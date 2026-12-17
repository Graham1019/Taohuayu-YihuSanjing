#version 330 core
centroid in vec3 position, local, normal, tint;
centroid in vec2 uv;
centroid in float detail;
flat in int kind;
layout(location=0) out vec4 color;
layout(location=1) out vec2 maskID;
uniform bool pot;
uniform vec3 eye,sun;
uniform mat4 sunlight;
uniform bool pigment, transmission, groveArt;
uniform sampler2DShadow shadowMap;
uniform sampler2D meadow, moss, dust, shelter;
uniform float shadowTexel,stonePulse;
#include "stone.glsl"
#include "day.glsl"
uniform float seconds;

float hash2d(vec2 p){
    vec3 k=fract(p.xyx*vec3(.1031,.1030,.0973));
    k+=dot(k,k.yzx+33.33);
    return fract((k.x+k.y)*k.z);
}
float mottling(vec2 p) {
    vec2 a=floor(p),d=fract(p);d=d*d*(3.-2.*d);
    return mix(mix(hash2d(a),hash2d(a+vec2(1,0)),d.x),
               mix(hash2d(a+vec2(0,1)),hash2d(a+1.),d.x),d.y);
}
// Project a height variation in metres to the local tangent plane. Clamp
// unresolved fine relief around silhouette pixels and grazing triangles.
vec3 relief(vec3 n,float height) {
    vec3 a=dFdx(position),b=dFdy(position);
    vec3 x=cross(b,n),y=cross(n,a);
    float det=dot(a,x);
    vec3 gradient=(dFdx(height)*x+dFdy(height)*y)*sign(det)/max(abs(det),1.e-12);
    return normalize(n-gradient/max(1.,length(gradient)*2.5));
}
float unblocked(float nl){
    vec3 s=(sunlight*vec4(position,1.)).xyz*.5+.5;
    float edge=max(abs(s.x-.5),abs(s.y-.5));
    vec3 u=dFdx(s),v=dFdy(s);
    float det=u.x*v.y-u.y*v.x;
    vec2 slope=vec2(u.z*v.y-v.z*u.y,v.z*u.x-u.z*v.x)*sign(det)/max(1.e-12,abs(det));
    if(edge>=.5||s.z<0.||s.z>1.)return 1.;
    // The receiver plane of a curled petal can turn almost edge-on to
    // the sun in one tiny triangle. Fit the depth tolerance to a texel
    // there, using only the interpolated normal on either side.
    bool thin=kind==2||kind==6;
    if(thin)slope=vec2(0.);
    float bias=thin ? .72+.53*(1.-abs(nl)) :
        .31+min(.004/shadowTexel,.93*length(slope))+.36*(1.-abs(nl));
    s.z-=shadowTexel*bias;
    vec2 d=vec2(.42,1.05)*shadowTexel;
    vec2 w=vec2(d.y,-d.x);
    vec3 a=vec3(d,clamp(dot(d,slope),-.002,.002));
    vec3 b=vec3(w,clamp(dot(w,slope),-.002,.002));
    float tap=texture(shadowMap,s+a)+texture(shadowMap,s-a)+texture(shadowMap,s+b)+texture(shadowMap,s-b);
    return mix(.25*tap,1.,smoothstep(.40,.5,edge));
}
vec3 ground(vec2 p,float y,float ny) {
    vec3 leafy=texture(meadow,p*.40).rgb;
    vec3 earth=texture(moss,mat2(.27,-.19,.19,.27)*p).rgb;
    vec3 soil=texture(dust,p*.56).rgb;
    float macro=mottling(p*.24);
    float tuft=.51*macro+.27*mottling(p*1.9)+.22*leafy.g;
    vec3 field=mix(earth*vec3(1.10,1.61,1.13),leafy*vec3(.68,.99,.78),smoothstep(.25,.62,tuft));
    float brush=mottling(p*.69)+.44*mottling(p*1.3);
    vec3 wood=mix(vec3(.086,.19,.154),vec3(.31,.386,.267),macro*brush);
    field=mix(field,wood,smoothstep(.10,4.7,y));
    field=mix(field,soil*vec3(.60,.68,.72),smoothstep(.17,.54,1.-ny));
    if(island){
        float edge=.16*(leafy.g-.38)+.125*(soil.g-.53);
        float walk=smoothstep(.13,.79,detail+edge);
        float loam=mottling(p*.77);
        field=mix(earth*vec3(.47,.78,.58),leafy*vec3(.64,.915,.72),smoothstep(.25,.74,tuft));
        field*=.77+.34*loam+.13*brush;
        field=mix(field,vec3(.36,.41,.247)*(.73+.59*soil),smoothstep(.12,.61,1.-ny));
        vec3 clay=soil*vec3(.89,.89,.87)*(.72+.32*macro+.20*leafy.r);
        field=mix(field,clay,walk*.88);
        vec3 gravel=mix(soil*vec3(.51,.535,.46),earth*vec3(.49,.68,.58),smoothstep(.28,.65,loam));
        field=mix(field,gravel,1.-smoothstep(-.018,.23+.16*season.y,y+.17*(loam-.53)));
        return field;
    }
    float z=p.y;
    float x=.95*sin(.34*z-.55)+.48*sin(.54*z+.1)-.12;
    float w=.86+.13*cos(.74*z)+.05*sin(3.17*z);
    float grain=(soil.g-.64)*.33+(leafy.g-.48)*.41+(mottling(p*2.7)-.5)*.22;
    float road=(1.-smoothstep(.45*w,1.29*w,abs(p.x-x)+grain))*smoothstep(-31.,-13.,z)*(1.-smoothstep(21.,30.,z));
    float verge=1.-smoothstep(.60,1.20,length((p-vec2(-2.05,4.15))*vec2(1.,1.36))+grain);
    if(groveArt){
        field*=vec3(.707,.774,.806);
        field=mix(field,vec3(.23,.32,.249),.12*(1.-macro));
        vec3 trail=mix(soil*vec3(.84,.81,.78),earth*vec3(.75,.77,.71),.09+.12*macro);
        return mix(field,trail*(.76+.18*macro+.23*leafy.r),max(road,.63*verge));
    }
    return mix(field,soil*vec3(.95,.93,.89)*(.79+.17*macro+.15*leafy.r),max(road,.66*verge));
}
// Reflections of the six bright openings in the glaze. Intersect a
// reflected viewing ray with the ring of columns and soften the gaps by
// roughness. This is local environment lighting, not a second scene trace.
vec3 pavilionLight(vec3 R,float roughness){
    vec2 p=position.xz-vec2(0.,-4.3);
    float a=max(dot(R.xz,R.xz),.0001);
    float b=dot(p,R.xz);
    float t=(-b+sqrt(max(0.,b*b+a*(2.8224-dot(p,p)))))/a;
    float y=position.y+t*R.y;
    vec2 hit=p+t*R.xz;
    float arch=atan(dot(hit,vec2(.8,-.6)),dot(hit,vec2(.6,.8)));
    float open=smoothstep(.10,.24+roughness,abs(cos(3.*arch)));
    open*=smoothstep(5.32-roughness,5.6+roughness,y)*(1.-smoothstep(6.87-roughness,7.21+roughness,y));
    float nearSun=smoothstep(-.18,.58,dot(R,sun));
    vec3 lakeSky=mix(horizon,skyFill,smoothstep(5.51,7.37,y));
    return lakeSky*(open*(.27+.71*nearSun));
}
void main(){
    maskID=vec2(float(kind==7),float(pot));
    vec3 N=normalize(normal),V=normalize(eye-position);
    bool sheet=kind==2||kind==6||kind==9||kind==11||kind==14||(kind>=23&&kind<=28)||kind==32||kind==33||(kind==34&&detail>.5);
    bool reverse=!gl_FrontFacing;
    if(sheet&&reverse)N=-N;
    float d=length(eye-position);
    vec3 albedo=tint;
    float shininess=15.,specular=.011,through=0.;
    if(kind==31){
        color=vec4(mix(vec3(.52,.648,.84),vec3(1.15,1.24,1.38),.5+.5*dot(N,sun)),1.);
        return;
    }
    if(kind==8) {
        albedo*=ground(position.xz,position.y,N.y);
        float grain=mottling(position.xz*12.);
        albedo*=mix(.84,1.12,grain);
        specular=.002;
    } else if(kind==10) {
        albedo*=.76+.47*mottling(local.xz*8.);
        albedo*=.6+.4*smoothstep(-.15,.32,local.y);
    } else if(kind==12||kind==13) {
        albedo*=.49+.57*mottling(position.xy*9.)+.36*mottling(position.yz*19.);
        albedo*=.75+.25*smoothstep(.0,.45,local.y);
        specular=.002;
    } else if(kind==7) {
        albedo=stoneColor(local,N,tint,detail,pigment);
        float quartz=smoothstep(.47,.76,albedo.g); specular=.014+.057*quartz; shininess=18.+45.*quartz;
    } else if(kind==15||kind==20||kind==29||kind==30){
        vec3 p=position+vec3(2.71,4.2,9.2);
        float macro=stoneNoise(p*1.97);
        float ridged=stoneNoise(p*vec3(3.87,10.,4.7)+macro);
        float sand=stoneNoise(p*42.+ridged);
        float grain=stoneNoise(p*197.)-.5;
        float fade=1.-smoothstep(.004,.041,max(length(dFdx(p)),length(dFdy(p))));
        float bed=p.y-.23*p.x+.34*p.z+.12*macro+.034*ridged;
        float seams=abs(fract(bed*2.8+.088*sand)-.5);
        float hair=1.-smoothstep(.002,.028+fwidth(seams),seams);
        float stripe=stoneNoise(vec3(p.x*.89,bed*22.,p.z*.62));
        float damp=1.-smoothstep(-.02,.21+.17*season.y,position.y+.10*(sand-.5));
        albedo*=(.73+.31*macro+.25*(ridged-.37)+.25*(sand-.34)+.23*grain*fade+.12*stripe);
        albedo*=1.-.16*hair*fade;
        float mossCover=smoothstep(.53,.79,macro*.61+ridged*.38+.16*sand-.08*abs(N.y-.67));
        float growth=kind==29?.71:kind==15?.21:.044;
        albedo=mix(albedo,vec3(.292,.416,.146)*(.71+ridged*.49+grain*.31),growth*mossCover);
        albedo*=1.-damp*.34;
        if(kind==29){
            float lip=smoothstep(.23,.88,N.y);
            float warm=stoneNoise(p*.53+.35*ridged);
            vec3 sunbleached=mix(vec3(.90,.91,.94),vec3(1.15,1.045,.978),warm);
            albedo*=sunbleached*(.881+.204*lip);
            albedo+=vec3(.088,.076,.077)*smoothstep(.49,.74,sand*.37+macro*.63)*lip;
            if(position.z>7.8&&abs(position.x+1.)<1.78)albedo*=1.08;
        }
        specular=mix(.013,.078,damp);shininess=mix(22.,81.,damp);
        if(kind==29){
            // A thin quartz vein follows the tilted bedding plane across blocks.
            float line=abs(sin(12.1*bed+.35*macro+.093*stripe));
            float coverage=1.-smoothstep(.024,.112+fwidth(line),line);
            albedo=mix(albedo,vec3(.801,.761,.707),fade*coverage*.31);
        }
        float height=(.009*ridged+.0031*sand+.00053*grain*fade-.0019*hair*fade);
        N=relief(N,height*(kind==29?1.4:.57));
    } else if(kind==16||kind==19){
        vec2 p=uv*vec2(2.32,37.);
        float band=mottling(p*.48);
        float fibre=mottling(p+band*2.);
        float line=mottling(p*vec2(4.,4.7)+fibre*.63);
        float wear=mottling(uv*19.+fibre);
        float split=smoothstep(.73,.89,fibre)*smoothstep(.3,.61,line);
        albedo*=.73+.22*band+.16*fibre+.14*line-.22*split;
        albedo=mix(albedo,vec3(.56,.335,.18),.31*smoothstep(.75,.93,wear+.07*line));
        N=relief(N,.00065*line+.0012*fibre-.001*split);
        specular=.026;shininess=44.;
    } else if(kind==17){
        vec3 p=position+9.;
        float mineral=stoneNoise(p*17.);
        float grit=stoneNoise(p*240.);
        if(detail>0.){
            albedo*=1.18+.05*grit;shininess=104.;specular=.16;
        }else{
        albedo*=.82+.25*mineral+.111*grit;
        albedo=mix(albedo,vec3(.51,.508,.4),.25*smoothstep(.62,.88,mineral+.15*grit));
        N=relief(N,.0006*mineral+.00024*grit);
        albedo*=1.14;specular=.086;shininess=66.;
        }
    } else if(kind==18){
        float bloom=stoneNoise(position*34.);
        albedo=mix(albedo,vec3(.239,.347,.272),.68*smoothstep(.55,.91,bloom));
        specular=.29;shininess=68.;
    } else if(kind==21){albedo=vec3(.91,.94,.977);specular=.026;shininess=36.;
    } else if(kind>=23&&kind<=28){
        float blade=abs(uv.y-.5)*2.;
        float rib=1.-smoothstep(.015,.053+.65*fwidth(blade),blade);
        float detailMask=1.-smoothstep(2.5,9.1,d);
        float vein=rib+.39*(1.-smoothstep(.04,.22,abs(sin(uv.x*24.-blade*3.8))));
        if(kind==26){
            vein=.91*smoothstep(.08,.31,uv.x)*(1.-smoothstep(.06,.34,abs(sin(43.982297*uv.y))))*(1.-uv.x);
            albedo*=.91+.19*mottling(uv*vec2(13.,9.));
        }
        if(kind==27&&detail>.5){
            float vein=.5+.5*cos(24.*uv.y+3.*uv.x+2.2*sin(4.*uv.x));
            albedo.gb*=vec2(1.-.12*vein,1.-.046*vein);
        }
        if(kind!=27)albedo+=vec3(.108,.089,.013)*vein*detailMask;
        if(reverse)albedo*=vec3(1.09,1.033,1.186);
        through=kind==27?.78:kind==26?.21:reverse?.53:.43;
        specular=kind==26?.087:reverse?.011:.034;
        shininess=kind==26?56.:31.;
        if(kind==24||kind==25) {
            albedo=mix(albedo,vec3(.596,.593,.242)*(.59+albedo.g*.96),.21);
            albedo*=vec3(1.03,.94,.94)*(.82+.2*detail);
        }
    } else if(kind==0||kind==1||kind==22) {
        vec2 tube=vec2(uv.y,uv.x);
        float groove=mottling(tube*vec2(22,5));
        float grain=mottling(tube*vec2(112,24)+groove);
        float band=sin(uv.x*118.+3.*groove+.7*grain);
        float lenticel=smoothstep(.78,.995,band)*smoothstep(.43,.78,mottling(tube*vec2(17,95)));
        float warp=groove*.68+grain*.19;
        float cracks=mottling(tube*vec2(50,9)+warp);
        float dark=1.-smoothstep(.013,.14,abs(cracks-.39));
        float micro=mottling(tube*vec2(240,144));
        float resolved=1.-smoothstep(.0018,.014,max(fwidth(tube.x),fwidth(tube.y)));
        float patina=smoothstep(.69,.9,mottling(tube*8.)+.25*(grain-.5));
        albedo*=.73+.30*grain+.28*groove+resolved*(.41*lenticel-.25*dark+.25*(micro-.42));
        albedo=mix(albedo,vec3(.53,.49,.38),.43*patina);
        if(kind==0||kind==22)N=relief(N,resolved*(.0016*(grain-.5)-.0017*dark+.00074*lenticel));
        if(kind==22&&detail>.056){
            float w=stoneNoise(position*2.4);
            float aged=mottling(tube*vec2(7.,2.)+groove*.41);
            albedo*=.77+.44*aged+.13*w;
            albedo=mix(albedo,vec3(.27,.348,.123),.51*smoothstep(.62,.88,w+.22*N.y+.21*grain));
            N=relief(N,.009*aged+.004*groove);
        }
        albedo=mix(albedo,vec3(.23,.26,.10),.45*(1.-smoothstep(.04,.43,position.y))*(.4+grain));
    } else if(kind==2) {
        float u=uv.x,v=uv.y*2.-1.;
        float wave=16.*v+2.2*sin(v*5.+u*3.);
        float fold=abs(sin(wave));
        float vein=(1.-smoothstep(.0,.27,fold))*smoothstep(.0,.3,u)*(1.-smoothstep(.32,.88,u));
        float frost=mottling(uv*vec2(46,72));
        float near=1.-smoothstep(.9,2.1,d);
        float filament=vein+near*.30*(1.-smoothstep(.07,.31,abs(sin(wave*2.+u*3.+.3*frost))))*(1.-u);
        albedo*=vec3(1.,1.-.095*filament,1.-.04*filament)*(1.+near*.036*(frost-.5));
        if(reverse)albedo*=vec3(1.,.88,.936);
        specular=reverse?.012:.032; shininess=reverse?12.:32.;
        float thin=mix(.43,.97,smoothstep(.04,.83,u))*(1.-.42*vein);
        if(transmission)through=thin*(reverse?.92:.79);
    } else if(kind==6) {
        float u=sat(uv.x),v=sat(abs(uv.y-.5)*2.);
        float near=1.-smoothstep(.6,2.2,d);
        float rib=(1.-smoothstep(.007,.016+.035*(1.-u)+.5*fwidth(v),v))*(1.-.47*u);
        float side=uv.y>.5?1.:-1.;
        float angle=30.*u-3.3*v-.78*v*v+.36*sin(9.*u)+.32*side;
        float secondary=(1.-smoothstep(.02,.2,abs(sin(angle))))*(1.-v*v);
        float minor=(1.-smoothstep(.06,.38,abs(sin(3.*angle+7.*v+.34*sin(v*11.)))))*(1.-v);
        float pigmentCell=mottling(uv*vec2(34.,11.));
        float spots=mottling(uv*vec2(131.,55.)+pigmentCell);
        float margin=smoothstep(.83,1.,v);
        albedo=mix(tint,vec3(.77,.79,.37),.48*rib+near*(.22*secondary+.071*minor+.07*margin));
        albedo*=1.+near*(.14*(pigmentCell-.5)+.094*(spots-.5)-.075*v);
        N=relief(N,near*(.000137*rib+.000037*secondary+.000045*(spots-.5)));
        if(reverse)albedo=albedo*vec3(1.19,1.07,1.26)+vec3(.036,.046,.048);
        specular=reverse?.017:.074; shininess=reverse?10.:43.;
        through=.32*(1.-.68*rib);
    } else if(kind==32){
        through=.31;specular=.017;
        albedo*=.975+.071*mottling(uv*vec2(31.,12.));
    } else if(kind==33){
        through=.61;specular=.022;
        albedo*=1.09;
    } else if(kind==34){
        if(detail>.5){
            float barbs=.6+.4*abs(cos(uv.x*91.+abs(uv.y-.5)*6.));
            albedo*=.93+.09*barbs;
            through=.205;
        }
        specular=.022;
    } else if(kind==9) {
        through=.34;specular=.008;
    }
    if(island) {
        if(kind==6||kind==23||kind==24||kind==25||kind==28||kind==9||kind==8||kind==14) {
            float variation=mottling(position.xz*.59+position.y*.31);
            float patch=clamp(.65*variation+.21*detail+.11*mottling(position.yz*5.3),0.,1.);
            float value=clamp(albedo.g*1.82,.31,1.3);
            vec3 tawny=kind==9||kind==8?vec3(.59,.44,.19):mix(vec3(.61,.165,.049),vec3(1.,.775,.144),smoothstep(.29,.77,patch));
            albedo=mix(albedo,albedo*vec3(.69,.89,.91),season.y);
            albedo=mix(albedo,tawny*value,season.z*(kind==8?.51:.86));
            albedo=mix(albedo,vec3(.47,.445,.391)*value,season.w*.9);
        }
        float top=0.;
        if(kind!=7&&kind!=20&&kind!=21&&kind!=18&&kind!=19&&kind!=16&&kind!=34&&season.w>.001) {
            float patches=stoneNoise(position*3.47);
            top=smoothstep(.06,.62,N.y+.53*(patches-.4));
            if(kind==17&&detail>0.)top=0.;
            if(kind==23)top=.82;
            if(kind==9||kind==24||kind==28)top=max(top,.52);
            if(kind==8)top*=smoothstep(-.043,.084,position.y);
            if(kind==15)top*=smoothstep(2.04,2.84,distance(position.xz,vec2(0,-4.3)));
            float cover=season.w*top;
            albedo=mix(albedo,vec3(.884,.919,.964)*(.91+.16*patches),cover);
            through*=1.-cover;specular=mix(specular,.031,cover);
        }
    }
    float nl=dot(N,sun);
    float vis=unblocked(nl);
    vec3 a=pow(max(albedo,vec3(.0)),vec3(2.2));
    vec3 sky=mix(groundFill,skyFill,.5+.5*N.y);
    float ao=1.;
    if(kind==7&&pigment)ao*=1.-.22*clamp(detail/.028,0.,1.);
    if(island){
        float beneath=1.-smoothstep(1.63,3.04,length(position.xz-vec2(0,-4.3)));
        float soffit=smoothstep(4.19,4.62,position.y)*(1.-smoothstep(6.95,7.63,position.y));
        ao*=1.-.285*beneath*soffit;
        vec2 cell=texture(shelter,position.xz/vec2(48.,32.)+.5).rg;
        float reach=1.-smoothstep(.012,.68,position.y-cell.r);
        float edge=1.-smoothstep(13.7,15.1,max(abs(position.z),abs(position.x)*.67));
        float contact=reach*edge*min(.77,1.22*cell.g);
        if(kind==7)contact*=.48;
        ao*=1.-contact;
        vis*=1.-.46*contact;
        if(kind==29||kind==8)ao*=mix(.79,1.,smoothstep(.01,.42,N.y));
        if(kind==16||kind==19)sky*=1.57;
        if(kind==9||kind==25||kind==24)ao*=.62+.38*sat(uv.x);
        if(kind==22&&local.y<.74)ao*=mix(.57,1.,smoothstep(-.02,.63,local.y));
        sky+=vec3(.055,.080,.10)*(1.-sat(N.y))*(1.-smoothstep(-.6,.3,position.y));
    }
    float direct=max(0.,nl)*(.99-.11*through);
    float back=max(0.,-nl)*through;
    float shade=1.;
    if(island){
        float pool=noise2d(position.xz*.193+vec2(.54,.13)-seconds*.003);
        shade=mix(.41,1.54,smoothstep(.20,.77,pool));
        float clearing=1.-smoothstep(2.,7.7,length((position.xz-vec2(-.54,6.31))*vec2(.78,1.58)));
        shade+=clearing*.22;
        if(kind==29||kind==15)shade+=.18*smoothstep(.5,.87,N.y);
        shade=mix(shade,1.48,smoothstep(4.76,9.7,position.y));
        if(kind==7||kind==2)shade=1.;
    }
    // Passing clouds leave pools of apricot light between the trees.
    // All modulation is anchored to the ground, independent of the lens.
    if(groveArt){
        vec2 q=(position.xz-position.y*sun.xz/max(.32,sun.y))*.22+vec2(.65,.28)-.004*seconds;
        float sunbreak=.69*noise2d(q)+.31*noise2d(q*2.71+1.6);
        shade=mix(.28,1.45,smoothstep(.27,.69,sunbreak));
        if(kind==7)shade=.79;
        if(kind==2)shade=mix(shade,1.23,.45);
        if(kind==9||kind==14||kind==6)a*=vec3(.59,.87,1.18);
        sky*=vec3(.64,.88,1.07);
        if(kind==0||kind==1)sky*=mix(.66,1.,smoothstep(-.05,1.3,position.y));
    }
    vec3 diffuse=a*(sky*ao+vis*beam*shade*(direct+vec3(1.,.92,.85)*back));
    vec3 H=normalize(V+sun);
    float gloss=pow(max(0.,dot(N,H)),shininess)*specular*max(nl,0.);
    vec3 outLinear=diffuse+vis*beam*gloss;
    if(island){
        float wrap=pow(1.-sat(abs(dot(N,V))),3.);
        if(kind==17&&detail>0.){
            vec3 ray=reflect(-V,N);
            float liquor=step(1.28,tint.r/max(.01,tint.g));
            vec3 arch=pavilionLight(ray,.029);
            outLinear*=mix(vec3(1.34,1.55,1.40),vec3(2.6,1.882,1.14),liquor);
            outLinear+=arch*(.29+.42*wrap);
            outLinear+=skyFill*(.013+.12*wrap)*smoothstep(.16,.86,ray.y);
        }else if(kind==18){
            vec3 ray=reflect(-V,N);
            float stripe=exp(-21.*abs(ray.y-.065));
            vec3 alloy=mix(vec3(.94,.67,.29),vec3(.065,.242,.22),step(tint.r,tint.g));
            outLinear+=alloy*(.033+.20*wrap+.14*stripe)*(.72+.28*sat(dot(ray,sun)));
        }
        if(sheet)outLinear+=.39*vis*through*wrap*beam*(a+.09);
        if(kind==9||kind==23||kind==24||kind==25||kind==28){
            float rim=sat(dot(-V,sun));
            outLinear+=vis*beam*(.099+.52*rim*rim*rim)*sat(uv.x)*(.19+.82*a);
        }
        if(position.y<.08){
            float ripple=noise2d(position.xz*4.61+seconds*.18);
            float ray=1.-abs(2.*noise2d(position.xz*6.07+ripple)-1.);
            float wet=smoothstep(-1.48,-.23,position.y)*(1.-smoothstep(-.07,.076,position.y));
            outLinear*=1.+.38*vis*wet*pow(ray,5.);
        }
        float mist=1.-exp(-haze*max(0.,d-6.)*(.29+.28*exp(-max(0.,position.y)*.31)));
        vec3 air=mistColor(-V,sun);
        outLinear=mix(outLinear,air*.58,mist);
    }else{
        float dist=length(eye.xz-position.xz);
        if(groveArt){
            float low=exp(-.19*max(0.,position.y));
            float wisps=noise2d(position.xz*.095+seconds*.005);
            float fog=1.-exp(-max(0.,dist-6.)*(.008+(.008+.011*wisps)*low));
            float farPlane=smoothstep(18.,62.,dist);
            vec3 air=mix(vec3(.127,.252,.319),vec3(.862,.827,.676),.53*low+.12*wisps);
            outLinear=mix(outLinear,air,mix(fog,.235+.61*fog,farPlane));
        }else{
            float mist=1.-exp(-.000044*dist*dist*(1.-.94*smoothstep(11.,52.,eye.y)));
            outLinear=mix(outLinear,horizon,mist);
        }
    }
    if(island) {
        float foreground=smoothstep(18.,24.,position.z)*smoothstep(22.,50.,eye.z);
        float shoreOcclusion=mix(.84,1.,smoothstep(-.1,.32,position.y));
        vec3 darkBank=vec3(.053,.082,.116);
        if(foreground>.0){
            float pool=noise2d(position.xz*.51+vec2(.21,.36));
            float ray=smoothstep(.51,.82,pool+.06*max(0.,N.y));
            darkBank+=vec3(.39,.317,.19)*ray*ray*(1.-smoothstep(1.31,3.11,position.y));
            if(kind==29)darkBank+=vec3(.36,.286,.182)*sat(N.y)*mix(1.,.40,smoothstep(-6.,4.6,position.x));
        }
        outLinear*=mix(vec3(shoreOcclusion),darkBank,foreground);
        if(kind==23||kind==25||kind==24||kind==9)
            outLinear*=mix(vec3(1.),vec3(.94,1.,1.37),season.x);
    }
    // Keep unresolved microfacets inside the HDR range feeding the veil.
    if(kind==7&&pigment&&stonePulse>0.){
        float recess=smoothstep(.00025,.0075,detail);
        outLinear+=stonePulse*(.032+.74*recess)*vec3(1.,.46,.155);
    }
    // RGB stays linear HDR. Only the inscribed stone has zero alpha.
    // Opaque geometry, thin sheets and the lake replace it on every winning
    // sample. Resolving MSAA gives the actual non-stone coverage fraction.
    color=vec4(clamp(outLinear,vec3(0.),vec3(9.)),kind==7?0.:1.);
}
