// Filter area in the same texture in the shadow, mirror and main views.
// The atlas is premultiplied. Near-tangent sprays still leave gaps.
void plantDepth(vec2 uv,float kind) {
    if(((kind>32.5 && kind<42.5)||(kind>52.5 && kind<53.5)) && texture(foliageMap,uv,-.65).a<(kind>52.5?.186:.479))discard;
}
void plantFragment(inout vec3 color,vec2 uv,float kind,float part,vec3 p) {
    int form=int(kind+.5);
    if(form==32) {
        vec2 grain=uv.yx*vec2(1.49,.887);
        vec2 footprint=fwidth(grain);
        float resolved=1.-smoothstep(.008,.158,max(footprint.x,footprint.y));
        vec2 texel=vec2(.7508)+fract(grain)*.2484;
        vec3 fiber=textureGrad(foliageMap,texel,dFdx(grain)*.2484,dFdy(grain)*.2484).xyz;
        float surface=clamp((fiber.r-.45)*.987+(fiber.b-.5)*.211,-.472,.413);
        color*=1.+resolved*surface;
        float shade=1.-smoothstep(1.04,4.25,p.y);
        float patch=smoothstep(.635,.762,fiber.g)*smoothstep(.052,.13,part);
        vec3 mossTint=vec3(.337,.413,.147)*(.617+.51*fiber.b);
        color=mix(color,mossTint,resolved*patch*(.176+.346*shade));
    } else if(form>=33 && form<=42) {
        vec4 map=texture(foliageMap,uv,-.65);
        if(map.a<.479)discard;
        vec3 data=map.rgb/map.a;
        vec3 tint=mix(vec3(.466,.382,.263),color,clamp(data.y,0.,1.));
        if(form==42||form==41)tint=mix(vec3(.485,.541,.228),tint,smoothstep(.04,.23,data.z));
        color=tint*(.303+1.05*data.x)*mix(vec3(.939,.928,1.028),vec3(1.093,1.068,.886),data.z);
    } else if(form==53) {
        if(texture(foliageMap,uv,-.65).a<.186)discard;
    } else if(form==44) {
        float a=uv.y*100.53096;
        float spoke=abs(sin(a*.5));
        float rib=1.-smoothstep(.011,.102+fwidth(a)*.38,spoke);
        float cell=sin(uv.x*119.+4.18*spoke+1.23*sin(a+uv.x*6.));
        float nearWeight=1.-smoothstep(.005,.038,max(fwidth(uv.x),fwidth(uv.y)));
        color+=vec3(.097,.116,.052)*rib*max(0.,1.-uv.x)*nearWeight;
        color*=1.+(.018*cell+.024*cos(a))*nearWeight;
        // Rain on the lotus leaf gathers on the waxy surface. This small
        // transient highlight is tied to the leaf, not to the display.
        if(climate.x>.005) {
            // Polar leaf UVs become a Cartesian neighbourhood. Vary
            // impact position, wet lifetime and size independently so the
            // leaf centre cannot turn into a grid of concentric beads.
            float angle=uv.y*6.2831853;
            vec2 q=uv.x*vec2(cos(angle),sin(angle))*10.68;
            vec3 h=fract(floor(q).xyx*vec3(.1031,.1030,.0973)+.162);
            h+=dot(h,h.yzx+33.33);
            h=fract((h.xxy+h.yzz)*h.zyx);
            vec2 offset=fract(q)-mix(vec2(.146),vec2(.854),h.xy);
            float t=fract(seconds*(.52+1.105*h.z)+h.x);
            float radius=.031+.083*h.y;
            float d=length(offset);
            float wet=smoothstep(.046,.303,t)*(1.-smoothstep(.75,.996,t));
            float bead=1.-smoothstep(.013,radius,d);
            float glint=1.-smoothstep(.0,radius*.71,length(offset+radius*vec2(.44,.36)));
            float crown=1.-smoothstep(.0,.037,abs(d-.17*t));
            float mask=smoothstep(.27,.61,h.z)*climate.x*nearWeight;
            color+=mask*vec3(.447,.557,.619)*(wet*(.51*bead+.839*glint)+.21*crown*(1.-t));
        }
    } else if(form==45) {
        if(part>.25) {
            float ridge=abs(2.*uv.y-1.);
            float vein=cos(54.*uv.y+1.43*uv.x+sin(15.*uv.y));
            float resolved=1.-smoothstep(.026,.124,fwidth(uv.y));
            color*=1.+resolved*(.024*vein+.065*pow(1.-min(1.,ridge),5.)
                          -.136*smoothstep(.871,1.,ridge));
        }
    } else if(form==46 && part>.6) {
        float vein=sin(uv.y*47.124);
        float resolved=1.-smoothstep(.012,.079,fwidth(uv.y));
        color*=1.+resolved*(.046*sin(67.*uv.x+4.119*vein)
                            -.166*(1.-smoothstep(.03,.147,abs(vein))));
    } else if(form==43 || form==47 || form==48 || form==49) {
        float edge=abs(.5-uv.y);
        color+=vec3(.052,.061,.015)*(1.-smoothstep(.0,.06,edge));
    }
}
