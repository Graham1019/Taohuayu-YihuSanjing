#version 330 core
#include "westWave.glsl"
uniform vec3 eye,wind,drift;
uniform float seconds;
uniform vec4 climate;
uniform mat4 vp;
uniform int cells;
#include "waterline.glsl"
out vec3 world;
out vec2 longSlope;
void main(){
    const vec2 low=vec2(-3200.,-2690.),high=vec2(1480.,2360.);
    int i=gl_VertexID;
    if(cells==0){
        vec2 uv=vec2(i==1||i==2||i==4?1.:0.,i==2||i==4||i==5?1.:0.);
        vec2 p=mix(low,high,uv);
        world=vec3(p.x,0.,p.y);longSlope=vec2(0.);
    }else{
        ivec2 v=ivec2(i%(cells+1),i/(cells+1));
        vec2 q=vec2(v)-.5*float(cells);
        vec2 p=clamp(eye.xz+knot(q),low,high);
        if(v.x==0)p.x=low.x;
        if(v.x==cells)p.x=high.x;
        if(v.y==0)p.y=low.y;
        if(v.y==cells)p.y=high.y;
        vec3 wave=waves(p,eye);
        longSlope=wave.yz;
        world=vec3(p.x,wave.x,p.y);
    }
    gl_Position=vp*vec4(world-eye,1.);
}
