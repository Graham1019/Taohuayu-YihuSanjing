#version 330 core
uniform sampler2D foliageMap;
uniform vec4 climate;
uniform float seconds;
uniform bool economy;
in vec2 tex;
flat in vec2 id;
#include "plantFragment.glsl"
void main(){plantDepth(tex,id.x);}
