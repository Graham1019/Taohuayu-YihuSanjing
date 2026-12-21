#version 330 core
uniform vec3 along, across, above;
out vec3 ray;
void main(){
    vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    ray=along+across*p.x+above*p.y;
    gl_Position=vec4(p,1.,1.);
}
