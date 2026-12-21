// West Lake planting pass. All positions in world metres, before projection.
// The same function is run for light, mirror and observer. info.xy are
// immutable plant variation and phase, z is whitewash, w the species index.
vec3 botanicalTint(int family,float h,float t) {
    vec3 a,b,c,d;
    if(family==33 || family==39) {
        a=vec3(.33,.52,.201);b=vec3(.219,.405,.18);
        c=mix(vec3(.193,.331,.219),vec3(.439,.489,.172),h);
        d=vec3(.212,.309,.222);
    } else if(family==34) {
        a=vec3(.52,.678,.225);b=vec3(.335,.52,.195);
        c=mix(vec3(.436,.219,.105),vec3(1.02,.784,.198),h);
        d=vec3(.449,.258,.13);
    } else if(family==35) {
        a=mix(vec3(.618,.24,.107),vec3(.488,.611,.159),t);
        b=vec3(.315,.479,.166);
        c=mix(vec3(.461,.068,.05),vec3(.973,.413,.074),h);
        d=vec3(.457,.139,.109);
    } else if(family==36) {
        a=vec3(.602,.726,.245);b=vec3(.385,.533,.162);
        c=mix(vec3(.32,.448,.176),vec3(.682,.638,.175),h);
        d=vec3(.557,.432,.226);
    } else if(family==37) {
        a=vec3(.58,.675,.186);b=vec3(.372,.55,.185);
        c=mix(vec3(.726,.307,.14),vec3(.917,.693,.116),h);
        d=vec3(.502,.315,.109);
    } else if(family==38) {
        a=vec3(.518,.657,.269);b=vec3(.238,.425,.244);
        c=mix(vec3(.469,.237,.119),vec3(.847,.466,.176),h);
        d=vec3(.496,.317,.233);
    } else if(family==40) {
        a=vec3(.49,.64,.258);b=vec3(.315,.501,.188);
        c=mix(vec3(.279,.398,.214),vec3(.67,.568,.198),h);
        d=vec3(.514,.453,.315);
    } else if(family==41) {
        return mix(vec3(.99,.261,.312),vec3(1.14,.763,.66),h);
    } else {
        return mix(vec3(.972,.229,.381),vec3(1.116,.794,.799),h);
    }
    return (season.x*a+season.y*b+season.z*c+season.w*d)*mix(.90,1.12,t);
}

