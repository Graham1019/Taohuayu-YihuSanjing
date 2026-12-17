#version 330 core
uniform vec3 eye;
uniform mat4 vp;
out vec3 world;
void main(){
    int i=gl_VertexID;
    vec2 uv=vec2(i==1||i==2||i==4?1.:0.,i==2||i==4||i==5?1.:0.);
    world=mix(vec3(-3200.,0.,-2690.),vec3(1480.,0.,2360.),vec3(uv.x,0.,uv.y));
    gl_Position=vp*vec4(world-eye,1.);
}
