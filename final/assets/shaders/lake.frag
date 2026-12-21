#version 330 core
in vec3 surfacePoint;
layout(location=0) out vec4 color;
layout(location=1) out vec2 maskID;

uniform vec3 eye,sun,hand;
uniform float seconds;
uniform vec4 rings[8];
uniform int ringCount;
uniform mat4 inverseVP,mirrorVP,sunlight;
uniform sampler2D behind, mirror, zBuffer;
uniform sampler2DShadow shadowMap;
#include "day.glsl"
#include "lake.glsl"
vec3 worldAt(vec2 coord,float depth){
    vec4 p=inverseVP*vec4(coord*2.-1.,depth*2.-1.,1.);
    return p.xyz/p.w;
}
float frameEdge(vec2 a){
    vec2 edge=min(a,1.-a);
    return smoothstep(.001,.048,min(edge.x,edge.y));
}
void main(){
    maskID=vec2(0.);
    vec3 V=normalize(eye-surfacePoint);
    float dist=length(eye-surfacePoint);
    vec2 w=surfacePoint.xz;
    float time=seconds;
    vec3 n=lakeNormal(w,seconds,hand);
    vec2 up=vec2(0);
    for(int i=0;i<8;++i){if(i>=ringCount)break;up+=lakeRing(w,rings[i]);}
    vec2 st=gl_FragCoord.xy/vec2(textureSize(behind,0));
    vec3 bed=worldAt(st,texture(zBuffer,st).x);
    float waterDepth=max(0.,surfacePoint.y-bed.y);
    float depth=clamp(dot(surfacePoint-bed,V),0.,53.);
    float open=smoothstep(.003,.24,waterDepth);
    vec2 s=w*vec2(4.47,9.66)+vec2(1.06*time,-time*.51);
    float waveA=noise2d(s+2.3*noise2d(s*.36+.14*time));
    float waveB=noise2d(s*vec2(2.2,3.1)-vec2(time*1.1,1.6*time));
    float waveC=noise2d(s.yx*.39+time*.18);
    vec2 fine=(vec2(waveA,waveB)+.51*waveC-.755)*(.035*breeze+.0035*length(hand));
    n.xz+=fine*mix(.41,1.,open)+up;
    n=normalize(n);
    vec2 grad=n.xz;
    vec2 warp=(grad+vec2(n.z,-n.x)*.18);
    vec2 offset=warp*mix(.23,.075,smoothstep(5.,64.,dist));
    vec2 bend=st+offset*open*frameEdge(st)*.40;
    vec3 hit=worldAt(bend,texture(zBuffer,bend).x);
    // Reject a screen-space candidate if it lies above this wave or in front.
    // At a grazing edge the undistorted opaque resolve is the safe fallback.
    float valid=smoothstep(.009,.17,surfacePoint.y-hit.y)*smoothstep(.002,.22,dot(surfacePoint-hit,V));
    vec3 bottom=mix(texture(behind,st).rgb,texture(behind,bend).rgb,valid);
    vec3 through=exp(-absorption*depth);
    vec4 q=mirrorVP*vec4(w.x,0.,w.y,1.);
    vec2 reflected=q.xy/q.w*.5+.5;
    vec2 reflUV=reflected+offset*vec2(1.,2.35)*frameEdge(reflected)*(.54+.46*open);
    vec3 image=texture(mirror,reflUV).rgb;
    float facing=sat(dot(n,V));
    float grazing=pow(1.-facing,4.6);
    float F=mix(.038,1.,grazing);
    // Include a soft, sky-coloured scattering layer in deep, clear water.
    float deep=smoothstep(.26,1.11,waterDepth);
    float weight=mix(F,.98,(.083+.53*(1.-facing)+.145*grazing)*open);
    weight=mix(weight,min(.91,weight+.16),deep*(1.-smoothstep(12.,20.,length(w))));
    vec3 sp=(sunlight*vec4(surfacePoint,1.)).xyz*.5+.5;
    float shadow=1.;
    if(max(abs(sp.x-.5),abs(sp.y-.5))<.494&&sp.z>0.&&sp.z<1.)
        shadow=texture(shadowMap,sp-vec3(0,0,.00054));
    vec3 opaque=mix(lakeTint*(.79+.21*shadow),bottom,through);
    vec3 h=normalize(V+sun);
    float sunspot=pow(sat(dot(h,n)),510.)*.71+pow(sat(dot(h,n)),1040.)*2.2;
    float pool=smoothstep(.59,.88,noise2d(w*.272+time*.03))*.58+.14;
    float glint=smoothstep(.763,.963,.44*waveB+.56*waveA)*(.037+.56*pow(1.-facing,3.))*pool;
    float ripple=(waveA-.5)*.032*(.7+waveB);
    image+=vec3(ripple)*smoothstep(9.,34.,dist);
    float crest=length(up);
    vec3 surface=mix(opaque,image,weight)*mix(.58,1.,smoothstep(.01,.52,image.b));
    surface+=shadow*(sunspot+.72*glint)*beam*(.4+.6*open);
    surface+=scatter*(.82*crest)*(.41+.59*shadow);
    float hazeSpan=1.-exp(-.0018*max(dist-165.,0.)-.000060*pow(max(dist-152.,0.),2.));
    color=vec4(mix(surface,mistColor(-V,sun),hazeSpan),1.);
}
