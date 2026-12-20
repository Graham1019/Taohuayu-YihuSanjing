#version 330 core
in vec2 st;
out vec4 color;
uniform sampler2D hdr,zBuffer,veil;
uniform float exposure,nearD,farD,focus,aperture;
uniform bool economical,hasAir,lakeBloom;
uniform sampler2D shafts;
uniform float tangentY;
uniform vec4 season;
uniform vec4 lakeLight,lakeCover;
uniform bool neutral;
uniform sampler2D selection,coverage;
uniform bool tea,stoneOnly;
uniform bool allowHover,showCinnabar;
uniform float pixelScale;
float member(vec2 uv,bool porcelain){
    if(stoneOnly){
        // Match the GL_NEAREST mask sampler even though the HDR image
        // uses linear filtering for colour.
        ivec2 sz=textureSize(coverage,0);
        ivec2 p=clamp(ivec2(uv*vec2(sz)),ivec2(0),sz-1);
        return porcelain?0.:1.-texelFetch(coverage,p,0).a;
    }
    vec2 c=texture(coverage,uv).rg;
    return porcelain?c.g:c.r;
}
float linearZ(vec2 uv){
    float z=texture(zBuffer,uv).x;
    return nearD*farD/max(nearD,farD+z*(nearD-farD));
}
float luminance(vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
// Film toe and shoulder are driven by scene luminance. Use one
// gain for all three channels before rolling the highlights.
vec3 negativeDensity(vec3 v){
    float Y=luminance(v);
    float day=lakeLight.x+.86*lakeLight.w+.697*lakeLight.y;
    float amount=day*(1.-.507*lakeCover.w-.272*lakeCover.z);
    float response=Y*(Y+.052);
    float density=.256+1.161*response/(.0084+response);
    // Keep the very last stop of the lantern and the moon legible.
    density=mix(.61,density,smoothstep(.001,.025,Y));
    return v*mix(1.,density,amount);
}
vec3 displayColor(vec3 linear){
    vec3 v=max(vec3(0),linear*exposure);
    if(lakeBloom&&!neutral)v=negativeDensity(v);
    vec3 extra=max(vec3(0),v-.50);
    vec3 rolled=min(v,vec3(.50))+extra/(1.+extra*1.93);
    vec3 c=mix(vec3(luminance(rolled)),rolled,1.056);
    vec3 s=pow(max(vec3(.0001),c),vec3(1./2.2));
    return mix(vec3(.017,.023,.043),vec3(.997,.998,.999),smoothstep(-.13,1.17,s))*.26+.74*s;
}
// The passage is a display-referred ink wash. x is the transition clock,
// y the fixed travel direction and zw the current stone origin in UV.
uniform vec4 passage;

float ink(vec2 p){
    vec2 i=floor(p),u=fract(p);
    u=u*u*(3.-2.*u);
    vec4 h=fract((i.x+151.*i.y+vec4(0.,1.,151.,152.))*.1031);
    h*=h+33.33;
    h=fract(h*(2.*h));
    return mix(mix(h.x,h.y,u.x),mix(h.z,h.w,u.x),u.y);
}

// A few petals drawn only in the moving mist, never stored in the grove.
// Before the scene swap, their paths disengage from the old origin.
vec3 driftPetals(vec3 rgb,float t,float side,vec2 metric,float pixel){
    float age=t-.91;
    for(int i=0;i<6;++i){
        if(economical&&i==3)break;
        float j=float(i);
        vec2 seed=fract(vec2(.275,.41)+vec2(.618034,.382732)*j+vec2(0.,.1635*j*j));
        vec2 centre=vec2(.52,.5)+vec2(.786,.613)*(seed-.5);
        centre.x+=side*age*(.15+.15*seed.y);
        centre.y+=.058*sin(age*3.7+j*2.46)-.087*age*age;
        if(t<.76)centre=mix(passage.zw,centre,smoothstep(.14,.76,t));
        vec2 p=(st-centre)*metric;
        float radius=.009+.014*seed.y;
        if(dot(p,p)>radius*radius*2.55)continue;
        float turn=age*(3.1+j*.35)+j*4.07;
        float tilt=.51+.24*sin(turn)+.068*sin(2.*turn);
        float a=side*(.38+.88*sin(turn*.72));
        p=mat2(cos(a),sin(a),-sin(a),cos(a))*p/radius;
        p.y=(p.y-.12*p.x*p.x)/tilt;
        p.y*=1.1-.36*p.x;
        float notch=.17*smoothstep(.4,1.,p.x)*(1.-smoothstep(0.,.32,abs(p.y)));
        float aa=clamp(pixel/radius,.05,.53);
        float edge=1.-smoothstep(1.-aa,1.+aa,length(p)+notch);
        vec3 silk=mix(vec3(.85,.30,.34),vec3(1.,.875,.74),smoothstep(-1.,.8,p.x+.31*p.y));
        silk+=.108*(1.-smoothstep(.05,.52,abs(p.y)));
        silk-=vec3(.016,.085,.065)*(1.-smoothstep(.04,.22,abs(p.y+.24*p.x)));
        silk+=.11*smoothstep(.35,1.,length(p));
        float alpha=smoothstep(.18,.54,t-.032*j)*(1.-smoothstep(1.33,1.97,t+.02*j));
        rgb=mix(rgb,silk,(.64+.36*seed.y)*alpha*edge);
    }
    return rgb;
}
// Two translucent, vanishing ridgelines in the fog. A wash is denser
// immediately below its edge, then breaks up into the horizontal vapour.
float ridge(vec2 p,float seed,float width,float rise,float air){
    float x=p.x*width+seed;
    x+=.127*(ink(vec2(2.28*x+p.y*1.9,seed))-.5);
    float a=ink(vec2(x,seed+8.1));
    float b=ink(vec2(x*2.74,seed+3.4));
    float y=p.y+.15-rise-.10*abs(p.x)+.236*(a-.46)+.136*(b-.47);
    float inkline=ink(vec2(x*21.26,p.y*3.8+seed));
    y+=.066*(ink(vec2(7.53*x,p.y*1.9+seed))-.5)+.031*(inkline-.45);
    if(!economical)y+=.016*(ink(vec2(52.*x,seed+p.y*6.9))-.5);
    return (1.-smoothstep(-.027,.018,y+air*.042))*
            (.26+.74*smoothstep(-.164,-.046,y+air*.084))*(.905+.19*inkline);
}
vec3 cloudPassage(vec3 base,vec2 px){
    float t=passage.x, side=passage.y;
    bool opening=t>=.91;
    // Both fills use an explicit solid end, independent of corner distance.
    float phase=clamp(opening?(t-1.06)/.96:(t-.15)/.61,0.,1.);
    vec2 metric=vec2(px.y/px.x,1.);
    vec2 p=(st-.5)*metric;
    vec2 q=p-vec2(side*.153,.043)*(t-.91);
    const mat2 spin=mat2(.80,.60,-.60,.80);
    vec2 flow=vec2(ink(2.56*spin*q+3.8),ink(q*3.07-vec2(.23,8.4)))-.5;
    vec2 k=(q+.155*flow)*vec2(3.26,7.9);
    float bank=ink(k+vec2(.47,.52));
    k+=vec2(.41,-.74)*(bank-.5);
    float mid=ink(spin*k*2.14+vec2(t*.075,8.8));
    k+=.125*(mid-.5);
    float field=.53*bank+.31*mid+.16*ink(k*4.25);
    if(!economical)field+=.083*(ink(9.52*spin*k)-.5)+.045*(ink(k*22.8)-.5);
    float sweep=q.y-.22*q.x-.23*flow.x-.17*flow.y;
    float ribbon=1.-smoothstep(.02,.58,abs(sweep+.46*field-.23));
    float light=clamp(.44+.31*sweep+.39*(field-.5)+.21*q.x,0.,1.);
    vec3 sky=mix(vec3(.129,.272,.341),vec3(.758,.831,.815),light);
    vec3 cloud=mix(sky,vec3(.936,.895,.797),max(0.,.73*ribbon+.16*(field-.5)));
    float r=length(p-vec2(.462,.216));
    float sun=1.-smoothstep(.036,.044,r);
    cloud=mix(cloud,vec3(1.,.829,.596),sun*(1.-smoothstep(.57,.77,field)));
    cloud+=vec3(.095,.057,.023)*(1.-smoothstep(.03,.32,r));
    float farHill=ridge(p-vec2(side*.024,0.)*t,6.8,3.86,.185,field-.5);
    float nearHill=ridge(p-vec2(side*.042,0.)*t,9.6,4.54,-.042,field-.5);
    cloud=mix(cloud,vec3(.18,.36,.437),.44*farHill);
    cloud=mix(cloud,vec3(.085,.236,.328),.63*nearHill);
    cloud=mix(cloud,vec3(.892,.918,.876),.66*smoothstep(.19,.86,field-.12*sweep));
    cloud+=vec3(.074,.052,.024)*smoothstep(.54,.87,field+.23*q.x);
    cloud+=vec3(.078,.043,.009)*ribbon*(1.-smoothstep(.06,.60,length(p-vec2(.26,.13))));
    cloud-=.088*min(1.,dot(p,p));
    // Dry pigment in the final silk fibres.
    if(!economical)cloud+=.024*(ink((st-.5)*metric*390.)-.5);
    vec2 stretch=vec2(sqrt(metric.x),1.36);
    float farthest=length(stretch*max(passage.zw,1.-passage.zw));
    float distanceToStone=length((st-passage.zw)*stretch)/farthest;
    float front=phase*(.56+.49*phase);
    float plume=distanceToStone*(1.+.89*(field-.5)+.28*flow.y);
    float softness=.059+.467*phase;
    float wash=1.-smoothstep(front-softness,front+softness,plume);
    wash=mix(wash*smoothstep(0.,.26,phase),1.,smoothstep(.68,1.,phase));
    float coverage=opening?1.-wash:wash;
    if(t>=.76&&t<=1.06)coverage=1.;
    vec3 film=coverage>=1.?cloud:mix(base,cloud,coverage);
    film+=vec3(.34,.22,.098)*coverage*(1.-coverage);
    return driftPetals(film,t,side,metric,px.y);
}

// The upright and drop handles stand millimetres above a fitted brass
// plate. Their radiance is resolved over all covered samples, but the
// depth attachment returns just one. Recover both receiver depths only
// in mixed pixels and only across the narrow gap to the facing metal.
vec2 plateDepths(float depth,float fraction,vec2 px,float radius){
    if(fraction>=.999)return vec2(depth);
    vec2 levels=vec2(depth);
    const ivec2 stepXY[4]=ivec2[4](ivec2(1,0),ivec2(-1,0),ivec2(0,1),ivec2(0,-1));
    for(int i=0;i<4;++i){
        vec2 tap=st+px*vec2(stepXY[i]);
        float z=linearZ(tap);
        if(abs(z-depth)<radius){
            float a=texture(hdr,tap).a;
            if(a>1.99)levels.y=max(levels.y,z);
            if(a<=1.)levels.x=min(levels.x,z);
        }
    }
    return levels;
}

float horizonPair(vec2 z,float depth,float radius,float span){
    float left=depth-z.x,right=depth-z.y;
    float slope=max(0.,(left+right)*.5-.026*span);
    float mask=1.-smoothstep(.77*radius,2.1*radius,max(abs(left),abs(right)));
    return mask*slope*inversesqrt(slope*slope+span*span);
}

// Same paired horizon estimator, strength and physical radius. The
// ordinary six pairs can cast six distinct arcs inside the 7 mm wire.
float plateHorizon(vec2 levels,float fraction,float extent,float radius,float metersPerPixel,vec2 px){
    const int count=30;
    float total=0.;
    for(int i=0;i<count;++i){
        // A golden step on a half circle. The second tap is opposite.
        float a=1.94161104*(float(i)+.5);
        vec2 v=vec2(cos(a),sin(a))*mix(.29,1.,(float(i)+.5)/float(count));
        vec2 offset=px*v*extent;
        vec2 z=vec2(linearZ(st+offset),linearZ(st-offset));
        float span=max(length(v)*extent*metersPerPixel,.00002);
        float back=horizonPair(z,levels.y,radius,span);
        if(fraction<.999)back=mix(horizonPair(z,levels.x,radius,span),back,fraction);
        total+=back;
    }
    return total*(6./float(count));
}

void main(){
    vec2 px=1./vec2(textureSize(hdr,0));
    vec4 original=texture(hdr,st);
    vec3 c=original.rgb;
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
            vec2 z=vec2(linearZ(st+offset),linearZ(st-offset));
            float project=max(length(v)*extent*metersPerPixel,.00002);
            occlusion+=horizonPair(z,depth,radius,project);
        }
        if(lakeBloom&&original.a>1.001&&metersPerPixel<.00152){
            float plate=min(original.a-1.,1.);
            vec2 levels=plateDepths(depth,plate,px,radius);
            float fine=plateHorizon(levels,plate,extent,radius,metersPerPixel,px);
            occlusion=mix(fine,occlusion,smoothstep(.00048,.00152,metersPerPixel));
        }
        c*=1.-min(.46,occlusion*.134);
    }
    if(!economical&&lakeBloom){
        c+=texture(veil,st).rgb*.283;
    }else if(!economical){
        vec3 halo=texture(veil,st).rgb*3.;
        for(int j=0;j<8;++j){
            float a=float(j)*2.3999632;
            halo+=texture(veil,st+vec2(sin(a),cos(a))*px*(7.+float(j)*2.22)).rgb;
        }
        c+=halo*.0252;
    }
    if(hasAir){
        // Depth-aware reconstruction protects fine silhouettes and eaves.
        vec2 pixel=1./vec2(textureSize(shafts,0));
        float limit=min(depth,72.);
        vec4 air=vec4(0.);
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            vec4 f=texture(shafts,st+pixel*vec2(i,j)*.86);
            float d=(f.a-limit)/(1.+.25*limit);
            float w=1./(1.+d*d);
            air+=vec4(f.rgb,1.)*w;
        }
        c+=air.rgb/max(.002,air.a)*min(1.,limit*1.6);
    }
    vec2 q=st*2.-1.;
    c*=1.0-.043*dot(q,q)-.036*q.x*q.x*q.y*q.y;
    vec3 srgb=displayColor(c);
    // The rim is an inward edge of the resolved object. A foreground
    // occluder always wins, including where the surface meets the lake.
    if(allowHover||(passage.x>=0.&&passage.x<.76)){
        vec2 hover=texelFetch(selection,ivec2(0),0).rg;
        bool porcelain=allowHover?hover.g>1.5:tea;
        float amount=allowHover?smoothstep(0.,1.,hover.r):
            1.-smoothstep(.25,.75,passage.x);
        float coverageHere=amount>.001?member(st,porcelain):0.;
        if(amount>.001&&coverageHere>.001){
            vec2 d=px*clamp((porcelain?.96:1.42)*pixelScale,1.25,3.1);
            float edge=1.-min(min(member(st+vec2(d.x,0),porcelain),member(st-vec2(d.x,0),porcelain)),
                            min(member(st+vec2(0,d.y),porcelain),member(st-vec2(0,d.y),porcelain)));
            float onStone=amount*coverageHere;
            vec3 jade=mix(vec3(1.,.864,.573),vec3(.89,.99,.82),.56*season.z);
            float red=showCinnabar?smoothstep(.054,.19,srgb.r-max(srgb.g,srgb.b)):0.;
            vec3 warmth=vec3(.063,.054,.023)*float(showCinnabar)+red*vec3(.155,.076,.025);
            if(porcelain){jade=vec3(.997,.923,.717);warmth=vec3(.056,.078,.060);}
            srgb+=onStone*warmth*(1.-.31*season.w);
            srgb=mix(srgb,jade,.89*onStone*smoothstep(.035,.84,edge));
        }
    }
    if(passage.x>.15&&passage.x<2.02)srgb=cloudPassage(srgb,px);
    float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
    color=vec4(srgb+(grain-.5)/255.,1.);
}
