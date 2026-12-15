#version 330 core
layout(location=0) in vec2 point;
layout(location=1) in vec2 tex;
layout(location=2) in vec4 fill;
out vec2 coord;
out vec4 paint;
void main(){
    gl_Position=vec4(point,0,1);
    coord=tex;paint=fill;
}
