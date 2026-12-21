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
layout(location=1) out vec4 identity;
float stars(vec2 p,float threshold,float scale){
    vec2 cell=floor(p);
    float r=rand2d(cell);
    vec2 delta=fract(p)-.21-.58*vec2(rand2d(cell+38.),rand2d(cell-3.17));
    float shape=dot(delta,delta);
    float flux=pow(sat((r-threshold)/(1.-threshold)),3.);
    float twinkle=.9+.10*sin(2.6*seconds+r*4468.);
    return flux*twinkle*(exp(-shape*scale)+.083*exp(-shape*35.));
}
uniform sampler3D cloudField;
uniform bool economy;
float vaporAt(vec3 q,float h,float cutoff,float mip){
    float top=1.-smoothstep(.35,1.,h);
    float base=smoothstep(0.,.154,h);
    float profile=.346*(1.-base*top)+.061*h;
    vec2 billow=textureLod(cloudField,q,mip).rg;
    return smoothstep(-.089,.184,billow.x+.246*billow.y-.122-cutoff-profile);
}
// A separate high layer behind the broken cumulus. Rays cut this
// flatter deck obliquely, revealing a shadowed shelf and its lower edge.
vec3 highBands(vec3 clear,vec3 d,float weight){
    float cover=smoothstep(.014,.814,weight)*smoothstep(.057,.091,d.y);
    if(cover<.001||study)return clear;
    float h=max(.028,d.y);
    vec3 p=eye+d*((9450.-eye.y)/h);
    p.xz-=pressurePath()*14.71;
    vec2 layer=vec2(0.00000335701,0.00000373712)*(p.xz+vec2(5266.6,35819.8));
    float textureBias=clamp(log2(.015/h),0.,2.1);
    float arc=smoothstep(.136,.562,dot(dayAxis.xz,d.xz));
    vec2 gap=textureLod(cloudField,vec3(layer*1.173,.362),textureBias).gr-.5;
    vec2 curl=textureLod(cloudField,vec3(layer*8.412,.742),textureBias).gr-.5;
    vec3 pos=vec3(layer+gap*.041+curl*.006,0.18084);
    vec3 stepD=vec3(d.xz*vec2(0.00000335701,0.00000373712)*466./h,.0631);
    vec3 ray=vec3(dayAxis.xz*vec2(0.00000335701,0.00000373712)*8820.,dayAxis.y*.371);
    float threshold=0.66316-.153*curl.x-.216*gap.y;
    vec2 rip=textureLod(cloudField,vec3(layer*24.614+curl*.117,.234),textureBias+.023).rg-.51;
    vec2 comb=textureLod(cloudField,vec3(layer*58.212+curl*.274,.683),textureBias+.322).rg-.497;
    threshold-=dot(rip,vec2(.061,.033))+dot(comb,vec2(.019,.026));
    float trans=1.;
    vec3 glow=vec3(0.);
    for(int i=0;i<8;++i){
        float t=(float(i)+.437)*.125;
        vec3 q=pos+stepD*t;
        vec2 vapour=textureLod(cloudField,q,textureBias).rg;
        float density=smoothstep(threshold-.064,threshold+.072,vapour.r+.214*vapour.g-.076*smoothstep(.24,.5,abs(t-.5)));
        if(density<.001)continue;
        vec2 next=textureLod(cloudField,q+.32*ray,textureBias+.152).rg;
        float shade=smoothstep(threshold-.132,threshold+.067,next.x+.193*next.y);
        float lit=exp(-2.63*shade-1.068*density+.316*curl.y);
        float cloudy=1.-exp(-density*.142/h);
        vec3 base=mix(vec3(.072,.076,.119),vec3(.259,.212,.236),.25+.75*t);
        float glowEdge=(.685+.169*rip.g+.419*curl.x);
        float umber=mix(1.,.683,arc);
        float vapourLight=lit*mix(.804,2.491,arc*arc);
        vec3 tint=base*(1.053-.216*density)*umber+vec3(1.443,.548,.341)*vapourLight*glowEdge;
        tint+=vec3(.534,.198,.081)*arc*arc*exp(-1.58*shade);
        glow+=trans*cloudy*tint;
        trans*=1.-cloudy;
    }
    vec3 veil=clear*trans+glow;
    float dense=smoothstep(.27,.732,1.-trans);
    veil=mix(veil,mix(clear,vec3(.096,.113,.124),.316),.227*dense);
    return mix(clear,veil,cover*(1.-.698*antiSolar(d)));
}
vec3 sunlightCloud(vec3 r,vec3 d,float cosine,float high,float sunSet){
    float deck=smoothstep(.032,.142,high)*(1.-.815*climate.y);
    if(deck<.001||study)return r;
    float travel=max(.04,d.y);
    float depth=deckDepth/travel;
    float horizonDistance=(deckBase-eye.y)/travel;
    vec3 midpoint=eye+(horizonDistance+depth*.42)*d;
    vec3 cell=strata(midpoint);
    float weather=front(cell.xy);
    // Bend the column with its air mass. Resolve details smaller than
    // the marching interval on the projected mean height, not as a
    // discontinuous comb of horizontal sampling planes.
    vec2 curl=textureLod(cloudField,cell*.607+vec3(.128,.492,.093),.17).gr;
    vec3 perturb=vec3(.077*(curl-.506),.067*(curl.y-.52));
    vec2 fringes=textureLod(cloudField,cell*2.91+perturb,0.).rg;
    vec2 flakes=textureLod(cloudField,cell*8.332+fringes.x*.19,0.).gr;
    float detail=.164*(fringes.x-.51)+.128*(fringes.y-.524)
                +.061*(flakes.x-.521)+.037*(flakes.y-.466);
    float cutoff=.682+(.071+.034*season.z)*hours.x*(1.-obscured)-.764*(weather-.45)-.031*sunSet-.235*obscured+.062*night;
    cutoff+=.089*copperSide(d);
    cutoff-=detail*smoothstep(.032,.119,high)*1.278;
    float steps=economy?14.:32.;
    float stride=depth/steps;
    float mip=clamp(log2(stride*(economy?.0047:.00373)),0.,3.4);
    float tau=stride*.00212;
    vec3 L=mix(dayAxis,moonAxis,night);
    vec3 lower=mix(vec3(.257,.419,.532),vec3(.161,.131,.181),sunSet);
    vec3 upper=mix(vec3(.57,.759,.939),vec3(.457,.317,.283),sunSet);
    vec3 warm=mix(vec3(1.486,1.366,1.237),vec3(1.601,.653,.216),sunSet);
    float rim=pow(cosine,9.),side=pow(cosine,3.);
    float twilight=afterglow()*(1.-.902*amberArc(d));
    lower=mix(lower,vec3(.117,.128,.284),twilight);
    upper=mix(upper,vec3(.426,.378,.587),twilight);
    warm=mix(warm,vec3(1.87,.626,.756),twilight);
    lower=mix(lower,vec3(.008,.018,.044),night);
    upper=mix(upper,vec3(.025,.052,.091),night);
    warm=mix(warm,vec3(.067,.122,.213),night);
    lower=mix(lower,horizon*.272,obscured);
    upper=mix(upper,horizon*.846,obscured);
    lower+=vec3(.224,.264,.322)*warmRain();
    upper+=vec3(.653,.753,.937)*warmRain();
    float blossom=blossomAir();
    lower+=vec3(.914,.561,.53)*blossom;
    upper+=vec3(1.224,.943,.698)*blossom;
    float amber=amberArc(d);
    lower=mix(lower,vec3(.068,.065,.063),.86*amber);
    upper=mix(upper,vec3(.329,.249,.184),.882*amber);
    warm=mix(warm,vec3(1.04,.485,.094),amber);
    vec3 sum=vec3(0.);
    float transparency=1.;
    vec3 pull=strata(midpoint+L*287.)-cell;
    vec3 stepInCloud=strata(midpoint+depth*d)-cell;
    for(int i=0;i<32;i++){
        if(economy&&i>=14)break;
        float h=(float(i)+.437)/steps;
        vec3 q=cell+perturb+stepInCloud*(h-.42);
        float water=vaporAt(q,h,cutoff,mip);
        if(water>.003){
            float outflow=1.-exp(-tau*water);
            float near=vaporAt(q+pull,h+L.y*.168,cutoff,mip+.19);
            float far=vaporAt(q+3.52*pull,h+L.y*.591,cutoff,mip+.71);
            float direct=exp(-1.327*near-1.821*far-.336*water);
            float silver=direct*(.77+.361*side+.834*rim)+.136*(1.-water);
            vec3 scatter=mix(lower,upper,smoothstep(.0,.885,h))*(1.-.462*water);
            scatter+=warm*silver*(1.-.864*obscured);
            sum+=scatter*(outflow*transparency);
            transparency*=1.-outflow;
            if(transparency<.009)break;
        }
    }
    sum+=r*transparency;
    float contrast=.916-.457*(1.-smoothstep(.053,.262,high));
    contrast*=1.-.73*blueHour();
    contrast*=1.-.614*copperSide(d);
    float aureole=1.-.764*pow(cosine,92.)*sourceVisibility()*(1.-obscured);
    contrast*=1.-(.32+.256*blossom)*hours.x*(1.-obscured);
    return mix(r,sum,deck*contrast*aureole);
}
void main(){
    identity=vec4(0.);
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
    vec3 ember=mix(vec3(.105,.071,.137),vec3(1.173,.273,.122),pow(rim,1.44)*toward);
    ember+=vec3(1.33,.485,.093)*pow(cosine,7.)*(.146+.908*rim);
    ember*=.86+.51*smoothstep(.057,.161,high);
    float warm=smoothstep(.35,.979,cosine);
    vec3 greyDusk=mix(vec3(.158,.19,.216),vec3(1.,.636,.301),rim);
    vapor=mix(vapor,mix(greyDusk,ember,.108+.892*warm),sunSet);
    vapor=mix(vapor,vec3(.016,.033,.065)+vec3(.108,.134,.154)*rim*pow(cosine,7.),night);
    vapor=mix(vapor,horizon*(.369+.67*rim),obscured*.938);
    vapor+=vec3(.038,.018,.007)*cityGlow(d)*(.61+rim);
    vapor+=vec3(.615,.696,.792)*(.617+.602*rim)*warmRain();
    float greySky=climate.y*(1.-.916*night);
    vapor+=vec3(.242,.264,.277)*greySky*(1.-smoothstep(.068,.42,high));
    float mistDay=morningMist();
    vapor=mix(vapor,vec3(.424,.662,.94)*(.62+.69*rim)+.13*highVeil,mistDay*.924);
    float tufts=smoothstep(.471,.674,.38*cells+.49*fragments+.13*granular);
    vapor+=mistDay*(.124+tufts*.417)*vec3(.898,.949,.98)*smoothstep(.041,.246,high);
    density*=1.-mistDay*(.65-.47*tufts);
    density*=1.-.65*afterglow();
    density*=1.-.65*blueHour();
    density*=1.-.837*copperSide(d);
    density*=1.-.614*blossomAir();
    density*=1.-hours.x*.64*(1.-obscured);
    density*=smoothstep(.003,.102,high);
    density*=.387+.477*obscured+.473*sunSet*pow(cosine,5.);
    // Saturate optical coverage continuously. A cloud with a value above
    // one formerly reversed the sign of the light behind it near sunset,
    // which produced a dark disc right in the middle of a bright sky.
    float optical=density*(1.-.736*exp(-r*13.)*sourceVisibility()*(1.-obscured));
    optical=min(.78,optical)+.22*(1.-exp(-max(0.,optical-.78)/.22));
    result=mix(result,vapor,optical);
    result=highBands(result,d,copperSide(d));
    result=sunlightCloud(result,d,cosine,high,sunSet);
    result=mix(horizonColor(d),result,smoothstep(-.011,.047,d.y));
    result=mix(result,horizonColor(d)*(.756+.173*highVeil),.412*silverMist()*silverMist());
    if(study)result=mix(vec3(.66),vec3(.33),high);
    scene=vec4(result,1);
}
