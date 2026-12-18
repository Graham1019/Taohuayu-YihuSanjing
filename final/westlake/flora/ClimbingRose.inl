    // Climbing roses on the carp terrace. Local +X points over the coping.
    // The corner plant has a long upper spray and two lower, pendant arms.
    // One seed per cane keeps the forks, colours and terminal blooms at
    // their original positions when intermediate leaves are simplified.
    void rosette(vec3 base,vec3 axis,float size,float tone,float id,bool trained) {
        vec3 a=tangent(axis),b=cross(axis,a);
        vec3 red(.991f,.061f,.169f),coral(1.153f,.326f,.316f),shell(1.169f,.64f,.735f);
        vec3 col=tone<.713f?mix(red,coral,.69f*tone):mix(red,shell,(tone-.713f)*3.38f);
        int n=lod==0?14:lod==1?8:5;
        for(int j=0;j<n;++j) {
            float angle=phyllo*j+tau*id;
            vec3 ray=std::cos(angle)*a+std::sin(angle)*b;
            float outer=1.f-(j+.11f)/n;
            float w=size*(.011f+.031f*outer);
            float h=size*(.051f-.028f*outer+.006f*std::sin(3.2f*angle));
            float r=size*(.006f+.055f*outer);
            vec3 tip=mix(col*.945f,col+vec3(.185f,.218f,.225f),outer*outer);
            petal(base,axis,ray,w,h,r,col*vec3(.539f,.238f,.327f),tip,
                  RosePetal,lod?2:3,lod?1:(trained&&j<6?3:2),id);
        }
        if(lod==0) {
            // Small golden anthers rise between the cupped inner petals.
            for(int j=0;j<5;++j) {
                vec3 dir=std::cos(j*phyllo)*a+std::sin(j*phyllo)*b;
                if(trained)
                    blade(base-axis*size*.006f,base+size*(dir*.029f+axis*.014f),
                          cross(dir,axis)*size*.0067f,dir,vec3(.136f,.271f,.121f),RosePetal,id);
                vec3 root=base+axis*(size*.029f);
                stem(root,root+size*(axis*.022f+dir*.008f),size*.001f,size*.0022f,
                     vec3(1.19f,.701f,.176f),RosePetal,id,1);
            }
        }
    }
    void roseLeaf(vec3 p,vec3 d,float extent,float light,Seed& r) {
        vec3 side=unit(cross(d,Y));
        vec3 n=unit(cross(side,d)+side*r(-.76f,.76f)+Y*.361f);
        vec3 tint=vec3(.643f,.891f,1.166f)*light;
        float seed=r();
        auto leaf=[&](vec3 a,vec3 b,float width) {
            vec3 edge=unit(cross(b-a,n));
            auto k=v(a,n,tint*.613f,Blade,{0,.5f},seed);
            for(int j=0;j<3;++j) {
                float t=.237f+.25f*j;
                vec3 mid=mix(a,b,t)+n*(.008f-.021f*(t-.423f)*(t-.423f));
                vec3 span=width*(j==0?.736f:j==1?1.f:.679f)*edge;
                auto row=v(mid-span,n-.52f*edge,tint,Blade,{t,0},seed);
                v(mid+width*.29f*n,n,tint*1.112f,Blade,{t,.5f},seed);
                v(mid+span,n+.49f*edge,tint*.859f,Blade,{t,1},seed);
                if(j==0){tri(k,k+1,k+2);tri(k,k+2,k+3);}
                else {
                    quad(row-3,row-2,row+1,row);
                    quad(row-2,row-1,row+2,row+1);
                }
            }
            auto tip=v(b,n+.37f*d,tint,Blade,{1,.5f},seed);
            tri(tip-3,tip,tip-2);tri(tip-2,tip,tip-1);
        };
        vec3 fork=p+extent*.41f*d;
        stem(p,fork,.0027f,.0019f,vec3(.171f,.239f,.074f),Trunk,-1,1);
        leaf(fork,p+d*extent,.141f*extent);
        for(float sign:{-1.f,1.f})
            leaf(mix(p,fork,.572f),fork+extent*(sign*side*.419f+d*.179f),.113f*extent);
    }
    void roses(bool trained=false) {
        bowl();
        if(trained) {
            // Deep jade glaze on the two larger vessels. Retain the
            // earthen surface inside the lip and the porcelain foot.
            for(auto& x:mesh.vertices)
                if(x.p.y>.03f&&x.color.g>.2f)x.color*=vec3(.139f,.287f,.236f);
        }
        struct Cane {vec3 shoulder,tip;int blooms;};
        constexpr Cane fan[]={
            {{.39f,.683f,.08f},{.73f,-.271f,.09f},5},
            {{.47f,.549f,-.16f},{.57f,.045f,-.311f},4},
            {{.33f,.558f,.25f},{.57f,.172f,.379f},4},
            {{.19f,.637f,-.25f},{.385f,.518f,-.453f},3},
            {{-.07f,.621f,.114f},{-.427f,.569f,.334f},4},
            {{.12f,.873f,.04f},{.273f,.837f,.332f},3},
            {{-.13f,.743f,-.09f},{-.352f,1.089f,-.162f},3},
            {{-.03f,.791f,.03f},{.019f,1.197f,.066f},4},
            {{-.124f,.613f,.043f},{-.48f,.316f,-.055f},3},
            {{.387f,.568f,.066f},{.683f,.449f,.185f},4},
            {{.138f,.466f,.21f},{.113f,.491f,.484f},3},
            {{.124f,.858f,-.121f},{.376f,1.049f,-.314f},3},
            {{.492f,.709f,.106f},{.902f,-.344f,.062f},10},
            {{.443f,.63f,.279f},{.770f,-.142f,.313f},8},
            {{-.317f,.941f,-.315f},{-.712f,.738f,-.631f},6},
            {{-.232f,1.123f,.217f},{-.439f,1.381f,.232f},5},
            {{.431f,1.004f,-.198f},{.594f,1.318f,-.317f},5},
            {{.178f,.833f,.413f},{-.092f,.122f,.702f},5},
            {{-.264f,.618f,.154f},{-.646f,.346f,.392f},4},
            {{-.247f,.546f,-.144f},{-.455f,.29f,-.354f},7},
            {{-.148f,.483f,.214f},{-.164f,.185f,.432f},6},
            {{.551f,.582f,.289f},{.877f,-.153f,.138f},7},
            {{.354f,.889f,-.17f},{.648f,1.242f,.137f},4}
        };
        const vec3 wood(.277f,.294f,.138f);
        const int count=trained?int(sizeof fan/sizeof *fan):12;
        for(int i=0;i<count;++i) {
            Seed r(155183u+101139u*i+(trained?513u:0u));
            auto arm=fan[i];
            // Tie the rear canes to the main stock above the path.
            if(trained&&arm.tip.x<0&&arm.tip.y>.3f) {
                arm.tip.x*=.34f;
                arm.shoulder.x*=.39f;
            }
            vec3 dir=unit(arm.tip*vec3(1,0,1));
            if(trained&&dir.x<0)dir.x*=.45f;
            vec3 side=cross(dir,Y);
            vec3 base=dir*r(.013f,.071f)+.245f*Y;
            // A tipped cane rises from the soil before turning over the lip.
            auto curve=[&](float t){
                vec3 bend=arm.shoulder-mix(base,arm.tip,.472f);
                return mix(base,arm.tip,t)+bend*(4*t*(1-t));
            };
            std::array<vec3,9> path;
            for(int j=0;j<9;++j)path[j]=curve(j*.125f);
            if(!lod)branch(path,.0086f,.0023f,4,wood);
            else for(int j=0;j<8;j+=lod*2)stem(path[j],path[j+lod*2],.008f,.004f,wood,Trunk,-1,1);
            // Attach the side shoots to the actual swept polyline.
            auto join=[&](float t){
                int step=lod?2*lod:1;
                float q=t*(8/step);
                int k=std::min(int(q),8/step-1);
                return mix(path[k*step],path[(k+1)*step],q-k);
            };
            Seed foliage(r.next());
            int sprays=lod==0?5:lod==1?3:2;
            for(int j=0;j<sprays;++j) {
                float t=(j+1.f)/(sprays+1);
                vec3 p=join(t);
                float across=foliage(-1.71f,1.71f),rise=foliage(-.81f,1.37f);
                vec3 shoot=unit(dir+side*across+Y*rise);
                float span=(lod==0?.282f:lod==1?.363f:.535f)*foliage(.767f,1.137f);
                vec3 tint=vec3(.62f,.738f,1.116f)*foliage(.68f,1.03f);
                if(!lod&&trained) {
                    // Rolled compound leaves replace the broad crown fans at
                    // arm's length. Separate paired stalks tilt into the light.
                    vec3 fork=p+shoot*(.392f*span);
                    vec3 flank=unit(cross(shoot,Y));
                    vec3 nearSide=unit(.337f*shoot+flank*(j%2?1.f:-1.f)+.287f*Y);
                    stem(p,fork,.0038f,.0023f,wood);
                    roseLeaf(fork,shoot,span*.587f,.743f+.201f*t,foliage);
                    roseLeaf(mix(p,fork,.523f),nearSide,span*.476f,.663f+.19f*t,foliage);
                } else {
                    spray(p,p+span*shoot,unit(cross(shoot,Y))*span*1.26f,.041f*Y,unit(Y+shoot),
                          tint,Shrub,lod==2?8:i%2,foliage(),lod==0?2:1,1);
                }
            }
            if(!lod)for(int j=0;j<(trained?4:6);++j) {
                float t=.138f+(trained?.215f:.145f)*j;
                vec3 d=unit(direction(i*.713f+j*phyllo)+Y*foliage(-.493f,.647f));
                float span=foliage(.133f,.194f);
                roseLeaf(join(t),d,span,.733f+.286f*t,foliage);
            }
            // Young leaves among the pendent buds break up the thin
            // silhouette on the water side of the two corner branches.
            if(lod<2&&arm.tip.y<.28f)for(int j=0;j<5;++j){
                vec3 a=join(.69f+j*.066f);
                vec3 e=a+.172f*dir+side*(j%2?.148f:-.148f)-.084f*Y;
                if(!lod&&trained)
                    roseLeaf(a,unit(e-a),.173f,.813f,foliage);
                else spray(a,e,side*.31f,.031f*Y,unit(dir+.57f*Y),vec3(.618f,.75f,.94f),
                           Shrub,j%2,foliage(),1,1);
            }
            float palette=i==12?.26f:r();
            for(int j=0;j<arm.blooms;++j) {
                float u=(j+r(.03f,.46f))/arm.blooms;
                float t=j?1.f-(arm.tip.y<.267f?.361f:.595f)*u:1.f;
                vec3 root=join(t);
                vec3 out=unit(dir+side*r(-1.261f,1.196f));
                float reach=j?r(.074f,.144f):0;
                vec3 tip=root+reach*unit(out+Y*r(-.241f,.94f));
                vec3 axis=unit(out+Y*(arm.tip.y<.26f?r(-.391f,.427f):r(.166f,.743f)));
                float size=r(.87f,1.31f)*(j?.927f:1.09f);
                float tone=clamp(palette+r(-.156f,.155f),.02f,.992f);
                float id=r();
                if(lod==2&&j>1)continue;
                if(j)stem(root,tip,.0047f,.0028f,wood,Trunk,-1,lod?1:2);
                if(!lod&&j%2==0)roseLeaf(mix(root,tip,.416f),unit(out-side*.97f),.134f,.887f,foliage);
                rosette(tip,axis,size,tone,id,trained);
            }
        }
    }
