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
    // Local stock in metric UVs. The existing surface and fish libraries keep
    // their original indices. 17–23 follow the bay master, 24 the fibre plate.
    if(layer==24)return vec2(1.);
    if(layer==17)return vec2(.60);
    if(layer==18)return vec2(2.32,.436);
    if(layer==19)return vec2(.412);
    if(layer==20)return vec2(.36,.32);
    if(layer==21)return vec2(.53,.38);
    if(layer==22)return vec2(.4505);
    if(layer==23)return vec2(.68,.38);
    if(layer==0)return vec2(.64);
    if(layer<=2)return vec2(1.12,.48);
    if(layer==3)return vec2(.47);
    if(layer==4)return vec2(.85);
    if(layer==5)return vec2(.36);
    if(layer==6)return vec2(.76);
    return vec2(.91);
}
int bayLayer(int part){
    if(part>=520&&part<=527)return 17+part-520; // isolated transfer board
    if(part==501||part==502||part==503||part==514)return 18;
    if(part==504)return 19;
    if(part==505||part==506)return 20;
    if(part==507||part==508||part==518||part==519||part==535||part==536)return 21;
    if(part>=509&&part<=513)return 22;
    return -1;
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

// A grazing tread may cover several mm of stone along the line of sight
// while still resolving individual grains in the other direction. Resolve
// the major axis of its pixel footprint and integrate four shorter taps.
// Limit this to the bay's close mineral finish, leaving the sampler shared
// with the old courtyards, wildlife and the angular fields unchanged.
vec4 dressedStone(vec3 coord,vec2 gx,vec2 gy){
    vec2 u=vec2(gx.x,gy.x);
    vec2 v=vec2(gx.y,gy.y);
    float a=dot(u,u),b=dot(u,v),c=dot(v,v);
    float root=length(vec2(a-c,2.*b));
    float major2=.5*(a+c+root);
    float minor2=max(0.,.5*(a+c-root));
    float narrow2=max(minor2,1./(512.*512.));
    if(major2<=narrow2*1.21)
        return textureGrad(studioSurface,coord,gx,gy);
    vec2 axis=normalize(a>c?vec2(major2-c,b):vec2(b,major2-a));
    float span2=max(narrow2,major2*.0625);
    float mip=.5*log2(span2*(512.*512.));
    vec3 stride=vec3(axis*(.1291*sqrt(major2-span2)),0.);
    vec4 sum=textureLod(studioSurface,coord-stride,mip)+textureLod(studioSurface,coord+stride,mip);
    sum+=textureLod(studioSurface,coord-stride*3.,mip)+textureLod(studioSurface,coord+stride*3.,mip);
    return sum*.25;
}

// The unwrapped metric lengths and handedness come from the edited mesh.
// Layer 17 carries a real pore pattern. Keep the clear coat's roughness
// independent of that unsealed sample. The opaque paint never reads wood.
vec4 bayFinish(int layer,int part,vec2 metric,inout vec3 tint,inout vec3 n,
               inout float gloss,inout float reflection){
    vec2 pitch=metres(layer);
    vec2 dx=dFdx(metric),dy=dFdy(metric);
    float size=max(length(dx),length(dy));
    float resolved=1.-smoothstep(.009,.109,size);
    bool stepFace=part>=510&&part<=512;
    float level=0.;
    vec2 origin=vec2(0.);
    if(stepFace){
        // From the nose back to the heel on a single stone. The riser UV
        // is negative below the eased front. Keep one phase on the return.
        level=floor((world.y-min(0.,metric.y)-1.218)/.1311667+.32);
        origin=level*vec2(.347,.208);
    }
    vec3 stock=vec3((metric+origin)/pitch,layer);
    vec4 data=layer==22?dressedStone(stock,dx/pitch,dy/pitch):
                          textureGrad(studioSurface,stock,dx/pitch,dy/pitch);
    float height=2.*data.a;
    float rough=data.b;
    vec2 relief=2.*data.rg-1.;
    if(layer==18){
        vec2 m=metric/.60;
        vec4 grain=textureGrad(studioSurface,vec3(m,17.),dx/.60,dy/.60);
        // The broad stock gives the growth lines. Narrower, interrupted
        // strands give each millimetre a direction under the clear finish.
        // Use the metric straight grain throughout; do not rotate direction
        // when a cylinder or a fillet turns through the angle of the light.
        vec2 sizeFine=vec2(.453,.092);
        vec2 stripeUV=metric/sizeFine+vec2(.531,.247);
        vec4 strand=textureGrad(studioSurface,vec3(stripeUV,18.),dx/sizeFine,dy/sizeFine);
        vec2 poreSpan=vec2(.163,.078);
        vec4 fleck=textureGrad(studioSurface,vec3(metric/poreSpan+.621,17.),dx/poreSpan,dy/poreSpan);
        float detail=1.-smoothstep(.00075,.0058,size);
        float mark=(strand.a-.5)*(.83+.472*data.b);
        float ray=(fleck.a-.5)*.48;
        // Board-length arcs from the measured walnut offcut. Use only
        // its short-range value, normal and roughness variations. Large
        // knots, pigment and the low-frequency cast stay out of the finish.
        vec2 span=part==501?vec2(1.167,.363):part==514?vec2(.757,.394):vec2(.61,.28);
        vec4 fibre=textureGrad(studioSurface,vec3(metric/span,24.),dx/span,dy/span);
        float poreWeight=1.-smoothstep(.003,.017,size);
        float figure=fibre.a-.5;
        // The shaft is close to the pith. Suppress the broad rays of a
        // tangentially cut board there, particularly around dark knots.
        if(part==501){
            figure=clamp(figure,-.139,.216)*.354;
            poreWeight*=.894;
        }
        float heart=figure*poreWeight;
        float cut=detail*(mark*.68+ray*.83);
        // Both grain axes follow U; combine unequal periods on long boards.
        float pore=grain.a-.5;
        height=1.+.628*(height-1.)+(part==501?.274:part==514?.251:.378)*pore+1.183*cut;
        height+=(part==501?1.51:part==514?1.126:1.216)*heart;
        relief=relief*.71+(grain.rg-vec2(.489,.506))*1.16;
        relief+=detail*((strand.xy-.5)*1.17+(fleck.xy-vec2(.489,.506))*1.13);
        rough+=.21*(grain.b-.89)-.122*pore+detail*(.512*(strand.b-.424)-.186*ray);
        relief+=poreWeight*(fibre.xy-.5)*(part==501?.954:1.661);
        rough+=poreWeight*.794*(fibre.b-.689)-.22*heart;
        tint*=vec3(1.+.109*cut,1.-.104*cut+.192*heart,1.-.22*cut+.384*heart);
        if(part==501){
            tint*=vec3(.915,.874,.851);
            rough-=.034;
        }else if(part==502){
            rough+=.086;
        }else if(part==503){
            tint*=vec3(1.017,.965,.942);
            rough+=.012;
        }else if(part==514){
            float touch=smoothstep(.18,.875,n.y)*(.82+.18*sin(9.8*metric.x));
            rough-=.161*touch;
            relief*=1.-.64*touch;
            tint*=mix(vec3(1.),vec3(1.077,1.068,1.038),touch);
        }
    }else if(layer==19){
        rough+=.085;
        tint*=vec3(.936,.908,.927);
    }else if(layer==20){
        // Changes of sheen in the enamel, without show-through of lumber.
        rough+=part==505?.026:.076;
        vec2 skinPitch=vec2(.089,.081);
        vec4 skin=textureGrad(studioSurface,vec3(metric/skinPitch,20.),dx/skinPitch,dy/skinPitch);
        height+=.71*(skin.a-.5);
        rough+=.68*(skin.b-.31);
        relief+=1.94*(skin.rg-.5);
    }else if(layer==21){
        // Fine runnels aligned to the roof pitch, stronger inside the
        // courses than on the exposed outside of a roll.
        float stream=smoothstep(.48,.733,data.b+.52*(.5-data.a));
        float water=stream*smoothstep(.37,.91,n.y);
        height*=1.-.076*water;
        tint*=mix(vec3(.974,.992,1.034),vec3(.941,.992,.967),water);
        rough+=part==508?.045:.092*water-.043;
        relief*=.864;
        if(part==508){
            // Pressed end tiles do not have the long roof-slope runnels.
            // Use the fired sample at two scales, keep small isolated pits
            // and vary the cloudy kiln tone across each stamped face.
            const mat2 spin=mat2(.745,.667,-.667,.745);
            const mat2 turn=mat2(.422,-.907,.907,.422);
            vec2 st=spin*metric/.264;
            vec2 gt=turn*metric/.162;
            vec4 clay=textureGrad(studioSurface,vec3(st,21.),spin*dx/.264,spin*dy/.264);
            vec4 fine=textureGrad(studioSurface,vec3(gt,21.),turn*dx/.162,turn*dy/.162);
            float pit=smoothstep(.635,.804,clay.b+.83*(.5-clay.a));
            float pore=smoothstep(.627,.806,fine.b+.76*(.5-fine.a));
            float clouds=.5*(textureLod(studioSurface,vec3(st*.501,21.),4.4).a+
                             textureLod(studioSurface,vec3(gt*.284,21.),4.2).a)-.5;
            float coarse=clamp(data.a-.5,-.129,.087);
            float hue=clamp(clouds*4.7+(clay.a-.5)*1.93,-.36,.34);
            float fleck=(clay.a-.5)*.42+(fine.a-.5)*.61;
            float detail=1.-smoothstep(.0006,.0062,size);
            float open=detail*(.152*pit+.196*pore);
            height=1.+clouds*1.64+.115*coarse+fleck-open;
            rough=.588+.71*(fine.b-.546)+.43*(clay.b-.546)+.398*open;
            relief=.093*relief+transpose(spin)*(clay.rg-.5)*1.449+
                   transpose(turn)*(fine.rg-.5)*1.316;
            tint*=vec3(.995+.149*hue,.993+.041*hue,1.013-.087*hue);
        }
        if(part==518||part==519||part==535||part==536){
            // The tea room and the pavilion have different row gauges
            // and run perpendicular to each other, in their own frames.
            // U runs uphill along the true laps, V marches along the eave.
            bool tea=part>=535;
            bool cap=part==518||part==535;
            vec2 outwards=tea?normalize(vec2(-.058,.998)):vec2(.98915,.14695);
            float gauge=tea?.2403:5.242/23.;
            vec2 centre=world.xz-vec2(-1697.8,-893.4);
            vec2 along=vec2(-outwards.y,outwards.x);
            float row=(tea?-dot(centre,along)-12.159:dot(centre,along))/gauge;
            float lane=floor(row+(cap?.5:0.))+(cap?0.:.5);
            float across=(row-lane)*gauge;
            float firing=fract((lane+13.3)*(.71774+.1313*lane));
            float u=metric.x;
            float v=metric.y;
            float face=dot(n.xz,outwards);
            float turn=smoothstep(.422,.938,face-.114*n.y);
            float top=smoothstep(.19,.948,n.y);
            // Light traces left around the clay during forming. They
            // curve around each roll independently of its actual joints.
            float slide=.026*sin(63.*v+u*10.+firing);
            float line=u*(122.+firing*59.)+firing*9.7+slide+
                       1.43*sin(23.*u+firing*16.+v*2.41)+.72*sin(47.*u+3.87*v);
            vec2 fineScale=vec2(.146,.121);
            vec4 slip=textureGrad(studioSurface,vec3(metric/fineScale,21.),
                                   dx/fineScale,dy/fineScale);
            float rake=1.-smoothstep(.0032,.017,max(abs(dx.x),abs(dy.x)));
            float kiln=clamp(.36+1.87*(data.b-.55)+.223*sin(17.3*u+firing*41.7),.07,.73);
            float band=kiln*rake*(.574+.426*top)*(cap?1.:.267)*(1.-.91*turn);
            float lip=smoothstep(.17,.956,cos(line+1.36*(data.a-.5)));
            float ridge=(sin(line)+.51*sin(2.*line))*(.719+.412*slip.b);
            float clay=.57*(data.b-.56)+.79*(slip.a-.5);
            relief.x+=band*(.129*ridge+.097*clay);
            relief+=.892*(slip.rg-.5);
            height*=1.+band*(.108*(lip-.44)+.293*clay)+.58*(slip.a-.5);
            // The exposed return is lighter, the top dries first. At the
            // bottom the restrained wash follows the actual drain centre.
            float edge=1.-smoothstep(.006,.074,u+.008*clay);
            float channel=1.-smoothstep(.001,.038,abs(across-.009*(slip.b-.5)));
            float trickle=cap?.17*(1.-top):.561+.439*channel;
            float salt=(.81+.36*clay)*edge+.49*turn;
            float pool=trickle*(.243+.552*stream+.37*edge);
            float film=smoothstep(.431,.694,.64*data.b+.43*slip.b-.186*slip.a);
            height*=1.+.102*salt-.113*pool+(firing-.5)*(.048+.094*top);
            rough+=.089*salt+.171*clay-.141*pool+.043*band*(lip-.5);
            tint*=mix(vec3(1.051,1.022,.973),vec3(.921,.969,.896),film*pool);
            tint*=mix(vec3(1.),vec3(1.046,1.038,1.012),salt);
        }
    }else if(layer==22){
        vec2 slab=metres(23);
        vec4 tool=textureGrad(studioSurface,vec3((metric+origin)/slab,23.),dx/slab,dy/slab);
        float dressed=part==510?.79:part==511?.49:part==512?.238:.477;
        // Use the real crystal sizes of a single slab cutout. Keep a
        // second, rotated, finer fraction as separate dressing grit.
        const mat2 orient=mat2(.808,.589,-.589,.808);
        vec2 chip=orient*(metric+origin)/.152;
        vec4 mineral=textureGrad(studioSurface,vec3(chip,22.),orient*dx/.152,orient*dy/.152);
        float fine=1.-smoothstep(.00064,.0043,size);
        float dark=1.-smoothstep(.204,.441,data.a+.137*(mineral.a-.5));
        float spark=(mineral.a-.5)*fine;
        float crystal=part==510?.578:part==511?.806:part==512?.62:.519;
        height=1.+crystal*(height-1.)+dressed*(2.*tool.a-1.)+.49*spark;
        relief=relief*.693+dressed*(tool.xy*2.-1.);
        relief+=transpose(orient)*(mineral.rg-.5)*.72*fine;
        tint*=mix(vec3(1.),vec3(.961,.977,1.023),dark);
        rough=mix(rough,tool.b,.43)-.326*(data.a-.5);
        rough+=fine*(.37*(mineral.b-.729)-.21*spark);
        if(stepFace){
            // Where feet turn onto the stair, the first few treads collect
            // two worn paths. The leading edge polishes before the heel.
            // The upper surface, rounded lip and riser share this chart.
            float stride=level*.736;
            float jitter=.034*sin(5.54*metric.y+stride)+.024*cos(stride*3.18);
            float u=metric.x+jitter;
            float centre=1.-smoothstep(.117,.76,abs(u));
            vec2 soles=(vec2(u+.239,u-.199)+vec2(.049*sin(2.14*level),.065*cos(2.77*level)));
            soles=exp(-soles*soles*vec2(28.,19.));
            float heightWeight=1.-smoothstep(.046,.241,abs(metric.y-.056));
            float patchy=.782+.218*tool.a+.128*(mineral.a-.5);
            float path=heightWeight*patchy*(.312*centre+.699*soles.x+.53*soles.y);
            float polish=clamp(path*(part==510?.17:part==512?1.27:1.1),0.,1.);
            float stoneWear=polish*smoothstep(-.063,-.022,metric.y);
            float nicks=clamp((.587-mineral.a)*3.1+(.451-tool.a),0.,1.);
            // The worn surface is smoother and slightly deeper in value.
            rough-=.413*stoneWear;
            relief*=1.-.76*stoneWear;
            height=mix(height,.966,.34*stoneWear);
            tint*=mix(vec3(1.),vec3(.861,.881,.914),stoneWear);
            if(part==512){
                float lip=1.-smoothstep(.008,.042,abs(metric.y+.023));
                relief*=1.+lip*(.917-.45*stoneWear);
                tint*=mix(vec3(1.),vec3(.883,.891,.886),lip*(.681+.228*nicks));
            }
            // Cold dampness lingers below the overhang, where the shoe
            // cannot reach and close to the raised cheeks. A shallow flow
            // line runs from the six actual mortar joints, in stair order.
            const float split[6]=float[6](.223,-.326,.217,-.292,.267,-.198);
            float join=abs(metric.x-split[clamp(int(level)-1,0,5)]);
            float runoff=1.-smoothstep(.002,.018+.034*data.a,join);
            float bleed=(tool.a-.5)*.052+.012*(data.b-.71)+.013*(mineral.a-.5);
            float toe=1.-smoothstep(-.139,-.083,metric.y+bleed);
            float backEdge=smoothstep(.198,.293,metric.y-bleed);
            float curb=smoothstep(.795,1.132,abs(metric.x)-.054*(data.a-.5));
            float base=(.91*toe+.86*backEdge)*(1.-.462*centre);
            float water=min(1.,.679*curb+base+.411*runoff);
            tint*=mix(vec3(1.),vec3(.726,.769,.786),water);
            rough-=.109*water;
            float lodged=(.274+.726*curb)*smoothstep(.463,.702,tool.b*.57+mineral.a*.61);
            tint*=mix(vec3(1.),vec3(.817,.883,.719),lodged*water);
            float longMark=(tool.a-.5)*(.61+.42*curb);
            if(part==510)height+=longMark;
        }else if(part==509){
            float foot=1.-smoothstep(2.012,2.16,world.y+.052*(tool.a-.5));
            tint*=mix(vec3(1.),vec3(.826,.867,.856),foot);
            rough-=.079*foot;
        }
    }
    vec3 t=tangentW.xyz-n*dot(n,tangentW.xyz);
    t*=inversesqrt(max(dot(t,t),1.e-7));
    vec3 b=sign(tangentW.w)*cross(n,t);
    vec2 xy=relief*resolved;
    n=normalize(n*sqrt(max(.038,1.-dot(xy,xy)))+t*xy.x+b*xy.y);
    tint*=pow(clamp(height,.345,1.846),1./2.18);
    rough=clamp(rough,.185,.941);
    gloss=.018+.59*(1.-rough)*(1.-rough);
    reflection=.012+.035*(1.-rough);
    return vec4(.5+.5*relief,rough,.5*height);
}


// The angular fields store linear diffuse return and sky visibility.
// Their illumination is evaluated with this frame's sun and ambient sky.
// The averaging width follows the roughness of the reflecting surface.
vec3 porchReflection(vec3 n,vec3 v,vec3 ambient,float opening,float rough,int part){
    vec3 r=reflect(-v,n);
    bool brass=part>=515&&part<=517;
    bool tablet=part>=528&&part<=534;
    bool foil=tablet&&part>=530;
    bool stair=part>=510&&part<=513;
    float azimuth=atan(r.z,r.x+.0000001)*.1591549431+.5;
    float height=asin(clamp(r.y,-1.,1.))*.3183098862+.5;
    float lobe=rough*rough;
    // The image of a 7 mm wire can cross a window in a single pixel.
    // Integrate over that angular span as well as the material's lobe.
    float angular=max(length(dFdx(r)),length(dFdy(r)));
    float radius=max(1.25,84.*lobe);
    if(brass||foil)radius=clamp(sqrt(radius*radius+angular*angular*3168.),4.,56.);
    float mip=clamp(log2(radius),.0,5.8);
    float guard=radius/512.;
    vec2 uv=vec2(azimuth,clamp(height,guard,1.-guard));
    float panel=world.z< -893.4?26.:25.;
    float layer=tablet?29.:brass?panel:stair?28.:27.;
    vec4 transfer=textureLod(studioSurface,vec3(uv,layer),mip);
    if(brass||foil){
        vec2 arc=guard*vec2(.77/max(.37,length(r.xz)),1.16);
        vec2 h=arc*vec2(.973,.23);
        vec2 s=arc*vec2(-.23,.973);
        vec4 wings=textureLod(studioSurface,vec3(uv+h,layer),mip)+
                   textureLod(studioSurface,vec3(uv-h,layer),mip)+
                   textureLod(studioSurface,vec3(uv+s,layer),mip)+
                   textureLod(studioSurface,vec3(uv-s,layer),mip);
        transfer=.374*transfer+.1565*wings;
    }
    float cavity=mix(opening,max(.03,contactLight.r),.71);
    vec3 sky=baseSky(r);
    vec3 indirect=diffuseSky+solar*(.845*sat(sun.y)*(.398+.602*sat(-r.y)));
    vec3 surround=transfer.rgb*indirect+transfer.a*sky;
    surround=mix(surround,ambient*.42,lobe*.31);
    surround*=.35+.65*cavity;
    float nv=clamp(abs(dot(n,v)),0.,1.);
    float fresnel=pow(1.-nv,5.);
    vec3 f0=vec3(.049);
    if(brass){
        f0=part==517?vec3(.765,.458,.171):part==516?vec3(.339,.178,.074):vec3(.544,.332,.127);
        surround+=ambient*(part==517?.103:.034);
    }
    if(foil){
        // The stroke face catches the view through the open side of the
        // porch. The return under it has only a bole-coloured undercoat.
        f0=part==534?vec3(.919,.592,.196):part==531?vec3(.987,.732,.324):
           part==530?vec3(.715,.416,.127):part==533?vec3(.581,.314,.097):
                     vec3(.246,.116,.033);
        // Worked leaf retains a high-gloss thread on its bevel but also
        // gathers a broader reflection from moving past the bright door.
        vec2 broadUV=vec2(uv.x,clamp(uv.y,.137,.863));
        vec4 broad=textureLod(studioSurface,vec3(broadUV,layer),5.78);
        vec3 spill=broad.rgb*indirect+broad.a*sky;
        surround=mix(surround,spill*(.31+.69*cavity),.184);
        surround+=ambient*(part==532?.018:part==531?.104:.079);
        f0*=vec3(1.,.932,.847);
    }
    vec3 f=f0+(max(f0,vec3(1.-rough))-f0)*fresnel;
    return surround*f*(1.-.84*lobe);
}

// Lacquer field, worked mouldings, brass fasteners and gilt lettering.
// All layers are on actual surfaces of the inscribed east tablet.
vec4 tabletFinish(int part,inout vec3 tint,inout vec3 n,inout float gloss,inout float reflection){
    bool gilt=part>=530;
    bool edge=part==531;
    bool ink=part==528;
    float rough=ink?.364:part==529?.373:part==532?.519:edge?.234:part==534?.315:.387;
    vec4 skin=texture(studioSurface,vec3(tex/vec2(.136,.109),20.));
    vec4 petal=texture(studioSurface,vec3(tex/vec2(.074,.093),21.));
    vec4 ground=texture(studioSurface,vec3(tex/vec2(.94,.46),20.));
    vec2 slope=(skin.rg-.5)*(gilt?.58:1.23)+(ground.rg-.5)*(gilt?.824:.481);
    if(gilt){
        slope+=(petal.rg-.5)*.496;
        // A shallow build-up in the ground below the gold leaf, following
        // the original strokes. The raised rim is in the mesh. Two filtered
        // samples across each axis give the direction inside this rim.
        if(part==534){
            float g=clamp((.5-tex.x/1.787)*3.,.001,2.999);
            vec2 centre=vec2((5.+floor(g)-fract(g))*128.,1600.-tex.y*(128./.456));
            vec2 px=1./vec2(textureSize(epigraphy,0));
            vec2 distanceUV=vec2(1.34,1.75);
            vec2 ex=vec2(distanceUV.x,0.);
            vec2 ey=vec2(0.,distanceUV.y);
            vec2 curve=vec2(textureLod(epigraphy,px*(centre-ex),1.44).r-
                            textureLod(epigraphy,px*(centre+ex),1.44).r,
                            textureLod(epigraphy,px*(centre+ey),1.57).r-
                            textureLod(epigraphy,px*(centre-ey),1.57).r);
            float size=max(length(dFdx(tex)),length(dFdy(tex)));
            float resolved=1.-smoothstep(.0028,.011,size);
            vec4 ply=texture(studioSurface,vec3(tex/vec2(.319,.416),20.));
            vec4 flake=texture(studioSurface,vec3(tex/vec2(.173,.139),21.));
            vec2 tilt=.63*(ply.rg-.5)+.426*(flake.rg-.5);
            slope+=resolved*(curve*.072+tilt);
            rough+=resolved*(.297*(flake.b-.56)-.644*(ply.a-.5)-.035);
        }else if(edge){
            vec4 burnish=texture(studioSurface,vec3(tex/vec2(.218,.154),21.));
            rough+=.791*(burnish.b-.55);
            slope+=(burnish.rg-.5)*.91;
            tint*=1.+.661*(burnish.a-.5);
        }
        slope+=(ground.rg-.5)*.286;
        tint*=.943+.118*petal.a-.141*(skin.b-.31);
        rough+=.893*(skin.b-.31)+.23*(petal.b-.55);
    }else{
        tint*=vec3(1.268,1.24,1.171)*(1.+.739*(ground.a-.5)+.946*(skin.a-.5));
        rough+=.871*(skin.b-.31)+.397*(ground.b-.31);
        if(part==529){
            // The moulding is rubbed reddish lacquer. Striations on the
            // visible underside follow the length, then turn at the mitre.
            vec2 brushUV=tex/vec2(.388,.036);
            vec4 brush=texture(studioSurface,vec3(brushUV,20.));
            vec4 fibres=texture(studioSurface,vec3(tex/vec2(.674,.105),18.));
            float rim=smoothstep(.24,.9,abs(n.y));
            float streak=(brush.a-.5)+.483*(fibres.a-.5);
            tint*=vec3(.891,.879,.902)*(1.+(.646+.821*rim)*streak);
            rough+=.817*(brush.b-.31)-.19*streak;
            slope+=vec2(.322,1.319)*(brush.rg-.5)+vec2(.23,.97)*(fibres.rg-.5);
        }
    }
    vec3 t=tangentW.xyz-n*dot(tangentW.xyz,n);
    t*=inversesqrt(max(1.e-7,dot(t,t)));
    n=normalize(n+t*slope.x+sign(tangentW.w)*cross(n,t)*slope.y);
    gloss=gilt?.192:.127;
    reflection=0.;
    return vec4(.5+.5*slope,clamp(rough,.209,.612),skin.a);
}

// Brass strap, worn pull and nail heads. Very fine directional marks
// remain in the local frame. Neither the horizon nor a sky highlight is
// carried by the pigment; the cast substrate has the broadest lobe.
vec4 handBrass(int part,inout vec3 tint,inout vec3 n,inout float gloss,inout float reflection){
    bool ring=part==517;
    bool plate=part==516;
    vec2 local=vec2(dot(world.xz-vec2(-1697.8,-893.4),vec2(-.14695,.98915)),world.y-3.221);
    // Finger wear is confined to the lower arc of each drop handle and
    // the middle of the upright pulls. The backplate ages behind the eye.
    bool tall=abs(local.x)<1.32;
    float grip=tall?1.-smoothstep(.027,.051,abs(local.y+.268)):
                     1.-smoothstep(-.034,.005,local.y);
    float touch=ring?grip:0.;
    vec2 mark=vec2(abs(abs(local.x)-2.313247)-.0282,local.y-.022);
    float socket=plate&&!tall?1.-smoothstep(.003,.018,length(mark*vec2(1.277,.888))):0.;
    vec2 st=tex*vec2(8.2,32.);
    vec4 metal=texture(studioSurface,vec3(st,20.));
    vec4 forging=texture(studioSurface,vec3(tex*vec2(9.11,9.43),5.));
    vec4 buff=texture(studioSurface,vec3(tex*vec2(36.,47.),20.));
    float haze=.638*(metal.b-.31)+.19*(forging.a-.5)+.41*(buff.b-.31);
    float pits=smoothstep(.423,.669,.56*forging.b+.74*metal.b);
    float rough=clamp((ring?.391-.071*touch:plate?.582:.436)+haze+.064*pits+.097*socket,.246,.748);
    tint*=plate?vec3(.925,.83,.725):ring?vec3(.881,.747,.58):vec3(.953,.872,.847);
    tint*=.902+.183*forging.a+.273*(buff.a-.5);
    tint*=mix(vec3(1.),vec3(.454,.497,.478),socket);
    tint*=mix(vec3(1.),vec3(1.168,1.16,1.099),touch);
    vec2 slope=(metal.rg-.5)*.82+(forging.rg-.5)*(plate?.739:.277)+(buff.rg-.5)*.67;
    vec3 t=tangentW.xyz-n*dot(n,tangentW.xyz);
    t*=inversesqrt(max(dot(t,t),1.e-7));
    n=normalize(n+t*slope.x+cross(n,t)*sign(tangentW.w)*slope.y);
    gloss=ring?.332+.094*touch:plate?.096:.212;
    reflection=0.;
    return vec4(.5+slope*.5,rough,forging.a);
}
