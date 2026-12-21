#version 330 core
// Each colour channel is an independent per-sample coverage, never
// an interpolated ordinal. On a tie there is no unambiguous target.
uniform sampler2D coverage, history;
uniform bool stoneOnly;
uniform vec4 probe;
out vec4 color;
void main(){
    vec4 before=probe.w>.5?texelFetch(history,ivec2(0),0):vec4(0.);
    vec4 raw=texelFetch(coverage,ivec2(probe.xy),0);
    vec2 v=stoneOnly?vec2(1.-raw.a,0.):raw.rg;
    float hit=v.r>=.5&&v.r>v.g?1.:v.g>=.5&&v.g>v.r?2.:0.;
    bool same=hit==before.g||hit==0.;
    float amount=clamp((same?before.r:0.)+probe.z*(hit>0.?1./.15:-1./.22),0.,1.);
    color=vec4(amount,hit>0.?hit:before.g,0.,hit);
}
