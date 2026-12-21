#include "atmosphere.glsl"
#include "sunprint.glsl"
in vec3 world, normalW, pigment;
#ifndef GARDEN
in vec4 tangentW;
noperspective centroid in vec3 coveredDetail;
centroid in vec4 contactLight;
centroid in vec4 bounceLightField;
noperspective centroid in vec4 coveredPosition;
#ifdef CUT_LAYER
in float detailField;
#endif
#endif
uniform int studioView;
uniform bool throughWater;
in float spill;
in vec2 tex;
flat in vec2 id;
flat in vec4 objectInfo;
layout(location=0) out vec4 scene;
layout(location=1) out vec4 identity;
uniform sampler2D epigraphy,meadow,dust,moss;
uniform float bellTime;
uniform vec3 bellCentre;
uniform sampler2DArray groundShade;
uniform sampler3D cloudField;
uniform vec3 rootTile,walkTile,heelTile;
uniform bool hasTrail;
in vec3 coat;
#ifdef GARDEN
uniform sampler2D foliageMap;
uniform sampler2DArray boleMap;
in vec4 barkAxis;
uniform mat4 frondView;
uniform vec3 frondCentre;
uniform float frondWeight;
uniform sampler2DShadow frondShadow;

// The wide landscape cascade covers many needles with one texel. When a
// gap opens far above this branch it illuminates a patch of leaves. Average
// that distant occlusion across the projected sun disc and leave the close
// contacts to the local moving-branch map.
float overstory(float key,float nl){
    vec3 p=(sunlight*vec4(world-shadowOrigin,1.)).xyz;
    float edge=max(abs(p.x),abs(p.y));
    if(edge>.81||abs(p.z)>=1.)return key;
    vec3 uv=p*.5+.5;
    float slope=.764+1.79*(1.-abs(nl))/max(.237,abs(nl));
    uv.z-=biasNear*(slope+.137);
    float invRadius=length(vec3(sunlight[0].x,sunlight[1].x,sunlight[2].x));
    // The assumed gap is roughly twenty metres up the light ray.
    // Integrate a soft disk with a denser centre. Bilinear comparison
    // provides the intervening visibility at the cascade's texel scale.
    float stepUV=clamp(.0197*invRadius,1.28*stepShadow,1.93*stepShadow);
    float sum=0.;
    for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){
        if(abs(x)+abs(y)==4)continue;
        float w=1.-.104*float(x*x+y*y);
        sum+=w*texture(shadowMap,uv+vec3(stepUV*vec2(x,y),0.));
    }
    // 21 taps with a total squared grid radius of 68.
    return mix((sum/(21.-.104*68.))*highland(world),key,smoothstep(.72,.81,edge));
}
// Reuse the close branch depth texture when looking across the water.
// The world-space footprint remains fixed as magnification changes.
// X and Y are the blend weights of the two disjoint stands. Z is the
// normalized depth bias per texel, or zero for the regular cascades.
uniform vec3 crownLight,inletStand,landingStand;
uniform vec3 canopyScale;
float contactCrown(float key,float nl){
    if(crownLight.z<=0.)return key;
    float a=1.-smoothstep(.826,1.,length((world-inletStand)/canopyScale));
    float b=1.-smoothstep(.826,1.,length((world-landingStand)/canopyScale));
    float weight=dot(crownLight.xy,vec2(a,b));
    if(weight<=0.)return key;
    vec3 q=(sunlight*vec4(world-shadowOrigin,1.)).xyz;
    float outer=abs(q.z)<1.?smoothstep(.81,1.,max(abs(q.x),abs(q.y))):1.;
    if(outer<=0.)return key;
    vec3 proj=(frondView*vec4(world-frondCentre,1.)).xyz;
    vec3 uv=proj*.5+.5;
    float slope=.764+1.79*(1.-abs(nl))/max(.237,abs(nl));
    uv.z-=crownLight.z*(slope+.17);
    vec2 t=vec2(.795,.416)/vec2(textureSize(frondShadow,0));
    vec3 u=vec3(t,0.),v=vec3(t.y,-t.x,0.);
    float pass=.25*(texture(frondShadow,uv+u)+texture(frondShadow,uv-u)+
                    texture(frondShadow,uv+v)+texture(frondShadow,uv-v));
    return mix(key,pass*highland(world),outer*weight);
}

// Slender shoots can project onto one another at a spacing of millimetres.
// The four depth taps sample the current *moving* branch, in addition to
// the broad landscape shadows already shared by the main view and mirror.
float frondLight(float key,float nl){
    if(frondWeight<=0.)return key;
    vec3 proj=(frondView*vec4(world-frondCentre,1.)).xyz;
    float edge=max(abs(proj.x),abs(proj.y));
    if(edge>=1.||abs(proj.z)>=1.)return key;
    vec3 uv=proj*.5+.5;
    float slope=(1.-abs(nl))/max(.205,abs(nl));
    uv.z-=(.00092+.00089*slope)/4.;
    vec2 t=vec2(.842,.419)/vec2(textureSize(frondShadow,0));
    vec3 u=vec3(t,0.),v=vec3(t.y,-t.x,0.);
    float pass=.25*(texture(frondShadow,uv+u)+texture(frondShadow,uv-u)+
                    texture(frondShadow,uv+v)+texture(frondShadow,uv-v));
    float weight=frondWeight*(1.-smoothstep(.834,.995,edge));
    return mix(key,min(overstory(key,nl),.206+.794*pass),weight);
}
#include "plantFragment.glsl"
#else
#include "relief.glsl"
#include "duskBell.glsl"
#include "stoneFlame.glsl"
// Markings are in bind coordinates. They stay on the cat in the shadow,
// colour and mirror passes as the muzzle turns or a paw moves.
vec3 tabby(vec3 c,vec3 p,float part,vec2 uv){
    if(part==5.){
        float r=length(uv),a=atan(uv.y,uv.x+.000001);
        float fiber=ink(vec2(a*2.13,r*.078));
        c*=.76+.22*fiber+.089*sin(a*51.+3.*r+2.*fiber);
        // The upper lid shades the iris. The dark slit dilates at night.
        c*=.43+.67*(1.-smoothstep(.08,.933,uv.y));
        float pupil=length(vec2(uv.x*mix(3.31,1.51,night)*(1.+.71*uv.y*uv.y),uv.y*1.51));
        c=mix(vec3(.013,.026,.032),c,smoothstep(.858,1.021,pupil));
        float reflection=smoothstep(-.034,.48,uv.y)*(.37+.63*ink(uv*vec2(.69,.27)));
        c+=vec3(.052,.118,.166)*reflection;
        return mix(c,vec3(.035,.029,.033),smoothstep(.762,.955,r));
    }
    if(part==9.)return c*(.77+.32*ink(p.yz*368.));
    if(part>=6.&&part!=7.&&part!=10.)return c;
    vec3 m=p*1000.;
    float x=m.x,y=m.y,z=abs(m.z);
    vec2 q=vec2(x+.38*y,z-.17*y);
    float grain=ink(q*.087);
    float fuzz=ink(vec2(z+.69*x,y+.19*x)*vec2(.023,.0086));
    float grain2=ink(vec2(z-.49*y,y+.63*x)*vec2(.073,.103));
    float mottle=ink(vec2(z+.21*y+.017*x,x-.16*y)*vec2(.37,.22));
    float ruffle=2.5*(grain-.5)+3.71*(fuzz-.5)+1.93*(grain2-.5)+1.87*(mottle-.5);
    float line=0.;
    if(part==0.){
        float ring=.244*(y-.007*z*z+5.*ruffle+3.*sin(z*.067))+.73*sin(y*.076);
        float band=x*.181-.049*y+sin(.069*y)*1.51+ruffle+.861*cos(z*.184+.64*sin(.23*x));
        float throat=smoothstep(24.,112.,x)*smoothstep(82.,162.,y);
        line=mix(smoothstep(.084,.957,sin(band)),smoothstep(.18,.912,sin(ring)),throat);
        c*=.738+.283*smoothstep(19.,84.,x);
    }else if(part==1.){
        line=smoothstep(.066,.851,sin(y*.245+.044*x+1.68*ruffle))*.82;
    }else if(part==2.){
        line=max(smoothstep(.19,.7,sin(uv.x*61.+ruffle)),smoothstep(.86,.924,uv.x));
    }else if(part==3.){
        float u=z+ruffle*1.75;
        float forehead=smoothstep(-.073,.881,cos(.384*u+.027*y+sin(.126*u)*1.52+.036*x+1.077*sin(.077*y+u*.19)));
        float v=y+.018*(z-28.)*(z-28.)-9.+2.51*ruffle;
        float cheeks=smoothstep(.157,.84,sin(v*.34))*smoothstep(23.,47.,u);
        line=mix(cheeks,forehead,smoothstep(14.,31.,y));
        float corner=1.-smoothstep(1.2,4.,abs(y-14.+.673*(z-40.)+ruffle));
        line=max(line,corner*smoothstep(35.,45.,z)*smoothstep(13.,39.,x));
        float blink=1.-smoothstep(.009,.113,abs(mod(seconds+.64,4.3)-2.15));
        blink=max(blink,1.-smoothstep(.002,.081,abs(mod(seconds+.64,8.6)-2.55)));
        float mask=length(vec2(z-28.,y-12.-.201*(z-28.))/vec2(16.1,mix(10.94,1.7,blink)));
        c=mix(c,vec3(.74,.678,.57),.65*(1.-smoothstep(1.,1.73,mask))*smoothstep(26.,55.,x));
        line=max(line,(1.-smoothstep(.9,1.09,mask))*smoothstep(19.,52.,x));
        float tear=abs(y-5.7-1.34*(z-15.)+.37*ruffle);
        float bridge=(1.-smoothstep(8.,21.,z))*smoothstep(35.,63.,x);
        float tract=(1.-smoothstep(1.01,3.43,tear))*smoothstep(6.,13.,z)*(1.-smoothstep(15.,19.,z));
        line=max(line,tract*bridge*1.48);
        c*=mix(vec3(1.),vec3(.959,.81,.72),bridge*(1.-smoothstep(.0,20.,y)));
        c*=.773+.234*smoothstep(-29.,49.,x);
        if(y<0.)c*=1.-.181*smoothstep(22.,60.,z);
    }else if(part==7.){
        float v=y-.181*z+.0028*z*z+.46*ruffle;
        line=.706*smoothstep(.14,.87,cos(v*1.276+.85))*smoothstep(4.,16.,z);
        line=max(line,.963*(1.-smoothstep(.51,1.68,z+.14*ruffle)));
        c*=.55+.42*smoothstep(-32.,-23.,y);
    }else if(part==10.&&y< -34.){
        line=(.24+.16*fuzz)*smoothstep(1.,17.,z);
    }
    c=mix(c,vec3(.116,.093,.089),.69*line);
    float tick=clamp(.003+.617*grain+.551*fuzz+.487*grain2+.368*mottle,.34,1.64);
    return c*tick;
}
#endif
// Each 128 px square has one glyph, file rows read from the top.
// Horizontal plaques run from reader's right to left.
float lettering(int k){
    bool vertical=k<10||k==27||k==33||k==35;
    float count=(k>=29&&k<=32)||k==34?1.:k==16||k==27?2.:((k>=10&&k<=17)||(k>=24&&k<=26))?3.:4.;
    vec2 q=clamp(tex,.0001,.9999);
    float turn=vertical?1.-q.y:1.-q.x;
    float glyph=turn*count;
    vec2 c=vertical?vec2(q.x,fract(glyph)):vec2(1.-fract(glyph),1.-q.y);
    vec2 at=vec2(k%2*4,k/2);
    vec2 dims=vec2(textureSize(epigraphy,0))/128.;
    vec2 base=vec2(floor(glyph),0.)+at;
    vec2 grad=(vertical?vec2(q.x,glyph):vec2(-glyph,-q.y))/dims;
    if(k==35){
        vec2 square=vec2(q.x,1.-q.y)*vec2(2.,3.);
        base=vec2(1.+(1.-floor(square.x))*3.+floor(square.y),17.);
        c=fract(square);
        grad=square/dims;
    }
    return textureGrad(epigraphy,(c+base)/dims,dFdx(grad),dFdy(grad)).r;
}
vec3 china(int k){
    if(k==33)return vec3(.112,.142,.168);
    if(k==34)return vec3(1.12,.767,.637);
    if(k>=29&&k<=32)return vec3(.719,.652,.511);
    if(k==2||k==8)return vec3(.894,.868,.804);
    if(k==7)return vec3(.106,.11,.103);
    if(k<10)return vec3(.832,.172,.087);
    if(k==24)return vec3(.12,.395,.358);
    if(k<=16||k==26)return vec3(.862,.823,.748);
    return vec3(1.013,.781,.342);
}
#ifndef GARDEN
#include "koi.glsl"
#endif
vec2 surfaceCoord(vec3 p,vec3 n){
    vec3 a=abs(n);
    if(a.y>max(a.x,a.z))return p.xz;
    return vec2(a.z>a.x?p.x:p.z,p.y);
}
float spots(vec2 p){
    vec2 s=p*6.18;
    float h=rand2d(floor(s));
    float t=fract(seconds*(2.71+h)+h*134.);
    float d=length(fract(s)-.5);
    return (1.-smoothstep(.019,.084,abs(d-.442*t)))*pow(1.-t,2.)*smoothstep(.67,1.,h);
}
#include "westBridge.glsl"
#ifndef GARDEN
#include "westTea.glsl"
// A periodic light field reprojected into world coordinates. The
// envelope of the tiling is evaluated in space, not in screen UVs.
uniform sampler2D photonSheet;
uniform float poolEnergy;
vec3 waveRays(vec2 p){
    vec2 east=normalize(vec2(.91,.42));
    vec2 local=p-drift.xy*.294;
    vec2 flow=vec2(dot(local,east),dot(local,vec2(-east.y,east.x)));
    vec2 q=flow*vec2(.222,.111);
    vec2 windage=textureLod(paper,q*.0217-drift.z*vec2(.0028,.00022),.46).ba*2.-1.;
    flow+=.119*windage.yx-drift.z*vec2(.085,.012);
    return textureLod(photonSheet,(fract(flow/9.6)*192.+3.)/198.,0.).rgb;
}

#endif

