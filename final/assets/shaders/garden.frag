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
    vec3 field=mix(earth*vec3(1.16,1.58,.94),leafy*vec3(.75,1.04,.65),smoothstep(.25,.62,tuft));
    field=mix(field,vec3(.33,.45,.23)*(.68+.51*macro),smoothstep(.4,9.,y));
    field=mix(field,soil*.65,smoothstep(.1,.45,1.-ny));
    float z=p.y;
    float x=.95*sin(.34*z-.55)+.48*sin(.54*z+.1)-.12;
    float w=.86+.13*cos(.74*z)+.05*sin(3.17*z);
    float grain=(soil.g-.64)*.33+(leafy.g-.48)*.41+(mottling(p*2.7)-.5)*.22;
    float road=(1.-smoothstep(.45*w,1.29*w,abs(p.x-x)+grain))*smoothstep(-31.,-13.,z);
    float verge=1.-smoothstep(.60,1.20,length((p-vec2(-2.05,4.15))*vec2(1.,1.36))+grain);
    return mix(field,soil*vec3(.99,.945,.87)*(.86+.22*macro),max(road,.66*verge));
}
void main(){
    vec3 N=normalize(normal),V=normalize(eye-position);
    bool sheet=kind==2||kind==6||kind==9||kind==11;
    bool reverse=!gl_FrontFacing;
    if(sheet&&reverse)N=-N;
    float nl=dot(N,sun);
    float d=length(eye-position);
    float vis=unblocked(nl);
    vec3 albedo=tint;
    float shininess=15.,specular=.011,through=0.;
    if(kind==8) {
        albedo*=ground(position.xz,position.y,N.y);
        specular=.002;
    } else if(kind==7) {
        albedo=stoneColor(local,N,tint,detail,pigment);
        float quartz=smoothstep(.47,.76,albedo.g); specular=.014+.057*quartz; shininess=18.+45.*quartz;
    } else if(kind==0||kind==1) {
        vec2 tube=vec2(uv.y,uv.x);
        float groove=mottling(tube*vec2(22,5));
        float grain=mottling(tube*vec2(112,24)+groove);
        float band=sin(uv.x*118.+3.*groove);
        float lenticel=smoothstep(.91,.997,band)*smoothstep(.48,.86,mottling(tube*vec2(17,95)));
        albedo*=.73+.30*grain+.28*groove+.28*lenticel;
        albedo=mix(albedo,vec3(.23,.26,.10),.45*(1.-smoothstep(.04,.43,position.y))*(.4+grain));
    } else if(kind==2) {
        float u=uv.x,v=uv.y*2.-1.;
        float fold=abs(sin(16.*v+2.2*sin(v*5.+u*3.)));
        float vein=(1.-smoothstep(.0,.27,fold))*smoothstep(.0,.3,u)*(1.-smoothstep(.32,.88,u));
        albedo*=vec3(1.,1.-.095*vein,1.-.04*vein);
        if(reverse)albedo*=vec3(1.,.88,.936);
        specular=reverse?.012:.032; shininess=reverse?12.:32.;
        float thin=mix(.43,.97,smoothstep(.04,.83,u))*(1.-.42*vein);
        if(transmission)through=thin*(reverse?.92:.79);
    } else if(kind==6) {
        float u=uv.x,v=abs(uv.y-.5)*2.;
        float rib=1.-smoothstep(.01,.045+.5*fwidth(v),v);
        float secondary=(1.-smoothstep(.0,.17,abs(sin(26.*u-v*3.6))))*(1.-v);
        albedo=mix(tint,vec3(.76,.78,.36),.37*rib+.18*secondary);
        if(reverse)albedo=albedo*vec3(1.19,1.07,1.26)+vec3(.036,.046,.048);
        specular=reverse?.017:.074; shininess=reverse?10.:43.;
        through=.32*(1.-.68*rib);
    } else if(kind==9) {
        through=.34;specular=.008;
    }
    vec3 a=pow(max(albedo,vec3(.0)),vec3(2.2));
    vec3 sky=mix(vec3(.235,.205,.184),vec3(.46,.54,.64),.5+.5*N.y);
    if(kind==7&&pigment)sky*=1.-.17*clamp(detail/.028,0.,1.);
    float reflectance=max(0.,nl)*(.97-.13*through);
    float transmitted=max(0.,-nl)*through;
    vec3 radiance=vec3(1.0,.91,.77)*1.02;
    vec3 diffuse=a*(sky+vis*radiance*(reflectance+vec3(1.,.86,.85)*transmitted));
    vec3 H=normalize(V+sun);
    float glint=pow(max(0.,dot(N,H)),shininess)*specular*max(nl,0.);
    vec3 outLinear=diffuse+vis*radiance*glint;
    // Continuous shoulder only above diffuse white; preserve the cool shadows.
    vec3 high=max(vec3(0.),outLinear-.70);
    outLinear=min(outLinear,vec3(.70))+high/(1.+high*3.33);
    vec3 srgb=pow(max(outLinear,vec3(0.)),vec3(1./2.2));
    float mist=1.-exp(-.011*max(0.,d-4.)-.000055*d*d);
    vec3 air=mix(vec3(.74,.82,.84),vec3(.97,.88,.77),pow(max(0.,dot(-V,sun)),3.));
    color=vec4(mix(srgb,air,clamp(mist,0.,1.)),1.);
}
