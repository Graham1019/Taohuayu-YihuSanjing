#version 330 core
#include "atmosphere.glsl"
uniform sampler2D lunarMap;
in vec3 ray;
// Orthographic intersection with a distant unit sphere. Its tangent frame
// belongs to the world, so the inverted lake eye sees the same near side.
// Map longitude 0 at u=0.5, north at v=0. The angular radius is enlarged
// for the landscape camera. This is an artistic full moon, not a calendar.
vec3 lunarRadiance(vec3 d,float radius,float footprint){
    vec3 east=normalize(cross(sun,vec3(0.,1.,0.)));
    vec3 north=cross(east,sun);
    vec2 p=vec2(dot(d,east),dot(d,north))/radius;
    float roll=-.23;
    p=mat2(cos(roll),sin(roll),-sin(roll),cos(roll))*p;
    float z=sqrt(max(.0001,1.-dot(p,p)));
    vec3 n=normalize(vec3(p,z));
    vec2 uv=vec2(.5+.15915494*atan(n.x,n.z),.5-.31830989*asin(clamp(n.y,-1.,1.)));
    float level=log2(max(1.,.846*footprint*325.95/(radius*max(.218,n.z))));
    float albedo=textureLod(lunarMap,uv,level).r;
    float sunlit=clamp(dot(n,normalize(vec3(-.236,.175,.955))),0.,1.);
    float phase=.073+.927*smoothstep(.0,.316,sunlit);
    float glow=(.212+3.39*pow(albedo,3.76))*phase*(.735+.265*sunlit);
    return glow*vec3(1.114,1.071,.944);
}
layout(location=0) out vec4 scene;
layout(location=1) out vec2 identity;
float stars(vec2 p,float threshold,float scale){
    vec2 cell=floor(p);
    float r=rand2d(cell);
    vec2 delta=fract(p)-.21-.58*vec2(rand2d(cell+38.),rand2d(cell-3.17));
    float shape=dot(delta,delta);
    float flux=pow(sat((r-threshold)/(1.-threshold)),3.);
    float twinkle=.9+.10*sin(2.6*seconds+r*4468.);
    return flux*twinkle*(exp(-shape*scale)+.083*exp(-shape*35.));
}
void main(){
    identity=vec2(0.);
    vec3 d=normalize(ray);
    float high=max(d.y,0.);
    float cosine=scatterCosine(d);
    float r=length(d-sun);
    vec3 result=baseSky(d);
    float nightCloud=smoothstep(.63,1.,night)*smoothstep(.025,.22,high)*(1.-smoothstep(.12,.89,obscured));
    if(nightCloud>.001){
        // Stereographic coordinates avoid an azimuth seam at true north.
        vec2 sphere=d.xz/(1.+high);
        float band=pow(1.-sat(abs(dot(d,normalize(vec3(.21,-.37,.96))))),8.);
        float gas=ink(sphere*.71);
        vec3 milk=vec3(.039,.043,.061)*max(0.,gas-.31)*band;
        float lights=stars(sphere*107.,.962,238.)+.22*stars(sphere*181.+18.,.914,140.);
        result+=nightCloud*sat(length(d-moonAxis)*1.9)*(milk+lights*vec3(.96,1.05,1.29));
    }
    float radius=mix(.0126,.019,night);
    float edge=max(.00007,.83*fwidth(r));
    float disk=1.-smoothstep(radius-edge,radius+edge,r);
    float sunSet=hours.y+.72*hours.w;
    vec3 source=mix(mix(vec3(9.5,8.2,6.8),vec3(9.5,5.8,2.35),sunSet),vec3(1.89,1.82,1.58),night);
    vec3 body=source;
    if(night>.001&&disk>.0)body=mix(source,lunarRadiance(d,radius,edge),night);
    float profile=.079*exp(-r*6.)+.257*exp(-r*21.)+.74*exp(-r*71.);
    vec3 corona=.44*source*profile*(1.-.963*disk*night);
    result+=(body*disk+corona)*(1.-.998*obscured)*sourceVisibility();
    // Two optical layers. Project onto drifting horizontal strata, warp
    // the footprints with large eddies, erode the caps with finer ones and
    // integrate a short path along the light direction to model silver lining.
    vec2 flow=pressurePath()*.000171;
    vec2 plane=d.xz/(max(0.,d.y)+.031);
    vec2 q=plane*vec2(.046,.052)-flow;
    float head=ink(q*.47+vec2(.365,.33));
    vec2 rift=.054*vec2(head,ink(q+vec2(.475,.96)));
    q=q*.729+rift;
    float broad=ink(q+vec2(.32,.917));
    float cells=ink(q*3.13+vec2(.054,.146)-flow*.41);
    float fragments=ink(q*9.3+vec2(.19,.298)-flow*.347);
    float granular=ink(q*18.67-flow*.21);
    float n=.509*broad+.266*cells+.168*fragments+.057*granular;
    float threshold=.585+.036*night-.078*sunSet-.191*obscured;
    float edgeCloud=n-threshold;
    float cap=smoothstep(-.043,.048,edgeCloud);
    vec2 scatterDirection=mix(dayAxis.xz,moonAxis.xz,night);
    float shadow=ink(q+.016*scatterDirection+vec2(.32,.917))*.7+
        ink(q*3.13+vec2(.054,.146)+scatterDirection*.054-flow*.41)*.3;
    float rim=sat(.518+3.6*(n-shadow)-1.46*edgeCloud);
    float cirrus=ink(plane*vec2(.033,.147)-flow*.31);
    float highVeil=smoothstep(.42,.736,cirrus+fragments*.13-.07);
    float density=sat(cap*.96+.349*highVeil+obscured*.693);
    vec3 vapor=mix(vec3(.251,.391,.492),vec3(1.547,1.51,1.313),rim);
    float toward=sat(.105+1.19*cosine);
    vec3 ember=mix(vec3(.099,.062,.121),vec3(1.248,.208,.078),pow(rim,1.44)*toward);
    ember+=vec3(1.33,.485,.093)*pow(cosine,7.)*(.146+.908*rim);
    ember*=.86+.51*smoothstep(.057,.161,high);
    float warm=smoothstep(.35,.979,cosine);
    vec3 greyDusk=mix(vec3(.143,.194,.247),vec3(.823,.582,.442),rim);
    vapor=mix(vapor,mix(greyDusk,ember,.108+.892*warm),sunSet);
    vapor=mix(vapor,vec3(.016,.033,.065)+vec3(.108,.134,.154)*rim*pow(cosine,7.),night);
    vapor=mix(vapor,horizon*(.369+.67*rim),obscured*.938);
    vapor+=vec3(.038,.018,.007)*cityGlow(d)*(.61+rim);
    float greySky=climate.y*(1.-.916*night);
    vapor+=vec3(.242,.264,.277)*greySky*(1.-smoothstep(.068,.42,high));
    float mistDay=morningMist();
    vapor=mix(vapor,vec3(.424,.662,.94)*(.62+.69*rim)+.13*highVeil,mistDay*.924);
    float tufts=smoothstep(.471,.674,.38*cells+.49*fragments+.13*granular);
    vapor+=mistDay*(.124+tufts*.417)*vec3(.898,.949,.98)*smoothstep(.041,.246,high);
    density*=1.-mistDay*(.65-.47*tufts);
    density*=1.-.65*afterglow();
    density*=smoothstep(.003,.102,high);
    result=mix(result,vapor,density*(1.-.736*exp(-r*13.)*sourceVisibility()*(1.-obscured)));
    result=mix(horizonColor(d),result,smoothstep(-.011,.047,d.y));
    if(study)result=mix(vec3(.66),vec3(.33),high);
    scene=vec4(result,1);
}