#ifndef GARDEN
// A rolled print in wet snow. Distances and edge widths are in metres.
// The heel is narrower than the ball. The concavity of the instep swaps
// sides on alternate steps. Both tread and rim disappear under new snow.
uniform vec4 shoe[96];
float pressureAt(vec2 p,float feather){
    float angle=smoothstep(-.111,.092,p.x);
    p.y+=mix(.002,-.005,angle)+.013*smoothstep(.074,.147,p.x);
    float heel=length((p+vec2(.094,0.))*vec2(.81,1.))-.041;
    float toe=length((p-vec2(.071,0.))*vec2(.736,1.))-.054;
    float arch=abs(p.y-.013)-mix(.022,.041,smoothstep(-.061,.037,p.x));
    arch=max(arch,abs(p.x+.025)-.061);
    float d=min(min(heel,toe),arch);
    float sole=1.-smoothstep(-feather,feather,d);
    float inner=1.-smoothstep(-.009-feather,-.009+feather,d);
    float stripe=abs(fract(51.*(p.x-.438*abs(p.y))+.24)-.5)*.01961;
    float grooves=1.-smoothstep(.0017-feather,.0017+feather,stripe);
    float pad=1.-smoothstep(.0014-feather,.0014+feather,abs(abs(p.y)-.026));
    float archDepth=1.-smoothstep(-.018,.008,min(heel,toe));
    float tooth=max(grooves,pad*.67)*(1.-smoothstep(.002,.009,feather));
    float depth=mix(.519,1.,archDepth)-inner*tooth*.41;
    float lip=(1.-sole)*(1.-smoothstep(.003,.011+feather,d));
    return depth*sole-.19*lip;
}
vec3 stampAt(vec4 stamp,float pixel,inout vec3 n){
    int j=clamp(int(abs(stamp.y)+.5)-1,0,95);
    vec4 shoePose=shoe[j];
    vec2 u=shoePose.zw,v=sign(stamp.y)*vec2(-u.y,u.x);
    vec2 d=world.xz-shoePose.xy;
    vec2 q=vec2(dot(d,u),dot(d,v));
    float m=1.-smoothstep(.065,.144,abs(world.y-stamp.x));
    float edge=clamp(pixel*.573+.0009,.001,.009);
    float grain=textureLod(paper,world.xz*.208,0.).b-.5;
    q+=grain*vec2(.0083,.0091);
    float press=pressureAt(q,edge);
    float ice=m*stamp.z;
    if(ice>.01&&abs(press)>.006){
        const float eps=.0035;
        vec2 slope=vec2(pressureAt(q+vec2(eps,0.),edge)-pressureAt(q-vec2(eps,0.),edge),
                        pressureAt(q+vec2(0.,eps),edge)-pressureAt(q-vec2(0.,eps),edge));
        n.xz+=(u*slope.x+v*slope.y)*(.757*ice);
        n=normalize(n);
    }
    return vec3(max(0.,press)*m*stamp.zw,max(-press,0.)*ice);
}
// Light through the two screened end bays. Trace to a second lattice and
// a hanging light at different depths. The near mullions are real joinery.
// Keep both virtual planes inside the hall and fade at oblique angles.
float innerScreen(vec2 p,vec3 v,float end,float pitch){
    float head=dot(v.xz,vec2(.70710678,-.70710678))*sign(end);
    vec2 travel=vec2(dot(v.xz,vec2(.70710678)),v.y)/max(abs(head),.18);
    vec2 back=p-1.648*travel;
    vec2 mid=p-.881*travel;
    float blur=clamp(.011+.31*length(fwidth(back)),.017,.166);
    float trim=smoothstep(.027,.116,abs(fract((back.x-.153)/.631)-.5));
    float frame=abs(fract(back.y/.626)-.5);
    trim*=smoothstep(.039,.138,frame);
    float rim=max(abs(back.x)-3.421,abs(back.y-1.944)-1.544);
    float inside=1.-smoothstep(-blur,blur,rim);
    float light=.541+.458*cos(2.476*back.x+.425*back.y);
    float bottom=1.-smoothstep(.612,.761,back.y);
    float curtain=smoothstep(.645,1.117,abs(back.x+.153));
    float uneven=.171+.839*pow(.509+.491*sin(1.884*back.y+.711),3.);
    float glass=(.094+.952*light*light)*(1.-bottom)*(.126+.881*trim)*uneven;
    glass=mix(glass*1.4,glass*.491,curtain);
    vec2 centre=vec2(abs(mid.x-.155)-.711,mid.y-2.816);
    float disk=dot(centre,centre);
    float pendant=exp(-9.8*disk)*.887+(1.-smoothstep(.007,.036,disk))*4.873;
    vec2 panel=abs(fract(vec2((p.x-.31)/pitch,p.y/1.31))-.5);
    float edge=mix(.008,1.,(1.-smoothstep(.426,.514,max(panel.x,panel.y))));
    float paper=.074+.132*pow(.5+.5*cos(3.216*p.x+.127*p.y),4.);
    float lit=(glass*inside+pendant)*smoothstep(.112,.598,abs(head));
    return .026+paper*.4+(.066+.934*edge)*lit*2.7;
}
#endif
// Keep the same field on both sides of the buried edge of the root bed.
void gardenTurf(inout vec3 c,inout vec3 n,vec2 q,float textureNear){
    c*=mix(vec3(.976,1.11,.93),vec3(1.211,.94,.788),season.z);
    c=mix(c,c*vec3(1.19,1.013,1.13),season.w);
    float m=ink(q*.0041);
    c*=mix(.68,1.36,m);
    if(textureNear>.002){
        // Three scales of clover, dry thatch and exposed earth. The
        // field stays in metres when the view or the wind changes.
        vec2 bed=mat2(.799,.601,-.601,.799)*world.xz;
        float tufts=ink(bed*.064+vec2(.093,.417));
        vec4 blades=texture(paper,bed*vec2(.552,1.173));
        float pile=texture(meadow,q*.233,-.47).g;
        float mossy=texture(moss,bed*.532,-.61).g;
        float root=ink(bed*.527);
        float seed=tufts*.53+root*.29+.18*blades.r;
        float bare=1.-smoothstep(.312,.449,seed);
        float green=smoothstep(.389,.608,seed);
        vec3 newGrass=mix(vec3(1.023,.906,.934),vec3(.872,.926,.992),green);
        vec3 ochre=vec3(.331,.282,.197)*(.501+1.292*pile);
        vec3 variation=newGrass*(.144+.646*pile+.496*mossy+.698*tufts+.151*blades.g);
        c=mix(c,mix(c*variation,ochre,.68*bare),textureNear);
        n=normalize(n+vec3(blades.b-.5,0.,blades.a-.5)*(.288*textureNear));
        // The island between the western rows at Liulang is a bed of
        // trodden earth, gravel and grass at the edge of the tree pits.
        vec2 north=vec2(-.65079129,-.75925666);
        vec2 li=world.xz-vec2(575.94,379.38);
        vec2 verge=vec2(dot(north,li),dot(vec2(-north.y,north.x),li));
        if(verge.x> -1.&&verge.x<46.&&verge.y< -1.6&&verge.y> -11.){
            float alley= -verge.y;
            float lengthwise=smoothstep(-1.,2.9,verge.x)*(1.-smoothstep(42.4,46.,verge.x));
            float boundary=lengthwise*smoothstep(1.7,2.57,alley)*(1.-smoothstep(8.91,10.98,alley));
            float bed=ink(verge*.376);
            float dirt=smoothstep(.166,.554,bed*.297+.32*root+.233*tufts+.314*blades.r);
            vec3 chips=texture(dust,q*2.037).rgb;
            vec3 soil=mix(vec3(.251,.237,.206),vec3(.451,.426,.402),.71*root+.29*tufts);
            soil*=.508+.537*chips+.442*blades.r+.149*mossy;
            c=mix(c,soil,boundary*mix(.699,1.,dirt));
        }
    }
}
#ifndef GARDEN
// Four reference directions are attached only to the placed courtyard.
// The two broad lobes above the paving follow the slab elevation in metres.
// They shape the bounce within each wood and masonry face. They do not
// supply the occlusion or replace either the moving sun or its shadows.
float courtLight(vec3 p,vec3 n,vec3 centre,float area){
    vec3 d=centre-p;
    float d2=dot(d,d);
    float inv=inversesqrt(d2+.125*area);
    return (area/(d2+area))*max(.0,-d.y*inv)*max(.0,dot(n,d)*inv);
}
#endif
void main(){
#if defined(GARDEN) || defined(CUT_LAYER)
    if(throughWater&&world.y<.002)discard;
#endif
    int k=int(id.x+.5);
    vec3 c=pigment;
    vec3 n=normalize(normalW);
#ifndef GARDEN
#ifdef CUT_LAYER
    if(detailField<0.)discard;
#endif
    bool studio=dot(tangentW.xyz,tangentW.xyz)>.5;
    // A tiny chamfer can cover a sample and miss the pixel centre.
    // Extrapolating pigment there can produce a bright single-pixel
    // flash. Recover it on the triangle without moving the UV gradients.
    if(studio&&id.y>=501.&&id.y<=541.&&coveredPosition.w>1.e-6){
        if(k==9&&id.y==517.)n=normalize(coveredDetail);
        else c=coveredDetail/coveredPosition.w;
    }
    vec3 faceColor=c;
    int layer=studio?finishIndex(k):-1;
    int stock=studio?bayLayer(int(id.y+.5)):-1;
    if(stock>=0)layer=stock;
    vec4 surfaceData=vec4(.5,.5,.7,.5);
#endif
    vec3 v=eye-world;
    float distanceToEye=max(.001,length(v));
    v/=distanceToEye;
    bool spray=k>=33&&k<=42;
    bool feather=k==38&&tex.x>=2.&&tex.x<3.;
    float overlap=0.;
    float openTip=0.;
    float clearLeaf=0.;
    bool thin=k==24||k==22||(k>=33&&k!=46&&k!=50&&k!=53&&k!=56&&k!=57)||(k==46&&id.y>.32);
    float back=dot(v,n);
#ifndef GARDEN
    // On these small, outward-wound clay overlaps the pixel centre can
    // fall beyond the visible arc of the smoothed cap. Use the actual
    // side of the covered triangle. The mirror projection reverses winding.
    if(studio&&k==7&&id.y==542.){
        if(gl_FrontFacing==throughWater)n=-n;
    }else
#endif
    if(back<0.&&!spray)n=-n;
    vec3 nearTea=world-teaCentre;
    bool onTray=dot(nearTea,nearTea)<.156;
    float moisture=climate.w;
    float top=sat(n.y);
    float reflection=0.,radiance=0.,gloss=.025;
    vec3 metalLight=vec3(0);
    float cover=0.,footOcclusion=1.;
    float emissive=0.;
    float textureNear=1.-smoothstep(39.,116.,distanceToEye);
    vec2 q=surfaceCoord(world,n);
#ifdef GARDEN
    plantFragment(c,tex,id.x,id.y,world,objectInfo.xy);
    if(feather){
        // Orient each spray with the actual bent blades from the sixteen
        // Blender branch samples. Coverage has its own fitted mip chain.
        // These four linear channels use the original area average, so
        // divide by their own coverage when recovering the projected data.
        vec2 coord=tex-vec2(2.,0.);
        vec2 dx=dFdx(coord),dy=dFdy(coord);
        float width=max(length(dx),length(dy));
        float detail=1.-smoothstep(.005,.034,width);
        float limit=min(1.,.017/max(width,1.e-7));
        vec2 clip=(floor(coord*4.)+clamp(fract(coord*4.),.036,.964))*.25;
        vec4 plate=textureGrad(boleMap,vec3(clip,4.),dx*limit,dy*limit);
        vec3 sampleN=plate.rgb/max(.034,plate.a);
        float visible=detail*smoothstep(.036,.261,plate.a);
        vec3 t=barkAxis.xyz-n*dot(n,barkAxis.xyz);
        t*=inversesqrt(max(dot(t,t),1.e-7));
        vec3 b=sign(barkAxis.w)*cross(n,t);
        vec2 xy=(sampleN.rg*2.-1.)*(.902*visible);
        n=normalize(n*sqrt(max(.076,1.-dot(xy,xy)))+t*xy.x+b*xy.y);
        overlap=sampleN.b*visible;
        vec2 sprig=fract(coord*4.);
        float perimeter=1.-smoothstep(.29,.861,plate.a);
        float terminal=smoothstep(.571,.949,sprig.y);
        openTip=visible*(.27+.56*perimeter+.17*terminal)*(1.-overlap);
        clearLeaf=visible*(1.-smoothstep(.0021,.0125,width));
        c*=vec3(1.)-vec3(.264,.241,.191)*overlap;
        // Dense interior leaves receive less lateral light even when
        // their parent points skyward. Keep the warm cut at the free edge.
        c*=1.+visible*(.106*openTip-.057);
    }
    if(k==56){
        // Embedded 2.35 m scan. Its UV islands and surface normals share
        // the metre survey used for the base grid. The vertex channels
        // hold exposed soil, capillary moisture and the surveyed bank mix.
        vec4 loam=texture(boleMap,vec3(tex,1.));
        vec4 slope=texture(boleMap,vec3(tex,2.));
        vec3 t=barkAxis.xyz-n*dot(n,barkAxis.xyz);
        t*=inversesqrt(max(dot(t,t),1.e-7));
        vec3 b=sign(barkAxis.w)*cross(n,t);
        vec2 rel=tex*6.38+vec2(.345,.124);
        vec4 dustLo=texture(boleMap,vec3(rel,2.));
        float fresh=1.-smoothstep(.0,.27,c.g);
        float bankInk=clamp(c.r+(.362*(loam.a-.5)+.471*(dustLo.g-.5))*min(1.,c.r*3.7),0.,1.);
        float mossy=smoothstep(.031,.627,loam.g-loam.r+.284*dustLo.x);
        float broad=sin(world.x*.018+world.z*.012)*sin(world.z*.027-world.x*.011);
        float small=sin(world.x*.34-world.z*.14)*sin(world.z*.46+world.x*.21);
        vec3 border=mix(vec3(.32,.406,.196),vec3(.345,.31,.22),c.b)*(1.+.033*small+.061*broad);
        vec3 tuftNormal=n;
        gardenTurf(border,tuftNormal,q,textureNear);
        vec3 soil=loam.rgb*vec3(1.48,1.496,1.375);
        soil=mix(soil,soil*vec3(.782,.999,.658),mossy*.412);
        vec2 xy=(2.*slope.xy-1.)*.679+(dustLo.rg-.5)*.369;
        n=normalize(mix(tuftNormal,normalize(n+t*xy.x+b*xy.y),bankInk));
        gloss=.021+(.114+.093*c.g)*(1.-slope.a);
        c=mix(border,soil*(.89+.104*fresh),bankInk);
    }else if(k==57){
        if(id.y>=2.){
            // Chisel-finished edging. The joints are separate bevelled
            // blocks, and each face has a metric patch of the stone grain.
            vec4 chip=texture(paper,tex*3.13);
            vec4 pits=texture(paper,tex*16.7+id.y);
            float patina=texture(dust,tex*1.28).g;
            float edge=smoothstep(.623,.814,patina+.063*chip.g);
            c*=vec3(.791+.264*chip.r+.174*pits.g-.049*edge);
            c*=mix(vec3(1.),vec3(.945,.973,.895),edge);
            n=normalize(n+(chip.rga-.5)*.126+(pits.grb-.5)*.063);
            gloss=.041+.069*moisture+.073*(pits.g-.5);
        }else{
            vec3 fleck=texture(moss,tex*.71).rgb;
            c*=.663+.656*fleck.g;
            gloss=.026+.069*moisture;
        }
    }else if(k==58){
        c*=.933+.066*tex.x;
        gloss=.021;
    }else if(k==59||k==60){
        float spine=1.-smoothstep(.014,.143,abs(tex.y-.5));
        float details=1.-smoothstep(.043,.399,fwidth(tex.y));
        c*=1.+details*(.129*spine-.078*tex.x);
        gloss=.058;
    }
    if(k==32&&id.y>=2.&&id.y<4.){
        // U follows the stem. V wraps the bole with three 960 mm repeats.
        // The scan is vertical, so (dU,dV) = (green,-red) after rotation.
        vec3 t=barkAxis.xyz-n*dot(n,barkAxis.xyz);
        t*=inversesqrt(max(dot(t,t),1.e-7));
        vec3 b=sign(barkAxis.w)*cross(n,t);
        vec2 meridian=vec2(-tex.y,tex.x);
        vec2 stepUV=fwidth(tex);
        float size=max(stepUV.x,stepUV.y);
        vec2 xy;
        if(id.y<3.){
            vec2 st=tex/vec2(1.75,.96);
            vec4 ridges=texture(boleMap,vec3(st,0.));
            float fade=1.-smoothstep(.016,.175,length(fwidth(st)));
            vec4 splinter=texture(boleMap,vec3(meridian/vec2(.96,1.64),3.));
            vec4 fibre=texture(boleMap,vec3(meridian/vec2(.32,.517)+.371,3.));
            float readable=1.-smoothstep(.004,.037,size);
            float closeSight=1.-smoothstep(.0012,.011,size);
            float skin=(splinter.a-.5)*readable;
            float hair=(fibre.a-.5)*closeSight;
            float hue=skin+.44*hair;
            float value=1.+1.16*(ridges.a-.5)+1.62*skin+.892*hair;
            xy=(ridges.rg*2.-1.)*.671*fade;
            xy+=vec2(1.,-1.)*((splinter.gr-.5)*1.61*readable+(fibre.gr-.5)*.819*closeSight);
            c*=pow(clamp(value,.13,2.24),1./2.18);
            c*=vec3(1.-.041*hue,1.+.164*hue,1.+.214*hue);
            float rough=ridges.b*.746+.254*splinter.b-.152*hue;
            gloss=.013+.296*(1.-rough)*(1.-rough);
        }else{
            // Young wood is smoother. Offset the fibre by shoot radius.
            // Keep a thin pitted skin and broken rows of lenticels, with
            // about a half millimetre diameter on an 8 mm shoot.
            float radius=id.y-3.;
            vec2 uv=meridian*1.619+radius*vec2(4.31,27.1);
            vec4 tissue=texture(boleMap,vec3(uv/vec2(.094,.197),3.));
            vec4 striae=texture(boleMap,vec3(uv/vec2(.152,.428)+.631,3.));
            vec2 st=uv*vec2(389.,136.);
            vec2 grid=floor(st);
            vec3 seed=fract(vec3(grid,grid.x+grid.y)*vec3(.1311,.1337,.1769));
            seed+=dot(seed,seed.zxy+31.73);
            seed=fract((seed.xyx+seed.yzx)*seed.yxz);
            vec2 ray=(fract(st)-(.25+.5*seed.xy))*vec2(.79,1.41);
            float freckle=1.-smoothstep(.057,.173,length(ray));
            float haze=1.-smoothstep(.00011,.00069,size);
            float fleck=freckle*haze*smoothstep(.354,.779,seed.z);
            float nearEye=1.-smoothstep(.00077,.0047,size);
            float fork=(striae.a-.5)*1.06+(tissue.a-.5)*.883;
            c*=mix(vec3(1.),vec3(1.082+.049*fork,.968+.097*fork,.908+.118*fork),nearEye);
            c*=1.+nearEye*fork*.817;
            c=mix(c,c*vec3(1.56,1.75,1.922),fleck);
            xy=vec2(1.,-1.)*((tissue.gr-.5)*.748+(striae.gr-.5)*.661)*nearEye;
            gloss=.057+.055*fork+.061*moisture-.036*fleck;
        }
        xy*=inversesqrt(max(1.,1.37*dot(xy,xy)));
        n=normalize(n*sqrt(max(.01,1.-dot(xy,xy)))+t*xy.x+b*xy.y);
    }
    if(k==49&&objectInfo.w>=65.){
        vec2 blade=tex-.5;
        float core=abs(blade.y+.056*blade.x*blade.x);
        float width=max(.008,fwidth(core));
        float midrib=1.-smoothstep(.006,.006+width,core);
        float fine=1.-smoothstep(.026,.086,width);
        float veins=1.-smoothstep(.018,.183,abs(fract(blade.x*7.-core*5.+.5)-.5));
        c*=1.+fine*(.477*midrib+.178*veins);
        gloss=.064;
    }
    if(k==43||k==45||k==51)gloss=.18;
    if(k==43&&id.y>=5.&&id.y<8.){
        float under=1.-smoothstep(-.068,.116,back);
        float age=fract(id.y);
        float tissue=smoothstep(.063,.132,tex.x);
        gloss=mix(.046,mix(id.y>=7.?.24:id.y<6.?.196:.104,.066,under),tissue);
        c=mix(c,c*vec3(1.064,1.109,1.136)+vec3(.021,.032,.024),tissue*under);
        // Roll a minute highlight across the wax without sliding the veins.
        float detail=1.-smoothstep(.04,.169,fwidth(tex.y));
        vec3 curl=vec3(cos(32.*tex.x+13.*age),sin(15.*tex.y+age),sin(41.*tex.x-15.*tex.y));
        n=normalize(n+curl*(.037*tissue*detail));
    }
    if(k==43&&id.y>=4.&&id.y<5.){
        // Paired stomatal strips beside the rib are lighter on the lower
        // face. Do not brighten the slim, leaf-bearing axis with them.
        float under=1.-smoothstep(-.13,.21,back);
        float axis=abs(tex.y-.5);
        float bands=smoothstep(.033,.124,axis)*(1.-smoothstep(.284,.41,axis));
        float readable=1.-smoothstep(.053,.348,fwidth(tex.y));
        float skin=step(.003,tex.y);
        // Patches of senescence follow neighbouring leaves on a short shoot.
        // Keep the phase in undeformed coordinates, including in the mirror.
        float age=fract(id.y*31.674);
        float patch=.5+.5*sin(dot(coat,vec3(133.,-167.,101.))+age*17.);
        float veins=1.-smoothstep(.013,.053+.28*fwidth(tex.y),axis);
        float tone=season.z*(.4+.6*patch);
        float copper=smoothstep(.337,.962,age*.481+patch*.763+.21*tex.x);
        float fade=smoothstep(.695,1.,tex.x+.085*patch);
        float crease=(1.-smoothstep(.268,.452,axis))*readable;
        vec3 colour=mix(vec3(.953,.923,.947),vec3(.972,1.054,1.117),copper);
        colour*=mix(vec3(1.),vec3(.869,.774,.724),fade*tone);
        colour*=mix(vec3(1.),vec3(.946,.982,1.094),season.z*(1.-copper));
        c*=mix(vec3(.898,.874,.823),colour,skin);
        c*=mix(vec3(1.),vec3(1.018,1.072,1.144),under*skin*(.371+.629*bands*readable));
        c*=1.-.085*skin*(1.-crease)*readable;
        // Denser reddish midrib, translucent pale stomatal strips below.
        float ridge=veins*readable*(1.-.81*fade)*skin;
        c=mix(c,c*mix(vec3(.863,.837,.783),vec3(.95,1.071,1.095),under),ridge);
        gloss=mix(.021,.063+.071*moisture,skin*(1.-.592*under))*(1.-.67*ridge);
        // The section of a dry needle rolls across the rib and the two
        // margins. Recover +V from the deformed leaf, even on the back.
        vec2 du=dFdx(tex),dv=dFdy(tex);
        vec3 across=du.x*dFdy(world)-dv.x*dFdx(world);
        across*=sign(du.x*dv.y-du.y*dv.x)*sign(back);
        across-=dot(n,across)*n;
        across*=inversesqrt(max(1.e-17,dot(across,across)));
        float roll=(.163+.19*age)*smoothstep(.23,.467,axis);
        float lip=.157*(1.-smoothstep(.009,.148,axis));
        float curl=(roll+lip)*smoothstep(.059,.267,tex.x)*(1.-.688*fade);
        n=normalize(n+readable*skin*across*curl*clamp((tex.y-.5)*21.,-1.,1.));
        // Tightly streaked tissue along the blade, with patches of
        // oxidised pigment on the oldest tips. Sample in the rest pose.
        float rolloff=1.-smoothstep(.029,.135,fwidth(tex.y));
        vec2 sprayUV=vec2(coat.x-.631*coat.y,coat.z+.517*coat.y);
        vec2 grainUV=vec2(coat.y-.482*coat.x+.284*coat.z,coat.x+.437*coat.y-.29*coat.z);
        vec2 pores=texture(paper,grainUV*.794).rg-.5;
        // Fine mottling of the dry lamina, filtered to the width of a
        // fresh blade. One texel covers about .20 mm along a full leaf.
        vec2 st=tex*vec2(.112,.026)+vec2(.619*age,.738*age)+sprayUV*2.763;
        vec2 stipple=texture(paper,st).rg-.5;
        float cells=texture(paper,st*.319).g-.5;
        float tint=texture(paper,sprayUV*.182).g-.5;
        float run=sin(dot(coat,vec3(438.,741.,-515.))+6.35*age+2.67*tint);
        float crush=smoothstep(.413,.974,age*.535+.621*patch+.37*tex.x+
                                   .185*run+.716*pores.x+.301*cells+.22*stipple.g);
        float gap=sin(37.25*tex.y+.82*run+.631*tex.x+.317*pores.y);
        float flake=rolloff*(.084*pores.y+.021*gap+.103*stipple.g+.139*stipple.r+.121*cells);
        float chip=smoothstep(.26,.495,axis)*(.421+.579*fade);
        float dry=season.z*(1.-.346*under);
        float flecks=rolloff*smoothstep(.238,.416,stipple.g+.319*cells)*crush*mix(.21,1.,chip);
        vec3 fleck=mix(vec3(1.027,1.13,1.149),vec3(.882,.814,.657),crush);
        fleck*=1.+.328*tint+.045*run-.111*chip*crush-.231*flecks;
        c*=mix(vec3(1.),fleck,dry*skin*readable);
        c*=1.+skin*flake;
        gloss*=1.+1.14*skin*readable*(1.-crush*.592);

    }
    if(k==46&&id.y>.32&&id.y<.5)gloss=mix(.046,.09,moisture);
    if(k==44){
        // A waxy upper face, paler vein network on the underside. Keep
        // the backlighting, but do not turn every drooping rim to white.
        float underside=1.-smoothstep(-.087,.149,back);
        c*=mix(vec3(1.),vec3(1.146,1.107,.967),underside);
        gloss=mix(.156+.069*climate.x,.063,underside);
    }
    if(spray||k==53)gloss=.006;
#else
    if(k==21){
        int name=int(id.y+.5);
        float mark=lettering(name);
        c=mix(c,china(name),mark);
        if((name>16&&name!=24&&name!=26&&name<=28)||name==35){radiance=mark*.091;gloss=.26*mark;}
    }else if(k==22){
        gloss=.075;c*=.82+.18*smoothstep(0.,.13,world.y);
        if(id.y<3.&&distanceToEye<11.){
            vec2 q=tex-vec2(.5);
            float side=q.y-.033*sin(tex.x*3.14)*(tex.x-.36);
            float centre=abs(side);
            // Tapered midrib and pairs of fine ascending lateral veins on
            // lanceolate blades. Petals instead curl around a radial fan.
            float run=q.x-.60*centre-.9*centre*centre;
            if(id.y==0.)run=atan(q.y,q.x+.478)*.9;
            if(id.y==1.)run=atan(q.y,q.x+.237)*.237;
            float a=abs(fract(run*8.6+.055*sin(q.x*42.+q.y*17.))-.5);
            float w=max(.024,fwidth(run)*8.);
            float rib=1.-smoothstep(.009,.009+max(.004,fwidth(side)),centre);
            float pair=(1.-smoothstep(.009,.009+w,a))*min(1.,.044/w);
            float coverage=1.-smoothstep(.074,id.y==1.?.47:.195,centre);
            float tissue=.81+.26*ink(tex*31.)+.17*ink(tex*79.);
            c*=mix(1.,tissue+coverage*(pair*.33+rib*.19),1.-smoothstep(3.5,11.,distanceToEye));
        }
    }else if(k==25){
        float slot=mod(id.y,10.);
        gloss=slot==3.?.062:.009;
        if(slot==6.||slot==7.||slot==5.){
            float thread=.897+.159*ink(coat.xy*1.36+coat.z*.377);
            c*=mix(1.,thread,1.-smoothstep(1.,6.,distanceToEye));
        }
        if(id.y==24.||id.y==44.)thin=true;
    }else if(k==27){
        bool bright=max(c.x,max(c.y,c.z))>.49;
        reflection=bright?.116:.025;
        gloss=bright?.361:.091;
        if(abs(coat.z)<1.11&&coat.y>1.161&&coat.y<2.44&&abs(coat.x)<3.89)
            emissive=(.286+.174*c.y)*night;
    }else if(k==28){
        reflection=.298;
        gloss=.64;
    }else if(k==23){
        c=tabby(c,coat,id.y,tex);
        if(id.y==5.){gloss=.462;reflection=.091;radiance=.109;}
        if(id.y==6.)radiance=1.467;
        if(id.y==9.)gloss=.084;
    }else if(k==17){
        c=carp(c,tex,objectInfo.z,n,gloss);
    }else if(k==19&&id.y==11.){
        // Linen over bowed bamboo. Irregular weft and spaced bindings
        // stay in local coordinates on the rolling boat.
        vec2 plane=vec2(coat.x,coat.z+.44*coat.y);
        float thread=ink(plane*vec2(.348,1.961));
        float reed=ink(plane*vec2(3.95,.217));
        float beam=(plane.x+1.757)/1.18466667;
        float rib=1.-smoothstep(.006,.019,abs(fract(beam+.5)-.5));
        c*=.873+.134*thread+.158*reed-.129*rib;
        c*=mix(vec3(1.),vec3(.811,.87,1.024),sat(objectInfo.z*.238));
        gloss=.045;thin=true;
    }else if(k==19&&studio&&objectInfo.w>1.5){
        // Local brushwork and a historic tide line move with each boat.
        // The narrow, wet meniscus uses the current lake elevation instead.
        float age=objectInfo.x;
        float phase=objectInfo.z;
        vec2 plank=tex+vec2(phase*.221,age*.873);
        vec2 side=vec2(coat.x,coat.y)+vec2(phase,0.);
        float brush=ink(plank*vec2(.326,4.59));
        float oil=ink(plank*vec2(.186,.493)+.056*brush);
        float worn=smoothstep(.414,.73,.63*oil+.37*brush+.045*sin(phase+coat.x*5.));
        if(id.y==9.){
            layer=-1;
            float pitch=tex.x*82.3+23.*tex.y;
            float fade=1.-smoothstep(.16,.72,fwidth(pitch));
            float yarn=cos(pitch*6.283185)*fade;
            c*=.75+.246*brush+.082*yarn;
            n=normalize(n+.124*yarn*tangentW.xyz);
            gloss=.037;
        }else if(id.y==12.){
            layer=5;reflection=.235;gloss=.38;
        }else{
            float outer=id.y==6.?1.:0.;
            float rail=id.y==7.?1.:0.;
            float scale=mix(.393,1.,max(outer,rail));
            vec3 glaze=mix(vec3(.519,.626,.732),vec3(1.074,.804,.723),age);
            glaze=mix(glaze,vec3(.753,.739,.643),.42*worn);
            c*=mix(vec3(1.),glaze,scale);
            float rake=ink(side*vec2(.49,6.7)+.043*brush);
            float scar=smoothstep(.58,.737,.41*rake+.27*brush+.32*oil);
            float ooze=smoothstep(.45,.863,ink(plank*vec2(1.93,.53)+phase*.17));
            c*=.71+.252*brush+.17*(oil-.5)+.17*scar-.103*ooze;
            if(id.y==10.)c*=mix(vec3(.817,.851,.91),vec3(1.),.26+.74*age);
            if(id.y==6.||id.y==7.){
                float shine=smoothstep(.33,.64,oil)*worn;
                c=mix(c,vec3(.67,.444,.284),shine*(.13+.28*rail));
                float tide=objectInfo.y+.031*(ink(side*vec2(.49,3.4))-.5)+.019*(brush-.5);
                float band=coat.y-tide;
                float stain=1.-smoothstep(-.027,.044,band);
                float chalk=1.-smoothstep(.003,.019,abs(band));
                c*=mix(vec3(1.),vec3(.51,.589,.605),stain);
                c+=vec3(.274,.249,.172)*chalk*(.31+.71*worn);
                // Sun-bleached repairs interrupt only the upper strakes;
                // a lower, damp seam carries an uneven trace of duckweed.
                float repair=smoothstep(.415,.61,abs(sin(1.29*coat.x+phase)*sin(.96*phase)));
                float lacuna=smoothstep(.255,.412,coat.y)*max(0.,scar-.07)*repair;
                c=mix(c,vec3(.616,.468,.34),.72*lacuna);
                c=mix(c,vec3(.166,.183,.103),.63*stain*smoothstep(.466,.68,.31*oil+.69*rake));
                float wet=1.-smoothstep(.004,.04,world.y-.011*brush);
                reflection+=.214*rail*top+.17*wet;
                // The oil film on exposed strakes reflects the vaulted sky
                // at grazing angles. Fibres break the lobe into short runs.
                float ribbon=(.039+.173*rail)*(.419+.581*top);
                reflection+=ribbon*(.421+.59*oil+.734*moisture)*(.32+.68*night);
                gloss+=.137*ribbon;
                c*=1.-.25*wet;
            }
        }
    }else if(k==19&&id.y>=6.){
        // Tangential grain and weathered lacquer in hull coordinates.
        // The worn gunwale reflects more sky than the soaked planks.
        vec2 board=vec2(coat.x,.716*coat.y+.72*abs(coat.z));
        board.y+=.009*ink(board*.19)+.0028*sin(12.2*board.x);
        board+=vec2(objectInfo.z*.341,objectInfo.z*.052);
        float patch=ink(board*vec2(.133,.667));
        float grain=ink(board*vec2(.263,3.28));
        float wear=smoothstep(.51,.824,patch*.6+.4*grain);
        c*=.723+.133*sin(objectInfo.z)+.432*grain+.271*wear;
        c*=mix(vec3(.236,.271,.327),vec3(1.),smoothstep(-.018,.17,coat.y+.032*grain));
        c+=vec3(.204,.136,.056)*wear;
        c.g*=.923+.118*cos(objectInfo.z);
        float gun=id.y==7.?1.:0.;
        float hemp=id.y==9.?1.:0.;
        float lacquer=(.064+.076*wear+.23*gun)*(1.-hemp);
        reflection=lacquer*(.3+.7*top);
        gloss=.046+.89*lacquer;
    }else if(k==19&&id.y==1.){
        vec2 f=tex*vec2(8.,13.);
        vec2 w=fract(f)-.5;
        float petals=.31+.116*cos(5.*atan(w.y,w.x));
        float ink=1.-smoothstep(petals-.04,petals+.02,length(w));
        c=mix(c,vec3(.729,.84,.82),ink*.9);
    }else if(k==1){
        gardenTurf(c,n,q,textureNear);
    }else if(k<=4||k==15||k==8){
        if(!studio){
        float s=k==8?.063:k==2?.219:.41;
        vec3 grit=texture(dust,q*s).rgb;
        float patina=.69+.54*ink(q*.044);
        c*=mix(1.,patina,textureNear);
        c*=mix(vec3(1.),(.719+.69*grit),textureNear);
        if(k==4||k==2){
            float age=smoothstep(.47,.68,ink(q*.146));
            c=mix(c,vec3(.327,.357,.236)*(.51+texture(moss,q*.546).y),
                  .36*age*(1.-smoothstep(.14,2.56,world.y)));
        }
        }
        if(k==15&&id.y==241.&&!studio){
            // Fine lamination follows the watercourse. Moss grows into
            // crevices above the persistent stain of capillary moisture.
            vec2 rock=vec2(world.x+.689*world.z,world.y);
            vec4 grain=texture(paper,rock*vec2(.281,.927)+.186*tex);
            float band=ink(world.xz*.079+world.y*.162);
            float stain=1.-smoothstep(.057,.21+.188*band,world.y+.067*grain.b);
            float cleft=.575*grain.r+.425*texture(moss,q*1.873).r;
            float living=smoothstep(.51,.76,cleft+.739*(band-.51)+.059*n.y);
            c*=.874+.313*cleft+.29*(grain.g-.475);
            c=mix(c,vec3(.266,.305,.114)*(.681+.637*grain.b),living*(1.-.846*stain));
            c*=mix(vec3(1.),vec3(.492,.557,.618),stain);
            float wetness=max(stain,moisture);
            gloss=.042+.219*wetness;
            reflection+=.119*wetness;
            n=normalize(n+textureNear*.163*(grain.gba-.5));
        }
        if(k==3&&id.y<64.&&textureNear>.01&&!studio){
            bool aligned=id.y<=-31.;
            vec2 loc=aligned?tex:q;
            vec2 dims=aligned?vec2(.803,.527):vec2(.843,.453);
            vec2 tiles=loc/dims;
            vec2 aa=fwidth(loc);
            vec2 offset=vec2(mod(floor(tiles.y),2.)*.5,0.);
            vec2 stone=floor(tiles+offset);
            vec2 local=(fract(tiles+offset)-.5)*dims;
            vec2 edge=.5*dims-abs(local);
            float px=max(.00025,min(.206,min(aa.x,aa.y)));
            float chip=ink(q*1.014);
            float line=min(edge.x,edge.y)+.012*(chip-.55);
            float joint=1.-smoothstep(.003-px*.57,.006+px*.57,line);
            float shoulder=1.-smoothstep(.003,.042+px*.53,line);
            float seams=1.-smoothstep(.019,.162,max(aa.x,aa.y));
            float wear=aligned?smoothstep(1.39,2.85,abs(loc.x)):0.;
            float randomStone=rand2d(stone);
            vec3 tint=mix(vec3(.924,.939,.963),vec3(1.112,1.063,1.017),randomStone);
            vec4 grit2=texture(paper,q*1.181);
            float patch=texture(dust,(q.yx+vec2(110.,44.))*.147,-.491).g;
            float cool=ink(q*.107);
            vec3 stoneColor=c*tint*(.661+.363*patch+.211*grit2.r);
            stoneColor*=vec3(.759+.343*cool,.885+.154*cool,1.028);
            float dirt=wear*smoothstep(.313,.682,.706*cool+.294*chip);
            stoneColor*=1.-.229*dirt;
            float slope=sign(edge.x<edge.y?local.x:local.y);
            stoneColor*=1.+seams*(.108*shoulder*slope-.424*joint);
            stoneColor*=.941+.153*chip;
            if(id.y==-33.&&tex.y> -1.&&tex.y<43.21){
                vec3 jointColor=vec3(.267,.276,.298)*(.798+.395*chip);
                c=mix(jointColor,c*vec3(.881,.909,.999),smoothstep(38.,83.,distanceToEye));
            }else c=mix(c,stoneColor,textureNear);
            n=normalize(n+vec3(grit2.b-.5,0.,grit2.a-.5)*(.147*textureNear));
        }
        if(k==0&&world.y<0.)c*=.81;
        gloss=k==4?.046:.022;
        if(k==4&&id.y== -235.){
            // Mineral veil, capillary rise and fine vertical run-off at
            // the foot of the actual bridge, including both cutwaters.
            vec4 quarry=texture(paper,q*.684);
            float run=ink(q*vec2(.774,.057));
            float vein=ink(q*vec2(.191,.041));
            float pits=texture(moss,q*1.683).r;
            float stain=smoothstep(.522,.847,.61*run+.31*vein+.08*pits);
            float spray=1.-smoothstep(.109,.739,world.y-.214*stain-.14*quarry.g);
            c*=.758+.187*quarry.g+.294*pits+.163*vein;
            c*=1.-stain*(.22+.26*spray);
            c=mix(c,c*vec3(.282,.327,.29),spray);
            gloss+=.086*spray;
            n=normalize(n+(quarry.bag-vec3(.5))*.116*(1.-smoothstep(8.,37.,distanceToEye)));
        }
        if(k==4&&!studio&&(id.y==61.||id.y==62.)){
            vec4 quarry=texture(paper,world.xz*1.472);
            float fine=texture(moss,world.xz*1.938).r;
            float groove=ink(world.xz*vec2(.656,.986));
            c*=vec3(.937,.946,1.055)*(.684+.217*groove+.301*quarry.r+.198*fine);
            n=normalize(n+vec3(quarry.b-.5,0.,quarry.a-.5)*.247);
            gloss=.062;
        }
        if(k==4&&id.y==60.){
            float wetEdge=ink(tex*vec2(2.13,.078));
            float stain=ink(tex*vec2(.938,.27)+vec2(.43,.032));
            float run=smoothstep(.39,.743,.46*wetEdge+.54*stain);
            c*=vec3(.956+.123*run,.943+.178*run,.901+.182*run);
            c*=.768+.23*smoothstep(.148,1.21,world.y-.51*run+.181*stain);
        }
        if(k==4&&!studio&&(id.y==58.||id.y==59.)){
            // The four edges of each restored ashlar and each wedge in
            // the arch ring are mesh seams. Integrate the narrow mortar
            // shadow over the projected width, including telephoto views.
            vec2 f=id.y==58.?vec2(.963,.324):vec2(.468,.417);
            vec2 st=clamp(tex,0.,1.);
            vec2 cell=(min(st,1.-st))*f;
            vec2 unit=fwidth(tex)*f;
            vec2 grain=vec2(world.x+.394*world.z,world.y+world.z*.041);
            vec2 cut=st*f;
            float seed=pigment.r+.19*pigment.g+.26*pigment.b;
            // Return part of the vertex edge darkening before deriving
            // a grain phase. Derivatives never cross a slice boundary.
            if(id.y==58.)seed/=.91+.09*st.y;
            vec2 plane=cut+vec2(seed,seed*1.619)*21.39;
            vec4 coarse=texture(paper,plane*vec2(.469,.729));
            vec4 dots=texture(paper,plane*vec2(2.291,2.262));
            float wear=.61*coarse.g+.39*dots.r;
            float chip=.009*(coarse.r-.48)+.008*(dots.r-.47);
            float side=cell.x<cell.y?1.:0.;
            float d=min(cell.x,cell.y)+chip;
            float px=clamp(mix(unit.y,unit.x,side),.001,.56);
            float groove=(1.-smoothstep(.004-.59*px,.011+.59*px,d))*sat(.039/px);
            float shoulder=(1.-smoothstep(.009,.031+.44*px,d))*sat(.123/px);
            float rise=mix(st.y-.5,.63*(.5-st.x),side);
            float eroded=.89+.177*smoothstep(.293,.681,wear);
            float scrape=smoothstep(.389,.683,coarse.r+.131*(dots.g-.43));
            float vein=.214*(dots.r-.494)*(1.-smoothstep(.019,.202,px));
            vec3 loam=mix(vec3(.736,.693,.631),vec3(1.178,1.229,1.236),.453+.477*scrape);
            float gully=ink(grain*vec2(.319,.063));
            float run=.53*wear+.47*gully;
            float moss=(1.-smoothstep(.056,.286+.992*run,world.y))*smoothstep(.363,.68,run);
            c=mix(c*loam,vec3(.291,.267,.183)*(.64+.769*wear),moss);
            c*=eroded+vein+.164*rise*shoulder-.333*groove;
            c*=.69+.31*smoothstep(.024,.237,world.y+chip*4.);
            // Slight local changes in the face, with the stone's original
            // cut normal as the dominant lobe, including at the foot.
            vec3 ridge=vec3(-n.z,0.,n.x)*(dots.a-.5)+vec3(0.,dots.b-.5,0.);
            n=normalize(n+ridge*(.218*textureNear));
        }
        if(k==4&&id.y==46.&&textureNear>.002){
            // Weathered limestone on the three lanterns. Blend over smooth
            // normals to carry each vein across the neck and carved ribs.
            vec3 t=abs(n);t*=t;t/=max(.001,t.x+t.y+t.z);
            vec3 p=world*vec3(1.,.84,1.);
            vec2 a=p.zy,b=p.xz,d=p.xy;
            vec4 stain=texture(paper,a*.541)*t.x+texture(paper,b*.541)*t.y+texture(paper,d*.541)*t.z;
            vec4 mineral=texture(paper,a*2.47)*t.x+texture(paper,b*2.47)*t.y+texture(paper,d*2.47)*t.z;
            float trace=stain.r*.71+mineral.r*.29;
            float chalk=smoothstep(.513,.676,trace);
            float pit=1.-smoothstep(.284,.441,trace);
            float quarry=.822+.34*stain.g+.467*(mineral.r-.503);
            float line=smoothstep(.022,.171,p.y+.072*(stain.r-.5));
            float calcium=smoothstep(.079,.156,p.y+.16*(stain.g-.5))*(1.-line);
            float lichen=(1.-smoothstep(.14,.285,p.y+.13*(stain.g-.5)))*smoothstep(.368,.661,trace);
            c=mix(c,vec3(.271,.292,.125),lichen*.741)+vec3(.159,.146,.139)*calcium;
            vec3 crust=mix(vec3(.49,.55,.395),vec3(1.293,1.342,1.453),.486+.49*chalk-.462*pit);
            float chalkEdge=1.-smoothstep(.012,.077,world.y);
            vec3 worn=.908*mix(vec3(1.),crust*quarry,.735)*(.77+.23*line+.165*chalkEdge);
            c*=mix(vec3(.921),worn,textureNear);
            vec2 slope=.66*mineral.ba+.34*stain.ba-.5;
            vec3 rough=vec3(slope.x*(1.-t.x),slope.y*(1.-t.y),dot(slope,t.xy));
            n=normalize(n+rough*(.53*textureNear));
            gloss+=.112*textureNear*(1.-line);
            reflection+=.046*textureNear*(1.-line);
        }
        if(k==8&&id.y==211.){
            // White lime over the reading room is wall-washed from the
            // recessed lamp at its base. The timber frame interrupts it.
            float wash=(.62+.527*(1.-smoothstep(.088,.951,tex.y)));
            float lent=dot(world.xz-vec2(-342.56,-1039.71),vec2(.70710678))-.5;
            wash*=.227+1.511*exp(-.536*lent*lent);
            metalLight+=vec3(1.092,.724,.314)*wash*(night+.424*hours.y+.089*hours.w);
        }
        if(k==8 && id.y<=-2.){
            // Distant urban walls only. Integrate a periodic window mask
            // over the pixel footprint to avoid aliasing across the lake.
            float style=fract(-id.y);
            vec2 grid=tex/vec2(3.02+1.42*style,3.29+.58*fract(style*7.));
            vec2 span=max(fwidth(grid),vec2(.001));
            vec2 opening=vec2(.62+.18*style,.55);
            vec2 hi=grid+.5*(span+opening),lo=hi-span;
            vec2 duty=((floor(hi)-floor(lo))*opening+min(fract(hi),opening)-min(fract(lo),opening))/span;
            float pane=sat(duty.x*duty.y)*smoothstep(1.8,3.4,tex.y);
            float detail=1.-smoothstep(.47,1.19,max(span.x,span.y));
            float room=rand2d(floor(grid+.5)+style*41.);
            c*=mix(vec3(1.),vec3(.431,.511,.591)+.16*detail*room,pane);
            gloss+=.118*pane;
            reflection=.105*pane;
            // Apartment lights. A room, a row of shops and a whole
            // building have different variation scales. As a pixel spans
            // several rooms, keep their average energy instead of letting
            // one undersampled on/off decision pop during a pan.
            float building=rand2d(vec2(style,style*7.13)*57.8);
            float floorId=floor(grid.y+.5);
            float office=rand2d(vec2(floorId,style*61.));
            float block=rand2d(floor((grid+.5)/vec2(3.,2.))+style*17.);
            float bulk=mix(.039,.351,building);
            float row=mix(bulk,.55*bulk+.62*bulk*office+.123*smoothstep(.93,.99,office),
                          1.-smoothstep(.22,1.15,span.y));
            float local=mix(row,row*(.13+1.7*block),1.-smoothstep(.51,1.77,max(span.x,span.y)));
            float lamp=mix(local,smoothstep(1.-local-.066,1.-local+.066,room)*(.438+.766*office),detail);
            float cool=smoothstep(.57,.91,fract(6.14*style));
            vec3 temperature=mix(vec3(.967,.463,.167),vec3(.428,.803,1.),cool*.762);
            temperature*=mix(1.,.84+detail*.281*room,detail);
            float lobby=(1.-smoothstep(5.,11.4,tex.y))*(.073+.327*building);
            metalLight+=temperature*(night+.193*hours.y+.078*hours.w)*pane*(lamp+lobby)*1.77;
        }
    }else if(k==5||k==6||k==14||k==19){
        vec2 board=vec2(q.x+sin(q.y*1.51)*.018,q.y);
        float cut=ink(board*vec2(.72,.096));
        if(!studio)c*=1.+(cut-.5)*textureNear*(k==6?.29:.62);
        gloss=k==6?.114:.056;
        if(studio&&id.y==221.){
            float rubbed=.063*texture(paper,tex*vec2(.29,1.77)).g;
            c*=(vec3(.871,.924,.983)+rubbed)*mix(vec3(1.),vec3(.617,.697,.874),snow);
        }
    }else if(k==7){
        if(!studio)c*=.834+.331*ink(q*.116);
        gloss=.105;
        if(id.y==235.){
            float wet=ink(q*.983);
            gloss=.166+wet*.131;
            c*=vec3(.968,.998,1.017)*(.821+.411*wet);
            reflection=.071;
        }
        if(id.y==215.){
            float wash=(.044+2.847*tex.x*tex.x)*exp(-2.611*tex.y);
            float joint=abs(fract(10.*tex.y+.361)-.5);
            float scale=fwidth(tex.y)*10.;
            float tile=1.-.39*(1.-smoothstep(.063,.107,joint))*(1.-smoothstep(.07,.63,scale));
            metalLight+=vec3(.982,.695,.275)*wash*tile*(night+.354*hours.y+.174*hours.w);
        }
    }else if(k==9||k==10){
        gloss=k==9?.274:.523;
        c*=.858+.284*ink(q*.319);
        reflection=k==9?.115:.212;
        if(k==9&&(id.y==231.||id.y==233.)){
            vec2 a=mat2(.7071,.7071,-.7071,.7071)*world.xz*32.;
            vec2 d=abs(fract(a)-.5);
            float fade=1.-smoothstep(.26,.93,max(fwidth(a.x),fwidth(a.y)));
            float knurl=1.-smoothstep(.257,.342,d.x+1.42*d.y);
            c*=.926+fade*(knurl*.311-.051);
            gloss+=knurl*.19*fade;
        }
        if(k==9&&(id.y==2.||(id.y>=350.&&id.y<=358.))&&distance(world,bellCentre)<2.35)
            castBell(v,n,c,gloss,reflection,metalLight);
        if(id.y== -19.){
            float fiber=.5+.5*cos(44.*tex.x+world.y*321.);
            c*=vec3(.91,.873,.664)*(.496+.494*fiber);
        }
    }else if(k==11||k==12){
        float light=k==11?.86:1.46;
        if(k==12&&dot(nearTea,nearTea)<.77){
            float fiber=ink(q*vec2(.82,1.53));
            float stripes=.5+.5*cos(world.y*921.);
            light*=.774+.235*fiber+.084*stripes;
            c*=.81+.231*fiber;
        }
        emissive=light*(night*1.716+hours.y*.421+hours.w*.162+.009);
        if(k==12&&id.y==211.)emissive*=2.512;
        emissive*=.829+.154*sin(0.83*world.x+0.341*world.z)+.166*ink(world.xy*.241);
        if(k==12&&id.y==213.)emissive*=7.4;
        if(k==12&&id.y==218.)emissive*=.279;
        if(k==12&&id.y==246.)emissive=4.51*wickStrength(world.x);
        if(k==12&&(id.y==232.||id.y== -233.)){
            float on=smoothstep(.29,.93,night);
            c=mix(vec3(.074,.12,.143),c,on);
            emissive*=on*(id.y==232.?.43:.25);
            gloss=.46;
            reflection=.067;
        }
        if(k==11){
            reflection=.24;
            // 0..1 is the older lamp occupancy field. Indexed glazing
            // selects its own treatment and must never magnify that value.
            float occupied=id.y>0.&&id.y<=1.?.113+1.036*sqrt(id.y):1.;
            if(studio&&id.y==467.){
                // An unoccupied gable light and a dim curtained room. Panes
                // are physically recessed, so the shutters mask either side.
                vec2 offset=world.xz-vec2(-1350.74045,-904.08076);
                float along=dot(vec2(.220001,.9755),offset);
                vec3 refl=reflect(-v,n);
                float glancing=pow(1.-max(0.,dot(n,v)),4.);
                float fold=.752+.199*ink(vec2(along*2.312,.061*world.y));
                float floorWindow=smoothstep(2.3,2.57,world.y)*(1.-smoothstep(5.14,5.478,world.y));
                float lampPool=exp(-.87*abs(along-2.9))*floorWindow;
                occupied=.067+fold*(.31+.89*lampPool);
                c*=vec3(.84,.871,.813)+(.082+.16*glancing)*smoothstep(-.12,.69,refl.y);
                reflection=.163+.238*glancing;
                gloss=.464;
            }
            float lamp=.76+.245*sin(world.y*1.517+1.71)+.183*ink(q*.035);
            if(id.y==213.||id.y==214.){
                // Reading room. A row of recessed lights beyond alternating
                // paper and clear bays, in the frame of the east/west walls.
                vec2 a=world.xz-vec2(-342.56,-1039.71);
                float u=dot(a,vec2(.70710678))-.5;
                float d=dot(a,vec2(.70710678,-.70710678));
                float level=world.y-(id.y==213.?1.15:6.422);
                if(id.y==213.){
                    occupied=innerScreen(vec2(u,level),v,d,.719);
                }else{
                    float rib=abs(fract(u/.6719)-.5);
                    float pane=1.-smoothstep(.389,.479,rib);
                    float glow=.5+.5*cos(u*2.61+level*.45+d*.53);
                    occupied=(.12+.543*glow*glow+.773*(1.-smoothstep(.173,1.31,level)))*(.53+.47*pane);
                }
            }
            emissive*=occupied*lamp;
        }
    }else if(k==13||k==16||k==20){
        reflection=k==20?.284:.084;
        gloss=k==20?.62:.43;
        if(k==13&&id.y>=310.&&id.y<=316.){
            // Local metres from the potter's wheel. Keep glaze on the lip,
            // let the iron in the clay show through near the unglazed foot.
            float lap=ink(.784*tex+vec2(.18,.761));
            float pit=ink(7.3*tex+.097*lap);
            float drips=ink(tex*vec2(2.38,.43)+.073*lap);
            float stain=(1.-smoothstep(.022,.138+drips*.04,tex.y))*(.27+.33*lap);
            c*=1.018+.131*(lap-.5)+.102*(pit-.5)-stain;
            float bare=id.y==316.?1.:0.;
            gloss=mix(.716+.083*drips,.176,bare);
            reflection=mix(.161+.041*lap,.045,bare);
            if(distanceToEye<14.){
                vec3 side=normalize(tangentW.xyz);
                vec3 across=cross(n,side)*tangentW.w;
                float marks=sin(1266.*tex.y+2.7*lap)*.014;
                float close=1.-smoothstep(1.9,9.6,distanceToEye);
                n=normalize(n+close*(side*(.037*pit-.018)+across*(marks+.034*(drips-.5))));
            }
        }
        if(onTray){
            c=glaze(c,nearTea,k);
            reflection=id.y==3.?.21:.156;
            gloss=.76;
            if(k==13&&id.y==3.){
                vec2 m=cupLocal(teaPlane(nearTea)*1000.);
                float curvature=smoothstep(31.35,36.1,length(m));
                vec2 tilt=curvature*.013*m;
                n=normalize(n+vec3((tilt.x-tilt.y)*.7071,0.,(-tilt.x-tilt.y)*.7071));
                reflection=.283;gloss=.831;
            }
        }
    }
    bool handle=studio&&k==9&&id.y>=515.&&id.y<=517.;
    bool bayPiece=stock>=0&&(id.y<520.||id.y>527.);
    bool tablet=studio&&id.y>=528.&&id.y<=534.;
    if(tablet){
        if(k==9||k==10)c=faceColor;
        surfaceData=tabletFinish(int(id.y+.5),c,n,gloss,reflection);
    }else if(handle){
        surfaceData=handBrass(int(id.y+.5),c,n,gloss,reflection);
    }else if(bayPiece){
        surfaceData=bayFinish(stock,int(id.y+.5),tex,c,n,gloss,reflection);
    }else if(layer>=0){
        vec2 metric=tex;
        if(k==9&&id.y==2.)metric.x*=6.214;
        if(k==4&&(id.y==58.||id.y==59.))metric*=id.y==58.?vec2(.963,.324):vec2(.468,.417);
        // Hand dressed bridge posts and inscriptions use the same metric
        // stone UV with finer pores and a shallower tool finish.
        bool carvedRail=k==4&&id.y== -71.;
        vec3 dressed=n;
        surfaceData=reliefAt(layer,k,carvedRail?metric*1.9:metric,c,n,gloss,reflection);
        if(k==19&&objectInfo.w>1.5){
            if(id.y==7.)gloss+=.151*top;
            if(id.y==6.)gloss+=.174*(1.-smoothstep(.01,.058,world.y));
        }
        if(carvedRail)n=normalize(mix(dressed,n,.55));
    }
    if(studio&&k==9&&id.y>=471.&&id.y<=478.){
        // Powder coat, rubber, exposed pivots and blue glass on the
        // moving-head fixtures share geometry but not a metal response.
        float p=id.y;
        float fleck=ink(q*5.3+world.xz*.272);
        bool enamel=p==471.||p==472.||p==476.;
        if(enamel){
            float rub=smoothstep(.69,.868,fleck)*(.13+.18*max(n.y,0.));
            c=mix(c*vec3(1.008,1.133,1.14),vec3(.389,.445,.447),rub);
            reflection=.152+.102*rub;
            gloss=.32+.182*rub;
        }else if(p==473.){
            reflection=.044;gloss=.117;
        }else if(p==474.){
            reflection=.293;gloss=.638;
        }else if(p>=477.){
            reflection=.28;gloss=.741;
        }
    }
    if(studio&&k==7&&id.y>=453.&&id.y<=455.){
        c*=vec3(.872,.918,.934);
        float join=smoothstep(.52,.844,ink(world.xz*.137+.02*world.y));
        c*=1.-join*.154;
    }
    if(studio&&k==8&&id.y==462.){
        vec2 a=world.xz-vec2(-1350.74045,-904.08076);
        float along=dot(a,vec2(.22,.9755));
        float t=ink(vec2(along*1.62,world.y*.177));
        float dark=smoothstep(.48,.815,t);
        float run=1.-smoothstep(.01,.31,min(abs(along+4.84),abs(along-4.56)));
        float low=1.-smoothstep(1.44,2.62,world.y);
        c*=1.-(.16+.21*dark)*(.41*run+.91*low);
    }
    if(studio&&id.y>=441.&&id.y<=444.&&distanceToEye<52.){
        // Water settles in the inset edges. Marks in exposed risers run
        // downhill and the tread centres are worn a little smoother.
        float shortRange=1.-smoothstep(25.,52.,distanceToEye);
        vec2 a=world.xz-vec2(-792.946,2472.598);
        vec2 off=vec2(dot(a,vec2(.64433,-.76475)),dot(a,vec2(.76475,.64433)))+vec2(3.906,.29);
        float gutter=1.-smoothstep(.06,.183,abs(abs(off.y)-1.158));
        gutter*=smoothstep(-.39,-.08,off.x)*(1.-smoothstep(1.25,1.46,off.x));
        float outfall=1.-smoothstep(.045,.51,length(vec2(off.x+.146,abs(off.y)-1.158)));
        float flutes=ink(vec2(.752*off.x+.651*off.y,.028*world.y)*1.971);
        float grit=ink(world.xz*1.46+.656*world.y);
        float wet=clamp(.69*gutter+.91*outfall+.32*flutes+.29*grit-.26,0.,1.);
        if(id.y==442.){
            float wear=clamp(.37+.59*grit-.37*flutes,0.,1.)*top;
            c*=.812+.08*flutes+.092*grit;
            gloss+=wear*.075*shortRange;
            n=normalize(mix(n,normalize(normalW),wear*.23*shortRange));
        }else if(id.y==443.){
            c*=vec3(.71,.756,.67)*(.764+.53*grit);
        }else{
            float stain=wet*(.47+.34*moisture);
            c*=mix(vec3(.92+.14*grit),vec3(.46,.586,.373),stain);
            gloss+=.18*wet;
        }
    }
    if(dot(nearTea,nearTea)<.98&&abs(nearTea.y)<.21)
        footOcclusion=teaWork(c,gloss,nearTea,n,k);
#endif
    // Project the shadow from a covered point. In particular a cap tile
    // can graze a sample while its centre extrapolates outside the eave.
    // Keep world and the UV gradients centred for material filtering.
    vec3 receiver=world;
#ifndef GARDEN
    // The pass eye is also the local origin in the lake reflection.
    if(studio&&id.y>=501.&&id.y<=541.&&coveredPosition.w>1.e-6)
        receiver=eye+coveredPosition.xyz/coveredPosition.w;
#endif
    float exposed=1.,film=0.;
    vec3 track=vec3(0.);
#ifndef GARDEN
    bool paving=(k<=5||k==8||k==14)&&top>.39;
    if(paving&&distanceToEye<16.){
        vec2 nearUV=(world.xz-walkTile.xy)*walkTile.z+.5;
        vec4 a=textureLod(groundShade,vec3(nearUV,1.),0.);
        float threshold=abs(world.y-a.x/max(a.w,.0001));
        float shadow=a.w*(1.-smoothstep(.078,.214,threshold));
        footOcclusion*=1.-.756*shadow*(1.-smoothstep(8.7,11.83,distanceToEye));
    }
    float groundPixel=max(length(dFdx(world.xz)),length(dFdy(world.xz)));
    if(hasTrail&&paving&&distanceToEye<5.4){
        vec2 uv=(world.xz-heelTile.xy)*heelTile.z+.5;
        ivec2 dims=textureSize(groundShade,0).xy;
        ivec2 xy=clamp(ivec2(uv*vec2(dims)),ivec2(0),dims-1);
        vec4 stamp=texelFetch(groundShade,ivec3(xy,2),0);
        if(abs(stamp.y)>.5)
            track=stampAt(stamp,groundPixel,n)*(1.-smoothstep(4.4,5.31,distanceToEye));
    }

#endif
    if((moisture>.003||snow>.003)&&k!=17&&k!=18&&k!=23&&k!=24&&k!=26&&(k!=25||id.y==24.)){
        exposed=1.-rainCover(world);
        moisture*=exposed;
        float wet=moisture*(.271+.729*top);
        float absorb=k==0||k==1||k==56?.336:(k==3||k==4||k==7||k==57?.259:k==5||k==14?.195:.083);
        c*=1.-absorb*wet;
        float puddle=0.;
        if(k==3||k==4){
            float pool=ink(world.xz*.135);
            puddle=wet*smoothstep(.462,.653,pool)*smoothstep(.912,.994,top);
        }
        if((k==3||k==4)&&top>.90&&!study&&!chart){
            // Unused radiance alpha stores the local film fraction in the
            // opaque resolve only. Selection has its own RG attachment.
            float smoothStone=ink(world.xz*.537);
            film=(wet*.267+puddle*.733)*smoothstep(.90,.99,top)*(.57+.63*smoothStone);
        }
        float slick=track.y*exposed*min(1.,wet*2.11);
        c*=1.-.226*slick;
        film*=1.-.631*slick;
        reflection+=wet*(.062+.314*puddle)+.043*slick;
        gloss+=wet*.251;
        if(climate.x>.001&&distanceToEye<25.){
            float catchment=top>.5?1.:0.;
            vec2 impact=world.xz;
#ifndef GARDEN
            if(k==7&&bayPiece&&eaveTile(int(id.y+.5),receiver)){
                // Impacts taper around the roll towards its steep side.
                catchment=smoothstep(.31,.877,normalize(normalW).y);
                impact=receiver.xz;
            }
#endif
            if(catchment>0.)
                c+=spots(impact)*climate.x*exposed*catchment*vec3(.126,.162,.18);
        }
        if(snow>.001){
            float pattern=ink(q*.233);
            float cap=top*top*(k==32?.81:1.);
            if(spray)cap*=.62;
            if((k==22&&objectInfo.w!=0.)||k==49)cap=0.;
            if(k==7)cap=sqrt(top);
            // The bench has separate snow geometry. Darken the wet
            // timber below it instead of repeating stripes on the bevels.
            if(id.y==221.&&(k==5||k==6))cap=0.;
            if(k==3)cap*=.52+.421*smoothstep(.35,.67,ink(q*.052));
            if((k==3||k==4)&&id.y>64.&&id.y<90.&&top>.8){
                // Local coordinates of each actual span. Slush follows
                // foot traffic over the crown. Keep snow by the parapets.
                float radius=id.y-64.;
                float track=tex.y+.286*sin(.422*tex.x)+.91*(ink(tex*.069)-.5);
                float width=1.-smoothstep(.19,.81,abs(track)/radius);
                float slush=ink(tex*vec2(.049,.216));
                float edge=ink(tex*vec2(.422,.529));
                cap=top*top*(1.-width*(.635+1.19*(slush-.5)+.529*(edge-.5)));
                pattern=.55*edge+.45*slush;
                // Broken pairs of impressions, following meandering tracks.
                if(distanceToEye<26.){
                    float lane=floor(track/.857+.5);
                    float stepN=tex.x*(1.43+.161*rand2d(vec2(lane,4.)))+3.1*lane;
                    float i=floor(stepN+.5);
                    float chance=rand2d(vec2(i,lane));
                    float across=track-lane*.857+.093*(mod(i,2.)*2.-1.)+.093*sin(lane+tex.x*.35);
                    vec2 mark=vec2((stepN-i)*.636,across+.072*(chance-.5));
                    float imprint=1.-smoothstep(.7,1.29,length(mark*vec2(7.86,15.8)));
                    cap-=width*smoothstep(.27,.74,chance)*.153*imprint*(1.-smoothstep(14.,26.,distanceToEye));
                }
                if(k==4&&abs(id.y-68.30)<.01)duanSnow(tex,edge,slush,cap,pattern);
            }
            // Flow keeps the drain throat open while the thin iron edges
            // carry only a trace of slush.
            if(id.y== -73.&&(k==4||k==9))cap=k==4?0.:.148*top;
            if(k==3&&id.y==51.&&top>.8){
                // Metric UVs are the easting and signed distance inland
                // from the surveyed coping. Keep this continuous across slabs.
                vec2 a=tex;
                float bale=ink(a*vec2(.19,.227));
                float scatter=ink(a*vec2(.891,1.623));
                float drift=ink(a*vec2(.043,.214));
                float spall=ink(a*3.768);
                float runnel=a.y-.455+.226*(scatter-.5)+.045*sin(6.66*a.x);
                float sweep=abs(a.y-2.742+.256*sin(.577*a.x)+1.47*(drift-.5)+.221*(bale-.5));
                float walk=1.-smoothstep(.131,1.057,sweep);
                float gutter=1.-smoothstep(.011,.186,abs(runnel));
                float margin=1.-smoothstep(.21,1.13,a.y);
                float runoff=ink(a*vec2(.118,.441)+.159);
                float breaker=ink(a*vec2(.597,1.177));
                float scour=1.-smoothstep(.0,.238,abs(a.y-.265+.35*(scatter-.5)+.089*sin(a.x*1.747)));
                float tide=margin*scour*smoothstep(.366,.577,runoff+.42*(breaker-.5));
                float leeward=.691+.157*margin+.468*(bale-.49)+.463*(scatter-.51)+.344*(spall-.5);
                cap=leeward-.297*walk-.193*gutter*smoothstep(.381,.634,bale)-.77*tide;
                pattern=.327*bale+.374*scatter+.259*spall+.041*drift;
                if(abs(a.x-103.4)<2.){
                    // Local shelter, wet footings and the small crescent
                    // worn into the snow where a sitter puts their feet.
                    vec2 offset=world.xz-vec2(103.396,-1863.891);
                    vec2 q=vec2(dot(offset,vec2(.994,-.112)),dot(offset,vec2(.112,.994)));
                    vec2 u=abs(q);
                    float bench=(1.-smoothstep(.67,.98,u.x))*(1.-smoothstep(.16,.397,u.y));
                    float drip=1.-smoothstep(.062,.173,length(u-vec2(.759,.219)));
                    float foot=1.-smoothstep(.227,.49,length(vec2(q.x*.54,q.y-.403)));
                    float sheltered=sat(.93*bench+.72*drip+.38*foot);
                    cap-=sheltered*.752+.117*foot;
                    film=max(film,sheltered*.349*snow);
                    c*=mix(vec3(1.),vec3(.38,.453,.524),sheltered*snow);
                    reflection+=.069*sheltered*snow;
                }
                // Slushy margins take up more light than clean new powder.
                float slush=sat(.61-cap)*snow;
                c*=vec3(1.)-vec3(.369,.217,.071)*slush;
                // Blue-grey river stone under a film. Fresh snow drifts
                // back across the channel long before it fills the track.
                c*=mix(vec3(1.),vec3(.727,.859,1.097),snow);
                film=max(film,.495*slush);
            }
            // Spring-facing stone loses snow first. Lower treads are wet and patchy.
            float thaw=.142*max(0.,dot(normalW,vec3(-.3,.7,.65)))+.06*max(0.,.4-world.y);
            cover=smoothstep(.18,.481,snow*cap+(.51*pattern-.246)-thaw)*exposed;
            if(onTray&&(k==13||k==16))cover=0.;
            if(dot(nearTea,nearTea)<.81&&world.y>teaCentre.y-.12&&world.y<teaCentre.y+.11)
                cover*=smoothstep(.27,.69,length(nearTea.xz));
            float sole=track.x*exposed*cover;
            cover*=1.-.901*sole;
            c*=1.-.274*sole;
            c=mix(c,vec3(.898,.939,.973)*(.89+.18*pattern),cover);
            c*=(1.-.156*sole)*(1.+.515*track.z*cover);
            gloss=mix(gloss,.038,cover);
            reflection*=1.-cover;
        }
    }
    if(k==26){
        float flake=ink(tex*1.971);
        float bump=ink(tex*.411);
        c*=id.y==337.?vec3(.946,.965,1.02)*(.806+.174*flake+.178*bump):
                         vec3(.823,.927,1.047)*(.743+.222*flake+.26*bump);
        if(id.y==337.){
            float crystals=smoothstep(.038,.327,snow+.061*(bump-.5));
            float skin=smoothstep(0.,.262,snow);
            c*=mix(vec3(.537,.582,.639),vec3(1.),crystals);
            gloss=mix(.34,.041,skin);
            reflection+=.12*(1.-skin);
        }else gloss=.041;
        cover=1.;
    }
    // Bounce from warm earth, diffuse sky and direct light. Petals and leaf
    // sprays also intercept sunlight from behind.
    // Mixed upland forest. Sub-canopy structure is measured in the world,
    // using the same crest, footprint and cast shadow in the mirror.
    float wooded=(k==1||k==2||k>=32)?smoothstep(22.,61.,world.y):0.;
    if(wooded>.001){
        // Full 3D support in metres: a point on an upright bough must
        // not inherit the same highlight as the ground far below it.
        vec3 cell=world*vec3(.0176,.0214,.0176);
        vec2 copse=texture(cloudField,cell,-.27).rg;
        vec2 tuft=texture(cloudField,cell.zxy*4.46+vec3(.307,.462,.524),-.31).rg;
        vec2 tip=texture(cloudField,cell.yzx*14.81+vec3(.377,.882,.071),-.16).rg;
        vec2 h=(copse.gr-.5)*1.36+(tuft.rg-.5)*1.61+(tip.gr-.5)*1.08;
        float crowns=clamp(.512+.83*(copse.x-.5)+.689*(tuft.y-.5)+.606*(tip.x-.5),.028,.974);
        float glade=smoothstep(.24,.774,crowns);
        float growth=smoothstep(144.,519.,distanceToEye)*wooded;
        float branch=clamp(.571+.431*glade+.297*h.y,.18,1.296);
        c*=mix(1.,branch,growth);
        bool floorBed=k==1||k==2;
        if(floorBed){
            n=normalize(n+vec3(h.x,0.,h.y)*growth);
            c*=mix(vec3(1.),vec3(1.237,1.113,1.248),growth);
        }
        float sunset=bronzeLight();
        if(sunset>.002){
            vec3 ridgeLight=normalize(vec3(h.x*.909,1.,h.y*.909)+n*.559);
            float scatter=sat(dot(ridgeLight,dayAxis)+.183);
            float leaf=(.241+scatter*.946)*(.234+glade*1.241);
            float canopy=highland(world+vec3(0.,floorBed?6.+3.*crowns:1.,0.));
            float outcrop=smoothstep(.283,.651,texture(cloudField,cell*.354).r+.19*h.y);
            metalLight+=vec3(.174,.109,.059)*(.213+.836*outcrop)*wooded*leaf*leaf*sunset*canopy*(floorBed?.317:1.);
        }
    }
    float nl=dot(n,sun);
    float ndv=sat(abs(dot(n,v)));
    float occlusion=sunprint(receiver,nl);
#ifdef GARDEN
    if(k>=32&&k<=43)occlusion=contactCrown(occlusion,nl);
    if((k==43&&id.y>=4.&&id.y<5.)||(k==32&&id.y>=3.&&id.y<4.))
        occlusion=frondLight(occlusion,nl);
#endif
    float direct=sat(nl);
    if(spray)direct=.178+.742*direct+.227*abs(nl);
    if(feather)direct=.169+.711*direct+(.125+.24*openTip+.026*clearLeaf)*abs(nl);
    if(thin)direct=max(direct,.31*abs(nl));
    if(k>=32&&k!=55&&k!=56){
        float distant=smoothstep(61.,620.,distanceToEye);
        bool crown=k>=33&&k<=43;
        float value=dot(c,vec3(.266,.596,.138));
        c=mix(c,vec3(value)*vec3(.969,1.013,1.04),.087+.154*distant);
        if(crown)c*=mix(1.,.841-.168*distant,1.-cover);
        if(crown){
            // Read under-leaf value and tilted breaks at the same local
            // branch position, before deformation. No screen-space seed
            // or normal-dependent texture axis for a spray or its mirror.
            float family=objectInfo.w;
            vec2 field=vec2(coat.x+.476*coat.z,coat.y-.629*coat.z);
            vec2 uvTip=tex*5.+vec2(id.y*.017,objectInfo.y*.817);
            vec4 bits=texture(paper,uvTip*vec2(.866,1.327));
            float branch=ink(field*.182+objectInfo.y*.574);
            float curl=ink(field*.717+objectInfo.x*.721);
            float minute=bits.g-.5;
            float patchV=smoothstep(.33,.817,curl*.63+branch*.37);
            float sunward=smoothstep(.162,.863,nl*.35+patchV*.313+branch*.705);
            float child=sat(.367+.67*sunward+minute*.53);
            float weight=hours.x*(1.-.466*obscured)*(1.-.92*cover)*(1.-smoothstep(17.,85.,world.y));
            float lift=smoothstep(.8,4.1,world.y);
            // Warm tips among older split leaves and a cooler underside
            // in open shade. Upper limit is reduced on red maple sprays.
            float bronze=(family==38.||k==38)?1.:0.;
            float evergreen=family==33.||family==39.||k==33||k==39?1.:0.;
            float flaming=family==35.?1.:0.;
            vec3 leaf=mix(vec3(.817,.853,.906),vec3(1.311,1.312,1.24),patchV);
            leaf*=vec3(.867,.873,.938)+child*vec3(.297,.29,.123);
            leaf*=mix(vec3(1.),vec3(1.12,1.126,1.27),season.z*evergreen*lift);
            vec3 amber=feather?vec3(1.002,1.072,1.161):vec3(.908,1.063,1.243);
            leaf*=mix(vec3(1.),amber,season.z*bronze);
            leaf*=mix(vec3(1.),vec3(.871,.912,1.),season.z*flaming);
            // The individually modelled needles already carry their own
            // colour and a sun-facing ridge. Limit the atlas-wide value
            // lift over those ridges, while keeping the same sky and sun.
            float modeled=k==43&&id.y>=7.&&id.y<8.?.756:
                          k==43&&id.y>=4.&&id.y<5.?1.:
                          feather?.533-clearLeaf*(.227+.301*openTip):0.;
            c*=mix(vec3(1.),leaf,weight*(1.-.704*modeled));
            c*=1.+(.152*(bits.b-.5)+.14*minute)*(1.-night);
            direct+=.461*sunward*sat(.19+abs(nl))*(1.-.77*flaming)*weight*(1.-.796*modeled);
        }

        if(k==32)c*=vec3(.879,.924,.904);
    }
    vec3 rgb=pow(max(c,vec3(.001)),vec3(2.18));
    float bounce=.71+.29*n.y;
    vec3 skyTerm=diffuseSky*mix(.57,1.,bounce);
    skyTerm*=mix(vec3(1.),vec3(.802,.892,1.166),quietSnow());
    skyTerm*=vec3(1.)+warmRain()*(vec3(.382,.531,.562)+vec3(.23,.279,.372)*max(n.y,0.));
    skyTerm*=mix(vec3(1.),vec3(.394,.481,.783),afterglow()*.659);
    float opening=skyOpening(world,n,distanceToEye);
    float hazeSpring=blossomAir();
    skyTerm*=mix(vec3(1.),vec3(1.041,1.06,1.454),hazeSpring);
    // At night, light scattered back by a cloud layer reaches even
    // the areas which are in the geometric shadow of the moon.
    skyTerm+=night*(.72+.76*obscured)*diffuseSky*vec3(1.164,1.006,.872)*bounce;
    float bounceLight=.126+.244*night;
    if(k==9||k==10)bounceLight+=.191;
    // Warm fill returned by the lacquered upper belfry.
    bounceLight+=.089*(1.-smoothstep(3.1,7.6,distance(world,bellCentre)));
    if(k==4||k==5||k==6||k==8)bounceLight+=.034;
    skyTerm*=mix(bounceLight,1.,opening*(.29+.71*opening));
    skyTerm*=mix(1.,.143+.857*opening*opening,silverMist());
    float shield=1.;
#ifndef GARDEN
    // Painted walls and split timber in older, unbaked courtyards.
    // Estimate light from the ground-facing hemisphere. Fall off into
    // closed interiors, in rain, and on upward-facing edges.
    if((k==5||k==6||k==8||k==14||k==21)&&!studio){
        float openGround=(.204+.796*opening)*(1.-.733*opening);
        float facing=sat(.853-.841*n.y);
        vec3 sunFloor=solar*sat(sun.y)*vec3(.305,.259,.198);
        skyTerm+=(sunFloor+.258*diffuseSky)*facing*openGround;
    }
    // Local transfer resolves 2-30 cm occlusion and open sightlines which
    // the half-metre sky lattice cannot represent. Values are independent
    // of the sun and of the current time and season.
    if(contactLight.r>.0001&&studio){
        float cavity=contactLight.r;
        float window=contactLight.g;
        float returnFlux=contactLight.b/2.2;
        float openFloor=clamp(cavity-window,0.,1.);
        float timber=float(k==5||k==6||k==14||k==19);
        float diffuse=.49+.51*opening;
        float ambient=(.125+.46*cavity+.647*window)*(.67+.33*opening);
        vec3 broad=diffuseSky*vec3(.994,.907,.864)*ambient;
        float daylight=1.-.908*night;
        float nearGround=1.-smoothstep(.74,8.,world.y);
        vec3 reflected=vec3(1.08,.915,.754)*(returnFlux*.64+.066*openFloor);
        reflected+=nearGround*openFloor*vec3(.009,.025,.04);
        float skyY=dot(diffuseSky,vec3(.23,.61,.16));
        float sunlight=dot(solar,vec3(.23,.61,.16))*(.28+.72*sat(sun.y));
        reflected*=daylight*(.55*skyY+.686*sunlight);
        vec3 lateral=vec3(.069,.0427,.03)*timber*(.31+.69*window)*diffuse*daylight;
        // The front hemisphere near a canopy or eave is often filled
        // by sunlit paving. Local sky transfer retains the contact gradient.
        vec3 paving=vec3(1.05,.938,.78)*sunlight*max(.0,.41-.37*n.y);
        paving*=openFloor*(.218+.263*returnFlux)*daylight;
        broad*=1.+night*(.69+.52*obscured);
        skyTerm=mix(skyTerm,broad,.683)+reflected+lateral+paving;
        skyTerm*=.711+.289*cavity;
        occlusion*=.814+.186*cavity;
        // A low indirect floor fades in crevices. The visibility term is
        // derived from line-of-sight tests to actual luminous surfaces.
        shield=.172*cavity+.828*contactLight.a;
        if(bounceLightField.w<.985){
            // Mix irradiance. The four channels carry high sun, low sun,
            // east and west visibility, without baked colour or exposure.
            vec4 o=bounceLightField;
            float sunAngle=smoothstep(.57,.982,dayAxis.y);
            float radiation=mix(o.y,o.x,sunAngle);
            float aperture=hours.x*sat(1.244*hours.x)+.55*(hours.y+hours.w);
            float penetration=smoothstep(.18,.632,dayAxis.y);
            radiation=mix(mix(o.w,o.z,smoothstep(-.14,.14,dayAxis.x)),radiation,penetration);
            float cool=.713+.287*smoothstep(.024,.8,window+.25*cavity);
            vec3 airLight=diffuseSky*vec3(.724,.991,1.268);
            vec3 room=airLight*(.084+.263*cavity+.839*window)*(.558+.442*opening);
            room+=reflected*vec3(.58,.648,.711)*cool;
            vec3 bounceSun=solar*vec3(1.,.896,.746)*radiation;
            float disk=courtLight(receiver,n,vec3(-1691.1,1.218,-889.693),4.408)+
                       courtLight(receiver,n,vec3(-1686.51,1.218,-889.647),6.825);
            float nearFace=smoothstep(.988,1.886,receiver.y)*smoothstep(.059,.775,cavity);
            float spread=nearFace*(.647+1.378*openFloor)*(.331+.683*smoothstep(.0,.048,radiation));
            vec3 floorReturn=solar*sat(sun.y)*vec3(.949,.759,.57)*disk*spread;
            vec3 edge=vec3(.183,.346,.401)*max(0.,dot(n.xz,vec2(-.137,.849)))*
                      opening*(.286+.714*openFloor);
            vec3 balance=(room+edge)*(.55+.478*cavity)+bounceSun*4.067+floorReturn*2.165;
            float porch=smoothstep(-1693.69,-1690.48,receiver.x)*smoothstep(3.285,4.687,receiver.y);
            balance=mix(balance,room*.588+balance*.327,porch);
            // Large triangles form the sockets between the raised strokes.
            // Their interpolated irradiance would show up as facets in the
            // lacquer. Keep its measured angular reflection instead.
            if(tablet)aperture*=id.y==528.?.033:.66;
            skyTerm=mix(skyTerm,balance,.911*aperture*(1.-.67*obscured));
        }
    }
#endif
    float shade=cloudShade(world);
    shade=mix(shade,1.,night);
    // Hemispherical sky visibility follows planting, not view direction.
    // Separate seasonal crown loss from the contact of the same trunk.
    bool soil=k==1||k==56||(k==3&&(id.y<-30.||id.y==1.||id.y==2.));
    float street=0.;
    bool avenue=night+.18*hours.y+.08*hours.w>.001 && world.y<14. && (k>=32||k==3||k==4||k==9||soil);
    if(distanceToEye<46.&&(soil||k==40||k==47||avenue)){
        vec4 field=texture(groundShade,vec3((world.xz-rootTile.xy)*rootTile.z+.5,0.));
        float influence=1.-smoothstep(7.22,14.,world.y);
        float heightWeight=mix(.573,1.,smoothstep(.83,3.4,world.y));
        street=field.a*heightWeight*influence*(night+.18*hours.y+.08*hours.w)*
               (1.-smoothstep(29.,45.4,distanceToEye));
        float foliage=dot(season,vec4(.79,1.,.68,.116));
        float enclosure=sat(field.g+foliage*field.b);
        float fade=(soil||k==40||k==47)?1.-smoothstep(32.,46.,distanceToEye):0.;
        float contact=field.r*fade*(soil?1.:.6);
        skyTerm*=1.-vec3(.45,.362,.296)*(enclosure*fade);
        skyTerm*=1.-.72*contact;
        shade*=1.-.38*contact;
    }
    vec3 light=skyTerm+solar*(direct*occlusion)*shade*mix(vec3(1.),vec3(.74,.726,.894),hazeSpring);
    if(k==3)light+=hazeSpring*skyTerm*vec3(.593,.542,.756);
    if(k==4&&id.y==61.)light+=hazeSpring*skyTerm*vec3(.213,.161,.378);
    if(k>=33&&k<=39)
        light*=mix(vec3(1.),vec3(1.03,.951,1.186),hazeSpring);
    if(k==9&&id.y>=471.&&id.y<=478.){
        // Surface fill for the metal edges facing water. The reflected
        // energy falls with cloud cover and vanishes with the sun.
        float lightBand=.644+.356*ink(world.xz*.963+drift.xy*.036);
        float scatter=(.62-.42*n.y)*lightBand*opening;
        light+=scatter*vec3(.181,.367,.404)*(solar*.43+diffuseSky*.916);
    }
    if(k==4&&id.y==46.){
        rgb*=vec3(.812,.827,.957);
        // The near sunlit plane of water returns a dancing band of
        // diffuse warmth to the shaded sides of the island stone lamps.
        float shimmer=ink(world.xz*.392+drift.xy*.027);
        float facingLake=(.81-.67*n.y)*(1.-smoothstep(.0,2.72,world.y));
        light+=opening*vec3(1.,.897,.763)*solar*(.266+.431*shimmer)*facingLake;
        light+=skyTerm*vec3(.215,.197,.164)*hours.x*(1.-obscured);
    }
    if(k>=32&&k<=46){
        float movingSun=hours.x*(1.-obscured);
        float birch=movingSun*(.168+.374*season.z)*(1.-smoothstep(26.,71.,world.y));
        float solarOpen=sat(.28+.92*occlusion)*shade;
        if(feather||(objectInfo.w==38.&&k==43&&id.y>=4.&&id.y<5.&&tex.y>=.003)){
            // Secondary transmission through neighbouring autumn sprays.
            // Use the existing sky opening and the projected blade density.
            float gaps=feather?sat(1.-.88*overlap+.19*openTip):.89;
            float through=mix(.46,1.,sat(.52-.62*nl));
            float flux=season.z*opening*shade*sat(sun.y*2.)*gaps*through*(1.-cover);
            light+=vec3(1.000,0.618,0.245)*solar*(0.126*flux*(1.-0.727*occlusion));
        }
        light+=birch*opening*vec3(.511,.513,.433)*solarOpen;
        if(k==46){
            float fibre=(id.y>.32&&id.y<.5)?.19:1.;
            light+=fibre*solarOpen*birch*vec3(1.758,1.571,1.205);
        }
    }
    if(k>=32&&k<=46){
        float softness=opening*silverMist()*season.y;
        vec3 fogLight=vec3(.377,.717,.626);
        if(k>=40)fogLight=vec3(.271,.791,.87);
        light+=softness*fogLight;
    }
    if(k==44||k==45){
        float shower=warmRain();
        if(k==44){
            // Downturned lotus margins transmit the diffuse dome. The
            // overlapping blades below them keep a cool shadow pocket.
            float facing=smoothstep(.028,.984,n.y);
            float curl=smoothstep(.903,.996,tex.x);
            float dapple=smoothstep(.178,.762,ink(world.xz*.237));
            float height=smoothstep(.16,.69,world.y);
            light*=mix(vec3(1.),(vec3(.198,.204,.18)+facing*vec3(.693,.586,.522))*(.579+.326*height+.295*dapple),shower);
            light+=vec3(.713,.596,.819)*shower*curl*(.072+.76*facing)*(.378+.62*dapple);
            light+=max(0.,nl)*shower*vec3(.272,.276,.119);
        }else light+=shower*opening*vec3(.726,.53,.56);
    }
    vec3 result=rgb*light+metalLight;
    // Buildings and coping already carry per-vertex lamp irradiance.
    // Use only a small fraction of the ground pool on these materials.
    float fill=soil||k>=32?1.:k==3?.291:k==4?.154:.223;
    result+=street*vec3(1.524,.798,.325)*(rgb+.009)*(.703+.297*top)*fill;
    if(spill>0.){
        float lampPower=night+.327*hours.y+.227*hours.w;
        vec3 energy=vec3(1.58,.719,.207)*lampPower*spill;
        if(k==4&&top>.935&&(id.y== -72.||abs(id.y-65.349)<.0005))
            energy*=sunsetCutoff(tex.y,id.y== -72.?1.181:1.241);
        // Marble parapets receive the upward grazing wash from
        // the segmented strip beneath them, including their lake face.
        if(k==4&&id.y==212.)energy*=1.+vec3(8.43,8.52,1.34)*(1.-.72*smoothstep(1.21,2.,world.y));
#ifdef GARDEN
        if(objectInfo.z == -2.)energy*=vec3(1.,1.57,2.16);
#endif
#ifndef GARDEN
        if(studio&&contactLight.r>.0001){
            float finish=(k==5||k==6||k==14||k==7)?1.:.25;
            float nearBulb=1.39-.777*smoothstep(.062,.656,spill);
            if(id.y== -18.||id.y== -19.)finish*=.133;
            energy*=mix(1.,4.91,finish)*nearBulb*vec3(1.048,.988,.896);
        }
#endif
        result+=energy*(rgb+.028)*shield;
    }
    if(thin){
        float translucent=pow(max(0.,dot(-v,sun)),2.);
        float thickness=feather?.382+.49*openTip-.21*overlap+
                                clearLeaf*(.408+.059*openTip):1.;
        result+=rgb*solar*occlusion*(.04+.316*translucent)*vec3(1.,.907,.628)*thickness;
    }
    vec3 h=normalize(sun+v);
    float nh=sat(dot(n,h));
    float highlight=pow(nh,mix(42.,226.,sat(gloss*2.)));
    result+=gloss*solar*highlight*occlusion*sat(.15+nl)*(.52+.71*pow(1.-ndv,3.));
#ifdef GARDEN
    if(k==43&&id.y>=4.&&id.y<5.){
        // Broad reflection of the sky in the cuticle on the lit face.
        float upper=smoothstep(-.16,.35,back);
        float tissue=smoothstep(.03,.174,tex.x)*step(.003,tex.y);
        float resolved=1.-smoothstep(.085,.41,fwidth(tex.y));
        float r=.034+.296*pow(1.-ndv,4.);
        float wash=smoothstep(-.131,.836,reflect(-v,n).y);
        float tip=1.-.509*smoothstep(.689,.997,tex.x);
        float mask=tissue*resolved*tip*mix(.193,1.,upper);
        vec3 dome=skyTerm*(.261+wash*1.162);
        result=mix(result,dome,mask*r);
    }
#endif
#ifndef GARDEN
    if(handle||tablet||bayPiece){
        int part=int(id.y+.5);
        float coatRough=surfaceData.b;
        float coatWeight=handle?1.:k==4?.85:k==7?.46:1.3;
        if(k==7&&eaveTile(part,receiver)){
            // A thin film gathers on exposed rolls and in the pans.
            // Use the unflipped side for rain. At a grazing view the
            // inner return of a drip can otherwise reflect open sky
            // through the next few millimetres of clay.
            vec3 outside=normalize(normalW);
            float run=moisture*(.118+.882*smoothstep(-.045,.813,outside.y));
            run*=smoothstep(-.41,-.016,outside.y);
            coatRough=max(.345,coatRough*(1.-.334*run));
            coatWeight=mix(.46,1.143,run);
            reflection*=1.-.51*run;
            if(part==508||(part>=539&&part<=541)){
                vec2 facing=part>=540?gableOut(part):part==539?vec2(.14695,-.98914):
                            receiver.y>5.?vec2(.98914,.14695):vec2(-.0581,.9983);
                float under=smoothstep(.214,.648,-outside.y);
                float inward=smoothstep(.04,.481,-dot(outside.xz,facing));
                float admittance=1.-.903*under*inward;
                coatWeight*=admittance;
                reflection*=admittance;
            }
        }
        vec3 local=porchReflection(n,v,skyTerm,opening,coatRough,part,receiver);
        if(handle)result*=mix(vec3(part==517?.273:part==516?.771:.462),vec3(1.),cover);
        if(tablet){
            coatWeight=part==534?.938:part==531?1.039:part<530?1.18:.862;
            if(part>=530)result*=mix(vec3(part==532?.548:part==534?.403:.334),vec3(1.),cover);
        }
        if(bounceLightField.w<.985&&k!=7){
            vec3 r=reflect(-v,n);
            vec3 courtyard=vec3(-1690.52,1.218,-890.67)-receiver;
            vec3 lightRay=courtyard*inversesqrt(max(.0001,dot(courtyard,courtyard)));
            float glossBand=dot(lightRay,r);
            float width=3.37/(dot(courtyard,courtyard)+3.37)+.327*coatRough*coatRough;
            float shine=exp2(-2.82*max(.0,1.-glossBand)/max(.042,width));
            float angular=1.-sat(abs(dot(n,v)));
            float mantle=.14+.86*smoothstep(.083,.884,contactLight.r);
            float openingA=max(contactLight.g,opening*.644);
            float south=max(.0,dot(r.xz,vec2(.074,.982)));
            float rim=smoothstep(-.682,.722,r.y)*pow(south,3.);
            float column=k==5?(part==501||part==514?1.:.713):k==6?.83:tablet?.075:.35;
            float spec=column*mantle*(1.-.734*coatRough)*(.762+1.47*angular*angular);
            vec3 stepReturn=solar*sat(sun.y)*vec3(.891,.788,.621)*shine;
            vec3 leafReturn=(diffuseSky*vec3(.754,1.169,1.12))*rim*(.23+.77*openingA);
            local+=(.146*stepReturn+.208*leafReturn)*spec*hours.x*(.216+.784*smoothstep(.0,.046,bounceLightField.x));
        }
        result+=local*coatWeight*(1.-cover);
    }
#endif
    if(reflection>.001){
        vec3 r=reflect(-v,n);
        float f=reflection*(.19+.81*pow(max(0.,1.-ndv),3.));
        result=mix(result,baseSky(r)*(.54+.37*occlusion)*(.131+.869*opening),f);
    }
    if(dot(nearTea,nearTea)<3.7){
        // Local analytical lantern. Unlike the vertex bounce field, it can
        // resolve the footprint of a 14 cm light on a single wide table face.
        vec3 toLamp=vec3(.5784,.057,-.307)-nearTea;
        float d2=dot(toLamp,toLamp);
        vec3 l=toLamp*inversesqrt(.0001+d2);
        float flame=night+.26*hours.w+.47*hours.y+.105*climate.x;
        flame*=.96+.017*sin(seconds*8.3)+.013*sin(seconds*3.9);
        float energy=.129*flame*(1.-smoothstep(.6,3.7,d2))/(d2+.017);
        if(k!=12){
            float light=pow(sat(dot(n,normalize(l+v))),53.);
            result+=vec3(1.61,.736,.263)*energy*((.21+.79*sat(dot(n,l)))*rgb+gloss*.66*light);
        }
        if((k==13||k==16)&&onTray){
            vec3 r=reflect(-v,n);
            float gleam=pow(sat(dot(r,normalize(vec3(-.483,.731,-.49)))),28.);
            result+=diffuseSky*(.47+.53*opening)*(gleam*.161+.12*pow(1.-ndv,3.));
#ifndef GARDEN
            result+=kilnLight(r,toLamp,flame,ndv)*(id.y==3.?.526:1.);
#endif
        }
    }
#ifndef GARDEN
    if(k==4&&id.y== -46.){
        vec2 az;
        vec2 d=stoneDelta(world.xz,az);
        vec3 ray=vec3(-d.x,.833-world.y,-d.y);
        float d2=dot(ray,ray);
        float facing=max(0.,dot(normalize(ray),n));
        float carbon=texture(paper,world.xy*.64+world.zy*vec2(.45,.38)).g;
        float mantle=smoothstep(.40,.44,length(d));
        float lip=1.-smoothstep(.435,.458,length(d));
        result+=vec3(1.,.304,.061)*wickStrength(world.x-d.x)*(.655+.77*carbon)*
            (.026+.167*facing)*(.146+.85*rgb)/(.027+d2)*
            (.43+.57*lip)*(1.+.393*mantle);
    }
#endif

    result*=footOcclusion;
    if(emissive>0.){
        vec3 tint=k==11&&id.y>2.&&id.y!=214.?vec3(1.816,1.183,.531):vec3(1.568,.662,.195);
        result+=emissive*tint*pow(max(c,vec3(.012)),vec3(1.14));
    }
    if(radiance>0.)result+=radiance*c;
    if(k==23){
        float velvet=pow(1.-ndv,3.);
        result+=(.143*rgb+vec3(.106,.087,.061)*velvet)*(.71+direct*.44)*(1.-night*.87);
    }
    if(k==25)result+=rgb*(.046+.092*pow(1.-ndv,3.))*(1.-.72*night);
    if(k==17){
        // Diffuse falloff around a real gill section and soft fin transmission.
        // The subsequent lake pass applies attenuation to the actual surface
        // depth. Do not inject a second fixed opacity or duplicate the fog.
        float backlit=sat(dot(-n,sun));
        float facing=clamp(.5+.5*n.y,0.,1.);
        float depth=smoothstep(.05,.51,-world.y);
        float rim=pow(1.-ndv,2.);
        float fin=float(id.y==1.);
        vec3 room=vec3(.437,.526,.459)*(.417+.547*facing)*(.7+.3*opening);
        vec3 key=solar*(.076+.656*direct)*(.193+.807*occlusion);
        key+=solar*fin*(.19*backlit+.126*rim)*occlusion;
        vec3 wet=solar*gloss*occlusion*(.38*pow(nh,72.)+.062*pow(nh,13.));
        float opal=(1.-.36*depth)*(.687+.313*facing)*(1.-.113*rim);
        vec3 underlight=(room+key)*rgb*opal;
        result=(underlight+wet+fin*vec3(.008,.021,.023)*(.51+.49*facing))*
               mix(vec3(1.),vec3(.079,.148,.26),night);
    }
#ifndef GARDEN
    // Dressed arch, submerged bed or koi. The two sides of a given
    // stone see one common caustic field, also in the mirror image.
    bool vault=k==4&&id.y==60.;
    bool rim=k==4&&(id.y==58.||id.y==59.||id.y==46.);
    bool sunken=(k==0||k==17)&&world.y<0.&&world.y>-2.81;
    if(poolEnergy>0.&&distanceToEye<62.&&(vault||rim||sunken)){
        float fade=poolEnergy*(1.-smoothstep(27.,62.,distanceToEye));
        if(!studio||!vault)fade*=smoothstep(.25,.48,sun.y);
        if(sunken){
            vec3 through=refract(-sun,vec3(0,1,0),.75);
            vec2 incident=world.xz-world.y*through.xz/through.y;
            float energy=waveRays(incident).b;
            float depth=smoothstep(.015,.126,-world.y)*(1.-smoothstep(.74,2.74,-world.y));
            float illumination=sat(-dot(n,through))*sunprint(vec3(incident.x,.024,incident.y),sun.y);
            float focus=clamp(energy-1.,-.58,.841);
            result*=1.+vec3(1.121,1.272,1.422)*focus*depth*fade*illumination;
        }else{
            float y=max(.0,world.y);
            vec2 incident=world.xz+y*sun.xz/max(.085,sun.y);
            vec3 lightPath=vec3(incident.x,.039,incident.y);
            float sky=sunprint(lightPath,sun.y);
            vec3 flux=waveRays(incident);
            float raw=mix(flux.r,flux.g,smoothstep(.54,2.91,y));
            raw=min(4.1,raw);
            float peak=smoothstep(1.264,2.39,raw);
            vec3 reflected=vec3(-sun.x,sun.y,-sun.z);
            float view=sat(.194+.958*dot(-reflected,n));
            // A much wider low-frequency return survives when the
            // direct light at the foot is interrupted by the crown.
            float spring=smoothstep(.016,.251,y)*(1.-smoothstep(2.5,4.45,y));
            float caustic=(.118+1.36*sky)*(.184+.274*raw+.887*peak);
            float boost=vault?.263:.05;
            float opening=vault?smoothstep(.041,1.03,abs(tex.x)):1.;
            float lift=smoothstep(.0,1.15,y);
            float diffuse=vault?.067*lift+.125*opening:.013;
            caustic*=vault?(.286+.714*opening):1.;
            vec3 pool=vec3(.579,.942,1.201)*(diffuse+boost*view*caustic);
            if(studio&&vault){
                float low=1.-smoothstep(.114,.59,sun.y);
                float flood=(.29+.71*opening)*(.103+.462*sky);
                float strip=smoothstep(.823,2.69,raw);
                float fire=.61*caustic+(.074+.58*sky)*strip;
                // Open ends of the barrel receive grazing sun from the
                // same projected water normal field visible from the boat.
                vec3 tint=mix(vec3(.843,1.02,1.1),vec3(1.62,1.39,1.02),low);
                pool=tint*(.55*diffuse+flood*(.118+.538*low)+
                     fire*(.28+.69*view)*(.891+1.43*low));
            }
            result+=rgb*pool*solar*(fade*spring*shade);
        }
    }
#endif
    if(!study){
        float edge=copperSide(-v);
        result*=mix(vec3(1.),vec3(.534,1.058,1.361),edge*(1.-smoothstep(.014,.157,dot(result,vec3(.21,.72,.07)))));
    }
    float brass=bronzeLight();
    if(!study&&brass>.001){
        float farShade=1.-smoothstep(193.,332.,distanceToEye);
        float dim=1.-smoothstep(.029,.147,dot(result,vec3(.23,.62,.15)));
        float bloom=farShade*dim*brass;
        result*=mix(vec3(1.),vec3(2.086,2.325,2.239),bloom);
        float depth=brass*(1.-smoothstep(.047,.171,dot(result,vec3(.24,.626,.134))));
        result*=mix(vec3(1.),vec3(.526,.722,.728),depth*smoothstep(45.,176.,distanceToEye));
        float gold=smoothstep(-.3,.64,n.y);
        float relief=.026+.176*gold;
        if(k==3||k==4||k==8||k==6||k==5||k==7){
            vec3 lamp=k==7||k==5?vec3(.232,.347,.33):vec3(.35,.232,.108);
            result+=rgb*(brass*(.621+.379*dim))*(.25+.75*opening)*lamp*(.319+farShade)*(.216+.784*pow(sat(1.1-dot(rgb,vec3(.3,.6,.1))),2.));
        }
        if(k>=33&&k<=42){
            float sunward=.136+.864*sat(nl+.27);
            float gap=smoothstep(.369,.646,ink(world.xz*.098+world.y*.026));
            result+=rgb*vec3(1.726,1.182,.563)*(relief+.208*gap)*brass*sunward*opening;
        }
    }
    if(world.y<.14&&world.y>-.97&&k!=17)result*=.64+.36*smoothstep(-.033,.142,abs(world.y));
    if(study)result=vec3(.211+.302*direct*occlusion+.066*n.y);
#ifndef GARDEN
    if(studioView!=0){
        bool edited=dot(tangentW.xyz,tangentW.xyz)>.5;
        vec2 mm=tex*10.;
        vec2 lines=abs(fract(mm+.5)-.5)/max(fwidth(mm),vec2(.0001));
        float grid=1.-smoothstep(.5,1.25,min(lines.x,lines.y));
        if(studioView==1&&edited)result=.5+.5*normalize(normalW);
        if(studioView==2&&edited)result=mix(vec3(.075,.18,.13),vec3(.74,.56,.23),
             mod(floor(mm.x)+floor(mm.y),2.))+vec3(.38*grid);
        if(studioView==3)result=edited?vec3(1.7,.016,.076):vec3(.035)*(.49+.51*direct);
        if(studioView==4)result=vec3(occlusion*.75);
        if(studioView==5)result=pow(faceColor,vec3(2.2));
        if(studioView==6)result=vec3(opening);
        if(studioView==7&&edited)result=.5+.5*tangentW.xyz;
        if(studioView==8&&edited)result=vec3(surfaceData.b);
        if(studioView==10&&edited)result=.5+.5*n;
        if(studioView==11&&edited)result=vec3(surfaceData.a);
        if(studioView==12)result=contactLight.rgb;
        if(studioView==13)result=vec3(shield);
        if(studioView==14&&edited)result=surfaceData.rgb;
        if(studioView==15){result=max(track,vec3(0.));film=0.;}
        if(studioView==16){result=vec3(cover);film=0.;}
        if(studioView==18){
            // Isolate airborne/landed petals, songbirds and herons.
            result=k==22?vec3(1.34,.01,min(distanceToEye/25.,.77)):
                   k==18?vec3(.08,1.11,.13):k==24?vec3(.02,.04,1.3):vec3(.021);
            film=0.;
        }
        if(studioView==17){
            result=k==19&&objectInfo.w>1.5?.38+.351*cos(13.*objectInfo.x+vec3(0.,2.1,4.2)):vec3(.003);
            film=0.;
        }
    }
#endif
    // Diagnostic swatch lighting retains the actual shadow direction.
    // A white hemisphere and key replace the seasonal sky irradiance.
    if(studioView==9){
        result=rgb*((.365+.134*n.y)*(.56+.44*opening)+.91*direct*occlusion)
              +vec3(.68*gloss*highlight*occlusion*sat(nl));
        film=0.;
    }
    film*=1.-cover;
    scene=vec4(studioView>0?result:aerial(result,world),film>.004?-film:1.);
#ifndef GARDEN
    // Positive radiance alpha above one requests finer contact sampling
    // on this opaque metalwork. Negative values remain reserved for film.
    if(handle&&id.y==516.)scene.a=2.;
#endif
#ifdef GARDEN
    if(shootAA&&k==38&&tex.x>=2.&&tex.x<3.)scene.a=shootCoverage;
#ifdef SHOOT_MASK
    gl_SampleMask[0]=shootBits;
#endif
#endif
    if(k==28&&!study)scene.a=mix(.516,.872,pow(1.-sat(abs(back)),3.));
    if(chart){
        // Contours use the displayed mesh. Distinguish recent buildings
        // from wooded slopes while keeping the chart legible at night.
        float h=max(0.,world.y);
        float wooded=smoothstep(7.,218.,h);
        vec3 land=mix(vec3(.245,.311,.164),vec3(.031,.149,.099),sqrt(wooded));
        float slope=max(0.,dot(normalize(vec3(-.56,.69,-.64)),n));
        land*=.562+.72*slope;
        float line=abs(fract(h/35.+.5)-.5);
        land+=vec3(.059,.071,.046)*(1.-smoothstep(.008,.08,line))*wooded;
        if(k==8&&id.y< -1.)land*=vec3(1.24,1.07,.88);
        if(k==3||k==4)land=vec3(.49,.413,.227);
        scene=vec4(land,1.);
    }
    bool book=(k==21&&(id.y==33.||id.y==34.))||((k==8||k==14||k==5||k==10)&&id.y==201.);
    // This attachment is written after vertex deformation and fragment
    // rejection. The empty bell mouth, rope gaps, and occluding joinery
    // therefore have no clickable area. The reflector has no ID target.
    bool casting=k==9&&(id.y==2.||(id.y>=350.&&id.y<=358.))&&
                 distance(world,bellCentre)<2.35;
    bool striker=id.y== -18.||id.y== -19.;
    identity=vec4(float(book),float(k==16),float(casting),float(striker));
}
