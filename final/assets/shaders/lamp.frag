#version 330 core
in vec2 uvLamp;
flat in vec3 energy;
layout(location=0) out vec4 scene;
void main(){
    float s=dot(uvLamp,uvLamp);
    float response=exp(-17.24*s)+.096*exp(-3.58*s);
    scene=vec4(energy*response*(1.-smoothstep(.67,1.,s)),0.);
}
