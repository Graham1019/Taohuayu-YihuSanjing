#version 330 core
// Reconstruct a view-space ray from the camera basis. Only exposed paving
// receives this second reflection. Traces that leave the frame keep the
// sky term already evaluated by the stone material.
uniform sampler2D behind,zBuffer,paper;
uniform float nearClip,farClip;
uniform vec3 along,across,above,eye;
in vec2 st;
out vec4 layer;
float depth(vec2 at){
    float z=texture(zBuffer,at).x;
    return nearClip*farClip/max(nearClip,farClip*(1.-z)+z*nearClip);
}
vec2 projectPoint(vec3 p,vec2 scale){
    return vec2(.5)+scale*p.xy/max(.001,p.z);
}
void main(){
    layer=vec4(0.);
    vec2 uv=st*2.-1.;
    vec2 scales=vec2(length(across),length(above));
    float z=depth(st);
    vec3 start=vec3(uv*scales,1.)*z;
    vec3 localNormal=cross(dFdx(start),dFdy(start));
    float film=-texture(behind,st).a;
    if(film<.013||z>45.)return;
    vec3 az=vec3(0.,above.y/scales.y,along.y);
    vec3 n=localNormal*inversesqrt(max(1.e-12,dot(localNormal,localNormal)));
    n*=sign(dot(n,az));
    if(dot(n,az)<.917)n=az;
    vec2 xz=eye.xz+(along.xz+across.xz*uv.x+above.xz*uv.y)*z;
    vec2 bump=textureLod(paper,xz*.047,.61).ab-.5;
    n=normalize(mix(az,n,.72)+vec3(bump*.041,0.));
    vec3 incident=normalize(start);
    float ndv=clamp(dot(-incident,n),0.,1.);
    if(ndv<.045)return;
    vec3 ray=reflect(incident,n);
    vec2 lens=.5/scales;
    start+=n*max(.013,.0018*z);
    float stride=clamp(.020*z,.067,.22);
    float lo=0.,travel=stride;
    vec2 hit=vec2(-1.);
    float confidence=0.;
    for(int i=0;i<24;i++){
        vec3 p=start+ray*travel;
        vec2 q=projectPoint(p,lens);
        if(p.z<nearClip||any(lessThan(q,vec2(.001)))||any(greaterThan(q,vec2(.999))))break;
        float gap=p.z-depth(q);
        if(gap>0.){
            // Step across a silhouette only when the refined endpoint
            // continues the same surface. Reject foreground occluders.
            float hi=travel;
            for(int j=0;j<5;++j){
                float mid=.5*(lo+hi);
                vec3 r=start+ray*mid;
                if(r.z>depth(projectPoint(r,lens)))hi=mid;
                else lo=mid;
            }
            vec3 end=start+ray*hi;
            hit=projectPoint(end,lens);
            float mismatch=abs(depth(hit)-end.z);
            float tol=.115+.026*end.z;
            confidence=1.-smoothstep(tol*.1,tol,mismatch);
            confidence*=smoothstep(.06,.28,hi)*(1.-smoothstep(13.,31.,hi));
            break;
        }
        lo=travel;
        stride*=1.177;
        travel+=stride;
        if(travel>31.)break;
    }
    if(confidence<=.001)return;
    vec2 edge=.5-abs(.5-hit);
    confidence*=smoothstep(.004,.115,min(edge.x,edge.y))*(1.-smoothstep(26.,45.,z));
    float weight=film*(.16+.637*pow(1.-ndv,2.5))*confidence;
    vec2 spread=(1.27+min(4.,travel*.48))/vec2(textureSize(behind,0));
    vec3 glimmer=texture(behind,hit).rgb*.4;
    for(int j=-1;j<=1;j+=2){
        glimmer+=.15*texture(behind,hit+float(j)*spread*vec2(.63,.55)).rgb;
        glimmer+=.15*texture(behind,hit+float(j)*spread*vec2(.17,-1.)).rgb;
    }
    layer=vec4(min(glimmer,vec3(3.1)),weight);
}
