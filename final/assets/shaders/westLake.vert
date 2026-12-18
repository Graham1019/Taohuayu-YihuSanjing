#version 330 core
#include "westWave.glsl"
uniform vec3 eye,wind,drift;
uniform float seconds;
uniform vec4 climate;
uniform mat4 vp;
uniform int cells;
uniform vec4 hull;
uniform float speed;
uniform vec4 ripples[8];
uniform int rippleCount;
out vec3 world;
out vec2 longSlope;
// Depth-independent gravity-wave dispersion is a visual approximation.
// Each component returns elevation in metres and its negative gradient.
vec3 train(vec2 p,vec2 axis,float k,float amplitude,float phase){
    float t=dot(p,axis)*k-sqrt(9.81*k)*seconds+phase;
    return amplitude*vec3(sin(t),-k*cos(t)*axis);
}
vec3 waves(vec2 p){
    float range=length(eye.xz-p);
    if(range>=36.)return vec3(0.);
    float altitude=1.-smoothstep(26.,58.,eye.y);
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
void main(){
    const vec2 low=vec2(-3200.,-2690.),high=vec2(1480.,2360.);
    int i=gl_VertexID;
    if(cells==0){
        vec2 uv=vec2(i==1||i==2||i==4?1.:0.,i==2||i==4||i==5?1.:0.);
        vec2 p=mix(low,high,uv);
        world=vec3(p.x,0.,p.y);longSlope=vec2(0.);
    }else{
        ivec2 v=ivec2(i%(cells+1),i/(cells+1));
        vec2 q=vec2(v)-.5*float(cells);
        vec2 p=clamp(eye.xz+q*(.068+.000054*q*q),low,high);
        if(v.x==0)p.x=low.x;
        if(v.x==cells)p.x=high.x;
        if(v.y==0)p.y=low.y;
        if(v.y==cells)p.y=high.y;
        vec3 wave=waves(p);
        longSlope=wave.yz;
        world=vec3(p.x,wave.x,p.y);
    }
    gl_Position=vp*vec4(world-eye,1.);
}
