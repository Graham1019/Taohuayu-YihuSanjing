// Hand-painted skin lies in the same bind-space UVs at every level.
// Layer 8 is the first fish canvas. The alpha channel is a height signal,
// never opacity. We use a full closed fin blade even in the coarsest LOD.
vec3 carp(vec3 pigmentIn,vec2 uv,float pattern,inout vec3 n,out float lustre) {
    float slice=8.+clamp(floor(pattern+.5),0.,8.);
    if(id.y==0.){
        vec4 skinInk=texture(studioSurface,vec3(uv,slice));
        vec2 texel=vec2(1./512.,0.);
        vec2 dx=dFdx(uv);
        vec2 dy=dFdy(uv);
        // The belly is the single UV seam. The operculum never crosses it.
        float cover=1.-smoothstep(.003,.014,max(length(dx),length(dy)));
        if(cover>0.){
            float ax=textureGrad(studioSurface,vec3(uv+texel,slice),dx,dy).a;
            float ay=textureGrad(studioSurface,vec3(uv+texel.yx,slice),dx,dy).a;
            vec3 dir=tangentW.xyz-n*dot(n,tangentW.xyz);
            dir*=inversesqrt(max(.000001,dot(dir,dir)));
            vec3 bow=sign(tangentW.w)*cross(n,dir);
            n=normalize(n-.38*cover*(dir*(ax-skinInk.a)+bow*(ay-skinInk.a)));
        }
        lustre=.17+.48*skinInk.a;
        return skinInk.rgb*(.961+.113*skinInk.a);
    }
    if(id.y==2.){
        float eyeSpot=1.-smoothstep(.1,.31,max(pigmentIn.r,pigmentIn.g));
        lustre=.33+.62*eyeSpot;
        return pigmentIn;
    }
    // Bind the rays to the membrane. Backlight reads through the thin tips.
    vec3 flank=textureLod(studioSurface,vec3(.433,.498,slice),3.).rgb;
    vec3 tip=textureLod(studioSurface,vec3(.151,.531,slice),3.).rgb;
    vec3 warm=mix(tip,flank,.56);
    if(id.y>2.5){lustre=.31;return mix(pigmentIn,warm,.415);}
    float fade=smoothstep(.36,.98,uv.x);
    float comb=.5+.5*cos(uv.y*62.832+.117*sin(uv.x*9.32));
    lustre=.284+.13*comb;
    vec3 clear=mix(pigmentIn,vec3(.911,.816,.696),.17);
    return mix(warm,clear,.29+.52*fade)*(.84+.153*comb);
}
