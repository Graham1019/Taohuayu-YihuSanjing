uniform mat4 sunlight,distantLight;
uniform vec3 distantOrigin;
uniform sampler2DShadow distantShadow;
uniform float biasNear,biasFar;
uniform vec3 shadowOrigin;
uniform sampler2DShadow shadowMap;
uniform sampler2D rooftops;
uniform vec4 roofBounds;
uniform float stepShadow;
uniform bool economy;
float roofHeight(vec2 p){
    vec2 q=(p-roofBounds.xy)*roofBounds.z+.5;
    if(any(greaterThan(abs(q-.5),vec2(.495))))return -100.;
    return 512.-texture(rooftops,vec2(q.x,1.-q.y)).r*576.;
}
float rainCover(vec3 p){
    float x=roofHeight(p.xz)-p.y;
    return smoothstep(.14,.54,x);
}
float sunprint(vec3 p,float nDotL){
    vec3 q=(sunlight*vec4(p-shadowOrigin,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    float farVisibility=1.;
    float slope=.764+1.79*(1.-abs(nDotL))/max(.237,abs(nDotL));
    if(edge>.808||abs(q.z)>=1.){
        vec3 f=(distantLight*vec4(p-distantOrigin,1.)).xyz;
        float e=max(abs(f.x),abs(f.y));
        if(e<1.&&abs(f.z)<1.){
            f=f*.5+.5;
            f.z-=biasFar*(slope+.17);
            float penumbra=texture(distantShadow,f);
            farVisibility=mix(penumbra,1.,smoothstep(.824,1.,e));
        }
        if(edge>=1.||abs(q.z)>=1.)return farVisibility;
    }
    q=q*.5+.5;
    q.z-=biasNear*(slope+.137);
    float sun=0.;
    if(economy)sun=texture(shadowMap,q);
    else{
        vec2 t=vec2(.784,.348)*stepShadow;
        sun=.25*(texture(shadowMap,q+vec3(t,0.))+texture(shadowMap,q-vec3(t,0.))+
            texture(shadowMap,q+vec3(-t.y,t.x,0.))+texture(shadowMap,q+vec3(t.y,-t.x,0.)));
    }
    return mix(sun,farVisibility,smoothstep(.81,1.,edge));
}
