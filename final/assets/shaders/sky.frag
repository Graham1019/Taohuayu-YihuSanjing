#version 330 core
in vec3 ray;
uniform sampler2D panorama;
uniform vec3 sun, eye;
uniform float seconds;
uniform bool groveArt;
layout(location=0) out vec4 color;
layout(location=1) out vec2 maskID;

#include "day.glsl"
void main(){
    maskID=vec2(0.);
    vec3 r=normalize(ray);
    vec2 uv=vec2(atan(r.z,r.x)*.15915494+.23,acos(clamp(r.y,-1.,1.))*.31830989);
    vec3 photo=pow(textureLod(panorama,uv,1.9).rgb,vec3(2.2));
    vec3 air=mistColor(r,sun);
    float h=max(r.y,0.);
    float rim=pow(sat(dot(r,sun)),7.);
    vec3 firmament=mix(air,zenith,1.-exp(-8.8*h))+.18*scatter*rim;
    // Two virtual cloud sheets. The common world-space projection includes eye
    // translation and works unchanged for the reflected viewpoint.
    vec2 p=(eye.xz+r.xz*max(100.,475.-eye.y)/max(.058,r.y))*.00346;
    p+=vec2(.0062,-.0011)*seconds;
    p=mat2(.922,-.387,.387,.922)*(p*vec2(.93,.62))+vec2(1.56,2.28);
    p+=.46*vec2(noise2d(p*2.3-.72),noise2d(p*2.15+.24));
    float a=rolling(p*.85);
    float b=rolling(p*vec2(1.38,1.78)+vec2(a*2.,.23));
    float density=.66*a+.34*b;
    float edge=smoothstep(.535,.77,density);
    float lobe=rolling(p*.97+vec2(.05,.09));
    float hole=smoothstep(.54,.84,lobe);
    vec3 cloud=mix(.74*air,scatter*1.32,sat(.29+5.1*(density-lobe)+.42*edge));
    firmament=mix(firmament,cloud,(.89*edge+.12*hole)*smoothstep(.052,.149,h)*(1.-.57*smoothstep(.42,.64,h)));
    firmament+=smoothstep(.49,.88,photo.b)*photo*.32;
    // Faint painted-looking, directionally continuous distant ridgelines.
    float az=atan(r.z,r.x);
    for(int i=0;i<3;++i){
        float layer=float(i);
        vec2 line=vec2(cos(az),sin(az))*(5.8+layer*1.53);
        float ridge=(rolling(line+layer*8.1)-.19)*(.25-.057*layer)-.012*layer;
        float mask=(1.-smoothstep(ridge-.0018,ridge+.0018,r.y))*smoothstep(-.079,.036,r.y);
        firmament=mix(firmament,mix(air,zenith,.39+.18*layer),mask*(.4+.165*layer));
    }
    float facing=sat(dot(r,sun));
    firmament+=scatter*(.57*pow(facing,63.)+6.5*smoothstep(.999875,.999957,facing));
    if(groveArt){
        vec3 pale=mix(vec3(.89,.85,.753),vec3(.056,.219,.382),smoothstep(.045,.49,h));
        firmament=mix(pale,firmament,.29);
        firmament+=pow(sat(density+.124),4.)*vec3(.65,.55,.37);
    }
    color=vec4(firmament,1.);
}
