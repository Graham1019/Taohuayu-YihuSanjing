// Filter area in the same texture in the shadow, mirror and main views.
// The atlas is premultiplied. Near-tangent sprays still leave gaps.
// The nursery uses the second horizontal repeat of the leaf drawing.
// Keep texture derivatives continuous across the atlas. At grazing angles
// a mip can become an opaque block. Cut a broken silhouette into its edge,
// and use exactly the same boundary for the mirror and the light.
vec4 spraySample(vec2 uv) {
    bool folded=uv.x>1.;
    vec4 ink=texture(foliageMap,uv,folded?-1.153:-.65);
    if(folded) {
        vec2 local=fract(uv*4.);
        vec2 span=abs(local*2.-1.);
        float inset=max(span.x,span.y);
        float shoulder=max(.0,span.x+span.y-1.2);
        float teeth=sin(38.*local.x+17.12*local.y)*sin(49.281*local.y-13.*local.x);
        float edge=inset+.211*shoulder+.042*teeth;
        if(edge>.958)ink=vec4(0.);
    }
    return ink;
}
void plantDepth(vec2 uv,float kind) {
    if(((kind>32.5 && kind<42.5)||(kind>52.5 && kind<53.5)) && spraySample(uv).a<(kind>52.5?.186:.479))discard;
}
void plantFragment(inout vec3 color,vec2 uv,float kind,float part,vec3 p,vec2 variation) {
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
        vec4 map=spraySample(uv);
        if(map.a<.479)discard;
        vec3 data=map.rgb/map.a;
        vec3 tint=mix(vec3(.466,.382,.263),color,clamp(data.y,0.,1.));
        if(form==42||form==41)tint=mix(vec3(.485,.541,.228),tint,smoothstep(.04,.23,data.z));
        color=tint*(.303+1.05*data.x)*mix(vec3(.939,.928,1.028),vec3(1.093,1.068,.886),data.z);
    } else if(form==53) {
        if(spraySample(uv).a<.186)discard;
    } else if(form==44) {
        // The leaf is peltate. Its veins branch out from the petiole and
        // lose their contrast in the distance. With a singular polar UV at
        // the hub, measure derivative width on the actual leaf surface.
        float theta=uv.y*6.2831853;
        float r=clamp(uv.x,0.,1.);
        vec2 polar=r*vec2(cos(theta),sin(theta));
        vec2 footprint=fwidth(polar);
        float px=max(.0002,max(footprint.x,footprint.y));
        float nearWeight=1.-smoothstep(.012,.084,px);
        float seed=variation.x*9.27+variation.y*21.187+part*3.46;
        float ripple=.25*sin(theta*5.+seed)+.39*sin(3.*theta+seed*.749);
        float a=theta*16.+r*(ripple+.17*sin(theta*5.+3.917*r))+.271*sin(theta*2.);
        float skin=sin(2.*theta+seed+2.11*polar.x)*sin(4.319*polar.y+1.7*seed);
        float blot=sin(31.*polar.x+2.66*sin(17.*polar.y)+seed)
                 *sin(23.*polar.y+1.973*sin(8.*polar.x+seed));
        float halfCell=(fract(a*.15915494+.5)-.5)*.39269908;
        float spoke=abs(halfCell)*r;
        float span=(.0065-.0047*r)*(.872+.18*skin+.172*blot);
        float rib=(1.-smoothstep(max(.0,span-px*.51),span+px,spoke))*span/max(span,.83*px);
        float arc=spoke-(r-.287-.119*skin)*(.137+.044*blot);
        float split=(1.-smoothstep(.001,.0039+px,abs(arc)))*smoothstep(.31,.55,r);
        float minor=abs(fract((r-1.28*spoke+.012*sin(a)+.024*blot)*15.+.5)-.5);
        float branches=(1.-smoothstep(.021,.069+12.*px,minor))*(1.-smoothstep(.006,.034,px));
        float cell=sin(r*149.+5.19*abs(sin(.5*a))+1.38*sin(a+r*6.));
        float shade=smoothstep(.026,.29,r)*(1.-smoothstep(.671,1.,r));
        float weight=.576+.274*skin+.153*blot;
        color+=vec3(.069,.081,.049)*(rib+.36*split)*(.129+.871*shade)*nearWeight*weight;
        color*=1.+(.022*cell+.017*cos(a)+.031*branches+.029*blot)*shade*nearWeight;
        color+=vec3(.049,.047,.022)*(1.-smoothstep(.01,.058,r))*nearWeight;
        color+=vec3(.032,.015,-.021)*skin*smoothstep(.071,.342,r);
        float lip=smoothstep(.947,.998,r);
        color+=vec3(.049,.063,.013)*lip*(.43+.36*cos(3.*theta)+.21*sin(a));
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
    } else if(form==54) {
        float nearPetal=1.-smoothstep(.033,.188,fwidth(uv.x));
        float fleck=sin(uv.x*35.14+uv.y*4.13+6.34*part)*sin(uv.x*19.8+uv.y*1.53);
        float blush=pow(smoothstep(.731,1.,uv.y),2.);
        color+=nearPetal*blush*vec3(.092,.061,.057);
        color*=1.+nearPetal*(fleck*.054-.082*smoothstep(.776,1.,abs(uv.x*2.-1.)));
    } else if(form==45) {
        if(part>.25) {
            float ridge=abs(2.*uv.y-1.);
            float vein=cos(54.*uv.y+1.43*uv.x+sin(15.*uv.y));
            float resolved=1.-smoothstep(.026,.124,fwidth(uv.y));
            color*=1.+resolved*(.024*vein+.065*pow(1.-min(1.,ridge),5.)
                          -.136*smoothstep(.871,1.,ridge));
        }
    } else if(form==52 && part>.3) {
        // The underside follows the ribs around the cone. The upper face
        // uses planar UVs so the freckles do not turn with each seed well.
        float seed=variation.x*9.413+21.174*variation.y;
        float resolved=1.-smoothstep(.016,.085,max(fwidth(uv.x),fwidth(uv.y)));
        if(part>.5&&part<.52) {
            float line=cos(94.24778*uv.x+.47*sin(uv.y*7.141+seed));
            color*=1.+resolved*(.056*line-.112*pow(max(0.,line),4.));
        } else if(part>.52&&part<.6) {
            vec2 q=uv*92.81;
            float spot=sin(q.x+.87*sin(.33*q.y+seed))*cos(q.y+1.169*sin(.417*q.x));
            color*=1.+resolved*(.064*spot-.166*smoothstep(.782,.957,spot));
        }
    } else if(form==46 && part>.32 && part<.5) {
        // Metric arc, circumference. Narrow longitudinal fibres darken
        // under moisture. Suppress subpixel ridges before the bank fades.
        vec2 footprint=fwidth(uv);
        float fine=1.-smoothstep(.00061,.0056,footprint.y);
        float broad=1.-smoothstep(.012,.086,footprint.x);
        float seed=variation.x*8.91+variation.y*16.363;
        float line=uv.y*2936.+seed+.83*sin(36.12*uv.x+seed);
        float streak=sin(line)*.072+cos(line*.711)*.043;
        float node=pow(.5+.5*cos(53.84*uv.x+seed+.31*cos(line*.23)),8.);
        color*=1.+streak*fine-.163*node*broad;
        color*=mix(vec3(.529,.49,.402),vec3(1.),smoothstep(-.026,.149,p.y));
    } else if(form==46 && part>.6) {
        float vein=sin(uv.y*50.2654825+.061*sin(uv.x*7.));
        float resolved=1.-smoothstep(.012,.079,fwidth(uv.y));
        vec2 folded=uv.x*vec2(sin(uv.y*6.2831853),cos(uv.y*6.2831853));
        float seed=22.431*variation.y;
        float dust=sin(folded.y*46.+1.54*cos(31.181*folded.x)+seed)
                  *sin(27.271*folded.x+1.38*cos(34.267*folded.y+seed));
        float ribs=1.-smoothstep(.03,.147,abs(vein));
        color*=1.+resolved*(.029*sin(72.*uv.x+3.851*vein+1.934*dust)
                        -.107*ribs+.129*dust-.196*smoothstep(.471,.927,dust));
    } else if(form==43 || form==47 || form==48 || form==49) {
        if(form==43) {
            float side=.5-uv.y;
            float micro=cos(uv.x*39.8-16.2*abs(side)+side*2.3);
            float resolved=1.-smoothstep(.019,.243,fwidth(uv.x));
            color*=1.+resolved*(.041*micro-.067*side);
        }
        float edge=abs(.5-uv.y);
        color+=vec3(.052,.061,.015)*(1.-smoothstep(.0,.06,edge));
    }
}
