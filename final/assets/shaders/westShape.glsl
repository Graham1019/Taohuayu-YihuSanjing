layout(location=0) in vec3 vertex;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 coord;
layout(location=3) in vec3 albedo;
layout(location=4) in vec2 skin;
layout(location=5) in vec4 base;
layout(location=6) in vec4 rotate;
layout(location=7) in vec4 info;
layout(location=8) in float lamp;
out float spill;
uniform mat4 vp;
uniform vec3 origin,wind;
uniform vec4 season,climate;
uniform float seconds,snow;
uniform bool instanced;
out vec3 world, normalW, pigment;
out vec2 tex;
flat out vec2 id;
flat out vec4 objectInfo;
vec3 rotateBy(vec3 p){return p+2.*cross(rotate.xyz,cross(rotate.xyz,p)+rotate.w*p);}
#ifdef GARDEN
#include "plantVertex.glsl"
#else
out vec3 coat;
#endif
void main(){
    vec3 p=vertex,n=normal,col=albedo;
    int k=int(skin.x+.5);
#ifndef GARDEN
    coat=vertex;
    if(k==23){
        float t=seconds;
        float hello=smoothstep(.0,.176,info.x)*(1.-smoothstep(.66,1.51,info.x));
        float part=skin.y;
        if(part==2.){
            p.z+=coord.x*coord.x*(.033*sin(1.97*t+2.*coord.x)+.018*hello);
            p.y+=coord.x*coord.x*(.014*sin(2.45*t+coord.x)+.047*hello);
        }
        float breath=sin(t*2.73);
        if(part==0.)p.z*=1.+.033*breath*smoothstep(.075,.207,p.y);
        if(part>=3.){
            vec3 h=vec3(.119,.303,0.);
            p-=h;coat=p;
            if(part==10.){
                float open=smoothstep(.016,.222,info.x)*(1.-smoothstep(.398,.703,info.x));
                p.y-=open*.016*smoothstep(.026,.069,p.x);
                p.x-=open*.0017;
            }
            if(part==5.||part==6.){
                float blink=max(1.-smoothstep(.024,.119,abs(mod(t+.64,4.3)-2.15)),
                    1.-smoothstep(.018,.08,abs(mod(t+.64,8.6)-2.55)));
                p.y=mix(p.y,.012+.003*coord.x,blink*.98);
                p.x-=blink*.0061;
                if(part==6.)p.x-=blink*.026;
            }
            if(part==4.){
                float tip=smoothstep(.044,.101,p.y);
                p.x+=tip*.011*sin(11.5*t)*pow(.5+.5*sin(2.92*t+sign(p.z)),8.);
            }
            float pitch=.117+.036*sin(t*1.193)+.116*hello;
            float yaw=1.083+.139*sin(t*.775)+.062*cos(t*1.76)-.084*hello;
            mat2 incline=mat2(cos(pitch),sin(pitch),-sin(pitch),cos(pitch));
            mat2 turn=mat2(cos(yaw),sin(yaw),-sin(yaw),cos(yaw));
            p.xy=incline*p.xy;n.xy=incline*n.xy;
            p.xz=turn*p.xz;n.xz=turn*n.xz;
            p+=h+vec3(-.003*hello,.0024*breath+.008*hello,0.);
        }
    }else if(k==17){
        float tail=clamp(.35-p.x,0.,1.);
        float phase=seconds*(5.3+4.2*info.x*.16)+info.x*3.012+3.8*p.x;
        float sweep=tail*tail*(.149+.093*min(info.y,1.));
        p.z+=sweep*sin(phase);
        p.y+=.016*tail*cos(phase);
        n.x+=.31*tail*cos(phase)*normal.z;
        if(skin.y==1.)p.y+=.018*sin(phase*1.43)*abs(p.z)*6.;
    }else if(k==22){
        col*=info.rgb;
    }else if(k==18){
        float wing=max(0.,abs(p.z)-.029);
        float phase=seconds*36.*info.y+info.x;
        float beat=sin(phase)*.95*max(0.,cos(.24*phase)+.51);
        p.y+=wing*sin(beat);
        p.z=sign(p.z)*(min(abs(p.z),.029)+wing*cos(beat));
    }else if(k==19){
        if(skin.y==4.){
            float a=sin(seconds*1.124+.864)*.098;
            mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
            vec2 hip=vec2(-2.343,.746);
            p.xy=hip+turn*(p.xy-hip);n.xy=turn*n.xy;
        }
        if(skin.y==5.){
            vec3 anchor=vec3(-2.689,.576,.597);
            float a=sin(seconds*1.124+.864)*(-.193);
            mat2 pivot=mat2(cos(a),sin(a),-sin(a),cos(a));
            p.xz=anchor.xz+pivot*(p.xz-anchor.xz);
            p.y+=.083*(p.z-anchor.z)*cos(seconds*1.124+.864);
            n.xz=pivot*n.xz;
        }
        if(skin.y==2.){
            vec3 o=vec3(-1.89,.648,.665);
            float a=.36*sin(info.y);
            mat2 pivot=mat2(cos(a),sin(a),-sin(a),cos(a));
            p.xz=o.xz+pivot*(p.xz-o.xz);
            p.y+=.129*(p.z-o.z)*max(0.,-cos(info.y));
            n.xz=pivot*n.xz;
        }
        float roll=sin(seconds*1.85+info.z*1.7244)*(.014+.003*length(wind.xz));
        p.y+=p.z*roll+.0093*p.x*cos(seconds*2.01+info.z);
    }
#endif
    if(instanced){
        p=base.xyz+rotateBy(p*base.w);
        n=rotateBy(n);
    }
#ifdef GARDEN
    plantVertex(p,n,col,coord,skin.x,skin.y,info,base);
#else
    // An actual lip on tiles, masonry coping and timber rails.
    if(snow>0.&&k>=4&&k<=7){
        p.y+=snow*snow*smoothstep(.29,.956,n.y)*(k==7?.047:.026);
    }
#endif
    gl_Position=vp*vec4(p-origin,1.);
    gl_ClipDistance[0]=p.y-.002;
    spill=instanced?0.:lamp;
    world=p;normalW=n;pigment=col;tex=coord;id=skin;objectInfo=info;
}
