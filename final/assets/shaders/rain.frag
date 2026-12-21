#version 330 core
in vec2 q;
in vec4 tint;
layout(location=0) out vec4 color;
void main(){
    float opacity=1.-smoothstep(.13,1.,dot(q,q));
    color=vec4(tint.rgb,opacity*tint.a);
}
