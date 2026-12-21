#version 330 core
layout(location=0) in vec2 lakeXZ;
uniform mat4 vp;
uniform vec3 hand;
uniform float seconds;
out vec3 surfacePoint;
#include "lake.glsl"
void main(){
    surfacePoint=vec3(lakeXZ.x,lakeHeight(lakeXZ,seconds,hand),lakeXZ.y);
    gl_Position=vp*vec4(surfacePoint,1.);
}
