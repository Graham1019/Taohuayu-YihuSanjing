#version 330 core
#include "atmosphere.glsl"
#include "sunprint.glsl"
#include "westWave.glsl"
#include "stoneFlame.glsl"
in vec2 longSlope;
uniform sampler2D mirror,behind,zBuffer,mirrorDepth;
uniform mat4 vp;
uniform float nearClip,farClip;
uniform vec3 axisX,axisY;
uniform vec4 hull;
uniform float speed;
uniform vec4 ripples[8], shoal[16];
uniform int rippleCount,koiCount,boats;
uniform vec4 passing[7],stroke[7];
in vec3 world;
layout(location=0) out vec4 scene;
layout(location=1) out vec4 identity;
float depthOf(vec2 uv){
    float z=texture(zBuffer,uv).x;
    return nearClip*farClip/max(nearClip,farClip*(1.-z)+z*nearClip);
}
vec2 ring(vec2 p,float t,float s){
    float lengthNow=length(p);
    float d=lengthNow-t*s;
    float a=clamp(1.-.29*t,0.,1.)*smoothstep(.012,.134,t);
    return p/max(.015,lengthNow)*cos(37.*d)*a*exp(-6.*abs(d+.102));
}
vec2 rainfall(vec2 p,float t){
    float seed=rand2d(floor(p));
    vec2 delta=fract(p)-.27-.43*fract(vec2(153.,531.)*seed);
    float r=length(delta);
    float a=fract(t*1.974+seed*17.7);
    float k=r-.39*a;
    float slope=sin(k*114.)*exp(-19.*abs(k))*smoothstep(.16,.79,seed);
    return slope*(1.-a)*delta/max(.057,r);
}
// Small wavelets ride on the gravity field. Smooth the footprint
// before Nyquist, especially where a ray grazes the far shore.
// On a grazing ray one pixel can span metres along the lake but only
// centimetres across it. Filter along that longer footprint instead of
// washing out the structure of the little cross-wind waves.
vec2 rippleBand(vec2 q){
    vec2 dx=dFdx(q),dy=dFdy(q);
    if(economy)return textureGrad(paper,q,dx,dy*.77).ab*2.-1.;
    vec2 v=dy*.182;
    vec2 a=textureGrad(paper,q-v*2.,dx,v).ab+textureGrad(paper,q+v*2.,dx,v).ab;
    vec2 b=textureGrad(paper,q-v*.655,dx,v).ab+textureGrad(paper,q+v*.655,dx,v).ab;
    return a*.451+b*.549-1.;
}
// Directional wind spectrum. The paired samples blend cyclic time
// layers without ever filtering time into a neighbouring wavelength.
// Move the two wave bands along different currents. The second band
// runs sqrt(3.391) times faster at the smaller spatial scale.
uniform sampler2DArray surfaceSpectrum;
vec2 atLayer(vec2 p,vec2 dx,vec2 dy,float layer){
    if(economy)return textureGrad(surfaceSpectrum,vec3(p,layer),dx,dy*.82).rg;
    vec2 stepY=dy*.25;
    vec2 a=textureGrad(surfaceSpectrum,vec3(p-stepY,layer),dx,dy*.51).rg;
    vec2 b=textureGrad(surfaceSpectrum,vec3(p+stepY,layer),dx,dy*.51).rg;
    return (a+b)*.5;
}
vec2 fetchSpectrum(vec2 m,float age){
    vec2 p=m*(1./9.6);
    vec2 dx=dFdx(p),dy=dFdy(p);
    float time=fract(age*(1./7.25))*160.;
    float early=floor(time),late=early>=159.?0.:early+1.;
    vec2 a=atLayer(p,dx,dy,early),b=atLayer(p,dx,dy,late);
    float u=fract(time);
    vec2 field=mix(a,b,u);
    if(!economy){
        // Cubic B-spline interpolation with a continuous first
        // derivative. The first pair crosses a cyclic boundary too.
        vec2 p0=atLayer(p,dx,dy,early==0.?159.:early-1.);
        vec2 p3=atLayer(p,dx,dy,late>=159.?0.:late+1.);
        float v=1.-u;
        field=(p0*v*v*v+p3*u*u*u+
               a*(4.-6.*u*u+3.*u*u*u)+b*(4.-6.*v*v+3.*v*v*v))*(1./6.);
    }
    return (field*255.-128.)/28.;
}
vec2 windSpectrum(vec2 flow,vec2 waver,vec2 crest,float spray){
    vec2 phase=flow+(.119*waver.yx+.018*crest)-drift.z*vec2(.085,.012);
    vec2 s=fetchSpectrum(phase,seconds);
    if(economy)return s*.925;
    mat2 crossBreeze=mat2(.912,.410,-.410,.912);
    vec2 fine=crossBreeze*(flow+.043*waver-.03*crest.yx)*3.391-drift.z*vec2(.194,-.036);
    vec2 q=fetchSpectrum(fine,seconds*1.84147+1.91)*crossBreeze;
    return s*.772+q*(.122+.31*spray);
}
float reflectedDepth(vec2 uv){
    float z=texture(mirrorDepth,uv).x;
    return nearClip*farClip/max(nearClip,farClip*(1.-z)+z*nearClip);
}
// Re-project the reflected ray, then correct its origin using the
// mirror's first-hit distance. A piling at the point of contact hardly
// moves, but the same local wave can break a cloud or tower reflection.
vec3 lakeMirror(vec2 uv,float surface,vec3 r,float rough,float scale,out float openWater,out float skyFetch){
    // Rays that fold beneath the mean plane meet the facing slope
    // of the next crest, rather than the unrendered mirror sky below it.
    float height=max(r.y,.315*abs(r.y));
    vec4 hc=vp*vec4(r.x,-height,r.z,0.);
    vec2 offset=hc.xy/max(.103,2.*hc.w)+.5-uv;
    offset*=scale/(1.+6.6*length(offset));
    vec2 margin=min(uv,1.-uv);
    offset*=smoothstep(vec2(.0),vec2(.066),margin);
    float depth=reflectedDepth(uv);
    float vertical=sat(1.-surface/depth);
    openWater=smoothstep(.02,.434,vertical);
    vec2 shift=offset*vertical;
    vec2 probe=uv+shift;
    if(!economy){
        float revised=sat(1.-surface/reflectedDepth(probe));
        shift=offset*mix(vertical,revised,.37*smoothstep(.0,.39,vertical));
        probe=uv+shift;
    }
    float hit=reflectedDepth(probe);
    float gap=hit/max(.03,surface);
    float valid=smoothstep(.968,1.023,gap);
    // Parallax is large even on the reflected roof of a nearby pavilion.
    // Such a ray cannot see the horizon. Keep the positions of the tree
    // line, the mirror of the eaves and the water contacts coherent.
    skyFetch=smoothstep(59.,286.,mix(depth,hit,valid));
    vec3 rightHere=texture(mirror,uv).rgb;
    vec3 color=texture(mirror,probe).rgb;
    if(!economy){
        // The reflected ray sweeps many pixels as its normal changes
        // over a single footprint. Filter an anisotropic patch in the
        // mirror, with a short cap to avoid smearing at pilings.
        vec2 uvPerPixel=1./vec2(textureSize(mirror,0));
        vec2 footprintRadius=uvPerPixel*(1.2+6.6*rough);
        vec2 x=dFdx(shift),y=dFdy(shift);
        float distance2=dot(x,x)+dot(y,y);
        vec2 span=footprintRadius*(.334+.666*smoothstep(.000001,.0016,distance2));
        float filterScale=mix(.094,.394,smoothstep(.37,1.06,eye.y));
        vec2 dx=clamp(filterScale*x,-span,span);
        vec2 dy=clamp(filterScale*y,-span,span);
        vec2 blur=(rough*.273+.064+.151*(1.-smoothstep(.37,1.06,eye.y)))*shift;
        vec2 left=dy+.36*dx+blur,right=dx-.36*dy+.193*blur.yx;
        color=color*.264+.184*(texture(mirror,probe+left).rgb+texture(mirror,probe-left).rgb+
                              texture(mirror,probe+right).rgb+texture(mirror,probe-right).rgb);
    }
    return mix(rightHere,color,valid);
}
// Oblique swell crosses the wind sea in the basin. In metres,
// omega^2=g*k. Guard each phase by its projected pixel footprint.
vec2 waveTrain(vec2 p,vec2 k,float warp,float secondsAtPoint){
    float k0=length(k);
    float phase=dot(p,k)+warp-sqrt(9.81*k0)*secondsAtPoint;
    float damp=1.-smoothstep(.729,3.067,fwidth(phase));
    return (k/k0)*(cos(phase)*damp);
}
vec2 crossedSea(vec2 p,float t,vec2 envelope,vec2 fine){
    float roll=1.17*envelope.x+.38*fine.y;
    float bend=2.38*envelope.y+.51*fine.x;
    vec2 phase=waveTrain(p,vec2(2.338,7.19),roll,t)*.812;
    phase+=waveTrain(p,vec2(3.934,11.86),roll+bend*.419,t)*.566;
    phase+=waveTrain(p,vec2(2.157,16.122),bend,t)*.416;
    phase+=waveTrain(p,vec2(.34,23.731),-bend+.78*roll,t)*.297;
    // A less dispersed group of returning wavelets. Keep their phase
    // on the water, even when the camera rounds a headland.
    phase+=waveTrain(p,vec2(5.846,9.768),-roll*.523+fine.x,t)*.649;
    phase+=waveTrain(p,vec2(7.673,13.523),-roll+bend*.73,t)*.417;
    return phase;
}
void main(){
    identity=vec4(0.);
    vec3 v=eye-world;
    float distanceToEye=max(.01,length(v));
    v/=distanceToEye;
    vec2 p=world.xz;
    vec2 uv=gl_FragCoord.xy/vec2(textureSize(behind,0));
    float surface=1./gl_FragCoord.w;
    float distFactor=distanceToEye/max(.001,surface);
    float gap=max(0.,depthOf(uv)-surface)*distFactor;
    float depth=gap*max(.01,v.y);
    float edge=smoothstep(.004,.27,depth);
    float close=1.-smoothstep(13.,54.,distanceToEye);
    float pond=fishPool(p),inlets=inletAt(p,pond);
    float shelter=1.-.57*inlets;
    vec2 w=wind.xz;
    float windSpeed=length(w);
    vec2 e=w/max(.16,windSpeed);
    vec2 f=vec2(-e.y,e.x);
    float strength=((.016+.0092*windSpeed)*shelter+.0044)*(.47+.53*edge);
    strength*=1.-.736*quietSnow();
    strength*=1.-.517*climate.y/(1.+.189*windSpeed*windSpeed);
    // Fixed wave bases preserve phase when the local gust rotates the normals.
    vec2 east=normalize(vec2(.91,.42)),eastSide=vec2(-east.y,east.x);
    vec2 local=p-drift.xy*.294;
    vec2 flow=vec2(dot(local,east),dot(local,eastSide));
    vec2 q=flow*vec2(.222,.111);
    vec2 a=texture(paper,q*.0217-drift.z*vec2(.0028,.00022),-.86).ba*2.-1.;
    vec2 b=rippleBand(q*.098-drift.z*vec2(.00342,-.0019));
    vec2 c=texture(paper,vec2(q.y,q.x)*.314+drift.z*vec2(.0078,-.0069)).ab*2.-1.;
    vec2 wave=a*.636+b*.462+c*.24;
    float flurry=ink(p*.0133-pressurePath()*.00062);
    vec2 slope=.725*longSlope+(e*wave.x+f*wave.y)*strength*(.64+1.036*flurry);
    vec2 fleck=windSpectrum(flow,a,b,flurry);
    float reach=hours.x*(1.-obscured)*shelter*smoothstep(.42,1.275,windSpeed);
    slope+=((.388+.376*reach)*(.72+.28*smoothstep(.31,.912,eye.y)))*strength*(e*fleck.x+f*fleck.y);
    slope*=1.+.306*reach;
    slope*=.658+.342*smoothstep(.016,.147,v.y);
    float anti=antiSolar(-v);
    // A longer glancing path along the short wave ridges gives
    // less contrast than looking nearly down the wind corridor.
    float across=smoothstep(.582,.838,abs(dot(east,v.xz)));
    vec2 crossSlope=vec2(0.);
    float strand=0.,openGust=0.,crossed=0.;
    if(bronzeLight()>.0001){
        crossSlope=crossedSea(local,seconds,a,b);
        crossed=(bronzeLight()-anti)*(.067+.93*inlets)*(.924+.076*smoothstep(.13,1.71,windSpeed));
        float waveSet=smoothstep(.244,.716,ink(p*.039-pressurePath()*.008));
        float reachSea=smoothstep(.036,.104,v.y)*(1.-smoothstep(.175,.269,v.y));
        float pop=(.72+.39*waveSet)*(.257+.934*reachSea);
        pop*=1.-.37*smoothstep(.132,.218,v.y);
        float chop=smoothstep(.029,.094,v.y)*(1.-smoothstep(.199,.316,v.y));
        float cap=smoothstep(.071,.159,v.y);
        pop*=1.-(.637-.497*across)*cap;
        vec2 catspaw=(e*fleck.x+f*fleck.y)*(.158+.212*chop);
        slope=mix(slope,slope*mix(vec2(.763,.593),vec2(.241,.229),reachSea)+
                  strength*(crossSlope*pop+catspaw),crossed);
        // On the exposed lake, integrate streaks of distant chop along
        // the long axis of the pixel. There is still a distribution of
        // slopes after individual capillary waves become sub-pixel.
        vec2 comb=rippleBand(flow*vec2(.032,.012)-drift.z*vec2(.009,.003));
        float combPhase=dot(p,vec2(.79,2.194))+2.376*a.y+4.5*b.x-4.766*seconds;
        float roll=cos(combPhase)*(1.-smoothstep(1.71,6.,fwidth(combPhase)));
        strand=.496*waveSet+.539*flurry+.205*roll+1.21*comb.y+.746*comb.x;
        openGust=(bronzeLight()-anti)*(1.-inlets)*smoothstep(.039,.076,v.y);
        slope*=1.-.469*openGust;
    }
    float carrier=flow.x*2.133;
    slope+=.263*strength*cos(carrier+3.6*a.y-seconds*1.85)*e*
        (1.-smoothstep(.75,3.5,fwidth(carrier)));
    // On the lee side the warm sky is seen in a much quieter
    // reflection. Impacts and boat wakes remain independent.
    slope*=1.-.709*anti;
    if(close>.001){
        if(climate.x>.001){
            float rain=climate.x*(1.-rainCover(world));
            slope+=rain*.119*close*(rainfall(p*2.346,seconds)+rainfall((p.yx+.97)*3.75,seconds*1.28));
        }
        for(int i=0;i<rippleCount;++i){
            vec4 r=ripples[i];slope+=.137*ring(p-r.xy,r.z,1.12)*close;
        }
        for(int i=0;i<koiCount;i++){
            vec4 r=shoal[i];
            slope+=.073*ring(p-r.xy,r.z,.37)*r.w*(1.-smoothstep(1.43,2.39,r.z));
        }
    }
    vec2 d=p-hull.xy;
    float forward=dot(d,hull.zw);
    float side=dot(d,vec2(-hull.w,hull.z));
    float hullRange=length(d);
    float foam=0.;
    if(hullRange<24.){
        float track=forward*sign(speed);
        float kelvin=abs(side)-.33*max(0.,2.96-track);
        float wake=smoothstep(0.,3.4,abs(speed))*(1.-smoothstep(1.,23.,hullRange));
        wake*=1.-smoothstep(2.15,3.2,track);
        float crest=sin(13.1*kelvin-1.54*seconds);
        slope+=vec2(-hull.w,hull.z)*sign(side)*.128*wake*crest*exp(-1.12*abs(kelvin));
        foam=wake*exp(-abs(kelvin)*2.7)*(.3+crest*.16);
        float contour=length(vec2(forward*.235,side))-.703;
        slope+=.079*normalize(d+vec2(.0001))*cos(contour*42.-seconds*3.57)*exp(-10.*abs(contour));
    }
    for(int i=0;i<boats;i++){
        vec4 craft=passing[i];
        vec2 delta=p-craft.xy;
        float d2=dot(delta,delta);
        if(d2>676.)continue;
        vec2 course=craft.zw,port=vec2(-course.y,course.x);
        float along=dot(delta,course),beam=dot(delta,port);
        float falloff=1.-smoothstep(9.,26.,sqrt(d2));
        float drive=smoothstep(.05,2.2,stroke[i].x);
        float bend=abs(beam)-.36*max(0.,2.86-along);
        float scale=falloff*(1.-smoothstep(2.4,3.42,along))*drive;
        float crest=sin(bend*11.7-1.92*seconds);
        slope+=port*sign(beam)*(.105*scale*crest*exp(-1.6*abs(bend)));
        foam+=.23*scale*exp(-1.92*abs(bend))*(1.+.41*crest);
        // The scull blade leaves a second, shorter train of rings.
        if(d2<42.){
            float strokeTime=seconds*1.124+.864+stroke[i].y;
            float phase=mod(strokeTime,3.14159)/1.124;
            float sway=sin(strokeTime);
            vec2 offset=vec2(along+3.27+phase*stroke[i].x,beam-1.38-.1*sway);
            slope+=.196*ring(offset,phase,.638)*(1.-smoothstep(1.26,2.66,phase));
            float edge=length(vec2(along*.235,beam))-.655;
            slope+=.045*normalize(delta+vec2(.0001))*cos(edge*37.-seconds*3.1)*exp(-10.*abs(edge));
        }
    }
    vec3 n=normalize(vec3(slope.x,1.,slope.y));
    float nv=sat(dot(n,v));
    vec3 r=reflect(-v,n);
    float facing=1.-nv;
    float f0=.027+.927*pow(facing,4.57);
    float fresnel=mix(f0,.46+.48*f0,(.216+.068*climate.x)*smoothstep(.17,1.,facing));
    fresnel=mix(fresnel,max(fresnel,.112+.142*flurry),pond);
    vec2 distort=vec2(dot(axisX,n-vec3(0,1,0)),dot(axisY,n-vec3(0,1,0)));
    float rough=sat(windSpeed*.096+.361*climate.x+.247*flurry+.32*(1.-smoothstep(.023,.166,v.y)));
    float sharp=(1.-.777*smoothstep(24.,380.,distanceToEye))*(.51+.49*edge);
    sharp*=.18+.82*smoothstep(.001,.049,v.y);
    sharp*=1.-.395*climate.y;
    sharp*=1.-.658*quietSnow();
    rough*=1.-.7*crossed;
    float openWater,skyFetch;
    vec3 reflected=lakeMirror(uv,surface,r,rough,.834*sharp,openWater,skyFetch);
    float horizon=mix(.071,1.,skyFetch);
    float dusk=hours.y+.51*hours.w;
    float day=hours.x*(1.-obscured);
    float density=smoothstep(16.,364.,distanceToEye);
    float velocity=sat((windSpeed-.3)*.213);
    float breakup=sat(.097+.189*flurry+climate.x*.24+.216*density+.026*windSpeed);
    breakup*=mix(.98,.54,inlets);
    float mirrorMist=morningMist()*(1.-pond)*smoothstep(.11,.83,facing);
    breakup*=1.-.818*mirrorMist;
    reflected*=mix(vec3(.796,.895,.94),vec3(.69,.81,.843),day);
    reflected*=mix(vec3(1.),mix(vec3(.872,.924,.957),vec3(.575,.879,.949),day),skyFetch);
    reflected*=mix(vec3(1.),vec3(1.072,1.046,1.134),mirrorMist);
    float sunsetHue=smoothstep(.623,.995,sat(dot(-v,dayAxis)));
    vec3 twilight=mix(vec3(1.19,1.128,.985),vec3(1.096,.964,.883),sunsetHue);
    reflected*=mix(vec3(1.),twilight,dusk);
    reflected*=mix(vec3(1.),vec3(1.346,1.221,1.73),afterglow());
    reflected*=mix(vec3(1.),vec3(.753,.941,1.112),blueHour());
    vec3 scattered=mix(horizonColor(-v)*vec3(.332,.562,.584),vec3(.019,.142,.141),.644*day);
    float amber=amberArc(-v);
    float fetch=(1.-.96*inlets)*smoothstep(.47,1.48,windSpeed);
    float away=1.-smoothstep(-.46,.35,dot(-v,dayAxis));
    float noonRake=fetch*day*(.247+.753*away);
    float graze=1.-smoothstep(.072,.226,v.y);
    float crestLight=sat(.47-.19*dot(v.xz,slope)/max(.014,strength)+.41*(flurry-.5));
    float caustic=sat(.214+.55*crestLight+.298*b.x+.204*b.y+.168*c.x);
    caustic*=openWater*(1.-.272*flurry);
    // Unresolved short waves broaden the specular lobe at a grazing
    // angle. Exposed reaches collect more sky than the sheltered ponds.
    breakup*=(1.-.725*amber)*(.21+.79*openWater)*mix(.31,1.,skyFetch);
    reflected=mix(reflected,scattered,breakup);
    vec3 openSky=horizonColor(-v)*vec3(.429,.643,.817);
    reflected=mix(reflected,openSky,graze*noonRake*caustic*horizon);
    float lagoon=noonRake*away*season.z;
    reflected*=mix(vec3(1.),vec3(.641,1.093,1.023),lagoon);
    reflected+=vec3(.01,.052,.057)*caustic*lagoon;
    reflected*=mix(vec3(1.),vec3(.897,.946,.913),amber);
    reflected*=mix(vec3(1.),vec3(1.041,.738,.836),day*(1.-away));
    reflected*=mix(vec3(1.),vec3(.62,.678,.815),quietSnow());
    reflected*=1.-.128*(1.-openWater);
    // Under rain, the dark lower cloud base is spread over the
    // reflection lobe. A wet, rough surface loses the bright horizon.
    float shower=warmRain();
    vec3 rainSurface=reflected*vec3(.557,.431,.487);
    rainSurface=mix(rainSurface,vec3(.084,.141,.204),.112+.185*graze);
    reflected=mix(reflected,rainSurface,shower);
    float shade=sunprint(world,sun.y)*cloudShade(world);
    vec2 refraction=uv-distort*(.155*edge+pond*.267);
    float zend=depthOf(refraction);
    if(zend<=surface){refraction=uv;zend=depthOf(uv);}
    float through=max(0.,(zend-surface)*distFactor);
    vec3 extinction=mix(vec3(1.778,1.234,.94),vec3(3.01,2.44,2.68),pond);
    vec3 transfer=exp(-extinction*min(through,9.));
    vec3 deep=mix(vec3(.009,.111,.118),vec3(.058,.126,.064),pond);
    deep=mix(deep,vec3(.026,.142,.128),season.z*.47);
    deep=mix(deep,vec3(.009,.072,.114),season.w*.33);
    deep=mix(deep,vec3(.014,.076,.153),mirrorMist);
    fresnel=mix(fresnel,.689*fresnel+.331*facing*facing,mirrorMist);
    deep=mix(deep,vec3(.021,.055,.093),.974*quietSnow());
    deep=mix(deep,vec3(.032,.055,.026),pond*.875);
    deep=mix(deep,vec3(.011,.026,.053),day*(1.-away)*.726);
    deep*=diffuseSky*1.13+solar*(.251*shade*sun.y)+vec3(.018);
    fresnel=mix(fresnel,max(fresnel,.17*openWater+.031),pond);
    float opening=skyOpening(world,vec3(0.,1.,0.),distanceToEye);
    deep*=mix(.146,1.,opening);
    // Sunlight returned by suspended organic matter. Use the moving shade
    // and sky aperture of the garden itself, including banks and parasols.
    float sunPool=pond*shade*max(.0,sun.y)*(.413+.587*opening);
    deep+=vec3(.024,.036,.004)*sunPool*solar*(.59+.76*flurry);
    vec3 immersed=texture(behind,refraction).rgb;
    if(pond>.01){
        float dazzle=.5+.5*sin(flow.x*5.7+seconds*.97+ink(p*.36)*3.14);
        immersed*=1.+sunPool*(.141*dazzle-.051);
        // Warm, shallow light loses strength quickly once the streaks fall
        // on submerged flanks instead of nearly exposed backs.
        immersed+=immersed*vec3(.189,.085,.019)*sunPool*transfer.g;
    }
    vec3 body=mix(aerial(deep,world),immersed,transfer);
    body*=mix(vec3(1.),vec3(.798,.691,.724),shower*.62);
    vec3 result=mix(body,reflected,fresnel);
    // Contrasting dark faces of capillary waves and sunward crests.
    // Damp the effect beyond the ray footprint and in lee water.
    float localSlope=dot(v.xz,slope)/max(.012,strength);
    float glitter=reach*(.27+.73*openWater)*(1.-smoothstep(28.,154.,distanceToEye));
    float back=smoothstep(-.45,.99,localSlope);
    float skim=smoothstep(.188,.548,nv);
    result*=mix(vec3(1.),vec3(1.041,.984,1.062),reach);
    result*=1.-glitter*(.529*back+.229*skim);
    vec3 wakecoat=mix(vec3(1.),vec3(.73,.853,.889),back*back);
    result*=mix(vec3(1.),wakecoat,lagoon);
    float disc=sat(dot(r,sun));
    float glint=pow(disc,mix(1836.,510.,velocity));
    glint+=.081*pow(disc,86.)*(.52+.48*velocity);
    vec3 shine=mix(vec3(1.03,.92,.682),vec3(1.08,.417,.095),hours.y+.43*hours.w);
    shine=mix(shine,vec3(.67,.86,1.),night);
    result+=sourceVisibility()*shade*shine*glint*(2.04-1.28*night)*(1.-.985*obscured)*(.28+.72*fresnel);
    float curtain=(copperSide(-v)-anti)*horizon;
    if(curtain>.001){
        float tint=smoothstep(.074,.257,v.y);
        float light=dot(result,vec3(.263,.592,.145));
        vec3 dye=mix(vec3(.976,.911,.712),vec3(.486,.844,1.126),tint);
        vec3 film=mix(vec3(.069,.304,.317),dye,smoothstep(.016,.26,light));
        result*=mix(vec3(1.),film,curtain);
        result*=1.-curtain*(.623*back+.096*skim)*(1.-.56*openGust);
        result+=curtain*(1.-back)*smoothstep(.127,.293,v.y)*opening*vec3(.021,.053,.065);
        float warmFace=smoothstep(.116,.154,v.y)*(1.-smoothstep(.18,.276,v.y));
        float returnRay=(.582+.418*sat(-localSlope))*(.42+.84*flurry);
        result+=curtain*warmFace*opening*returnRay*vec3(.134,.068,.032);
        result+=curtain*smoothstep(.12,.287,v.y)*opening*vec3(.004,.016,.023);
        // At glancing angles a wave's back face looks into another
        // wave, while its shoulder catches a wide strip of bright sky.
        float shoulder=smoothstep(.039,.095,r.y);
        float slopeSky=1.-smoothstep(.08,.32,dot(v.xz,slope));
        float gate=curtain*openWater*(1.-smoothstep(.147,.239,v.y))*opening;
        float shineSky=smoothstep(.043,.089,r.y)*(1.-smoothstep(.171,.306,r.y));
        vec3 hot=mix(vec3(.209,.156,.082),vec3(.181,.131,.083),smoothstep(.057,.16,v.y));
        float low=1.-smoothstep(.071,.173,v.y);
        result*=mix(1.,mix(.48,1.341,shoulder),low*gate);
        result+=hot*(shineSky*gate*slopeSky)*(.104+(.659+1.171*across)*inlets);
        // The lee of the crest masks the high sky. Use the envelope
        // of the returning wave train for grazing rays into the wind.
        float band=smoothstep(.04,.088,v.y)*(1.-smoothstep(.115,.166,v.y));
        float airy=smoothstep(.05,.106,v.y);
        float twist=.211*fleck.x-.123*fleck.y+.048*b.x;
        float turn=(1.-.921*airy*(1.-across))*smoothstep(.122-.258*across,.616,twist-dot(v.xz,crossSlope));
        result*=1.-.999*band*turn*sqrt(inlets)*gate;
        float wrack=(1.-smoothstep(.027,.05,v.y))*mix(openWater,sqrt(openWater),.81)*curtain*(1.-inlets);
        float fetchLight=curtain*(1.-inlets);
        float wrap=smoothstep(.027,.053,r.y);
        float pearl=smoothstep(.376,.772,dot(v.xz,slope)/strength);
        float ridge=smoothstep(.598,.863,strand+.217*localSlope);
        float bright=smoothstep(.31,.696,opening);
        result+=vec3(.391,.308,.158)*wrack*max(.42*wrap*pearl,ridge)*bright;
        result*=mix(1.,.24+smoothstep(.019,.135,light),wrack*(1.-ridge));
        result*=mix(vec3(1.),vec3(.659,.704,.558),fetchLight*smoothstep(.08,.167,v.y));
        result*=1.-wrack*(1.-wrap)*.38;
        float thin=smoothstep(.027,.066,v.y)*(1.-smoothstep(.08,.125,v.y));
        result+=hot*openGust*(.114+.653*thin)*max(.1,shoulder);
        float folded=1.-smoothstep(-.024,.018,r.y);
        result*=1.-.683*folded*gate;
        float shoulderSea=smoothstep(.035,.061,v.y)*(1.-smoothstep(.071,.13,v.y));
        float shortSea=smoothstep(.051,.104,v.y)*(1.-smoothstep(.093,.199,v.y));
        float mica=sat(.501+.389*fleck.x-.267*fleck.y+.309*c.x);
        result*=1.+((.091+.275*across)*shoulderSea-(.552-.514*across)*shortSea+
                  (mica-.5)*(.168*shortSea+.236*shoulderSea))*curtain*mix(.173,1.,inlets);
        result+=vec3(.014,.022,.021)*shoulderSea*curtain*opening;

    }
    if(anti>.001){
        float clear=smoothstep(.009,.133,v.y);
        float sky=openWater*smoothstep(.083,.278,r.y)*horizon;
        vec3 tinted=mix(body,reflected,max(fresnel,.531-.198*clear));
        tinted*=mix(vec3(.656,.83,.927),vec3(1.298,1.682,1.703),sky);
        float luma=dot(tinted,vec3(.24,.626,.134));
        tinted*=mix(vec3(.408,.612,.592),vec3(1.648,1.48,1.257),smoothstep(.008,.143,luma));
        result=mix(result,tinted,anti*mix(.34,1.,skyFetch));
    }
    result+=vec3(.33,.53,.54)*foam*diffuseSky;
    result+=wickSpill(world,n,r);
    if(study){
        // Neutral inspection of submerged meshes. Use the same camera
        // sample for colour and path length to preserve thin silhouettes.
        vec3 clayWater=mix(vec3(.135,.213,.245),reflected,.34);
        vec3 clayBed=texture(behind,uv).rgb*vec3(.86,.938,.975);
        float span=(1.-smoothstep(1.35,4.2,gap))*smoothstep(.0,.23,v.y);
        result=mix(clayWater,clayBed,span*(.96-.46*smoothstep(.03,1.31,depth)));
    }
    if(chart){
        float fleck=ink(p*.000312);
        result=mix(vec3(.018,.121,.146),vec3(.042,.184,.191),fleck);
        result+=vec3(.129,.126,.084)*(1.-smoothstep(.08,.86,depth));
    }
    scene=vec4(result,1.);
}
