#version 330 core
in vec3 position, local, normal, tint;
in vec2 uv;
in float detail;
flat in int kind;
out vec4 color;
uniform vec3 eye,sun;
uniform mat4 sunlight;
uniform bool pigment, transmission;
uniform sampler2DShadow shadowMap;
uniform sampler2D meadow, moss, dust;
uniform float shadowTexel;
#include "stone.glsl"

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
    if(edge>=.5||s.z<0.||s.z>1.)return 1.;
    // Offset along the light ray. Use |N.L| for the back of thin blades as well.
    s.z-=shadowTexel*(.39+1.15*(1.-abs(nl)));
    vec2 d=vec2(.42,1.05)*shadowTexel;
    float tap=texture(shadowMap,s+vec3(d,0))+texture(shadowMap,s-vec3(d,0))
             +texture(shadowMap,s+vec3(d.y,-d.x,0))+texture(shadowMap,s+vec3(-d.y,d.x,0));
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
    float z=p.y;
    float x=.95*sin(.34*z-.55)+.48*sin(.54*z+.1)-.12;
    float w=.86+.13*cos(.74*z)+.05*sin(3.17*z);
    float grain=(soil.g-.64)*.33+(leafy.g-.48)*.41+(mottling(p*2.7)-.5)*.22;
    float road=(1.-smoothstep(.45*w,1.29*w,abs(p.x-x)+grain))*smoothstep(-31.,-13.,z)*(1.-smoothstep(21.,30.,z));
    float verge=1.-smoothstep(.60,1.20,length((p-vec2(-2.05,4.15))*vec2(1.,1.36))+grain);
    return mix(field,soil*vec3(.95,.93,.89)*(.79+.17*macro+.15*leafy.r),max(road,.66*verge));
}
void main(){
    vec3 N=normalize(normal),V=normalize(eye-position);
    bool sheet=kind==2||kind==6||kind==9||kind==11||kind==14;
    bool reverse=!gl_FrontFacing;
    if(sheet&&reverse)N=-N;
    float d=length(eye-position);
    vec3 albedo=tint;
    float shininess=15.,specular=.011,through=0.;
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
    } else if(kind==0||kind==1) {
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
        if(kind==0)N=relief(N,resolved*(.0016*(grain-.5)-.0017*dark+.00074*lenticel));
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
        float u=uv.x,v=abs(uv.y-.5)*2.;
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
    } else if(kind==9) {
        through=.34;specular=.008;
    }
    float nl=dot(N,sun);
    float vis=unblocked(nl);
    vec3 a=pow(max(albedo,vec3(.0)),vec3(2.2));
    vec3 sky=mix(vec3(.22,.20,.21),vec3(.38,.472,.57),.5+.5*N.y);
    if(kind==7&&pigment)sky*=1.-.17*clamp(detail/.028,0.,1.);
    float reflectance=max(0.,nl)*(.97-.13*through);
    float transmitted=max(0.,-nl)*through;
    vec3 radiance=vec3(1.0,.927,.795)*1.16;
    vec3 diffuse=a*(sky+vis*radiance*(reflectance+vec3(1.,.86,.85)*transmitted));
    vec3 H=normalize(V+sun);
    float glint=pow(max(0.,dot(N,H)),shininess)*specular*max(nl,0.);
    vec3 outLinear=diffuse+vis*radiance*glint;
    // Continuous shoulder only above diffuse white; preserve the cool shadows.
    vec3 high=max(vec3(0.),outLinear-.70);
    outLinear=min(outLinear,vec3(.70))+high/(1.+high*3.33);
    vec3 srgb=pow(max(outLinear,vec3(0.)),vec3(1./2.2));
    float horizontal=length(eye.xz-position.xz);
    float depth=mix(d,horizontal,smoothstep(9.,53.,eye.y));
    float overhead=smoothstep(5.,48.,eye.y);
    float lookDown=1.-.954*overhead;
    float distant=overhead*1.9*smoothstep(1.65,3.1,horizontal/max(70.,eye.y));
    float mist=1.-exp(-lookDown*(.0095*max(0.,depth-4.)+.000052*depth*depth)-distant);
    vec3 air=mix(vec3(.76,.836,.875),vec3(.984,.89,.755),pow(max(0.,dot(-V,sun)),3.));
    air=mix(air,vec3(.86,.87,.91),smoothstep(73.,144.,depth)*.52);
    color=vec4(mix(srgb,air,clamp(mist,0.,1.)),1.);
}
