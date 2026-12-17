#version 330 core
#include "atmosphere.glsl"
#include "sunprint.glsl"
uniform sampler2D mirror,behind,zBuffer;
uniform float nearClip,farClip;
uniform vec3 axisX,axisY;
uniform vec4 hull;
uniform float speed;
uniform vec4 ripples[8], shoal[16];
uniform int rippleCount,koiCount,boats;
uniform vec4 passing[6],stroke[6];
in vec3 world;
layout(location=0) out vec4 scene;
layout(location=1) out vec2 identity;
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
void main(){
    identity=vec2(0);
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
    float pond=1.-smoothstep(25.,85.,length(p-vec2(-901.,1361.)));
    float inlets=max(pond,1.-smoothstep(170.,240.,length(p-vec2(-401.,354.))));
    inlets=max(inlets,1.-smoothstep(153.,310.,length(p-vec2(-1639.,-827.))));
    float shelter=1.-.57*inlets;
    vec2 w=wind.xz;
    float windSpeed=length(w);
    vec2 e=w/max(.16,windSpeed);
    vec2 f=vec2(-e.y,e.x);
    float strength=((.016+.0092*windSpeed)*shelter+.0044)*(.47+.53*edge);
    strength*=1.-.478*climate.y/(1.+.189*windSpeed*windSpeed);
    // Fixed wave bases preserve phase when the local gust rotates the normals.
    vec2 east=normalize(vec2(.91,.42)),eastSide=vec2(-east.y,east.x);
    vec2 local=p-drift.xy*.294;
    vec2 flow=vec2(dot(local,east),dot(local,eastSide));
    vec2 q=flow*vec2(.222,.111);
    vec2 a=texture(paper,q*.0217-drift.z*vec2(.0028,.00022),-.86).ba*2.-1.;
    vec2 b=texture(paper,q*.136-drift.z*vec2(.0042,-.0026),-.73).ab*2.-1.;
    vec2 c=texture(paper,vec2(q.y,q.x)*.314+drift.z*vec2(.0078,-.0069)).ab*2.-1.;
    vec2 wave=a*.96+b*.724+c*.46;
    float flurry=ink(p*.0133-pressurePath()*.00062);
    vec2 slope=(e*wave.x+f*wave.y)*strength*(.64+1.036*flurry);
    slope+=.26*strength*cos(flow.x*2.133+3.6*a.y-seconds*1.85)*e;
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
    float f0=.028+.946*pow(facing,4.33);
    float fresnel=mix(f0,.46+.48*f0,(.216+.068*climate.x)*smoothstep(.17,1.,facing));
    fresnel=mix(fresnel,max(fresnel,.112+.142*flurry),pond);
    vec2 distort=vec2(dot(axisX,n-vec3(0,1,0)),dot(axisY,n-vec3(0,1,0)));
    float fade=1.-smoothstep(25.,710.,distanceToEye);
    fade+=pond*.418;
    vec2 ripple=vec2(distort.x*.36,distort.y*.35+slope.x*.65+slope.y*.39);
    vec2 mirrorUv=uv+ripple*(.112+.381*fade)*(.57+.43*edge);
    vec3 reflected=texture(mirror,mirrorUv).rgb;
    if(!economy){
        vec2 blur=ripple*.08;
        reflected=reflected*.58+.21*(texture(mirror,mirrorUv+blur).rgb+texture(mirror,mirrorUv-blur).rgb);
    }
    float dusk=hours.y+.51*hours.w;
    float day=hours.x*(1.-obscured);
    float density=smoothstep(16.,364.,distanceToEye);
    float calm=1.-smoothstep(0.,4.86,windSpeed);
    float breakup=sat(.072+.138*flurry+climate.x*.24+.216*density+.026*windSpeed);
    breakup*=mix(.98,.54,inlets);
    float mirrorMist=morningMist()*(1.-pond)*smoothstep(.11,.83,facing);
    breakup*=1.-.76*mirrorMist;
    reflected*=mix(vec3(.694,.827,.90),vec3(.407,.762,.81),day);
    reflected*=mix(vec3(1.),vec3(1.072,1.046,1.134),mirrorMist);
    float sunsetHue=smoothstep(.623,.995,sat(dot(-v,dayAxis)));
    vec3 twilight=mix(vec3(.77,.92,1.087),vec3(1.096,.964,.883),sunsetHue);
    reflected*=mix(vec3(1.),twilight,dusk);
    reflected=mix(reflected,mix(horizonColor(-v)*vec3(.42,.69,.702),vec3(.028,.148,.139),.643*day),breakup);
    float shade=sunprint(world,sun.y);
    vec2 refraction=uv-distort*(.155*edge+pond*.267);
    float zend=depthOf(refraction);
    if(zend<=surface){refraction=uv;zend=depthOf(uv);}
    float through=max(0.,(zend-surface)*distFactor);
    vec3 extinction=mix(vec3(1.778,1.234,.94),vec3(3.47,2.33,2.01),pond);
    vec3 transfer=exp(-extinction*min(through,9.));
    vec3 deep=mix(vec3(.016,.142,.139),vec3(.058,.126,.064),pond);
    deep=mix(deep,vec3(.026,.142,.128),season.z*.47);
    deep=mix(deep,vec3(.009,.072,.114),season.w*.33);
    deep=mix(deep,vec3(.014,.076,.153),mirrorMist);
    fresnel=mix(fresnel,.689*fresnel+.331*facing*facing,mirrorMist);
    deep*=diffuseSky*1.13+solar*(.251*shade*sun.y)+vec3(.018);
    vec3 immersed=texture(behind,refraction).rgb;
    if(pond>.01){
        float dazzle=.5+.5*sin(flow.x*5.7+seconds*.97+ink(p*.36)*3.14);
        immersed*=1.+pond*(.126*dazzle-.044);
    }
    vec3 body=mix(aerial(deep,world),immersed,transfer);
    vec3 result=mix(body,reflected,fresnel);
    float glint=pow(sat(dot(r,sun)),mix(1233.,427.,sat(.15*windSpeed)));
    vec3 shine=mix(vec3(1.03,.92,.682),vec3(1.08,.417,.095),hours.y+.43*hours.w);
    shine=mix(shine,vec3(.67,.86,1.),night);
    result+=sourceVisibility()*shade*shine*glint*(2.26-1.32*night)*(1.-.985*obscured)*(.28+.72*fresnel);
    result+=vec3(.33,.53,.54)*foam*diffuseSky;
    if(study)result=mix(vec3(.187,.26,.28),reflected,.4);
    if(chart){
        float fleck=ink(p*.000312);
        result=mix(vec3(.018,.121,.146),vec3(.042,.184,.191),fleck);
        result+=vec3(.129,.126,.084)*(1.-smoothstep(.08,.86,depth));
    }
    scene=vec4(result,1.);
}
