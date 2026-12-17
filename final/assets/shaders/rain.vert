#version 330 core
uniform vec3 eye,wind,across,above;
uniform mat4 vp;
uniform vec4 climate;
uniform vec4 roofBounds;
uniform sampler2D rooftops;
uniform float seconds,night;
uniform int drops;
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
    bool water=id<drops;
    vec3 a=randoms(float(id)+31.);
    vec3 b=randoms(22.41+float(id)*.313);
    vec3 size=water?vec3(33.,19.,33.):vec3(42.,32.,42.);
    vec3 velocity=water?vec3(wind.x*.61,-10.-4.2*b.x,wind.z*.61):
        vec3(wind.x*.42,-.644-.86*b.x,wind.z*.42);
    float turn=seconds*(1.22+1.5*b.y)+b.z*6.28;
    vec3 dance=water?vec3(0.):vec3(.33*sin(turn),.092*cos(turn),.23*sin(turn*1.29));
    vec3 p=mod(a*size+velocity*seconds+dance-eye+.5*size,size)-.5*size;
    vec3 at=p+eye;
    float height=top(at.xz);
    float z=length(p);
    float fade=smoothstep(.32,.916,z)*(1.-smoothstep(.317,.499,length(p/size)));
    q=vec2(i==1||i==2||i==4?1.:-1.,i==2||i==4||i==5?1.:-1.);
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
