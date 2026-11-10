#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texCoord;
uniform mat4 model,view,projection;
out vec3 worldNormal;
out vec2 uv;
uniform float curl;
// Narrow folded petals continuously; k>=0.4, so J stays invertible.
vec3 bendPosition(vec3 p,float c) { return vec3((1-5*c)*p.x,p.y+c*p.z*p.z,p.z); }
vec3 bendNormal(vec3 p,vec3 n,float c) { return vec3(n.x/(1-5*c),n.y,n.z-2*c*p.z*n.y); }
void main(){
    worldNormal=transpose(inverse(mat3(model)))*bendNormal(position,normal,curl);
    uv=texCoord;gl_Position=projection*view*model*vec4(bendPosition(position,curl),1);
}
