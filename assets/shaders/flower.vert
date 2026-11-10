#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texCoord;
uniform mat4 model,view,projection;
out vec3 worldNormal;
out vec2 uv;
void main(){worldNormal=transpose(inverse(mat3(model)))*normal;uv=texCoord;gl_Position=projection*view*model*vec4(position,1);}
