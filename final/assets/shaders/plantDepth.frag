#version 330 core
uniform sampler2D foliageMap;
uniform vec4 climate;
uniform float seconds;
uniform bool economy;
in vec2 tex;
flat in vec2 id;
#include "plantFragment.glsl"
void main(){
    // The five verge stones rise 15–29 mm. Their short ground shadows
    // flicker across the paving under the landscape shadow filter.
    // Skip only these casters. Keep eye and reflection depth and shading.
    if(id.x==57.&&id.y>=2.)discard;
    plantDepth(tex,id.x);
}
