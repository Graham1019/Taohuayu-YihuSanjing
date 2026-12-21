// Scene-linear radiance, wavelengths approximated by RGB. Distances in metres.
// The mirror and the observer sample the same incident sky and low clouds.
uniform vec4 climate;   // precipitation, fog, snowing, accumulated wetness
uniform vec4 hours;     // noon, sunset, lunar night, dawn
uniform vec4 season;
uniform vec3 eye, sun, wind, drift, teaCentre;
uniform vec3 dayAxis, moonAxis;
vec2 pressurePath(){return vec2(.91,.42)*drift.z;}
// Stratocumulus above the highest free-flight altitude. Heights and
// advection are in metres. The view and its mirror use different origins
// and intersect the same moving cells. The distant rim fades into haze.
uniform float night,obscured;
uniform sampler2D paper;
const float deckBase=6130.,deckDepth=1710.;
vec3 strata(vec3 p){
    p.xz-=pressurePath()*5.72;
    return vec3((p.xz+vec2(697.,3761.))*vec2(.000031,.000045),(p.y-deckBase)*.000117+.228);
}
float front(vec2 uv){return textureLod(paper,uv*.041+vec2(.059,.442),1.2).r;}
float cloudShade(vec3 p){
    // The mean vertical column casts a soft projected penumbra.
    vec3 d=dayAxis;
    vec3 q=strata(p+d*((deckBase+.41*deckDepth-p.y)/max(d.y,.04)));
    return 1.-.448*(1.-night)*(1.-obscured)*smoothstep(.458,.674,front(q.xy));
}
uniform float seconds, snow, haze, air;
uniform vec3 zenith, horizon, solar, diffuseSky, hazeColor;
uniform bool study,chart;
// Fog hugs the lake and leaves the dry upper sky visible in daylight.
float morningMist(){return climate.y*(hours.w+.84*hours.x);}
float silverMist(){return climate.y*hours.x;}
float quietSnow(){return silverMist()*smoothstep(.27,.84,snow);}
// A bright summer shower under the edge of an illuminated cloud deck.
// Wet leaves, the geometric horizon, mist and reflections share this light.
float warmRain(){return climate.x*(.29+.71*season.y)*(hours.x+.28*hours.w);}
// A pale aerosol layer over the spring islands, weighted by the
// same visibility control as the volumetric air over the lake.
float blossomAir(){
    return season.x*hours.x*(1.-obscured)*smoothstep(.651,2.526,haze);
}
float sat(float x){return clamp(x,0.,1.);}
float ink(vec2 q){return texture(paper,q).r;}
// During a time change the sky passes through a short blue hour.
// Dim the disc and corresponding water glint while the key changes sides.
float sourceVisibility(){
    return 1.-smoothstep(.041,.293,night)+smoothstep(.737,.974,night);
}
// Blend *intensities* from distinct directions. A rotating axis would
// carry a streak of red light all the way across the lake at twilight.
float scatterCosine(vec3 d){
    return mix(sat(dot(d,dayAxis)),sat(dot(d,moonAxis)),night);
}
float afterglow(){
    float t=4.*hours.y*night;
    return t*t*(1.-obscured);
}
// Low amber light travels through a longer atmospheric path. Its
// strongest ochres come before the violet anti-twilight band.
// The last band of colour narrows towards the skyline as the
// solar limb drops out of view. The upper sky cools first.
float blueHour(){
    return (1.-obscured)*smoothstep(.44,.73,night)*(1.-smoothstep(.729,.974,night));
}
// A grazing clear afternoon beyond the densest part of the lower
// atmosphere. The cool strip above the horizon is shared by direct
// sky radiance, aerial perspective, and water.
float bronzeLight(){
    return (1.-obscured)*hours.y*(1.-smoothstep(.177,.383,night));
}
// With the sun behind the observer the opposite horizon keeps a cool
// shadow. Use the continuous scattering angle in reflections as well.
float antiSolar(vec3 ray){
    return bronzeLight()*(1.-smoothstep(-.811,-.316,dot(ray,dayAxis)));
}
float copperSide(vec3 ray){
    return bronzeLight()*(1.-smoothstep(.53,.877,dot(dayAxis,ray)));
}
float amberArc(vec3 d){
    float flank=1.-smoothstep(.33,.93,dot(d,dayAxis));
    return flank*hours.y*(1.-obscured)*(1.-smoothstep(.18,.54,night));
}
float rand2d(vec2 p){
    vec3 x=fract(p.xyx*.1031);
    x+=dot(x,x.yzx+33.33);
    return fract((x.x+x.y)*x.z);
}
// Broad spill above the illuminated north-east shore. The axis is
// re-evaluated from the 3D eye for free flight and the lake reflection.
float cityGlow(vec3 d){
    vec2 rel=vec2(2510.,-840.)-eye.xz;
    float turn=dot(d.xz,rel*inversesqrt(dot(rel,rel)+200000.));
    return night*pow(sat(.34+.693*turn),3.)*exp(-5.71*abs(d.y))*(1.-.32*obscured);
}
vec3 horizonColor(vec3 d){
    float along=sat(dot(d,dayAxis));
    float tint=hours.y+.68*hours.w;
    float glow=pow(scatterCosine(d),5.)*(1.-.87*obscured);
    float duskSide=hours.y*(1.-smoothstep(.53,.972,along))*(1.-obscured);
    vec3 hue=mix(horizon,vec3(.798,.613,.317),duskSide*.94);
    hue=mix(hue,vec3(.972,.508,.151),amberArc(d)*.896);
    hue=mix(hue,vec3(.708,.878,.937),hours.x*.87*(1.-obscured)*(1.-along*along));
    hue+=climate.y*vec3(.184,.176,.165)*(1.-.947*night);
    hue=mix(hue,vec3(.431,.762,1.075),morningMist()*(1.-.51*along));
    hue=mix(hue,vec3(1.263,1.412,1.847),silverMist()*.938);
    hue+=vec3(.062,.027,.008)*cityGlow(d);
    hue=mix(hue,vec3(2.657,2.113,2.047),blossomAir());
    hue+=vec3(1.723,1.947,2.287)*warmRain()*(.672+.572*along);
    hue=mix(hue,vec3(1.625,.716,.845),.723*afterglow()*(.28+.72*along)*(1.-.93*amberArc(d)));
    hue=mix(hue,vec3(.363,.197,.181)+vec3(.184,.051,.012)*along,blueHour());
    hue=mix(hue,vec3(.683,.544,.497),antiSolar(d));
    return hue+glow*(vec3(.528,.208,.071)*tint+vec3(.143,.113,.063)*hours.x+
        vec3(.057,.073,.084)*night);
}
vec3 baseSky(vec3 d){
    float h=sat(d.y);
    vec3 low=horizonColor(d);
    vec3 upper=mix(zenith,vec3(.027,.341,.347),hours.y*.928*(1.-obscured)*(1.-.892*sat(dot(d,dayAxis))));
    upper=mix(upper,vec3(.192,.441,.749),morningMist());
    upper=mix(upper,vec3(.541,.659,.923),silverMist());
    upper+=vec3(.368,.432,.502)*warmRain();
    float amber=amberArc(d);
    upper=mix(upper,vec3(.021,.203,.224),amber);
    float blue=hours.x*(1.-obscured)*(1.-smoothstep(-.245,.279,dot(d,dayAxis)));
    upper=mix(upper,vec3(.044,.204,.402),hours.x*(1.-obscured));
    upper=mix(upper,vec3(.021,.187,.311),blue);
    float depth=4.9+hours.y*1.33+2.16*amber+blue*10.83;
    float pollen=blossomAir();
    upper=mix(upper,vec3(1.41,1.005,.918),pollen);
    depth=mix(depth,4.25,pollen);
    vec3 result=mix(upper,low,exp(-h*depth));
    float aureole=pow(sat(dot(d,dayAxis)),18.)*(1.-obscured*.94);
    float rose=afterglow()*(1.-.90*amber)*(.23+.77*sat(dot(d,dayAxis)));
    result=mix(result,vec3(.052,.171,.546),rose*smoothstep(.123,.527,h)*.996);
    result+=vec3(.786,.376,.686)*rose*exp(-54.*(h-.14)*(h-.14));
    result+=vec3(.38,.26,.115)*aureole*(hours.w+.38*hours.x);
    result+=vec3(.38,.113,.049)*(hours.y+.48*hours.w)*(1.-.91*obscured)*
        exp(-abs(h-.152)*8.)*(.063+.937*aureole);
    float az=sat(.5+.5*dot(d,dayAxis));
    vec3 blueHourSky=mix(vec3(.027,.067,.167),vec3(.066,.135,.302),az);
    float waist=.054+(1.-night)*.127;
    vec3 pink=mix(vec3(.298,.204,.241),vec3(.521,.214,.156),az*az);
    vec3 band=mix(low,pink,smoothstep(.019,.089,h));
    band=mix(band,blueHourSky,smoothstep(waist-.018,waist+.094,h));
    band+=vec3(.061,.018,.007)*az*exp(-40.*abs(h-waist));
    result=mix(result,band,blueHour());
    // The cool anti-twilight arc sits above the amber aerosol layer.
    vec3 jade=mix(vec3(.063,.102,.176),vec3(.336,.245,.317),exp(-9.*max(h-.173,0.)));
    vec3 dye=mix(vec3(.739,.354,.173),vec3(.502,.318,.289),smoothstep(.033,.128,h));
    dye=mix(dye,jade,smoothstep(.091,.235,h));
    float aerosol=smoothstep(.078,.429,dot(d.xz,dayAxis.xz));
    vec3 sunwash=mix(vec3(.615,.291,.159),vec3(.168,.118,.187),smoothstep(.059,.161,h));
    dye=mix(dye,sunwash,aerosol*.804);
    result=mix(result,dye,copperSide(d));
    vec3 cool=mix(vec3(.705,.411,.326),vec3(.092,.18,.342),smoothstep(.077,.226,h));
    result=mix(result,cool,antiSolar(d));
    return result;
}
vec3 atmosphere(vec3 result,vec3 position,bool additive){
    vec3 v=position-eye;
    float z2=max(dot(v,v),.000001);
    float z=sqrt(z2);
    if(z<4.)return result;
    vec3 d=v/z;
    float h=max(0.,position.y),eh=max(0.,eye.y);
    // Independent thin boundary layer and denser lake fog. Integrate
    // the exponential height profile along a straight segment.
    float delta=abs(eh-h);
    float minimum=min(eh,h);
    float airLength=exp(-.0024*minimum)*(1.-exp(-.0024*max(.1,delta)))/(.0024*max(.1,delta));
    float lakeLength=exp(-.022*minimum)*(1.-exp(-.022*max(.1,delta)))/(.022*max(.1,delta));
    float layer=0.;
    float wisps=0.,belt=0.;
    if(climate.y>.002&&z>24.){
        vec2 flow=pressurePath()*.00121;
        vec2 loc=mix(eye.xz,position.xz,.72);
        float fleck=textureLod(paper,loc*.000161-flow,2.1).r;
        // Trace a tilted, ragged suspension between treeline and summit.
        // Two co-moving scales soften the bands where neighbouring hills
        // lie hundreds of metres apart in range but share an elevation.
        vec2 q=position.xz*.000179-flow;
        float shelf=textureLod(paper,q,2.38).r;
        float tear=textureLod(paper,q*3.22+vec2(.116,.256)+flow*.464,1.94).r;
        float filaments=textureLod(paper,q*9.27-flow*.25,1.28).r;
        float over=float(smoothstep(202.,1091.,z));
        float lift=clamp(.68*(shelf-.5)+.22*(tear-.5)+.10*(filaments-.5),-.36,.36);
        float crest=101.+over*lift*301.;
        float t=(h-crest)/(.51*crest+26.);
        belt=exp(-t*t)*over;
        wisps=(tear-.5)*.57+(filaments-.5)*.32;
        float foot=1.-smoothstep(42.,168.,h);
        layer=climate.y*(lakeLength*(.35+fleck)*(.26+.52*foot)*(1.-.68*morningMist())+belt*(.132+.153*wisps));
    }
    float tau=max(0.,z-3.)*haze*(1.-hours.y*.27*(1.-obscured))*(air*airLength+lakeLength*(.000052+.00067*climate.x+
        .00073*climate.z)+layer*.00141);
    // Optically thicker, cool air forms above the shaded garden pools
    // on foggy days. Preserve the first few metres of the foreground.
    float earlyBank=silverMist()*max(0.,haze-.64);
    tau+=.00362*earlyBank*min(32.,max(0.,z-5.))*lakeLength;
    tau+=.006*earlyBank*season.y*min(43.,max(0.,z-22.))*lakeLength;
    tau+=.00127*hours.x*season.z*max(.015,haze-.844)*(1.-obscured)*max(0.,z-268.)*airLength;
    float shower=warmRain();
    float bankWet=shower*smoothstep(24.,206.,z);
    tau+=bankWet*.144*lakeLength;
    float spring=blossomAir();
    tau+=spring*.71*(1.-exp(-.013*max(0.,z-24.)))*lakeLength;
    float vis=exp(-tau);
    float sunlit=pow(scatterCosine(d),7.);
    vec3 ambientHaze=mix(hazeColor,vec3(.061,.105,.13),hours.y*(1.-sunlit)*(1.-obscured));
    ambientHaze=mix(ambientHaze,vec3(.028,.101,.128),amberArc(d));
    vec3 scatter=mix(ambientHaze,horizonColor(d),.39*sunlit+.345*(1.-vis));
    scatter=mix(scatter,vec3(.571,.354,.162),.42*amberArc(d)*smoothstep(500.,2180.,z));
    float copper=copperSide(d);
    if(copper>.001){
        vec3 cool=vec3(.008,.024,.042);
        vec3 smoke=mix(cool,vec3(.249,.205,.155),smoothstep(621.,3281.,z));
        float warmBand=(.639+.42*ink(vec2(h*.00382,position.x*.0003)))*lakeLength;
        smoke+=vec3(.823,.581,.211)*smoothstep(983.,2926.,z)*warmBand;
        scatter=mix(scatter,smoke,copper);
    }
    scatter=mix(scatter,vec3(.367,.565,.583),.548*hours.x*(1.-obscured)*smoothstep(700.,2000.,z));
    if(climate.y>.008){
        // Travelling banks of low cloud break into the tree line, with
        // stronger in-scatter half-way up the hills than above the crest.
        float bank=climate.y*belt*sat(.39+wisps)*smoothstep(.05,.96,haze);
        vis*=1.-.77*bank;
        // Leave residual air in front of the farther ridge. Clearing the
        // whole optical path used to equalise all peaks above 284 metres.
        float farBank=smoothstep(1760.,5950.,z);
        float openAir=1.-.87*bank;
        float clearTop=smoothstep(43.,236.,h)*climate.y*(1.-.79*night)*smoothstep(66.,558.,z)*openAir;
        vis=mix(vis,exp(-.000071*z*haze),clearTop*(.73-.36*farBank));
        vec3 crest=mix(vec3(.061,.157,.195),vec3(.043,.117,.266),morningMist());
        result=mix(result,crest,(.34+.18*morningMist())*clearTop);
        scatter=mix(scatter,vec3(.159,.366,.557),morningMist()*.66);
        scatter=mix(scatter,horizonColor(d),.36*bank);
        scatter=mix(scatter,vec3(.531,.717,.98),silverMist()*(.143+.582*smoothstep(37.,112.,z)));
        scatter=mix(scatter,vec3(1.163,1.29,1.46),.551*silverMist()*season.y);
        scatter=mix(scatter,vec3(.178,.312,.529),quietSnow()*.375);
    }
    scatter=mix(scatter,vec3(.205,.191,.351),.458*afterglow());
    scatter=mix(scatter,vec3(.171,.236,.412),.813*spring);
    scatter=mix(scatter,vec3(.223,.368,.679),.721*shower);
    scatter+=vec3(.07,.104,.162)*bankWet;
    scatter=mix(scatter,vec3(.061,.096,.181),blueHour()*.721);
    vec3 attenuated=additive?result*vis:mix(scatter,result,vis);
    // The outer DEM ring dissolves into the same horizon as the sky
    // hemisphere. Use absolute survey limits as well as ray length so
    // climbing or flying across the basin cannot uncover a straight edge.
    if(z>3600.){
        vec2 border=min(position.xz+vec2(10800.,7560.),vec2(8160.,7920.)-position.xz);
        float terminal=1.-smoothstep(320.,2860.,min(border.x,border.y));
        terminal=max(terminal,smoothstep(5300.,10700.,z));
        float sky=terminal*smoothstep(3600.,5030.,z);
        attenuated=mix(attenuated,additive?vec3(0.):horizonColor(d),sky);
    }
    return attenuated;
}
vec3 aerial(vec3 result,vec3 position){return atmosphere(result,position,false);}
