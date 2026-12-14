#version 330 core
uniform mat4 inverseVP;
uniform vec3 eye;
out vec3 ray;
void main(){
    vec2 p=vec2((gl_VertexID==1)?3.:-1.,(gl_VertexID==2)?3.:-1.);
    vec4 q=inverseVP*vec4(p,1.,1.);
    ray=q.xyz/q.w-eye;
    gl_Position=vec4(p,1.,1.);
}
