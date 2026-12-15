#version 330 core
in vec2 coord;
in vec4 paint;
out vec4 color;
uniform sampler2D font;
void main(){
    color=vec4(paint.rgb,paint.a*(coord.x<-.5?1.:texture(font,coord).r));
}
