#version 330 core
layout(location=0) in vec3 worldPosition;
layout(location=1) in vec3 color;
uniform mat4 view;
uniform mat4 projection;
out vec3 lineColor;
void main(){ lineColor=color;gl_Position=projection*view*vec4(worldPosition,1); }
