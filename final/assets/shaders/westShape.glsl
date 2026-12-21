layout(location=0) in vec3 vertex;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 coord;
layout(location=3) in vec3 albedo;
layout(location=4) in vec2 skin;
layout(location=5) in vec4 base;
layout(location=6) in vec4 rotate;
layout(location=7) in vec4 info;
layout(location=8) in float lamp;
layout(location=9) in vec4 grain;
#ifndef GARDEN
layout(location=10) in vec4 transfer;
layout(location=11) in vec4 courtyard;
centroid out vec4 bounceLightField;
out vec4 tangentW;
// A subpixel riser can miss the pixel centre by many triangle widths.
// Sample the baked visibility inside its covered MSAA footprint.
centroid out vec4 contactLight;
// Keep pigment and position on the same covered point below.
noperspective centroid out vec3 coveredDetail;
noperspective centroid out vec4 coveredPosition;
uniform float detailWeight;
out float detailField;
#else
out vec4 barkAxis;
#endif
out float spill;
uniform mat4 vp;
uniform vec3 origin,wind,hammer;
uniform vec4 season,climate,hours;
uniform float seconds,snow,night;
uniform bool instanced;
out vec3 world, normalW, pigment;
out vec2 tex;
flat out vec2 id;
flat out vec4 objectInfo;
vec3 rotateBy(vec3 p){return p+2.*cross(rotate.xyz,cross(rotate.xyz,p)+rotate.w*p);}
out vec3 coat;
uniform vec3 lakeViewer,drift;
uniform bool chart;
#include "westWave.glsl"
#include "waterline.glsl"
// Locate the exact non-uniform grid triangle under this vertex. An
// analytic wave evaluated directly at the leaf diverges from the mesh on
// the coarse outer rings. The diagonal here follows RippleGrid's a--c.
vec3 waterline(vec2 p){
    vec2 d=p-lakeViewer.xz;
    if(chart||lakeViewer.y>=58.||dot(d,d)>=37.75*37.75)return vec3(0.);
    vec2 lo=vec2(0.),hi=vec2(88.);
    for(int j=0;j<7;++j){
        vec2 q=floor((lo+hi)*.5);
        bvec2 low=lessThanEqual(knot(q),abs(d));
        lo=mix(lo,q,low);
        hi=mix(q,hi,low);
    }
    vec2 a=mix(-hi,lo,greaterThanEqual(d,vec2(0.)));
    vec2 x=lakeViewer.xz+knot(a);
    vec2 y=lakeViewer.xz+knot(a+1.);
    vec2 s=clamp((p-x)/(y-x),0.,1.);
    vec2 z=s.x>=s.y?vec2(y.x,x.y):vec2(x.x,y.y);
    float top=min(s.x,s.y),baseWeight=1.-max(s.x,s.y);
    return waves(x,lakeViewer)*baseWeight+waves(y,lakeViewer)*top+
           waves(z,lakeViewer)*abs(s.x-s.y);
}
#ifdef GARDEN
#include "plantVertex.glsl"
#else
uniform sampler2D rooftops;
uniform vec4 roofBounds;
// Displace a welded point equally across every split normal or UV seam.
// The height map is drawn once with snow disabled. For an eave with
// hard normals this keeps its side attached as the upper edge rises.
float accretion(vec3 p){
    vec2 local=p.xz-lakeViewer.xz;
    float d=max(abs(local.x),abs(local.y));
    if(d>33.)return 0.;
    vec2 uv=(p.xz-roofBounds.xy)*vec2(roofBounds.z,-roofBounds.z)+.5;
    if(any(lessThan(uv,vec2(.002)))||any(greaterThan(uv,vec2(.998))))return 0.;
    vec2 at=uv*vec2(textureSize(rooftops,0))-.5;
    ivec2 ij=ivec2(floor(at));
    vec4 near=vec4(texelFetch(rooftops,ij,0).r,texelFetch(rooftops,ij+ivec2(1,0),0).r,
                   texelFetch(rooftops,ij+ivec2(0,1),0).r,texelFetch(rooftops,ij+ivec2(1),0).r);
    vec4 loaded=smoothstep(-.073,.006,vec4(p.y-512.)+near*576.);
    vec2 f=fract(at);
    vec2 row=mix(loaded.xz,loaded.yw,f.x);
    return mix(row.x,row.y,f.y)*(1.-smoothstep(22.,33.,d));
}

