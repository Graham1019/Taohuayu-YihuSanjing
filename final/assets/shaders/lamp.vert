#version 330 core
#include "atmosphere.glsl"
layout(location=0) in vec4 light;
uniform mat4 vp;
// Width, height, focal length in image heights.
uniform vec3 screen;
out vec2 uvLamp;
flat out vec3 energy;
void main(){
    vec3 p=light.xyz-eye;
    float d=max(length(p),.01);
    // Reject resolved, nearby bulbs. The maximum bias is less than a
    // lantern globe, so nearer stone, timber or a trunk can hide the glow.
    float diameter=screen.y*screen.z*sqrt(light.w*.303)/d;
    float flux=(1.-smoothstep(.8,3.84,diameter))*smoothstep(27.,82.,d);
    flux*=night+.148*hours.y+.073*hours.w;
    uvLamp=vec2(gl_VertexID%2,gl_VertexID/2)*2.-1.;
    if(flux<.0001){
        gl_Position=vec4(0.,-2.,1.,1.);
        energy=vec3(0.);
        return;
    }
    float lens=max(.682,screen.y/1060.);
    float radius=lens*(3.07+1.09*min(1.,diameter));
    vec4 clip=vp*vec4(p*(1.-.177/d),1.);
    gl_Position=clip+vec4(2.*uvLamp*radius*clip.w/screen.xy,0.,0.);
    float tea=rand2d(floor(light.xz*1.41));
    vec3 tint=mix(vec3(1.,.385,.082),vec3(1.,.736,.295),tea);
    float irradiance=light.w*screen.z*screen.z*1182000./(d*d);
    float peak=2.52*irradiance/(.794+irradiance);
    energy=atmosphere(tint*peak*flux,light.xyz,true);
}
