#include "atmosphere.glsl"
#include "sunprint.glsl"
in vec3 world, normalW, pigment;
in vec2 tex;
flat in vec2 id;
flat in vec4 objectInfo;
layout(location=0) out vec4 scene;
layout(location=1) out vec2 identity;
uniform sampler2D foliageMap,epigraphy,meadow,dust,moss;
uniform float bellTime;
#ifdef GARDEN
#include "plantFragment.glsl"
#endif
// Each 128 px square has one glyph, file rows read from the top.
// Horizontal plaques run from reader's right to left.
float lettering(int k){
    bool vertical=k<10||k==27;
    float count=k==16||k==27?2.:((k>=10&&k<=17)||(k>=24&&k<=26))?3.:4.;
    vec2 q=clamp(tex,.0001,.9999);
    float turn=vertical?1.-q.y:1.-q.x;
    float glyph=turn*count;
    vec2 c=vertical?vec2(q.x,fract(glyph)):vec2(1.-fract(glyph),1.-q.y);
    vec2 at=vec2(k%2*4,k/2);
    vec2 dims=vec2(8.,16.);
    vec2 base=vec2(floor(glyph),0.)+at;
    vec2 grad=(vertical?vec2(q.x,glyph):vec2(-glyph,-q.y))/dims;
    return textureGrad(epigraphy,(c+base)/dims,dFdx(grad),dFdy(grad)).r;
}
vec3 china(int k){
    if(k==2||k==8)return vec3(.894,.868,.804);
    if(k==7)return vec3(.106,.11,.103);
    if(k<10)return vec3(.832,.172,.087);
    if(k==24)return vec3(.12,.395,.358);
    if(k<=16||k==26)return vec3(.862,.823,.748);
    return vec3(1.013,.781,.342);
}
vec3 carp(vec3 c,vec2 uv,float pattern){
    if(id.y>1.5)return c;
    int breed=int(pattern+.5);
    vec3 red=vec3(1.286,.32,.06);
    if(breed==3||breed==8)red=vec3(1.323,.692,.07);
    if(breed==2)red=vec3(.282,.239,.193);
    vec2 q=vec2(uv.x,cos(uv.y*6.283));
    float d=ink(q*vec2(.372,.097)+pattern*.173);
    float patches=smoothstep(.409,.477,d+.08*cos(uv.x*18.));
    if(breed==0||breed==4||breed==5)patches=1.;
    if(breed==6)patches=smoothstep(.45,.52,uv.x*.63+d-.24);
    if(id.y>.5)return mix(c,red,.52);
    vec3 body=mix(c*1.17,red*vec3(1.,.924,.935),patches);
    if(breed==1||breed==6||breed==7)body=mix(body,vec3(.119,.113,.095),smoothstep(.618,.647,d));
    float scales=sin(136.*uv.x+sin(135.*uv.y)*.92)*sin(135.*uv.y);
    return body*(1.+.053*scales);
}
vec2 surfaceCoord(vec3 p,vec3 n){
    vec3 a=abs(n);
    if(a.y>max(a.x,a.z))return p.xz;
    return vec2(a.z>a.x?p.x:p.z,p.y);
}
float spots(vec2 p){
    vec2 s=p*6.18;
    float h=rand2d(floor(s));
    float t=fract(seconds*(2.71+h)+h*134.);
    float d=length(fract(s)-.5);
    return (1.-smoothstep(.019,.084,abs(d-.442*t)))*pow(1.-t,2.)*smoothstep(.67,1.,h);
}
void main(){
    int k=int(id.x+.5);
    vec3 c=pigment;
    vec3 n=normalize(normalW);
    vec3 v=eye-world;
    float distanceToEye=max(.001,length(v));
    v/=distanceToEye;
    bool spray=k>=33&&k<=42;
    bool thin=k>=33&&k!=44&&k!=46&&k!=50&&k!=53;
    float back=dot(v,n);
    if(back<0.&&!spray)n=-n;
    float moisture=climate.w;
    float top=sat(n.y);
    float reflection=0.,radiance=0.,gloss=.025;
    float cover=0.;
    float emissive=0.;
    float textureNear=1.-smoothstep(39.,116.,distanceToEye);
    vec2 q=surfaceCoord(world,n);
#ifdef GARDEN
    plantFragment(c,tex,id.x,id.y,world);
    if(k==44||k==43||k==45||k==51)gloss=.18;
    if(spray||k==53)gloss=.006;
#else
    if(k==21){
        int name=int(id.y+.5);
        float mark=lettering(name);
        c=mix(c,china(name),mark);
        if(name>16&&name!=24&&name!=26){radiance=mark*.091;gloss=.26*mark;}
    }else if(k==17){
        c=carp(c,tex,objectInfo.z);gloss=.247;
    }else if(k==19&&id.y==1.){
        vec2 f=tex*vec2(8.,13.);
        vec2 w=fract(f)-.5;
        float petals=.31+.116*cos(5.*atan(w.y,w.x));
        float ink=1.-smoothstep(petals-.04,petals+.02,length(w));
        c=mix(c,vec3(.729,.84,.82),ink*.9);
    }else if(k==1){
        c*=mix(vec3(.976,1.11,.93),vec3(1.211,.94,.788),season.z);
        c=mix(c,c*vec3(1.19,1.013,1.13),season.w);
        float m=ink(q*.0041);
        c*=mix(.68,1.36,m);
        if(textureNear>.002)c*=mix(vec3(1.),vec3(.57)+.93*texture(meadow,q*.237).rgb,textureNear);
    }else if(k<=4||k==15||k==8){
        float s=k==8?.063:k==2?.219:.41;
        vec3 grit=texture(dust,q*s).rgb;
        float patina=.69+.54*ink(q*.044);
        c*=mix(1.,patina,textureNear);
        c*=mix(vec3(1.),(.719+.69*grit),textureNear);
        if(k==4||k==2){
            float age=smoothstep(.47,.68,ink(q*.146));
            c=mix(c,vec3(.327,.357,.236)*(.51+texture(moss,q*.546).y),
                  .36*age*(1.-smoothstep(.14,2.56,world.y)));
        }
        if(k==3&&textureNear>.01){
            vec2 m=q*vec2(1.19,2.42);
            m.x+=floor(m.y)*.5;
            vec2 w=abs(fract(m)-.5);
            float f=max(w.x,w.y);
            float line=smoothstep(.478,.501,f);
            c*=1.+textureNear*(.099*(rand2d(floor(m))-.5)-.25*line*
                (1.-smoothstep(.024,.21,max(fwidth(m.x),fwidth(m.y)))));
        }
        if(k==0&&world.y<0.)c*=.81;
        gloss=k==4?.046:.022;
    }else if(k==5||k==6||k==14||k==19){
        vec2 board=vec2(q.x+sin(q.y*1.51)*.018,q.y);
        float cut=ink(board*vec2(.72,.096));
        c*=1.+(cut-.5)*textureNear*(k==6?.29:.62);
        gloss=k==6?.114:.056;
    }else if(k==7){
        c*=.834+.331*ink(q*.116);
        gloss=.105;
    }else if(k==9||k==10){
        gloss=k==9?.274:.523;
        c*=.858+.284*ink(q*.319);
        reflection=k==9?.115:.212;
        if(k==9)radiance=.168*exp(-bellTime*.7);
    }else if(k==11||k==12){
        float light=k==11?.86:1.46;
        emissive=light*(night*2.39+hours.y*.428+hours.w*.367+.041);
        if(k==11)reflection=.24;
    }else if(k==13||k==16||k==20){
        reflection=k==20?.284:.084;
        gloss=k==20?.62:.43;
    }
#endif
    float exposed=1.;
    if((moisture>.003||snow>.003)&&k!=17&&k!=18){
        exposed=1.-rainCover(world);
        moisture*=exposed;
        float wet=moisture*(.271+.729*top);
        float absorb=k==0||k==1?.336:(k==3||k==4||k==7?.259:k==5||k==14?.195:.083);
        c*=1.-absorb*wet;
        float puddle=0.;
        if(k==3||k==4){
            float pool=ink(world.xz*.135);
            puddle=wet*smoothstep(.462,.653,pool)*smoothstep(.912,.994,top);
        }
        reflection+=wet*(.062+.314*puddle);
        gloss+=wet*.251;
        if(climate.x>.001&&distanceToEye<25.&&top>.5){
            c+=spots(world.xz)*climate.x*exposed*vec3(.126,.162,.18);
        }
        if(snow>.001){
            float pattern=ink(q*.233);
            float cap=top*top*(k==32?.81:1.);
            if(spray)cap*=.62;
            if(k==7)cap=sqrt(top);
            if(k==3)cap*=.52+.421*smoothstep(.35,.67,ink(q*.052));
            // Spring-facing stone loses snow first. Lower treads are wet and patchy.
            float thaw=.142*max(0.,dot(normalW,vec3(-.3,.7,.65)))+.06*max(0.,.4-world.y);
            cover=smoothstep(.18,.481,snow*cap+(.51*pattern-.246)-thaw)*exposed;
            c=mix(c,vec3(.898,.939,.973)*(.89+.18*pattern),cover);
            gloss=mix(gloss,.038,cover);
            reflection*=1.-cover;
        }
    }
    // Bounce from warm earth, diffuse sky and direct light. Petals and leaf
    // sprays also intercept sunlight from behind.
    float nl=dot(n,sun);
    float ndv=sat(abs(dot(n,v)));
    float occlusion=sunprint(world,nl);
    float direct=sat(nl);
    if(spray)direct=.178+.742*direct+.227*abs(nl);
    if(thin)direct=max(direct,.31*abs(nl));
    vec3 rgb=pow(max(c,vec3(.001)),vec3(2.18));
    float bounce=.71+.29*n.y;
    vec3 skyTerm=diffuseSky*mix(.57,1.,bounce);
    vec3 light=skyTerm+solar*(direct*occlusion);
    vec3 result=rgb*light;
    if(thin){
        float translucent=pow(max(0.,dot(-v,sun)),2.);
        result+=rgb*solar*occlusion*(.094+.43*translucent)*vec3(1.,.907,.628);
    }
    vec3 h=normalize(sun+v);
    float nh=sat(dot(n,h));
    float highlight=pow(nh,mix(42.,226.,sat(gloss*2.)));
    result+=gloss*solar*highlight*occlusion*sat(.15+nl)*(.52+.71*pow(1.-ndv,3.));
    if(reflection>.001){
        vec3 r=reflect(-v,n);
        float f=reflection*(.19+.81*pow(max(0.,1.-ndv),3.));
        result=mix(result,baseSky(r)*(.54+.37*occlusion),f);
    }
    if(emissive>0.)result+=emissive*vec3(1.21,.448,.109)*(.54+.713*c.r);
    if(radiance>0.)result+=radiance*c;
    if(k==17)result=rgb*(.428+solar*(.16+.36*direct)*(.67+.33*occlusion))*mix(vec3(1.),vec3(.08,.23,.44),night);
    if(study)result=vec3(.211+.302*direct*occlusion+.066*n.y);
    scene=vec4(aerial(result,world),1.);
    identity=vec2(0.,k==16?1.:0.);
}
