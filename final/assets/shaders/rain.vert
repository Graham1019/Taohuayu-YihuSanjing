#version 330 core
uniform vec3 eye,wind,across,above;
uniform mat4 vp;
uniform vec4 climate;
uniform vec4 roofBounds;
uniform sampler2D rooftops;
uniform float seconds,night;
uniform int drops,precipitation;
uniform vec3 drift,teaCentre;
uniform vec4 season,hours;
out vec2 q;
out vec4 tint;
vec3 randoms(float number){
    vec3 p=fract(vec3(number)*vec3(.1031,.11369,.13787));
    p+=dot(p,p.yzx+31.32);
    return fract((p.xxy+p.yzz)*p.zyx);
}
float top(vec2 p){
    vec2 uv=(p-roofBounds.xy)*roofBounds.z+.5;
    return max(0.,512.-textureLod(rooftops,vec2(uv.x,1.-uv.y),0.).r*576.);
}
void main(){
    int id=gl_VertexID/6;
    int i=gl_VertexID-6*id;
    q=vec2(i==1||i==2||i==4?1.:-1.,i==2||i==4||i==5?1.:-1.);
    if(id>=precipitation){
        // Three slender plumes, rooted in the actual spout and both teacups.
        int j=(id-precipitation)/48;
        vec3 x=vec3(-.707107,0.,.707107),front=vec3(.707107,0.,.707107);
        vec3 origin=teaCentre+(j==0?-x*.116+vec3(0.,.049,0.):
                     -x*(j==1?.138:.216)+front*(j==1?-.045:.045)-vec3(0.,.014,0.));
        float a=fract(float(id-precipitation-j*48)/48.+seconds*(.51+.045*float(j)));
        float seed=float(j)*9.63;
        vec3 p=origin-eye;
        p.y+=a*(j==0?.314:.215);
        p+=x*(.028*sin(a*6.84+seed-2.16*seconds)+.018*sin(a*13.06+seed-3.45*seconds))*pow(a,.79);
        p+=front*.013*cos(seed+5.1*a-seconds*1.76)*a;
        p.xz+=wind.xz*(.113*a*a+.017*a);
        float width=(j==0?.0053:.008)+.041*pow(a,1.32);
        p+=width*(q.x*across+q.y*above*1.26);
        float fade=smoothstep(.0,.072,a)*pow(1.-a,1.19)*(.028+.009*season.w+.018*climate.x);
        vec3 light=mix(vec3(1.23,1.24,1.18),vec3(.58,.442,.309),hours.y+.693*hours.z);
        tint=vec4(light,fade*(.89+.26*sin(seed+14.*a-2.*seconds)));
        gl_Position=vp*vec4(p,1.);return;
    }
    bool water=id<drops;
    vec3 a=randoms(float(id)+31.);
    vec3 b=randoms(22.41+float(id)*.313);
    vec3 size=water?vec3(33.,19.,33.):vec3(42.,32.,42.);
    vec3 velocity=water?vec3(wind.x*.61,-10.-4.2*b.x,wind.z*.61):
        vec3(wind.x*.42,-.644-.86*b.x,wind.z*.42);
    float turn=seconds*(1.22+1.5*b.y)+b.z*6.28;
    vec3 dance=water?vec3(0.):vec3(.33*sin(turn),.092*cos(turn),.23*sin(turn*1.29));
    vec2 run=(vec2(.91,.42)*drift.z+drift.xy)*(water?.61:.42);
    vec3 offset=vec3(run.x,velocity.y*seconds,run.y);
    vec3 p=mod(a*size+offset+dance-eye+.5*size,size)-.5*size;
    vec3 at=p+eye;
    float height=top(at.xz);
    float z=length(p);
    float fade=smoothstep(.32,.916,z)*(1.-smoothstep(.317,.499,length(p/size)));
    vec3 color=water?vec3(.562,.684,.751):vec3(1.,1.03,1.068);
    float alpha=water?climate.x*.337:climate.z*.943;
    if(at.y<height)fade=0.;
    vec3 side=across,vertical=above;
    if(water){
        float w=.0026+.00036*z;
        float tail=.0064+.009*b.y;
        if(at.y-height<.084){
            tail*=.236;
            w*=1.65;
        }
        p+=side*q.x*w+q.y*velocity*tail;
    }else{
        float w=.0067+.014*b.z+.00053*z;
        float angle=1.4*turn;
        p+=w*(side*(q.x*cos(angle)-q.y*sin(angle))+vertical*(q.y*cos(angle)+q.x*sin(angle))*(.72+.27*sin(turn)));
    }
    tint=vec4(color*(1.-night*.672),alpha*fade);
    gl_Position=fade>0.?vp*vec4(p,1.):vec4(2.,2.,2.,1.);
}
