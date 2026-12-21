#version 330 core
// One invocation per frame. Work in the resolved, *main* colour attachment.
// R tracks linear fade progress. GB hold the last hit through fade-out.
// A is the hard pick for diagnostics. The CPU never polls this texture.
uniform sampler2D hdr, history;
uniform vec4 probe; // integer pixel xy, delta seconds, previous frame valid
out vec4 color;
void main(){
    ivec2 at=ivec2(probe.xy);
    vec4 before=probe.w>.5?texelFetch(history,ivec2(0),0):vec4(0.);
    bool hit=texelFetch(hdr,at,0).a<=.5;
    float amount=clamp(before.r+probe.z*(hit?1./.15:-1./.22),0.,1.);
    vec2 uv=(vec2(at)+.5)/vec2(textureSize(hdr,0));
    color=vec4(amount,hit?uv:before.gb,hit?1.:0.);
}
