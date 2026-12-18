// Surface channels are data, separate from sRGB pigments and scene lighting.
// The Blender caster and WLT1 writer use bottom-up pixels and positive green.
uniform sampler2DArray studioSurface;
int finishIndex(int k){
    if(k==4)return 0;
    if(k==5||k==14||k==19)return 1;
    if(k==6)return 2;
    if(k==7)return 3;
    if(k==8)return 4;
    if(k==9||k==10)return 5;
    if(k==3)return 6;
    if(k==2||k==15)return 7;
    return -1;
}
vec2 metres(int layer){
    if(layer==0)return vec2(.64);
    if(layer<=2)return vec2(1.12,.48);
    if(layer==3)return vec2(.47);
    if(layer==4)return vec2(.85);
    if(layer==5)return vec2(.36);
    if(layer==6)return vec2(.76);
    return vec2(.91);
}
vec4 reliefAt(int layer,int k,vec2 metric,inout vec3 tint,inout vec3 n,
              inout float gloss,inout float reflectivity){
    vec2 uv=metric/metres(layer);
    vec2 dx=dFdx(uv),dy=dFdy(uv);
    vec4 grain=textureGrad(studioSurface,vec3(uv,layer),dx,dy);
    // The native tangent is byte-packed. Orthogonalise again after interpolation.
    vec3 t=tangentW.xyz-n*dot(n,tangentW.xyz);
    t*=inversesqrt(max(dot(t,t),1.e-7));
    vec3 b=sign(tangentW.w)*cross(n,t);
    vec2 xy=grain.rg*2.-1.;
    float scale=layer==4?.55:layer==6?.67:layer==3?.84:1.;
    float fade=1.-smoothstep(.084,.47,max(length(dx),length(dy)));
    xy*=scale*fade;
    n=normalize(n*sqrt(max(.01,1.-dot(xy,xy)))+t*xy.x+b*xy.y);
    // Linear 50% represents no change in reflectance. Use the same transfer
    // exponent as the main surface shader for the pigment multiplier.
    tint*=pow(max(.14,2.*grain.a),1./2.18);
    float polished=1.-grain.b;
    if(layer==5){
        gloss*=.63+.68*polished;
        reflectivity*=.61+.86*polished;
        float bloom=smoothstep(.44,.77,grain.b);
        tint*=mix(vec3(1.),vec3(.64,.94,.868),bloom*(k==9?.83:.16));
    }else{
        gloss=.016+.408*polished*polished;
        reflectivity+=.028*polished;
    }
    if((layer==0||layer==6||layer==7)&&world.y<1.21){
        // Percolation is separate from rain cover. Vary the run-up along
        // the bank and preserve a cooler damp band just above the lake.
        float channels=ink(world.xz*.67+vec2(world.y*.077));
        float stain=ink(world.xz*.191-world.y*.29);
        float tide=world.y+.043*(grain.a-.5)+.021*(grain.b-.6);
        float rise=.084+.166*channels+.094*stain;
        float capillary=1.-smoothstep(.009,rise,tide);
        float pocket=smoothstep(.52,.89,grain.b)*smoothstep(.418,.649,stain+.18*(channels-.36));
        float moss=pocket*(1.-smoothstep(.135,rise+.21,tide))*smoothstep(-.08,.096,tide);
        tint=mix(tint,tint*vec3(.556,.714,.426),moss);
        tint*=mix(vec3(1.),vec3(.673,.713,.746),capillary);
        gloss+=.164*capillary;
        reflectivity+=.082*capillary;
    }
    return grain;
}
