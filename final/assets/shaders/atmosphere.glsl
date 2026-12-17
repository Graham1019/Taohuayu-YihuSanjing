// Scene-linear radiance, wavelengths approximated by RGB. Distances in metres.
// The mirror and the observer sample the same incident sky and low clouds.
uniform vec4 climate;   // precipitation, fog, snowing, accumulated wetness
uniform vec4 hours;     // noon, sunset, lunar night, dawn
uniform vec4 season;
uniform vec3 eye, sun, wind;
uniform float seconds, snow, haze, air, night, obscured;
uniform vec3 zenith, horizon, solar, diffuseSky, hazeColor;
uniform bool study;
uniform sampler2D paper;
float sat(float x){return clamp(x,0.,1.);}
float ink(vec2 q){return texture(paper,q).r;}
float rand2d(vec2 p){
    vec3 x=fract(p.xyx*.1031);
    x+=dot(x,x.yzx+33.33);
    return fract((x.x+x.y)*x.z);
}
vec3 horizonColor(vec3 d){
    float along=sat(dot(d,sun));
    float tint=hours.y+.68*hours.w;
    float glow=pow(along,5.)*(1.-.87*obscured);
    return horizon+glow*(vec3(.528,.208,.071)*tint+vec3(.143,.113,.063)*hours.x+
        vec3(.057,.073,.084)*night);
}
vec3 baseSky(vec3 d){
    float h=sat(d.y);
    vec3 low=horizonColor(d);
    vec3 upper=mix(zenith,vec3(.16,.136,.172),hours.y*.24*(1.-obscured));
    vec3 result=mix(upper,low,exp(-h*(3.7+hours.y*1.33)));
    float aureole=pow(sat(dot(d,sun)),18.)*(1.-obscured*.94);
    result+=vec3(.38,.26,.115)*aureole*(hours.w+.38*hours.x);
    result+=vec3(.38,.113,.049)*(hours.y+.48*hours.w)*(1.-.91*obscured)*
        exp(-abs(h-.152)*8.)*(.25+.75*aureole);
    return result;
}
vec3 aerial(vec3 result,vec3 position){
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
        vec2 flow=wind.xz*seconds*.00052;
        vec2 loc=mix(eye.xz,position.xz,.72);
        float fleck=ink(loc*.000161-flow);
        float crest=48.+119.*fleck;
        float mist=exp(-abs(h-crest)*.019);
        layer=climate.y*(lakeLength*(.32+fleck)+mist*.47);
    }
    float tau=max(0.,z-3.)*haze*(air*airLength+lakeLength*(.000066+.00072*climate.x+
        .00114*climate.z)+layer*.00236);
    float vis=exp(-tau);
    float sunlit=pow(sat(dot(d,sun)),7.);
    vec3 scatter=mix(hazeColor,horizonColor(d),.41*sunlit+.4*(1.-vis));
    return mix(scatter,result,vis);
}
