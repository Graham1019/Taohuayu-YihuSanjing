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
uniform vec4 ridgeBasis;
uniform sampler2D ridgeMap;
// The ordinary directional shadow sees only one emitter. These four
// moments of the blocked *upper hemisphere* are integrated from the
// actual walls, bridges and roofs. Use the identical position and
// normal in the mirror. Lighting remains live even beneath the eaves.
uniform usampler3D skyPages;
uniform sampler3D skyProbes;
float skyOpening(vec3 p,vec3 n,float span){
    if(p.y>254.||span>706.)return 1.;
    vec3 point=p+n*.323+vec3(0.,.107,0.);
    vec3 node=(point-vec3(-2688.,-2.,-2112.))*.125;
    // Same two vertical bands as SkyVolume::startRow. The southern
    // highland pages contain positions 126..254 m above the water.
    if(node.z>=496.)node.y-=16.;
    ivec3 cell=ivec3(floor(node));
    if(any(lessThan(cell,ivec3(0)))||any(greaterThanEqual(cell,textureSize(skyPages,0))))return 1.;
    int page=int(texelFetch(skyPages,cell,0).r)-1;
    if(page<0)return 1.;
    ivec3 brick=ivec3(page%16,(page/16)%16,page/256);
    vec3 uv=(vec3(brick*17)+.5+fract(node)*16.)/vec3(textureSize(skyProbes,0));
    vec4 h=textureLod(skyProbes,uv,0.);
    vec2 tilt=(255.*h.rb-128.)/476.;
    // The vertical irradiance moment is exact apart from quadrature,
    // quantization and spatial interpolation. Tilt the zeroth moment
    // toward the exposed side for any non-horizontal receiving plane.
    float vertical=max(n.y,0.);
    float enclosure=clamp(mix(h.a,h.g,vertical)+1.637*dot(tilt,n.xz),0.,1.);
    return 1.-enclosure*(1.-smoothstep(341.,706.,span));
}
float highland(vec3 p){
    if(ridgeBasis.w<=0.)return 1.;
    vec2 r=(p.xz+vec2(900.,0.))*ridgeBasis.z;
    vec2 uv=vec2(dot(r,vec2(ridgeBasis.y,-ridgeBasis.x)),-dot(r,ridgeBasis.xy))/vec2(textureSize(ridgeMap,0));
    float weight=ridgeBasis.w*(1.-smoothstep(.402,.487,max(abs(uv.x),abs(uv.y))));
    vec2 h=textureLod(ridgeMap,uv+.5,0.).rg;
    return mix(1.,smoothstep(-h.y,h.y,p.y-h.x+1.5),weight);
}
float rainCover(vec3 p){
    vec2 q=(p.xz-roofBounds.xy)*roofBounds.z;
    float edge=max(abs(q.x),abs(q.y));
    if(edge>.493)return 0.;
    q=vec2(q.x,-q.y)+.5;
    // Compare heights *before* interpolation. Interpolating raw depths
    // between the sky and an awning would spill snow underneath the roof.
    vec2 grid=q*vec2(textureSize(rooftops,0))-.5;
    ivec2 cell=ivec2(floor(grid));
    vec2 blend=fract(grid);
    vec4 z=vec4(texelFetch(rooftops,cell,0).r,texelFetch(rooftops,cell+ivec2(1,0),0).r,
                texelFetch(rooftops,cell+ivec2(0,1),0).r,texelFetch(rooftops,cell+ivec2(1),0).r);
    vec4 cover=smoothstep(.14,.54,vec4(512.-p.y)-z*576.);
    vec2 row=mix(cover.xz,cover.yw,blend.x);
    return mix(row.x,row.y,blend.y)*(1.-smoothstep(.423,.49,edge));
}
float sunprint(vec3 p,float nDotL){
    vec3 q=(sunlight*vec4(p-shadowOrigin,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    float mountain=highland(p);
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
        if(edge>=1.||abs(q.z)>=1.)return farVisibility*mountain;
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
    return mountain*mix(sun,farVisibility,smoothstep(.81,1.,edge));
}
