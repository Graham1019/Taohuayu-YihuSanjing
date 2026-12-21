// Shared displacement for the water mesh, petals and windfall. All
// passes use the same observer, even when the mirror eye is inverted.
uniform vec4 hull;
uniform float speed;
uniform vec4 ripples[8];
uniform int rippleCount;
vec2 knot(vec2 q){return q*(.068+.000054*q*q);}
// Depth-independent gravity-wave dispersion is a visual approximation.
// Each component returns elevation in metres and its negative gradient.
vec3 train(vec2 p,vec2 axis,float k,float amplitude,float phase){
    float t=dot(p,axis)*k-sqrt(9.81*k)*seconds+phase;
    return amplitude*vec3(sin(t),-k*cos(t)*axis);
}
vec3 waves(vec2 p,vec3 viewer){
    float range=length(viewer.xz-p);
    if(range>=36.)return vec3(0.);
    float altitude=1.-smoothstep(26.,58.,viewer.y);
    float pond=fishPool(p),inlet=inletAt(p,pond);
    float scale=clamp(.292+.332*length(wind.xz),.25,1.38)*(1.-.56*inlet);
    scale*=1.-.45*climate.y;
    vec2 w=p-drift.xy*.195;
    vec3 value=train(w,vec2(.883,.469),1.53,.0096,4.183);
    value+=train(w,vec2(.467,.884),2.103,.0058,2.615);
    value+=train(w,vec2(.999,-.045),3.31,.0039,.453);
    value+=train(w,vec2(.707,.707),5.05,.0027,2.67)*(1.-smoothstep(8.,18.,range));
    value+=train(w,vec2(.979,.204),7.21,.0021,.518)*(1.-smoothstep(4.,11.,range));
    value*=scale;
    // Actual traversing crest near the prow, tapering into the wider
    // normal-map wake. The close contour is present when moored.
    vec2 delta=p-hull.xy;
    float along=dot(delta,hull.zw),beam=dot(delta,vec2(-hull.w,hull.z));
    float keel=length(vec2(along*.235,beam))-.701;
    value.x+=.0023*sin(26.*keel-seconds*3.57)*exp(-7.42*abs(keel));
    float track=along*sign(speed);
    float bend=abs(beam)-.33*max(0.,2.96-track);
    float moving=smoothstep(.0,3.4,abs(speed))*(1.-smoothstep(1.,18.,length(delta)));
    value.x+=.0079*moving*(1.-smoothstep(2.15,3.2,track))*sin(13.1*bend-seconds*1.54)*exp(-1.12*abs(bend));
    for(int i=0;i<rippleCount;i++){
        vec4 event=ripples[i];
        float r=length(p-event.xy)-event.z*1.12;
        value.x+=.0034*cos(23.*r)*exp(-7.*abs(r))*(1.-smoothstep(.0,2.5,event.z));
    }
    value.x=clamp(value.x,-.042,.042);
    return value*altitude*(1.-smoothstep(17.,36.,range));
}
