    // Older trees over the water. A fork can reach out over the pond,
    // whereas the high centre and the shorter back limbs clear the path.
    // Positions are relative to the shaft, in units of crown radius and
    // total height. The same forks drive all five levels of detail.
    void bankTree() {
        struct Fork {float split,x,y,z;};
        constexpr Fork arm[]={
            {.178f,1.086f,.356f, .184f}, {.221f,-.253f,.467f,-.621f},
            {.245f, .322f,.492f, .764f}, {.284f, .811f,.541f,-.461f},
            {.314f,-.663f,.504f, .155f}, {.329f, .721f,.612f, .416f},
            {.408f,-.336f,.644f, .548f}, {.436f, .173f,.618f,-.696f},
            {.485f,-.512f,.707f,-.215f}, {.541f, .552f,.729f,-.084f},
            {.596f, .166f,.808f, .404f}, {.682f,-.101f,.857f,-.101f}
        };
        bool plane=form==LakePlane;
        vec3 tint=plane?vec3(.977f,.982f,.89f):vec3(.904f,.991f,1.027f);
        for(auto& a:arm) {
            float y=a.split*s.height;
            auto base=shaftAt(y);
            vec3 dir=unit(vec3(a.x,0,a.z)),side=cross(dir,Y);
            vec3 end=base+vec3(a.x*s.radius,(a.y-a.split)*s.height,a.z*s.radius);
            float lean=rng(-.146f,.177f);
            float run=distance(end,base);
            auto joint=[&](float t) {
                float turn=std::sin(pi*t);
                vec3 p=mix(base,end,t);
                return p+run*(turn*(lean*side-.071f*dir)+.075f*std::sin(t*5.83f)*Y);
            };
            std::array<vec3,5> limb{base,joint(.227f),joint(.534f),joint(.781f),end};
            float thick=s.trunk*mix(.697f,.264f,a.y);
            float shade=(.538f+.517f*a.y)*rng(.842f,1.034f);
            Seed twigs(rng.next());
            if(lod==0)branch(smoothPath(limb),thick,.039f,7,bark);
            else if(lod==1)branch(limb,thick,.042f,4,bark);
            else if(lod==2||lod==3) {
                stem(base,limb[2],thick,thick*.62f,bark);
                stem(limb[2],end,thick*.62f,.054f,bark);
            }
            if(lod==4) {
                float w=s.radius*.72f;
                // Hold the lowest fan above the sloping bridge deck.
                float drop=w*std::min(.35f,a.y-.211f);
                vec3 top=end+Y*(s.height*.174f)+dir*w*.121f;
                stem(base,end,thick,.061f,bark,Trunk,-1,1);
                spray(end-drop*Y,top,side*w*1.51f,vec3(0),unit(dir+Y),
                      tint*shade,s.material,8,1.f+twigs(),1,1);
                spray(end-.92f*drop*Y,top,dir*w*1.38f,vec3(0),unit(side+Y),
                      tint*shade,s.material,9,1.f+twigs(),1,1);
                if(plane)spray(base,top,side*w,vec3(0),Y,bark,Twigs,13,twigs(),1,1);
                continue;
            }
            for(int k=0;k<7;++k) {
                auto start=limb[k<2?2:k<4?3:4];
                float angle=k*phyllo+twigs(-.51f,.51f);
                vec3 out=unit(dir*(.514f+std::sin(angle))+.94f*std::cos(angle)*side);
                float length=s.radius*twigs(.189f,.346f);
                vec3 tip=start+out*length+Y*twigs(.13f,1.68f);
                vec3 elbow=mix(start,tip,.526f)+Y*twigs(.084f,.526f)+side*twigs(-.36f,.31f);
                float tone=shade*twigs(.797f,1.24f);
                Seed leaves(twigs.next());
                if(lod<=1) {
                    branch(std::array<vec3,3>{start,elbow,tip},.061f,.014f,lod==0?5:3,bark);
                }else stem(start,tip,.068f,.019f,bark,Trunk,-1,1);
                if(plane) {
                    spray(start,tip+out*.518f+Y*1.133f,cross(out,Y)*1.77f,vec3(0),
                          unit(out+Y),bark,Twigs,13,leaves(),1,1);
                }
                int n=lod==0?10:lod==1?9:lod==2?9:7;
                for(int i=0;i<n;++i) {
                    vec3 radial=direction(i*phyllo+angle+leaves(-.444f,.421f));
                    vec3 ray=unit(radial+.377f*out+Y*leaves(-.354f,1.518f));
                    float span=leaves(.741f,1.162f)*(lod==0?1.16f:lod==1?1.542f:lod==2?1.743f:2.004f);
                    // Against the sunset the isolated side branches carry
                    // smaller, separated sprays, tapering before the tip.
                    if(form==DamCamphor)span*=.754f+.145f*smoothstep(.271f,.687f,a.y);
                    vec3 head=lod==0?tip:mix(elbow,tip,leaves(.59f,1.f));
                    if(lod==0) {
                        head+=ray*leaves(.423f,.919f);
                        stem(tip,head,.018f,.005f,bark);
                        terminal(leaves,head,ray,unit(out+Y),tone);
                    }
                    vec3 normal=unit(dir+.214f*ray+.371f*out+Y);
                    vec3 flank=unit(cross(ray,unit(Y+radial*leaves(-.62f,.62f)))+
                                      Y*leaves(-.481f,.481f));
                    vec3 color=shadeColor(tint,tone,ray.y,leaves);
                    int tile=lod==0?leaves.index(2):8+leaves.index(2);
                    if(form==DamCamphor) {
                        if(i%5)tile=i%2?10:14;
                        else tile=k%2?1:8;
                        color*=vec3(.977f,1.113f,1.059f);
                    }
                    spray(head,head+span*ray,flank*(span*1.375f),.121f*Y,normal,
                          color,s.material,tile,leaves(),lod==0?2:1,lod==0?2:1);
                }
            }
        }
    }
    static vec3 shadeColor(vec3 tint,float tone,float rise,Seed& paint) {
        return tint*(tone*(.95f+.169f*rise)*paint(.867f,1.19f));
    }
    vec3 shaftAt(float y) const {
        int k=1;
        while(k<8&&main[k].y<y)++k;
        return mix(main[k-1],main[k],(y-main[k-1].y)/(main[k].y-main[k-1].y));
    }

    // Water-edge conifers have short upright leaders and slender, open
    // whorls. The oldest lateral boughs sag before turning up at the tips.
    // Independently seeded twig fans preserve the silhouette across LODs.
    void spire() {
        bool evergreen=form==LakeFir;
        vec3 tint=evergreen?vec3(.59f,.763f,.847f):vec3(.88f,.962f,1.071f);
        for(int i=0;i<s.limbs;++i) {
            float t=float(i)/(s.limbs-1);
            vec3 p=shaftAt(mix(s.branchStart,.954f,t)*s.height);
            vec3 d=direction(i*phyllo+rng(-.522f,.522f)),side=cross(d,Y);
            float spread=(.589f+.367f*smoothstep(0.f,.249f,t))*std::pow(1.f-t,.653f);
            float reach=s.radius*spread*rng(.526f,1.068f)*(1.f-.317f*t*t)+.046f;
            float lift=rng(-.517f,.356f)+t*.694f;
            vec3 end=p+d*reach+Y*lift;
            vec3 elbow=mix(p,end,.437f)+side*rng(-.198f,.207f)-Y*(.218f*(1.f-t));
            float value=(.674f+.402f*t)*rng(.747f,1.119f);
            float span=.293f+spread*1.201f;
            Seed sprig(rng.next());
            if(lod==4&&i%3)continue;
            if(lod<=1)branch(std::array<vec3,3>{p,elbow,end},.042f*span,.008f,lod==0?5:3,bark);
            else if(lod<4)stem(p,end,.051f*span,.012f,bark,Trunk,-1,1);
            if(!evergreen && (lod<4||i%2==0)) {
                spray(p,end+Y*.754f,side*(1.451f*span),vec3(0),unit(d+Y),
                      bark,Twigs,13,sprig(),1,1);
            }
            // Slender exposed tips admit sky between branchlets, while
            // the lower crown carries older, denser sprays. A few low
            // branches are bare beneath the living rim.
            if(t<.26f&&i%3==0)continue;
            int n=lod==0?10:lod==1?9:lod==2?8:lod==3?6:2;
            for(int j=0;j<n;++j) {
                float a=1.f-.778f*j/n;
                auto base=lod<=1?(a<.437f?mix(p,elbow,a/.437f):mix(elbow,end,(a-.437f)/.563f)):mix(p,end,a);
                float bias=(j%2?-1.f:1.f)*sprig(.28f,1.034f);
                vec3 axis=unit(d*.616f+side*bias+Y*(sprig(-.539f,.927f)+t*.711f));
                float extent=span*sprig(.824f,1.231f)*(lod==0?.764f:lod==1?.936f:lod==2?1.046f:lod==3?1.22f:2.02f);
                if(evergreen)extent*=.773f;
                auto tip=base+axis*extent;
                vec3 width=unit(cross(axis,Y)+Y*sprig(-.69f,.79f));
                auto normal=unit(Y*.778f+d+.38f*axis);
                if(lod==0)stem(base,tip,.018f,.004f,bark);
                int cell=lod<2?7:lod==4?8:(j%4==0?9:7);
                if(evergreen&&lod<4)cell=j%3?7:6;
                auto col=shadeColor(tint,value,axis.y,sprig);
                spray(base,tip,width*extent*.898f,-Y*.084f,normal,col,s.material,cell,
                      sprig(),lod==0?2:1,lod==0?2:1);
                if(lod<2||j%3==0) {
                    auto other=unit(cross(axis,width));
                    spray(base,tip,other*extent*.873f,-Y*.071f,normal,col,s.material,
                          (lod==0||evergreen)?6:9,sprig(),lod==0?2:1,1);
                }
            }
        }
    }
