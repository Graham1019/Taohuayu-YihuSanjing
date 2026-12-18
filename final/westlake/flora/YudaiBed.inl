    // K1A1603 shows three dark, low spans in front of a line of paler
    // stakes. This is a cultivation boundary, separate from the walk on
    // the west side of the cove. Its extent is inferred, not surveyed.
    Group curls;
    void yudaiBed() {
        // On this sunlit stand the last curls of dry ochre leaf catch
        // light above much darker broken stalks. Continue to use Spent's
        // standard seasonal thinning, bending and wind response.
        curls.center=.39f*Y;
        curls.radius=.91f;
        auto harvest=[&](vec2 p,float height,float yaw,float age){
            place(ReedStem,p,0,height,yaw,age);
            auto& stems=groups[ReedStem].instances;
            curls.instances.push_back(stems.back());
            stems.pop_back();
        };
        constexpr vec2 east{-1399.264f,-678.687f},end{-1416.452f,-680.181f},
                       west{-1420.146f,-680.39f},se{-1391.987f,-659.504f},sw{-1415.114f,-656.92f};
        Pen rail,wire;
        constexpr vec3 stain{.579f,.227f,.108f},wet{.163f,.129f,.105f},
                       bleached{.693f,.636f,.581f},rope{.328f,.302f,.197f};
        auto stake=[&](vec2 p,float top,float r,vec3 tone){
            vec3 low=lift(p,ground(p)-.13f),cap=lift(p,top);
            rail.branch<3>({low,lift(p,.023f),cap},r*1.131f,r,8,tone,Timber,-1);
            auto k=rail.v(cap,Y,tone*1.18f,Timber,{},-1);
            for(unsigned i=k-9;i<k-1;++i)rail.tri(k,i,i+1);
            rail.branch<2>({lift(p,.008f),lift(p,.115f)},r*1.19f,r*1.135f,7,wet,Timber,-1);
        };
        auto panel=[&](vec3 a,vec3 b,float radius,vec3 col){
            rail.branch<2>({a,b},radius,radius,8,col,Timber,-1);
            int n=int(std::ceil(distance(a,b)/.134f));
            // Retain an open mesh through to the waterline and a slack
            // lacing below each span. The bottom ends are under water.
            for(int j=0;j<n;++j){
                vec3 p=mix(a,b,float(j)/n);
                wire.stem(p,{p.x,-.069f,p.z},.0027f,.0021f,rope,Timber,-1,1);
            }
            for(float t:{.37f,.67f,.891f}){
                auto run=[&](float s){
                    vec3 p=mix(a,b,s);
                    p.y=p.y*(1-t)-.031f*std::sin(pi*s);
                    return p;
                };
                for(int j=0;j<4;++j)
                    wire.stem(run(.25f*j),run(.25f*(j+1)),.0031f,.0031f,rope,Timber,-1);
            }
        };
        vec3 start=lift(east,.301f),finish=lift(end,.301f);
        constexpr float bays[]={0.f,.38f,.686f,1.f};
        for(int i=0;i<=3;++i){
            vec3 p=mix(start,finish,bays[i]);
            float h=i==0?.39f:i==3?.655f:.327f;
            stake(flat(p),h,i==3?.081f:.078f,i==3?bleached*.76f:wet);
            if(i<3)panel(p,mix(start,finish,bays[i+1]),.052f,wet);
        }
        auto side=[&](vec3 a,vec3 b,int n,vec3 tone){
            for(int i=1;i<=n;++i){
                vec3 p=mix(a,b,float(i-1)/n),q=mix(a,b,float(i)/n);
                if(i<n)stake(flat(q),q.y+.178f+.061f*std::sin(i*1.697f),.051f,tone);
                panel(p,q,.032f,stain);
            }
        };
        vec3 farEast=lift(se,.487f),farWest=lift(sw,.392f),nearWest=lift(west,.315f);
        for(auto p:{farEast,farWest,nearWest})stake(flat(p),p.y+.221f,.068f,bleached);
        side(start,farEast,11,bleached);
        side(farEast,farWest,6,stain);
        side(farWest,nearWest,14,stain);
        side(nearWest,finish,2,bleached);
        // The two pinpoints at the waterline in 1603, small marker
        // floats in front of the bed, each with a submerged stem.
        auto marker=[&](vec2 p,float r){
            const vec3 chalk(.793f,.772f,.693f),vermilion(.821f,.167f,.091f);
            vec3 at=lift(p,.004f);
            rail.branch<2>({at-.091f*Y,at+.029f*Y},.031f,r,8,wet,Timber,-1);
            rail.branch<2>({at+.028f*Y,at+.119f*Y},r,r*.85f,8,vermilion,Timber,-1);
            rail.branch<2>({at+.117f*Y,at+.169f*Y},r*.85f,r*.091f,8,chalk,Timber,-1);
        };
        marker({-1408.799f,-686.258f},.083f);
        marker({-1394.232f,-682.617f},.061f);
        // Seen from the north the far edge of the rushes comes much
        // closer to the right shore in projection. Leave water between.
        constexpr vec2 e0{-1388.87f,-647.67f},e1{-1392.11f,-653.94f},
                       w0{-1428.16f,-641.63f},w1{-1427.19f,-649.71f};
        auto nook=[](float u,vec2 a,vec2 b){
            return mix(a,b,u)-vec2(0,2.016f)*std::sin(pi*u);
        };
        for(float v:{0.f,1.f}){
            auto at=[&](float u){return lift(mix(nook(u,e0,w0),nook(u,e1,w1),v),.318f+.039f*std::sin(tau*u+.718f));};
            for(int j=0;j<=11;++j){
                vec3 q=at(j/11.f);
                stake(flat(q),q.y+.197f,.05f,stain);
                if(j)panel(at((j-1)/11.f),q,.029f,wet);
            }
        }
        side(lift(e0,.344f),lift(e1,.344f),3,stain);
        side(lift(w0,.344f),lift(w1,.344f),3,stain);
        for(int j=0;j<13;++j)for(int i=0;i<53;++i){
            Seed pick(0x60fead97u+uint32_t(i+83*j)*0x98210u);
            float u=(i+pick(.11f,.89f))/53.f,v=(j+pick(.11f,.89f))/13.f;
            if(u<.021f||v<.064f||u>.983f||v>.943f||pick()<.16f)continue;
            vec2 p=mix(nook(u,e0,w0),nook(u,e1,w1),v);
            if(bankDistance(p)>-.49f||occupied(p,.72f))continue;
            float height=(.916f+smoothstep(.0f,.327f,u)*.624f)*pick(.806f,1.186f);
            float yaw=pick(0,tau),age=pick(.561f,.77f);
            harvest(p,height,yaw,age);
            place(pick()<.43f?Pads:PadRise,p,0,height*.72f,yaw+.911f);
            if(pick()<.273f)spentLeaf(Dry,p+spin(yaw)*.22f,height,yaw+.62f,age);
            if(pick()<.052f)place(Blossom,p+.131f*spin(yaw),0,height*.771f,yaw-.71f);
        }
        world.add(std::move(rail.mesh),0,300,false);
        world.add(std::move(wire.mesh),0,117,false);

        // Parameterise the stand between the same rails. Lower broken
        // stalks on the eastern rim leave the water and the stakes visible.
        for(int j=0;j<58;++j)for(int i=0;i<38;++i){
            Seed pick(0x6d43f21u+uint32_t(127*j+i)*0x758cf37u);
            float u=(i+pick(.11f,.89f))/38.f,v=(j+pick(.11f,.89f))/58.f;
            float edge=.037f+.132f*(1.f-v)+.033f*std::sin(13.f*v);
            float front=.037f+.089f*(1.f-u)+.024f*std::sin(21.f*u);
            if(u<edge||v<front||u>.969f||v>.974f)continue;
            vec2 a=u<.835f?mix(east,end,u/.835f):mix(end,west,(u-.835f)/.165f);
            vec2 p=mix(a,mix(se,sw,u),v);
            if(bankDistance(p)>-.49f||occupied(p,.72f))continue;
            float wave=.5f+.21f*std::sin(37.f*u+4.f*v)+.171f*std::cos(21.f*v+3.41f*u)
                          +.116f*std::cos(68.f*u-42.f*v);
            float rise=smoothstep(edge,edge+.258f,u)*smoothstep(front,front+.22f,v);
            float shelter=.686f+.342f*smoothstep(.327f,.718f,u);
            float rim=smoothstep(.648f,.941f,u);
            rise=mix(rise,1.f,.83f*rim);
            if(pick()>.653f+.394f*wave)continue;
            float yaw=pick(0,tau),scale=(.862f+.328f*rise)*pick(.771f,1.17f)*shelter;
            float type=pick();
            place(type<.203f?Pads:type<.285f?Folded:PadRise,p,0,scale,yaw);
            if(pick()<.092f){
                float k=pick();
                place(k<.481f?Blossom:k<.759f?Bud:Pod,p+.16f*spin(yaw),0,scale,yaw+.821f);
            }
            float h=(.602f+.711f*rise)*pick(.773f,1.207f)*(.916f+.208f*wave)*shelter;
            float age=pick(.521f,.805f),curl=pick();
            if(curl<.213f)spentLeaf(curl<.082f?Shredded:Dry,p,h,yaw,age);
            harvest(p+spin(yaw)*.19f,h*pick(.802f,1.18f),yaw+2.396f,age);
        }
    }
    // Dry lotus gathered against the Chang quay, below the vents.
    // The small return of clear water at the gangway is deliberate.
    // Along and away follow precisely the quay used by gardenWall().
    void quayLotus(){
        const vec2 o(-1346.018f,-906.991f),axis=unit(vec2(.22f,.9755f));
        const vec2 v=perp(axis);
        for(int j=0;j<8;++j)for(int i=0;i<92;++i){
            Seed r(salt(vec2(i,j),3876615u));
            float s=-3.714f+.209f*(i+r(.03f,.97f));
            float depth=.272f*(j+r(.22f,.986f))+.312f;
            float t=9.125f-.125f*s;
            float row=1.283f+.611f*std::cos(.687f*s)+.346f*std::sin(2.184f*s);
            float lobe=.692f+.307f*std::sin(.89f*s-.54f*depth);
            if(depth>row+r(-.168f,.334f)||r()>.497f+.49f*lobe)continue;
            vec2 p=o+axis*s+(t+depth)*v;
            if(ground(p)>-.118f)continue;
            float fade=.435f+.576f*smoothstep(.17f,1.31f,row-depth+.37f);
            float scale=r(.667f,1.244f)*fade;
            float turn=r(0,tau),age=r(.413f,.943f);
            if(r()<.491f){
                float type=r();
                place(type<.22f?Pads:type<.291f?Folded:PadRise,p,0,scale,turn);
                if(r()<.131f)place(r()<.6f?Blossom:Pod,p,0,scale,turn+.762f);
            }
            float high=r(.766f,1.518f)*fade;
            if(r()<.556f)spentLeaf(r()<.712f?Dry:Shredded,p-.092f*spin(turn),high,turn,age);
            float spinRate=r(0,tau);
            place(ReedStem,p,0,r(.651f,1.826f)*fade,spinRate,age);
            auto& stems=groups[ReedStem].instances;
            curls.instances.push_back(stems.back());
            stems.pop_back();
        }
    }
    void finishYudai() {
        constexpr float ranges[]={5.8f,17.f,41.f,116.f,310.f};
        for(int k=0;k<5;++k){
            Nelumbo leaf(ReedStem,k);
            leaf.winter();
            for(auto& v:leaf.mesh.vertices){
                float exposure=smoothstep(.049f,.639f,v.p.y);
                v.color=mix(vec3(.607f,.368f,.222f),vec3(1.197f,.824f,.491f),exposure);
            }
            // The split leaf is still attached at the bend in the stem.
            vec3 tip(.203f,.772f,-.12f),fold=tip+vec3(.049f,.021f,.027f);
            vec3 base=tip+vec3(.062f,-.138f,.064f);
            vec3 tint(1.173f,.813f,.453f);
            leaf.blade(tip,base,{.029f,.016f,-.022f},{.75f,.41f,.66f},tint,Spent,0);
            if(k<4)leaf.blade(tip,base+vec3(.024f,-.055f,-.049f),
                            {.021f,.01f,.031f},{-.77f,.35f,.56f},tint*.862f,Spent,0);
            vec3 joint=k<3?vec3(.113f,.641f,-.048f):mix(-.11f*Y,tip,.82f);
            if(k<3)leaf.stem(tip,fold,.0062f,.0084f,tint,Spent,0);
            if(k<4)leaf.blade(joint,joint+vec3(-.059f,-.194f,-.064f),
                            {.028f,.027f,-.016f},{.5f,.25f,-.863f},tint*.94f,Spent,0);
            curls.levels.push_back({std::move(leaf.mesh),k?ranges[k-1]:0.f,ranges[k],k<3});
        }
        world.groups.push_back(std::move(curls));
    }
