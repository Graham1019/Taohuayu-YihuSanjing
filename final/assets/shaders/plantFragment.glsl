// Filter area in the same texture in the shadow, mirror and main views.
// The atlas is premultiplied. Near-tangent sprays still leave gaps.
void plantDepth(vec2 uv,float kind) {
    if(((kind>32.5 && kind<42.5)||(kind>52.5 && kind<53.5)) && texture(foliageMap,uv,-.65).a<(kind>52.5?.186:.479))discard;
}
void plantFragment(inout vec3 color,vec2 uv,float kind,float part,vec3 p) {
    int form=int(kind+.5);
    if(form==32) {
        vec2 bark=uv.yx;
        float groove=sin(73.*bark.x+2.7*sin(23.*bark.x+4.*bark.y)+sin(12.*bark.y));
        float chips=sin(139.*bark.x-17.*bark.y+groove*.9)*sin(327.*bark.x+68.*bark.y);
        float resolved=1.-smoothstep(.003,.093,max(fwidth(bark.x),fwidth(bark.y)));
        color*=1.+resolved*(.128*groove+.122*chips-.13*smoothstep(.85,1.,groove));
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
        float rib=1.-smoothstep(.011,.095+fwidth(a)*.81,abs(sin(a*.5)));
        float cell=sin(uv.x*137.+2.*sin(a));
        float nearWeight=1.-smoothstep(.005,.038,max(fwidth(uv.x),fwidth(uv.y)));
        color+=vec3(.13,.133,.058)*rib*max(0.,1.-uv.x)*nearWeight;
        color*=1.+.049*cell*nearWeight;
        // Rain on the lotus leaf gathers on the waxy surface. This small
        // transient highlight is tied to the leaf, not to the display.
        if(climate.x>.005) {
            vec2 q=vec2(uv.x*15.,uv.y*54.);
            float drop=fract(seconds*1.84+dot(floor(q),vec2(.745,.441)));
            float d=length(fract(q)-.5);
            float bead=(1.-smoothstep(.04,.128,d))*smoothstep(.09,.62,drop);
            float splash=1.-smoothstep(.0,.057,abs(d-.44*drop));
            color+=climate.x*nearWeight*vec3(.417,.539,.608)*(bead+.35*splash*(1.-drop));
        }
    } else if(form==45) {
        color*=1.+.048*sin(19.*uv.y+1.36*uv.x);
    } else if(form==43 || form==47 || form==48 || form==49) {
        float edge=abs(.5-uv.y);
        color+=vec3(.052,.061,.015)*(1.-smoothstep(.0,.06,edge));
    }
}
