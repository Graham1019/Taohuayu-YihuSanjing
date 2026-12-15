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
centroid out vec3 position, local, normal, tint;
centroid out vec2 uv;
centroid out float detail;
flat out int kind;
#include "wind.glsl"
#include "lake.glsl"
uniform vec4 season;
uniform bool island;
uniform bool clipLake;
uniform float breeze;
void rejectFace(){gl_Position=vec4(2,2,2,1);gl_ClipDistance[0]=-1.;}
vec3 rotateQ(vec4 q, vec3 v) { return v + 2.0*cross(q.xyz,cross(q.xyz,v)+q.w*v); }

void main(){
    vec3 p=inP, n=inN;
    kind=int(kindPart.x+.5);
    detail=kindPart.y; local=inP; uv=inUV;
    tint=inColor;
    vec3 pivot=posScale.xyz;
    if(kind==21) {
        if(season.w<.014){rejectFace();return;}
        p.y-=(1.-season.w)*max(0.,detail);
    }
    if(kind==18&&detail>0.)p.xz+=detail*(.023+.031*length(hand))*sin(5.2*seconds)*vec2(.8,-.6);
    if(island&&mode==2&&season.x<.999){
        if(season.x<timing.z){rejectFace();return;}
        p*=smoothstep(timing.z-.13,timing.z+.04,season.x);
    }
    if(kind==23||kind==24||kind==25||kind==26||kind==27||kind==33){
        float keep=kind==23?dot(season,vec4(.99,1.,.76,.024)):kind==24?dot(season,vec4(.98,1.,.85,.28)):
                    (kind==25||kind==33)?dot(season,vec4(.85,1.,.58,.016)):kind==27?season.y:dot(season,vec4(.48,1.,.25,0.));
        if((kind==27?timing.z:detail)>keep+.0001){rejectFace();return;}
    }
    if(kind==22||kind==23||kind==24||kind==25||kind==28||kind==33||kind==21){
        vec3 rest=pivot+rotateQ(rotation,p*posScale.w);
        // Season modulates the flutter amplitude. Scaling elapsed time
        // by a changing wind strength would reverse phase on a long visit.
        vec3 motion=worldWind(rest,seconds,hand);
        float flex=pow(clamp(p.y*.163,0.,1.),2.);
        if(kind==21||kind==22||kind==23)flex=max(flex,misc.w*.54*smoothstep(.65,2.25,length(p.xz))*smoothstep(.45,1.8,p.y));
        if(kind==25||kind==28||kind==33)flex=.54*pow(clamp(p.y*.91,0.,1.),2.);
        float wave=sin(2.14*seconds+rest.x*.45+rest.z*.53);
        if(kind!=21||posScale.x!=0.||posScale.z!=0.)
            pivot.xz+=(motion.xz+vec2(.57,.47)*wave*breeze)*flex*.031;
        if(kind==23||kind==24)
            p.y+=.012*uv.x*uv.x*sin(seconds*3.14+17.*detail+rest.x*2.1)*(.61+.162*length(hand));
    }
    if(kind==33&&inColor.b>.52)tint*=mix(vec3(1),vec3(.76,.87,1.06),season.y);
    if(kind==26||kind==27) {
        if(kind==26)pivot.y+=lakeHeight((pivot+rotateQ(rotation,p*posScale.w)).xz,seconds,hand);
        else p.xz+=max(0.,p.y)*.009*worldWind(pivot,seconds,hand).xz;
    }
    if(mode==2){
        float open=bloomProgress(bloomClock,timing);
        if(kind==2) {
            int i=int(kindPart.y+.5);
            if((int(timing.w+.5)&(1<<i))!=0){
                // Shared mask also clips all vertices in the depth pass.
                rejectFace();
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
        if(island&&timing.z>dot(season,vec4(1.,1.,.68,.013))){rejectFace();return;}
        p*=dot(season,vec4(1.,1.21,1.,.78));
        float young=smoothstep(.66,.99,timing.z);
        float aspect=.80+.39*fract(timing.z*13.19);
        p.z*=aspect;n.z/=aspect;
        tint=mix(tint,vec3(.57,.66,.24),.72*young);
        float a=sin(seconds*2.6+timing.z*39.+pivot.x*3.)*(.044+.021*length(hand));
        mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
        p.xy=turn*p.xy; n.xy=turn*n.xy;
        tint*=.84+.24*timing.z;
    }
    if(mode==8){
        float seed=fract(.537*detail+timing.z*2.594);
        float cover=season.y+.61*season.z;
        float growth=smoothstep(seed*.78,.205+seed*.78,cover);
        if(growth<.02){rejectFace();return;}
        float angle=timing.z*6.2831853+sin(seconds*2.16+seed*21.+pivot.z)*(.066+.026*length(hand));
        mat2 turn=mat2(cos(angle),sin(angle),-sin(angle),cos(angle));
        p.xz=turn*p.xz;n.xz=turn*n.xz;
        p*=growth;
        tint*=.84+.32*seed;
    }
    if(kind==32)tint=mix(vec3(.56,.121,.036),vec3(.986,.717,.164),timing.z);
    if(mode==5) {
        if(island){
            float keep=1.-.58*season.w-.098*season.z;
            if(timing.z>keep){rejectFace();return;}
            p*=1.+.094*season.y-.37*season.w;
        }
        vec3 w=worldWind(pivot,seconds,hand);
        p.xz+=uv.x*uv.x*w.xz*.005;
        tint*=.87+.22*timing.z;
    }
    if(mode==6) {
        if(island&&timing.z>season.x){rejectFace();return;}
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
    if((mode>=1&&mode<=3)||mode==8)
        position+=sway(mode==1?position:pivot,misc.x,misc.y,seconds,hand);
    if(island&&kind==29&&normal.y>.08)position.y+=season.w*.059*smoothstep(.08,.8,normal.y);
    // Give non-reflection draws a strictly positive distance as well as
    // disabling the GL plane. This keeps the submerged bed in the main pass
    // on software drivers that otherwise clip negative distances here.
    gl_ClipDistance[0]=clipLake ? position.y+.009 : 1.;
    gl_Position=vp*vec4(position,1.);
}
