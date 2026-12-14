#version 330 core
layout(location=0) in vec3 inP;
layout(location=1) in vec3 inN;
layout(location=2) in vec2 inUV;
layout(location=3) in vec3 inColor;
layout(location=4) in vec2 kindPart;
layout(location=5) in vec4 posScale;
layout(location=6) in vec4 rotation;
layout(location=7) in vec4 timing;
layout(location=8) in vec4 misc;
uniform mat4 vp;
uniform int mode;
uniform float seconds,bloomClock;
uniform vec3 hand;
out vec3 position, local, normal, tint;
out vec2 uv;
out float detail;
flat out int kind;
#include "wind.glsl"
vec3 rotateQ(vec4 q, vec3 v) { return v + 2.0*cross(q.xyz,cross(q.xyz,v)+q.w*v); }

void main(){
    vec3 p=inP, n=inN;
    kind=int(kindPart.x+.5);
    detail=kindPart.y; local=inP; uv=inUV;
    tint=inColor;
    vec3 pivot=posScale.xyz;
    if(mode==2){
        float open=bloomProgress(bloomClock,timing);
        if(kind==2) {
            int i=int(kindPart.y+.5);
            if((int(timing.w+.5)&(1<<i))!=0){
                // Shared mask also clips all vertices in the depth pass.
                gl_Position=vec4(2,2,2,1);
                return;
            }
            // Folding narrows the blade, while a curled rim closes around the flower centre.
            float width=mix(.44,1.,open);
            p.z*=width; n.z/=width;
            float h=(1.-open)*.011;
            p.y+=h*uv.x*(uv.x-.65);
            n.x-=n.y*h*(2.*uv.x-.65)/.052;
            vec4 q=petalRotation(kindPart.y,open,timing.z);
            p=rotateQ(q,p)*mix(.60,1.,open);
            p.y-=.0035*(1.-open);
            n=rotateQ(q,n);
            tint=mix(tint*vec3(.91,.37,.53),tint,open);
            tint.gb*=.79+.23*timing.z+.075*misc.z;
            tint.r*=.955+.045*timing.z;
        } else if(kind==3) { p.xz*=mix(.78,1.,open); } else if(kind==4||kind==5) {
            p*=mix(.14,1.,smoothstep(.18,.94,open));
        }
    }
    if(mode==3) {
        float young=smoothstep(.66,.99,timing.z);
        float aspect=.80+.39*fract(timing.z*13.19);
        p.z*=aspect;n.z/=aspect;
        tint=mix(tint,vec3(.57,.66,.24),.72*young);
        float a=sin(seconds*2.6+timing.z*39.+pivot.x*3.)*(.044+.021*length(hand));
        mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
        p.xy=turn*p.xy; n.xy=turn*n.xy;
        tint*=.84+.24*timing.z;
    }
    if(mode==5) {
        vec3 w=worldWind(pivot,seconds,hand);
        p.xz+=uv.x*uv.x*w.xz*.005;
        tint*=.87+.22*timing.z;
    }
    if(mode==6) {
        kind=11;
        tint=mix(vec3(.89,.57,.61),vec3(1.,.86,.87),timing.z);
    }
    if(mode==4) { tint.gb*=.79+.23*timing.z+.075*misc.z; tint.r*=.955+.045*timing.z; }
    if(kind==10) tint*=.72+.52*timing.z;
    // Inverse transpose of the vertical squash on the pre-scattered litter.
    if(kind==11){p.y*=.38; n.y/=.38;}
    if(kind==12||kind==13) tint*=vec3(.85+.41*timing.z,.82+.29*timing.z,.90+.24*misc.z);
    if(kind==14) tint=mix(tint,vec3(.98,.68,.16),smoothstep(.48,.74,timing.z));
    position=pivot+rotateQ(rotation,p*posScale.w);
    normal=rotateQ(rotation,n);
    if(mode>=1&&mode<=3)
        position+=sway(mode==1?position:pivot,misc.x,misc.y,seconds,hand);
    gl_Position=vp*vec4(position,1.);
}
