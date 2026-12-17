#version 330 core
#include "atmosphere.glsl"
in vec3 ray;
layout(location=0) out vec4 scene;
layout(location=1) out vec2 identity;
float stars(vec2 p,float threshold,float scale){
    vec2 cell=floor(p);
    float r=rand2d(cell);
    vec2 delta=fract(p)-.21-.58*vec2(rand2d(cell+38.),rand2d(cell-3.17));
    float shape=dot(delta,delta);
    float flux=pow(sat((r-threshold)/(1.-threshold)),3.);
    float twinkle=.9+.10*sin(2.6*seconds+r*4468.);
    return flux*twinkle*(exp(-shape*scale)+.083*exp(-shape*35.));
}
void main(){
    identity=vec2(0.);
    vec3 d=normalize(ray);
    float high=max(d.y,0.);
    float cosine=sat(dot(d,sun));
    float r=length(d-sun);
    vec3 result=baseSky(d);
    float nightCloud=night*smoothstep(.025,.22,high);
    if(nightCloud>.001){
        // Stereographic coordinates avoid an azimuth seam at true north.
        vec2 sphere=d.xz/(1.+high);
        float band=pow(1.-sat(abs(dot(d,normalize(vec3(.21,-.37,.96))))),8.);
        float gas=ink(sphere*.71);
        vec3 milk=vec3(.039,.043,.061)*max(0.,gas-.31)*band;
        float lights=stars(sphere*107.,.962,238.)+.22*stars(sphere*181.+18.,.914,140.);
        result+=nightCloud*sat(r*1.9)*(milk+lights*vec3(.96,1.05,1.29));
    }
    float radius=mix(.0126,.019,night);
    float edge=max(.00007,.83*fwidth(r));
    float disk=1.-smoothstep(radius-edge,radius+edge,r);
    float sunSet=hours.y+.72*hours.w;
    vec3 source=mix(mix(vec3(9.5,8.2,6.8),vec3(9.5,5.8,2.35),sunSet),vec3(1.89,1.82,1.58),night);
    if(night>.001&&r<.024){
        vec2 coords=(d.xy-sun.xy)*12.6;
        source*=mix(1.,.37+1.33*ink(coords+vec2(0.,.67)),night);
    }
    float profile=.079*exp(-r*6.)+.257*exp(-r*21.)+.74*exp(-r*71.);
    result+=source*(disk+.44*profile)*(1.-.998*obscured);
    // Two advected altitude bands, one broad and one finer with a warm rim.
    vec2 flow=seconds*wind.xz*.000121;
    vec2 sky=d.xz/max(.048,d.y+.068);
    vec2 q=sky*vec2(.074,.042)-flow;
    float lower=ink(q+vec2(.316,.531));
    float upper=ink(q*2.43+vec2(.21,.066)-flow*.86);
    float clouds=lower*.71+.29*upper;
    float threshold=.571+.048*night-.084*sunSet-.18*obscured;
    float over=smoothstep(threshold-.081,threshold+.069,clouds);
    float rim=1.-smoothstep(threshold-.066,threshold+.114,clouds);
    float streak=smoothstep(.43,.7,ink(sky*vec2(.037,.096)-flow*.52));
    float density=over*.91+streak*.22;
    density=sat(density*smoothstep(.004,.082,high)+obscured*.33);
    vec3 vapor=mix(vec3(.698,.762,.824),vec3(1.52,1.49,1.43),rim);
    float amber=sat(.26+cosine*1.3);
    vec3 ember=mix(vec3(.208,.118,.168),vec3(1.06,.235,.087),rim*amber);
    ember+=vec3(1.36,.674,.117)*pow(cosine,9.)*(.17+.73*rim);
    vapor=mix(vapor,ember,sunSet);
    vapor=mix(vapor,vec3(.028,.046,.085)+vec3(.145,.158,.177)*rim*pow(cosine,7.),night);
    vapor=mix(vapor,horizon*(.567+.528*rim),obscured*.92);
    result=mix(result,vapor,density);
    result=mix(horizonColor(d),result,smoothstep(-.021,.058,d.y));
    if(study)result=mix(vec3(.66),vec3(.33),high);
    scene=vec4(result,1);
}