void plantVertex(inout vec3 p,inout vec3 n,inout vec3 color,vec2 uv,float kind,float part,vec4 info,vec4 base) {
    int form=int(kind+.5);
    if(form<32)return;
    vec3 local=(p-base.xyz)/base.w;
    int species=int(info.w+.5);
    int family=form==43?(species==56?34:(species==57||species==58)?35:species):form;
    float phase=info.y*6.2831853;
    float chosen=fract(part+.779*info.y);
    float keep=1.;
    // The surveyed bed, gravel and shed needles have no trunk pivot.
    // A complete shed shoot shares one phase, including its central axis.
    if(form>=56&&form<=60){
        if(form==58){
            keep=dot(season,vec4(.133,.073,1.,.691));
            if(part>=keep)p=base.xyz;
        }else if(form==59||form==60){
            float motion=sin(dot(p.xz,vec2(.74,.893))+2.371*seconds+phase);
            p.xz+=uv.x*uv.x*wind.xz*(.0012+.00042*motion);
            color*=mix(vec3(1.),vec3(1.31,.981,.844),.47*season.z+season.w);
        }
        return;
    }
    // Root ribs in a fitted bed use world elevations, not stem height.
    // They continue the planted, immobile bark below the wind joint.
    if(form==32&&species==59){
        color*=.99;
        return;
    }
    if(form==32) {
        // Compact the exposed end of a low root on saturated banks.
        // Leave the contact ring and the full bole unchanged. The same
        // deformation reaches the depth pass and the planar mirror.
        // Keep the long, water-skimming timber at Kuahong extended.
        if(base.y<1.71&&local.y<.241&&info.z!=-9.){
            float toe=length(local.xz);
            float ridge=.616+.633*smoothstep(.48,1.71,base.y);
            float edge=max(0.,toe-ridge);
            float rest=ridge+edge/(1.+edge*2.84);
            float fall=(1.-smoothstep(-.019,.241,local.y))*(1.-smoothstep(1.03,1.71,base.y));
            p.xz-=local.xz*(max(0.,toe-rest)*base.w*fall/max(.001,toe));
            p.y-=edge*fall*.356*base.w;
        }
        float lime=1.-smoothstep(.803,.831,local.y+.017*sin(8.*p.x));
        // info.z above 2 stores a separately measured whitewash height
        // in world metres. Keep legacy colour bands on the other species.
        if(info.z>2.) {
            float coat=info.z-2.;
            float rough=.034*sin(dot(p.xz,vec2(13.3,-6.3))+phase)
                       +.027*sin(dot(p.xz,vec2(25.1,21.7)))+.012*cos(87.*p.z+phase*4.);
            float y=(p.y-base.y)+rough;
            float wetFoot=smoothstep(-.07,.23,y);
            lime=(1.-smoothstep(coat-.053,coat+.013,y))*(.501+.469*wetFoot);
            vec3 chalk=mix(vec3(.576,.577,.539),vec3(.868,.854,.818),wetFoot);
            color=mix(color,chalk,lime*(.902+.084*info.x));
        } else {
            color=mix(color,vec3(.88,.864,.823),max(0.,info.z)*lime*step(-.04,local.y));
        }
        float moss=.29*smoothstep(.36,.9,n.y+.17*sin(.66*p.z))*
                   smoothstep(.125,.271,part>=2.&&part<4.?fract(part):part)*smoothstep(.57,.93,info.x);
        color=mix(color,vec3(.299,.404,.106),moss);
        color*=.72+.27*smoothstep(.01,.43,local.y);
        if(info.z==-9.)color*=vec3(1.33,1.295,1.41)-.239*smoothstep(.18,2.72,local.y);
    } else if(form<=43) {
        float hue=clamp(.83*info.x+.51*fract(part)-.14,0.,1.);
        bool leaflet=form==43&&species==38&&part>=4.&&part<5.;
        bool lip=form==43&&(((species==33||species==34)&&part>=5.&&part<7.)||
                            (species==39&&part>=7.&&part<8.));
        if(part>=1.&&!leaflet&&!lip)chosen=.22+.407*chosen;
        vec3 tint=botanicalTint(family,hue,info.x);
        if(info.z== -3.&&(family==34||family==35)) {
            // The last autumn shoots along the north bank lighten in
            // uneven patches. Expose the old wood below the crown.
            float edge=smoothstep(2.18,7.24,local.y);
            float age=clamp(.271*hue+.538*fract(part)+.208*edge,0.,1.);
            vec3 straw=mix(vec3(.434,.409,.221),vec3(.811,.734,.413),age);
            tint=mix(tint,straw,season.z);
        }
        color*=tint;
        if(species==57) {
            color*=mix(vec3(1.),mix(vec3(.936,.602,.771),vec3(1.48,1.678,1.491),fract(part)),season.z);
        }
        if(species==35&&info.z<0.&&info.z!= -3.)
            color*=mix(vec3(1.),vec3(1.112,1.79,1.42),season.z);
        if(species==58) {
            float honey=fract(part*3.927);
            color*=mix(vec3(1.),mix(vec3(1.273,.757,.897),vec3(1.658,1.738,1.394),honey),season.z);
        }
        float upland=smoothstep(3.,26.,base.y);
        if(family==33)color*=mix(vec3(1.),vec3(.819,.916,.988),upland);
        if(family==34||family==35||family==38)
            color*=mix(vec3(1.),vec3(.784,.842,.963),upland);
        if(family==34)keep=dot(season,vec4(.84,1.,.837,0.));
        if(family==35)keep=dot(season,vec4(.95,1.,.895,0.));
        if(family==36)keep=dot(season,vec4(.75,.953,.701,0.));
        if(family==37)keep=dot(season,vec4(.188,1.,.668,0.));
        if(family==38)keep=dot(season,vec4(.97,1.,.91,.029));
        if(family==39)keep=dot(season,vec4(.98,1.,.953,.463));
        if(family==40)keep=dot(season,vec4(.93,1.,.85,.317));
        if(family==41)keep=dot(season,vec4(.96,.67,.13,0.));
        if(family==42)keep=season.x*(1.-.381*snow);
        if(species==56)keep=dot(season,vec4(.864,1.,.092,0.));
        if(info.z==-9.) {
            // The thin crown over the bridge landing is already losing
            // its leaves in the two autumn references. Keep the long
            // branches distinct from the darker stand behind it.
            keep=dot(season,vec4(.771,.956,.624,.116));
            float olive=dot(color,vec3(.266,.609,.125));
            color=mix(color,mix(color,vec3(olive),.291)*vec3(1.662,1.429,1.491),season.z);
        }
        if(info.z== -3.) {
            // One shoreline willow frames the summer view through the
            // arch. It is already losing long switches in the December
            // surveys. Sparse lower branches open a window under the lime.
            if(family==36) {
                keep=dot(season,vec4(.72,.992,.027,0.));
                color*=mix(vec3(1.),vec3(.943,.886,.981),season.z);
            }
            if(family==34) {
                keep=dot(season,vec4(.82,.984,.418,0.));
            }
            if(family==35) {
                // The two smaller crowns shed in stages, retaining
                // different amounts of last season's upper leaves.
                keep=dot(season,vec4(.95,1.,mix(.232,.104,info.y),0.));
            }
            if(family==38) {
                keep=dot(season,vec4(.941,.986,.868,.006));
                // Faded copper needles turn tawny in the pale variant.
                float young=smoothstep(.31,.854,info.x);
                color*=mix(vec3(1.),mix(vec3(1.187,1.248,1.408),vec3(.947,.889,1.053),young),season.z);
            }
            if(family==33){
                float chroma=dot(color,vec3(.268,.618,.114));
                color=mix(color,vec3(chroma),.126)*vec3(1.049,1.013,.968);
            }
        }
    } else if(form==44 || form==50) {
        keep=dot(season,vec4(.252,1.,.107,0.));
        chosen=info.y;
        // Separate a blue-green wax bloom from the warmer new shoots.
        // Vary whole leaves without moving markings through the surface.
        float lustre=fract(.583*info.y+info.x*1.733);
        vec3 variation=mix(vec3(.747,.849,.945),vec3(1.378,1.144,.843),lustre);
        color*=mix(vec3(1.),variation,season.y);
        color*=season.x*vec3(1.07,1.12,.79)
              +season.y*mix(vec3(.712,.891,.931),vec3(1.088,1.11,1.042),info.x)
              +season.z*mix(vec3(1.612,1.082,.679),vec3(2.177,.81,.463),info.x)
              +season.w*vec3(.761);
    } else if(form==45) {
        keep=season.y*(1.-.693*snow);
        chosen=info.y;
        if(local.y>.79)color*=mix(vec3(.984,.939,.967),vec3(.963,.906,.908),info.x);
    } else if(form==46) {
        // A small scattering of bent stems still stands above the winter
        // water. The transition band below spans .154 of the population.
        keep=dot(season,vec4(.033,.008,.924,.167));
        chosen=info.y;
        // Independent curvature, age and height. All points on a broken
        // stem, including its folded blade, share the same deformation.
        float bend=smoothstep(.06,.953,local.y);
        vec2 dir=vec2(cos(phase),sin(phase*2.));
        float shoulder=sin(6.891*local.y+1.724*phase)*smoothstep(-.012,.31,local.y);
        vec2 sideways=vec2(-dir.y,dir.x);
        p.xz+=base.w*(bend*vec2(.176,.122)*dir+.048*shoulder*sideways);
        p.y=base.y+(p.y-base.y)*(.854+.257*info.x)+base.w*.333*dot(dir,local.xz)*bend;
        vec3 ochre=mix(vec3(.524,.499,.531),vec3(1.092,1.136,1.162),info.x);
        color*=mix(ochre,vec3(.594,.878,.563),smoothstep(.731,.982,info.x));
    } else if(form==47) {
        color*=season.x*vec3(1.1,1.08,.918)+season.y*vec3(.846,1.,.944)
              +season.z*vec3(1.15,.90,.82)+season.w*vec3(1.273,.88,.87);
        if(info.z==-8.) {
            color*=mix(vec3(.681,.799,.923),vec3(1.178,1.123,.977),info.x);
            color*=mix(vec3(1.),vec3(1.298,.911,.712),season.z*info.y);
        }
        if(part>.74 && part<.83)
            color*=1.+season.z*vec3(.362,.309,.034)+season.w*vec3(.181,.197,.08);
    } else if(form==48||form==49) {
        keep=dot(season,vec4(.186,.049,.99,.35));
        if(form==49&&species>=65){
            // Age controls waterlogging. Turnover is continuous in
            // season, with a brief shrink towards the centre at release.
            chosen=info.z;
            keep=dot(season,vec4(.153,.027,1.,.138));
            float growth=smoothstep(-.001,min(.137,1.-chosen),keep-chosen);
            p.xz=base.xz+(p.xz-base.xz)*growth;
            color*=mix(vec3(.337,.313,.383),vec3(1.211,1.073,.781),info.x);
        }
        if(form==48&&info.z==-8.) {
            keep=dot(season,vec4(.449,.283,.936,.373))*(1.-.867*snow);
            float age=fract(info.x+.567*info.y);
            color*=mix(vec3(.352,.496,.483),vec3(.878,.979,.877),age*age);
            color*=mix(vec3(.83,.862,.931),vec3(1.326,1.126,.896),season.z);
        } else if(form==48&&info.z==-7.) {
            keep=part>1.?.435*season.x*(1.-.817*snow):dot(season,vec4(.041,.18,.98,.282));
            color*=.794+.242*info.x;
        } else color=mix(color,vec3(.978,.66,.723),season.x);
    } else if(form==51) {
        keep=season.x*(1.-.38*snow);
        color*=botanicalTint(42,info.x,part);
    } else if(form==52) {
        keep=dot(season,vec4(0.,.39,1.,.033));
        chosen=info.y;
        color*=mix(vec3(.816,.577,.411),vec3(.924,1.,.954),season.y);
        if(part>.5)color*=mix(vec3(1.083,1.042,.986),vec3(.774,.917,.765),season.y);
        color*=mix(vec3(1.),mix(vec3(.681,.557,.651),vec3(.982,.863,.84),info.x),season.z);
    } else if(form==55) {
        keep=smoothstep(.032,.315,snow);
        p.y+=uv.x*snow;
    } else if(form==54) {
        keep=dot(season,vec4(.995,.743,.522,.0))*(1.-.624*snow);
        if(info.z==-5.)keep=dot(season,vec4(.889,.967,.423,0.))*(1.-.624*snow);
        color*=mix(vec3(.855,.651,.728),vec3(1.156,1.172,1.034),info.x);
        if(info.z==-5.)color*=vec3(1.221,1.121,1.193);
    } else if(form==53) {
        keep=season.w+(species==56?season.z:0.);
    }
    // Every vertex belonging to an organ has the same identity. The
    // collapsed point is shared by all three vertices, including shadows.
    if(chosen>=keep){p=base.xyz;return;}
    if(form==48)return;
    if((form>=44&&form<=46)||form==50||form==52) {
        // One growth coefficient for the entire organ, including its
        // petiole. Emergence and collapse both pass through the water.
        float opening=clamp((keep-chosen)/max(.001,min(.154,1.-chosen)),0.,1.);
        float growth=opening*opening*(3.-2.*opening);
        p.xz=mix(base.xz,p.xz,.431+.569*growth);
        p.y=base.y+mix(-.132*base.w,p.y-base.y,growth);
    }
    if(form<=43||form==51||form==53||form==55) {
        bool sapling=species!=39&&species!=40;
        if(sapling) {
            float u=smoothstep(.21,6.51,local.y);
            vec2 lean=vec2(2.*info.y-1.,2.*info.x-1.);
            p.xz+=u*base.w*(lean*.37+vec2(.182,.123)*sin(phase+.91*local.y));
        }
    }
    float speed=min(9.,length(wind.xz));
    float gust=sin(dot(p.xz,vec2(.31,.22))+1.43*seconds+phase);
    float wave=sin(dot(p.xz,vec2(-.16,.53))+2.21*seconds-1.7*phase);
    vec2 air=wind.xz*(.84+.163*wave)+vec2(.42,.31)*(gust+.36*wave);
    if(info.z==-5.) {
        // Huagang: one hinge through wood, petioles and corollas. A cane
        // hanging over water still bends below the pot's ground plane.
        float span=length(local-vec3(0.,.267,0.));
        float pass=smoothstep(.15,1.23,span);
        p.xz+=air*(.012*pass)*min(base.w,1.2);
        p.y+=wave*.0123*pass;
        if(form==43){
            float flex=uv.x*uv.x;
            p.xz+=air*(flex*.0035*pass);
            p.y+=gust*flex*.005*pass;
        }
    } else if(form==49) {
        p.xz+=.016*air+.026*vec2(wave,gust);
        if(species>=65){
            float age=phase+.717*seconds;
            vec2 margin=vec2(.112,.058)*sin(age+.161*base.z);
            vec2 move=margin+vec2(.076,-.133)*cos(.571*age-.175*base.x);
            float rotation=sin(.677*age)*.421;
            mat2 driftTurn=mat2(cos(rotation),sin(rotation),-sin(rotation),cos(rotation));
            p.xz=base.xz+move+driftTurn*(p.xz-base.xz);
            n.xz=driftTurn*n.xz;
        }
        vec3 crest=waterline(p.xz);
        p.y=crest.x+.0019+base.w*(.0015+.081*(local.y-.024));
        if(species>=65)p.y=crest.x+(species==68?.00091:.00153)+base.w*local.y;
        n.xz+=n.y*crest.yz;
    } else if(form<=43||form==51||form==53||form==55) {
        float height=max(0.,local.y);
        float bend=smoothstep(.41,9.1,height);
        if(species==36) {
            float drape=smoothstep(.72,2.95,length(local.xz))*smoothstep(.02,.92,height);
            bend=max(bend,drape*.639);
        }
        if(info.z==-6.)
            bend=smoothstep(.003,1.143,height)*.29;
        else if(form==39||form==40||form==41||form==43&&species==39)
            bend=max(bend,smoothstep(.0,1.1,height)*.316);
        p.xz+=.049*air*bend*min(1.3,base.w);
        if(form!=32 && form!=53 && form!=55) {
            float tip=form==43||form==51?uv.x:fract(uv.y*4.);
            if(form==38&&uv.x>=2.&&uv.x<3.)tip=max(0.,(tip-.022)/.978);
            float flutter=sin(3.15*seconds+dot(p.xz,vec2(1.16,1.93))+13.*part+phase);
            if(form==43&&species==38&&part>=4.&&part<5.)tip*=.207;
            if(form==43&&part>=5.&&part<7.)tip*=.736;
            if(form==43&&species==39&&part>=7.&&part<8.)tip*=.244;
            float swing=family==36?.053:.014;
            p.xz+=tip*tip*air*(swing*(.36+.35*flutter));
            p.y+=tip*tip*flutter*(.007+.0027*speed);
            n.xz+=tip*flutter*vec2(.087,.067);
        }
    } else {
        float flex=smoothstep(-.16,1.13,local.y);
        if(form==47&&info.z==-8.)flex=smoothstep(.021,.814,local.y);
        float tilt=sin(3.1*seconds+8.*info.y+2.4*p.x);
        float radius=form==44?uv.x:0.;
        // Each root has one phase shared from petiole to blade. The
        // neighbouring flower, leaf and seed head flex at different rates.
        float response=.024;
        if(form==44||form==50||form==45||form==46||form==52) {
            float rate=(form==44||form==50)?1.94:form==45?1.47:1.68;
            response*=.923+.268*sin(seconds*rate+phase+.187*local.y);
        }
        p.xz+=air*flex*response;
        p.y+=radius*(tilt*(.009+.0036*speed)-.031*snow);
        n.xz+=radius*tilt*.083*vec2(1,.7);
        // Shallow pads and petioles use the same vertical wave at their
        // attachment. The lower stem remains rooted below the surface.
        if(form==44||form==50)
            p.y+=.006*gust*smoothstep(-.12,.01,local.y)*(1.-smoothstep(.04,.16,local.y));
        if(form==47)p.xz+=air*.041*flex*flex;
    }
}
