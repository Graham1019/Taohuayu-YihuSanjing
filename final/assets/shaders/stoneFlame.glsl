// Fixed light axes, in the same order as Islands.inl. These are optical
// parameters in frame space. World-space grain varies between the stones.
vec2 stoneDelta(vec2 atPoint,out vec2 axis){
    vec2 a=atPoint-vec2(-524.604,580.720);
    vec2 b=atPoint-vec2(-519.847,646.367);
    vec2 c=atPoint-vec2(-469.465,609.122);
    axis=vec2(-.31,.95);
    if(dot(b,b)<dot(a,a)){axis=vec2(.743,-.669);a=b;}
    if(dot(c,c)<dot(a,a)){axis=vec2(.984,.173);a=c;}
    axis=normalize(axis);
    return a;
}
float wickStrength(float x){
    return (night+.24*hours.y+.12*hours.w)*(.931+.043*sin(8.31*seconds+.32*x)+
        .022*sin(3.79*seconds)+.017*sin(12.3*seconds+x));
}
vec3 wickSpill(vec3 p,vec3 normal,vec3 reflectedRay){
    // At 84 cm above the lake a ray cannot exit the 8.45 cm throat
    // and strike the water directly under the lantern. Project it through
    // the actual ring. Only a grazing arc can reach the lake.
    if(night+hours.y+hours.w<=.001||any(greaterThan(abs(p.xz-vec2(-500.,614.)),vec2(49.,53.))))return vec3(0.);
    vec2 axis;
    vec2 d=stoneDelta(p.xz,axis);
    float r2=dot(d,d);
    if(r2<12.25||r2>256.)return vec3(0.);
    vec2 south=vec2(-axis.y,axis.x);
    float delta=atan(dot(d,axis),dot(d,south));
    float phi=1.2566370614*floor(delta/1.2566370614+.5);
    vec2 ray=cos(phi)*south+sin(phi)*axis;
    float f=.437/max(.01,dot(d,ray));
    float aperture=length(vec2(f*dot(d,vec2(ray.y,-ray.x)),(p.y-.833)*f-.007));
    float through=1.-smoothstep(.078,.094,aperture);
    vec3 toward=normalize(vec3(-d.x,.833-p.y,-d.y));
    float shine=pow(max(0.,dot(reflectedRay,toward)),190.);
    return vec3(1.,.39,.093)*(wickStrength(p.x-d.x)*through*(.061*max(0.,dot(normal,toward))+1.92*shine)
        *(1.-smoothstep(100.,256.,r2))/r2);
}
