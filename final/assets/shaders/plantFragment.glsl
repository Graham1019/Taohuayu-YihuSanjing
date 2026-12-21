// Filter area in the same texture in the shadow, mirror and main views.
// The atlas is premultiplied. Near-tangent sprays still leave gaps.
// The nursery uses the second horizontal repeat of the leaf drawing.
// Keep texture derivatives continuous across the atlas. At grazing angles
// a mip can become an opaque block. Cut a broken silhouette into its edge,
// and use exactly the same boundary for the mirror and the light.
uniform sampler2DArray shootAtlas;
uniform bool shootAA;
uniform float lodExchange;
// Stratify each small block independently in the target's pixel grid.
// Only the one sample that is changing sides uses this threshold.
// The default rank gives each screen sample to one LOD. The registered
// leaves and sprays below can carry the decision with the moving branch.
void crownCut(){
    if(lodExchange==0.)return;
    uvec2 uv=uvec2(gl_FragCoord.xy);
    uint index=(uv.x>>1u)+32768u*(uv.y>>1u);
    index=(index^uint(0x96a1351b))*747796405u+2891336453u;
    uint r=((index>>((index>>28u)+4u))^index)*277803737u;
    r=(r>>22u)^r;
    uint slot=(((uv.x^uv.y)&1u)*2u+(uv.y&1u))^(r&3u);
    float rank=.25*(float(slot)+(float(r>>12u)+.5)/1048576.);
    // Consecutive LODs of the redwoods share thousands of spray keys.
    // Stagger them within the overlap in economy mode. The mirror and
    // the shadow maps follow the same policy as the main view even on
    // hardware where only the main render target has multiple samples.
    if(economy&&id.x==38.&&tex.x>=2.&&tex.x<3.){
        float key=fract(id.y*1303.373);
        rank=.872*key+.128*rank;
    }
    if(economy&&id.x==43.&&id.y>=5.&&id.y<7.){
        // Same seasonal key and sockets on the four reductions of each
        // overhanging leaf. Replace its petiole and blade in one step.
        rank=fract(id.y*1303.373);
    }
    if(economy&&(id.x==33.||id.x==34.)){
        // A single channel switch on a big spray makes a whole branch
        // appear at once. Divide it into domains in the local atlas cell,
        // stagger by shoot, then spread only the moving edge over pixels.
        float seed=fract(id.y*1303.373);
        vec2 xy=fract(tex*4.);
        vec2 q=xy+vec2(seed);
        float sweep=abs(2.*fract(seed+dot(xy,vec2(.354,.628))+
                   .10*sin(43.*q.x+22.*q.y)+.167*cos(46.*q.y-15.*q.x)+
                   .064*sin(81.*q.y-73.*q.x))-1.);
        rank=min(.999999,1.-abs(1.-abs(sweep+.113*(rank-.5))));
    }
    bool useCoarse=rank<abs(lodExchange);
    if(useCoarse!=(lodExchange>0.))discard;
}
float shootCoverage=1.;
vec3 shootCell(vec2 st){
    vec2 grid=clamp(floor(st),vec2(0.),vec2(3.));
    return vec3(st-grid,grid.x+4.*grid.y);
}
#ifdef SHOOT_MASK
int shootBits=-1;
vec4 coveredSpray(vec2 uv){
    // Estimate the area of a premultiplied shoot over a pixel. A rotated
    // four-point filter sees the gaps between the two ranks of leaflets.
    // These are quadrature points, independent of the driver's mask order.
    vec2 st=(uv-vec2(2.,0.))*4.;
    vec3 centre=shootCell(st);
    vec2 dx=.887*dFdx(st),dy=.887*dFdy(st);
    const vec4 x=vec4(-1., 3.,-3.,1.);
    const vec4 y=vec4(-3.,-1., 1.,3.);
    vec4 sum=vec4(0.),alpha;
    for(int i=0;i<4;++i){
        vec3 p=centre+vec3(.1325*(x[i]*dx+y[i]*dy),0.);
        vec4 t=textureGrad(shootAtlas,p,dx*.614,dy*.614);
        alpha[i]=t.a;
        sum+=t*t.a;
    }
    // Keep the .479 contour of the fitted mips. The rank is attached to
    // the spray across wind and LOD changes. Reusing the same hardware
    // pattern on overlapping sprays opens unwanted holes in the canopy.
    float samples=floor(dot(smoothstep(.183,.775,alpha),vec4(1.))+.5);
    int phase=int(4.*fract(id.y*1303.373));
    ivec4 rank=(ivec4(0,1,3,2)+phase)&3;
    shootBits=int(dot(vec4(lessThan(rank,ivec4(int(samples)))),vec4(1.,2.,4.,8.)));
    return sum*.25;
}
#endif
vec4 spraySample(vec2 uv) {
    if(uv.x>=2.&&uv.x<3.&&id.x==38.){
        // Sixteen independent subtrees, each anchored at the bottom.
        // Derive footprint before taking the fractional cell coordinate.
        vec2 st=(uv-vec2(2.,0.))*4.;
        vec3 coord=shootCell(st);
        vec2 dx=.887*dFdx(st),dy=.887*dFdy(st);
        float sx=dot(dx,dx),sy=dot(dy,dy);
        vec2 axis=sx>sy?dx:dy;
        float span=max(sx,sy);
        float area=abs(dx.x*dy.y-dx.y*dy.x);
        // A grazing spray has an elongated footprint. Integrate along
        // the long axis instead of erasing a whole rank of short shoots.
        // Clamp to the same layer and to the coverage-fitted mip chain.
        if(span>max(1.97*area,.000011)&&span<.026){
            float minor=max(area*area/span,span/9.);
            float lod=9.+.5*log2(minor);
            vec3 off=vec3(axis*.321,0.);
            return (textureLod(shootAtlas,coord-off,lod)+
                    textureLod(shootAtlas,coord,lod)+
                    textureLod(shootAtlas,coord+off,lod))*(1./3.);
        }
        return textureGrad(shootAtlas,coord,dx,dy);
    }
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
// The dithered LOD boundary can remove members of a derivative quad.
// Sample first in every pass, including the binary shadow and mirror
// paths. Otherwise a coarse mip can fill the gaps in a backlit spray.
void plantDepth(vec2 uv,float kind) {
    if(((kind>32.5 && kind<42.5)||(kind>52.5 && kind<53.5)) && spraySample(uv).a<(kind>52.5?.186:.479))discard;
    crownCut();
}
vec3 sprayColor(vec3 color,vec4 map,int form) {
    vec3 data=map.rgb/map.a;
    vec3 tint=mix(vec3(.466,.382,.263),color,clamp(data.y,0.,1.));
    if(form==42||form==41)tint=mix(vec3(.485,.541,.228),tint,smoothstep(.04,.23,data.z));
    return tint*(.303+1.05*data.x)*mix(vec3(.939,.928,1.028),vec3(1.093,1.068,.886),data.z);
}
void shadePlant(inout vec3 color,vec2 uv,float kind,float part,vec3 p,vec2 variation) {
#ifdef SHOOT_MASK
    if(kind==38.&&uv.x>=2.&&uv.x<3.){
        vec4 map=coveredSpray(uv);
        if(shootBits==0)discard;
        color=sprayColor(color,map,38);
        return;
    }
#endif
    int form=int(kind+.5);
    if(form==32) {
        if(part>=2.&&part<4.)return; // paired bark and young cambium, colour pass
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
        if(shootAA&&form==38&&uv.x>=2.&&uv.x<3.){
            // Preserve the fitted 50% contour. The single-sample mirror,
            // the two shadow maps and the economy tier still take the
            // identical binary cut. Only camera MSAA can resolve this ramp.
            shootCoverage=floor(4.*smoothstep(.244,.714,map.a)+.5)*.25;
            if(shootCoverage<=.0001)discard;
        }else if(map.a<.479)discard;
        color=sprayColor(color,map,form);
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
        if(form==43&&part>=5.&&part<8.){
            // Local branch inserts. Width is a fraction of the lamina,
            // not the width of its petiole. Reconstruct the physical offset
            // from the central rib so the secondary veins fan towards the rim.
            bool camphor=part<6.;
            bool privet=part>=7.;
            float t=clamp((uv.x-.077)*1.08342,.0,1.);
            float y=abs(uv.y-.5)*2.;
            float breadth=pow(max(0.,sin(3.141593*t)),privet?.564:camphor?.663:.84);
            float s=y*breadth*(1.+(privet?-.46:camphor?.41:-.16)*(.46-t));
            float width=max(.0021,fwidth(s));
            float resolve=1.-smoothstep(.066,.321,width);
            float stalk=1.-smoothstep(.071,.109,uv.x);
            float rib=(1.-smoothstep(.004,.017+width*.631,s))*mix(1.,.31,t)*.027/max(.027,width);
            float branch=.897*(1.-exp(-4.91*max(.0,t-.138)))*(1.-.764*t*t);
            float pair=(1.-smoothstep(.003,.011+width*.614,abs(s-branch)))*
                       smoothstep(.113,.183,t)*(1.-smoothstep(.68,.835,t));
            float age=fract(part);
            float row=t*(privet?4.42:camphor?5.6:8.38)-s*(1.015+.349*s)+.075*age+step(.5,uv.y)*.31;
            float minor=1.-smoothstep(.005,.018+.5*fwidth(row),abs(fract(row+.5)-.5));
            minor*=smoothstep(.048,.33,y)*(1.-smoothstep(.33,.82,fwidth(row)));
            if(camphor)minor*=smoothstep(branch-.091,branch+.019,s)+.16;
            float vein=clamp(rib+.386*minor*.063/max(.063,fwidth(row))+
                        (camphor?.626*pair*.027/max(.027,width):0.),.0,1.)*resolve;
            float border=smoothstep(.839,.997,y)*resolve;
            float tint=.039*sin(18.*t+5.*age)*sin(8.*uv.y+2.*age)*resolve;
            color*=vec3(1.+tint-.083*border);
            color+=vec3(.077,.083,.051)*vein;
            color=mix(color,color*vec3(.954,.827,.613),stalk);
            return;
        }
        // The three near branches are real needles. A cream-coloured
        // central vein survives a few pixels of minification. The basal
        // socket and dry end have their own colour, independent of the
        // pigment variation already painted in the mesh.
        if(form==43&&part>=4.&&part<5.){
            float arclength=uv.x;
            float px=max(.003,fwidth(uv.y));
            float age=fract(71.921*part);
            float axis=abs(uv.y-.5);
            float vein=(1.-smoothstep(.019,.042+px*.64,axis))*.091/max(.091,px);
            float clear=1.-smoothstep(.162,.432,px);
            float margin=smoothstep(.321,.481,axis);
            float dry=smoothstep(.738+.134*age,.99,arclength);
            float foot=1.-smoothstep(.017,.257,arclength);
            float leaf=step(.003,uv.y);
            vec3 tissue=mix(vec3(.723,.652,.591),vec3(.974,.975,1.04),1.-foot);
            tissue*=mix(vec3(1.),vec3(.893,.79,.686),dry);
            tissue*=1.-.104*margin*clear;
            color*=mix(vec3(.792,.719,.649),tissue,leaf);
            color+=vec3(.057,.054,.016)*vein*leaf*(1.-dry);
            return;
        }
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

void plantFragment(inout vec3 color,vec2 uv,float kind,float part,vec3 p,vec2 variation) {
    shadePlant(color,uv,kind,part,p,variation);
    crownCut();
}