#endif
void main(){
    vec3 p=vertex,n=normal,col=albedo;
    int k=int(skin.x+.5);
    coat=vertex;
#ifndef GARDEN
    vec3 fibre=grain.xyz;
    // The top pair of rope ends is fixed to the transverse beam.
    if(k==12&&skin.y==246.){
        float h=smoothstep(.817,.902,p.y);
        float time=seconds+.176*p.x;
        p.x+=h*(.004*cos(13.*time)+.003*sin(4.8*time));
        p.z+=h*.005*sin(9.71*time);
        p.y+=h*.007*cos(8.31*time);
        // Withdraw the flame into the candle as daylight returns. In a
        // depth-only pass an unbound hours vector also extinguishes it.
        p.y-=.155*(1.-smoothstep(0.,.142,hours.y+hours.z+hours.w));
    }
    if(skin.y == -18.)p+=hammer;
    if(skin.y == -19. && p.y < 13.5)p+=hammer;
    if(skin.y==233.||skin.y==234.||skin.y== -233.)
        p.y+=.77*smoothstep(.27,.972,night);
    if(k==25){
        int type=int(skin.y*.1+.002);
        int slot=int(skin.y+.5)-10*type;
        float beat=seconds*(1.+.039*info.w)+info.w;
        if(slot==6||slot==7){
            vec3 baseCoat=type==0?vec3(.895,.371,.155):(type==1||type==3)?
                vec3(.196,.293,.389):vec3(.975,.872,.724);
            col=clamp(col/baseCoat*info.rgb,.002,.985);
        }
        // The photographer's head, hands, lens and sleeves share a
        // pivot. The shutter never slips between the eye and the camera.
        if(slot==2||(type==0&&(slot==3||slot==7))){
            vec3 pivot=type==0?vec3(0.,1.422,0.):(type==1||type==3)?
                vec3(-.0436,1.447,.005):vec3(-.0279,1.403,-.0096);
            float yaw=type==0?.041*sin(.994*beat)+.016*sin(.397*beat):
                .142*sin(.739*beat)+.074*cos(.393*beat);
            float pitch=type==0?.024+.032*sin(.49*beat):.028*sin(.517*beat+.5);
            if(type==3){
                // A glance at the view, then back to the sketch.
                float glance=smoothstep(.42,.91,cos(.673*beat));
                pitch+=mix(-.113,.341,glance);
                yaw*=mix(.271,1.09,glance);
            }
            mat2 turn=mat2(cos(yaw),sin(yaw),-sin(yaw),cos(yaw));
            mat2 tilt=mat2(cos(pitch),sin(pitch),-sin(pitch),cos(pitch));
            p-=pivot;p.xy=tilt*p.xy;p.xz=turn*p.xz;p+=pivot;
            n.xy=tilt*n.xy;n.xz=turn*n.xz;
        }
        float gust=min(1.,length(wind.xz)*.247);
        if(type==3&&slot==8){
            // Pivot the pencil about the fingers. Fades out on the upstroke.
            float stroke=.124*sin(beat*7.11)+.084*cos(beat*3.37);
            p.z+=stroke*(1.209-p.y);
            n.y+=stroke*n.z;
        }
        if(slot==4){
            vec3 pivot=vec3(.177785,1.14359,.183551);
            float tilt=.023*sin(1.57*beat)+.029*gust*cos(4.16*beat);
            if(type==4)tilt+=.071*sin(3.171*beat);
            mat2 lean=mat2(cos(tilt),sin(tilt),-sin(tilt),cos(tilt));
            p-=pivot;p.zy=lean*p.zy;p+=pivot;n.zy=lean*n.zy;
        }
        if(slot==5){
            float hem=1.-smoothstep(.27,.91,p.y);
            p.z+=hem*hem*(.004+gust*.017)*sin(2.42*beat-6.95*p.y+6.*p.x);
        }
        p.y+=.0042*sin(2.093*beat)*smoothstep(.925,1.427,p.y);
    }else if(k==27&&(skin.y==11.||skin.y==12.)){
        vec2 centre=vec2(.986,skin.y==11.?-.338:.562);
        float swing=.411*(1.-cos(seconds*4.638))*smoothstep(.011,.271,climate.x);
        mat2 sweep=mat2(cos(swing),sin(swing),-sin(swing),cos(swing));
        p.yz=centre+sweep*(p.yz-centre);
        n.yz=sweep*n.yz;
    }else if(k==23){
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
            if(part==10.||part==11.){
                float open=smoothstep(.016,.222,info.x)*(1.-smoothstep(.398,.703,info.x));
                p.y-=open*.016*smoothstep(.026,.069,p.x);
                p.x+=open*(part==11.?.0046:-.0017);
                if(part==11.)p.y+=.0024*open;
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
        float sideOffset=p.z;
        float phase=seconds*(5.3+4.2*info.x*.16)+info.x*3.012+3.8*p.x;
        float amplitude=.149+.093*min(info.y,1.);
        float sweep=tail*tail*amplitude;
        float bend=sweep*sin(phase);
        float lateral=(-2.*tail*amplitude)*sin(phase)+3.8*sweep*cos(phase);
        float heave=tail>0.?-.016*(cos(phase)+3.8*tail*sin(phase)):0.;
        p.z+=bend;
        p.y+=.016*tail*cos(phase);
        // Inverse-transpose of the axial displacement, including heave.
        n.x-=lateral*n.z+heave*n.y;
        if(skin.y==1.||skin.y==3.){
            float beat=phase*1.43;
            float freeEdge=smoothstep(.036,.127,abs(sideOffset));
            float flick=.018*abs(sideOffset)*6.*freeEdge;
            p.y+=flick*sin(beat);
            n.x-=flick*5.434*cos(beat)*n.y;
            n.z-=.108*freeEdge*sign(sideOffset)*sin(beat)*n.y;
        }
        n=normalize(n);
    }else if(k==22){
        col*=info.rgb;
    }else if(k==18){
        float wing=max(0.,abs(p.z)-.029);
        float phase=seconds*36.*info.y+info.x;
        float beat=sin(phase)*.95*max(0.,cos(.24*phase)+.51);
        p.y+=wing*sin(beat);
        p.z=sign(p.z)*(min(abs(p.z),.029)+wing*cos(beat));
    }else if(k==24&&skin.y>0.){
        // Transform in a plane normal to the body axis. Decompose the
        // resting feather into upper arm, forearm and hand contributions.
        float side=sign(p.z),l=abs(p.z);
        float beat=info.x,fold=1.-info.y;
        vec2 A=vec2(.027,.047);
        vec2 B=A+.195*vec2(cos(.192),sin(.192));
        vec2 C=B+.235*vec2(cos(.019),sin(.019));
        float a=.628*beat+.19*fold,b=.903*beat-.186*fold,c=.945*beat-.943*fold;
        mat2 u=mat2(cos(a),sin(a),-sin(a),cos(a));
        mat2 v=mat2(cos(b),sin(b),-sin(b),cos(b));
        mat2 w=mat2(cos(c),sin(c),-sin(c),cos(c));
        vec2 elbow=A+u*(B-A);
        vec2 wrist=elbow+(v*(C-B))*(1.-.111*fold);
        vec2 t=vec2(l,p.y);
        float lower=smoothstep(B.x-.046,B.x+.046,l);
        float hand=smoothstep(C.x-.038,C.x+.038,l);
        vec2 f=mix(mix(A+u*(t-A),elbow+v*(t-B),lower),wrist+w*(t-C),hand);
        p.zy=vec2(side*f.x,f.y);
        p.x-=fold*(.058*lower-.04*hand+.082*smoothstep(C.x,C.x+.18,l));
        vec2 face=vec2(n.z*side,n.y);
        vec2 m=mix(mix(u*face,v*face,lower),w*face,hand);
        n.zy=vec2(side*m.x,m.y);
    }else if(k==19){
        float strokeTime=seconds*1.124+.864+info.y*(info.w<0.?1.:0.);
        if(info.w<0.&&col.r>col.b*2.&&col.g>col.b*1.8)
            col*=vec3(.91+.09*sin(info.z*5.),1.+.082*cos(info.z*4.),1.+.18*cos(info.z));
        if(skin.y==4.){
            float a=sin(strokeTime)*.098;
            mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
            vec2 hip=vec2(-2.343,.746);
            p.xy=hip+turn*(p.xy-hip);n.xy=turn*n.xy;
        }
        if(skin.y==5.){
            vec3 anchor=vec3(-2.689,.576,.597);
            float a=sin(strokeTime)*(-.193);
            mat2 pivot=mat2(cos(a),sin(a),-sin(a),cos(a));
            p.xz=anchor.xz+pivot*(p.xz-anchor.xz);
            p.y+=.083*(p.z-anchor.z)*cos(strokeTime);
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
        float end=info.w==3.?-4.056:-3.577;
        float attach=smoothstep(end,-2.871,p.x);
        float attachment=skin.y==9.?attach:1.;
        float pitch=.0093*cos(seconds*2.01+info.z);
        float height=p.z*roll+p.x*pitch;
        if(info.w>1.5){
            float t=clamp((p.x-end)/(-2.871-end),0.,1.);
            float slope=skin.y==9.?6.*t*(1.-t)/(-2.871-end):0.;
            vec2 d=attachment*vec2(pitch,roll)+vec2(slope*height,0.);
            n.xz-=d*n.y;
            fibre.y+=dot(fibre.xz,d);
        }
        p.y+=attachment*height;
    }
#endif
    if(instanced){
        if(k==25&&dot(rotate.xz,rotate.xz)>1.e-10){
            // The shortest swing component stores the deck normal. Twist
            // gives upright heading. Only soles follow both cross slopes.
            vec3 surface=rotateBy(vec3(0,1,0));
            vec2 slope=-surface.xz/surface.y;
            vec2 yaw=normalize(rotate.yw);
            float c=1.-2.*yaw.x*yaw.x,s=2.*yaw.x*yaw.y;
            mat2 frame=mat2(c,-s,s,c);
            p.xz=frame*p.xz;n.xz=frame*n.xz;
            float ankle=1.-smoothstep(.072,.283,p.y);
            p.y+=dot(slope,p.xz)*ankle;
            n.xz-=n.y*slope*ankle;
            p=p*base.w+base.xyz;
        }else{
            p=base.xyz+rotateBy(p*base.w);
            n=rotateBy(n);
        }
    }
#ifdef GARDEN
    plantVertex(p,n,col,coord,skin.x,skin.y,info,base);
    barkAxis=vec4(instanced?rotateBy(grain.xyz):grain.xyz,grain.w);
#else
    if(k==22&&info.w<0.){
        vec3 w=waterline(p.xz);
        p.y-=info.w*w.x;
        n.xz-=info.w*w.yz*n.y;
    }
    if(k==26){
        // The wind-polished edge disappears into the real slat below it.
        float depth=smoothstep(.014,.953,snow);
        p-=(albedo-.5)*(.25*(1.-depth));
        if(skin.y==337.){
            // More slush stays in the hollows than on the rounded edges.
            // Use the common source position so neighbouring UV islands
            // never open as the upper layer loses its last few millimetres.
            float melt=1.-smoothstep(.077,.39,snow);
            float pocket=.61+.21*sin(vertex.z*34.+vertex.x*17.)+.18*cos(vertex.x*43.);
            p.y-=melt*(.008+.015*pocket);
        }
        if(depth<.0001)p=vec3(0.,-20.,0.);
        col=vec3(.89,.931,.971);
    }
    // An actual lip on tiles, masonry coping and timber rails.
    // The iron grates are let into the Duanqiao slabs. Keep their ribs
    // with the rising snow surface of the narrow stone drain below.
    // The summit treads, cast bars, bed and dressed cheeks move together.
    bool steps=(k==3&&skin.y==442.)||(k==9&&skin.y==444.);
    if(snow>.002&&!instanced&&((k>=4&&k<=7)||(k==9&&skin.y== -73.)||steps)&&skin.y!=221.){
        p.y+=snow*snow*accretion(p)*.036;
    }
#endif
    gl_Position=vp*vec4(p-origin,1.);
#ifndef GARDEN
    tangentW=vec4(instanced?rotateBy(fibre):fibre,grain.w);
    contactLight=transfer;
    bounceLightField=courtyard*courtyard;
    // Interpolate P/w and 1/w at the same covered location. Mixed
    // centre/centroid perspective interpolation can otherwise put
    // the receiver metres away on a grazing MSAA triangle.
    float clipW=gl_Position.w;
    float validW=clipW<0. ? min(clipW,-1.e-6) : max(clipW,1.e-6);
    coveredPosition=vec4(p-origin,1.)/validW;
    // The wire uses one alloy tint on every vertex. There the
    // unresolved quantity at grazing incidence is its smooth normal.
    coveredDetail=(k==9&&skin.y==517.?n:col)/validW;
    // Shared endpoints use the same fade field, also in the mirror and depth maps.
    uvec3 ix=floatBitsToUint(floor(vertex*128.)+vec3(1.));
    uint h=ix.x*1664525u^ix.y*22695477u^ix.z*1103515245u;
    h=(h^(h>>15u))*2246822519u;
    detailField=detailWeight-(float((h^(h>>13u))&65535u)+.5)/65536.;
#endif
    spill=instanced?0.:lamp;
#ifdef GARDEN
    if(instanced&&info.z== -2.){
        // Two small grilles in the planting bed. Follow wind-displaced
        // vertices in both the main and reflected views.
        for(int side=-1;side<=1;side+=2){
            float u=.434*float(side);
            vec3 spot=base.xyz+vec3(.707107*(.325+u),.078,.707107*(.325-u));
            vec3 light=spot-p;
            float radius=dot(light,light);
            vec3 l=light*inversesqrt(.00001+radius);
            float beam=smoothstep(.48,.934,-l.y);
            float sight=.004+.996*max(0.,dot(n,l)-.025);
            spill+=beam*sight*(side==1?178.:53.)/(13.7+radius);
        }
    }
#endif
    world=p;normalW=n;pigment=col;tex=coord;id=skin;objectInfo=info;
}
