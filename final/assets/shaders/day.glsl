uniform vec3 beam, zenith, horizon, scatter, lakeTint, absorption, skyFill, groundFill;
uniform vec4 season;
uniform float haze, breeze;
uniform bool island;
float sat(float x){return clamp(x,0.,1.);}
float noiseHash(vec2 q) {
    vec3 p=fract(q.xyx*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise2d(vec2 q){
    vec2 p=floor(q),d=fract(q);d=d*d*(3.-2.*d);
    return mix(mix(noiseHash(p),noiseHash(p+vec2(1,0)),d.x),
               mix(noiseHash(p+vec2(0,1)),noiseHash(p+1.),d.x),d.y);
}
float rolling(vec2 p){
    mat2 turn=mat2(1.711,-1.27,1.27,1.711);
    float a=.48*noise2d(p); p=turn*p+3.6;
    a+=.255*noise2d(p);p=turn*p+2.1;
    a+=.154*noise2d(p);p=turn*p-7.2;
    a+=.075*noise2d(p);p=turn*p;
    return a+.036*noise2d(p);
}
vec3 mistColor(vec3 dir,vec3 sun){
    return mix(horizon,scatter,.37*pow(sat(dot(dir,sun)),3.));
}
