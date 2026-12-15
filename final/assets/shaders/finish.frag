#version 330 core
in vec2 st;
out vec4 color;
uniform sampler2D hdr,zBuffer,veil;
uniform float exposure,nearD,farD,focus,aperture;
uniform bool economical;
uniform float tangentY;
uniform vec4 season;
float linearZ(vec2 uv){
    float z=texture(zBuffer,uv).x;
    return nearD*farD/max(nearD,farD+z*(nearD-farD));
}
float luminance(vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
vec3 displayColor(vec3 linear){
    vec3 v=max(vec3(0),linear*exposure);
    vec3 extra=max(vec3(0),v-.50);
    vec3 rolled=min(v,vec3(.50))+extra/(1.+extra*1.93);
    vec3 c=mix(vec3(luminance(rolled)),rolled,1.056);
    vec3 s=pow(max(vec3(.0001),c),vec3(1./2.2));
    return mix(vec3(.017,.023,.043),vec3(.997,.998,.999),smoothstep(-.13,1.17,s))*.26+.74*s;
}
void main(){
    vec2 px=1./vec2(textureSize(hdr,0));
    vec3 c=texture(hdr,st).rgb;
    float depth=linearZ(st);
    vec3 sum=c;
    if(aperture>0.&&focus>0.){
        float coc=abs(focus-depth)/max(depth,.021);
        float rad=aperture*min(11.,smoothstep(.21,.71,coc)*9.)/(1080.*px.y);
        if(rad>.25){
            vec2 dir=vec2(.983,.182);
            float weight=1.;
            for(int k=0;k<16;++k){
                dir=mat2(-.73737,.67549,-.67549,-.73737)*dir;
                vec2 p=st+dir*(sqrt((float(k)+.6)/16.)*rad)*px;
                float sampleDepth=linearZ(p);
                float w=.18+.82*smoothstep(.12,.52,abs(focus-sampleDepth)/max(sampleDepth,.01));
                sum+=texture(hdr,p).rgb*w;weight+=w;
            }
            c=sum/weight;
        }
    }
    if(!economical&&depth<132.) {
        // Paired horizon samples. Opposite sides cancel on a smooth sloping
        // face; a discontinuity beyond the local radius contributes nothing.
        float radius=clamp(.0186*depth,.024,.44);
        float metersPerPixel=depth*px.y*tangentY*2.;
        float extent=clamp(radius/metersPerPixel,1.8,19.);
        float occlusion=0.;
        for(int k=0;k<6;++k){
            float a=2.39996323*float(k);
            vec2 v=vec2(cos(a),sin(a))*mix(.29,1.,float(k)/5.);
            vec2 offset=px*v*extent;
            float left=depth-linearZ(st+offset),right=depth-linearZ(st-offset);
            float project=max(length(v)*extent*metersPerPixel,.00002);
            float slope=max(0.,(left+right)*.5-.026*project);
            float mask=1.-smoothstep(.77*radius,2.1*radius,max(abs(left),abs(right)));
            occlusion+=mask*slope*inversesqrt(slope*slope+project*project);
        }
        c*=1.-min(.46,occlusion*.134);
    }
    if(!economical){
        vec3 halo=texture(veil,st).rgb*3.;
        for(int j=0;j<8;++j){
            float a=float(j)*2.3999632;
            halo+=texture(veil,st+vec2(sin(a),cos(a))*px*(7.+float(j)*2.22)).rgb;
        }
        c+=halo*.0211;
    }
    vec2 q=st*2.-1.;
    c*=1.0-.043*dot(q,q)-.036*q.x*q.x*q.y*q.y;
    vec3 srgb=displayColor(c);
    float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
    color=vec4(srgb+(grain-.5)/255.,1.);
}
