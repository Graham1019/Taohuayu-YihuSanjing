// Scene-linear radiance, wavelengths approximated by RGB. Distances in metres.
// The mirror and the observer sample the same incident sky and low clouds.
uniform vec4 climate;   // precipitation, fog, snowing, accumulated wetness
uniform vec4 hours;     // noon, sunset, lunar night, dawn
uniform vec4 season;
uniform vec3 eye, sun, wind, drift, teaCentre;
uniform vec3 dayAxis, moonAxis;
vec2 pressurePath(){return vec2(.91,.42)*drift.z;}
uniform float seconds, snow, haze, air, night, obscured;
uniform vec3 zenith, horizon, solar, diffuseSky, hazeColor;
uniform bool study,chart;
uniform sampler2D paper;
// Fog hugs the lake and leaves the dry upper sky visible in daylight.
float morningMist(){return climate.y*(hours.w+.84*hours.x);}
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
    vec3 hue=mix(horizon,vec3(.339,.403,.434),duskSide*.968);
    hue+=climate.y*vec3(.184,.176,.165)*(1.-.947*night);
    hue=mix(hue,vec3(.431,.762,1.075),morningMist()*(1.-.51*along));
    hue+=vec3(.062,.027,.008)*cityGlow(d);
    hue=mix(hue,vec3(.662,.213,.167),.425*afterglow()*(.35+.65*along));
    return hue+glow*(vec3(.528,.208,.071)*tint+vec3(.143,.113,.063)*hours.x+
        vec3(.057,.073,.084)*night);
}
vec3 baseSky(vec3 d){
    float h=sat(d.y);
    vec3 low=horizonColor(d);
    vec3 upper=mix(zenith,vec3(.16,.136,.172),hours.y*.24*(1.-obscured));
    upper=mix(upper,vec3(.192,.441,.749),morningMist());
    vec3 result=mix(upper,low,exp(-h*(4.9+hours.y*1.33)));
    float aureole=pow(sat(dot(d,dayAxis)),18.)*(1.-obscured*.94);
    float rose=afterglow()*(.23+.77*sat(dot(d,dayAxis)));
    result=mix(result,vec3(.031,.082,.187),rose*smoothstep(.101,.227,h)*.94);
    result+=vec3(.182,.042,.044)*rose*exp(-141.*(h-.066)*(h-.066));
    result+=vec3(.38,.26,.115)*aureole*(hours.w+.38*hours.x);
    result+=vec3(.38,.113,.049)*(hours.y+.48*hours.w)*(1.-.91*obscured)*
        exp(-abs(h-.152)*8.)*(.063+.937*aureole);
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
    if(climate.y>.002&&z>24.){
        vec2 flow=pressurePath()*.00121;
        vec2 loc=mix(eye.xz,position.xz,.72);
        float fleck=ink(loc*.000161-flow);
        float crest=52.+114.*fleck;
        float mist=exp(-abs(h-crest)*.019);
        float foot=1.-smoothstep(42.,168.,h);
        layer=climate.y*(lakeLength*(.35+fleck)*(.24+.66*foot)*(1.-.62*morningMist())+mist*.247);
    }
    float tau=max(0.,z-3.)*haze*(air*airLength+lakeLength*(.000052+.00067*climate.x+
        .00073*climate.z)+layer*.00141);
    float vis=exp(-tau);
    float sunlit=pow(scatterCosine(d),7.);
    vec3 ambientHaze=mix(hazeColor,vec3(.117,.213,.269),hours.y*(1.-sunlit)*(1.-obscured));
    vec3 scatter=mix(ambientHaze,horizonColor(d),.39*sunlit+.345*(1.-vis));
    if(climate.y>.008){
        // Travelling banks of low cloud break into the tree line, with
        // stronger in-scatter half-way up the hills than above the crest.
        float relief=ink(position.xz*.000406-pressurePath()*.0012);
        float ridge=exp(-abs(h-95.-(relief-.49)*96.)*.027);
        float bank=smoothstep(.17,.64,relief)*ridge*climate.y*smoothstep(91.,551.,z);
        vis*=1.-.88*bank;
        // Above the cloud bank, cool peaks emerge cleanly against the sky.
        float clearTop=smoothstep(115.,284.,h)*climate.y*(1.-.71*night);
        vis=mix(vis,1.,.776*clearTop);
        vec3 crest=mix(vec3(.092,.171,.218),vec3(.057,.149,.361),morningMist());
        result=mix(result,crest,(.51+.28*morningMist())*clearTop);
        scatter=mix(scatter,vec3(.159,.366,.557),morningMist()*.66);
        scatter=mix(scatter,horizonColor(d),.36*bank);
    }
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
