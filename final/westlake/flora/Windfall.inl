    // Small remnants collect against the lee of the causeway and in
    // sheltered pools. All coordinates are fixed in the lake frame.
    // Each fragment has its own contact, age, lobes and curled margin.
    void windfall(){
        std::array<Group,3> kinds;
        for(int k=0;k<3;++k){
            auto& g=kinds[k];
            g.radius=.982f;
            for(int lod=0;lod<2;++lod){
                Pen leaf;
                vec3 tone=k==0?vec3(.621f,.384f,.112f):k==1?
                    vec3(.591f,.112f,.033f):vec3(.783f,.512f,.096f);
                float taper=k==0?.345f:k==1?.831f:.684f;
                int count=lod?(k==1?16:8):(k==1?48:26);
                auto centre=leaf.v({0,0,0},Y,tone*.747f,Floater,vec2(.5f),.31f);
                for(int j=0;j<count;++j){
                    float a=tau*j/count;
                    float r=.482f;
                    float sharp=std::pow(std::abs(std::cos(3.f*a)),3.f);
                    if(k==1)r*=.614f+.397f*sharp;
                    if(k==2)r*=.901f+.107f*std::cos(4.f*a);
                    float x=r*std::cos(a);
                    float z=r*std::sin(a)*taper;
                    z*=k==0?1.21f-2.06f*x*x:1.012f+.446f*x;
                    float curl=.029f*std::sin(3*a+.637f*k)+.221f*z*z+.128f*x*x;
                    vec3 n=unit(Y+vec3(-.46f*x,0,-.587f*z));
                    float split=z<0?.886f:1.f;
                    leaf.v({x,curl,z},n,tone*split*(1.076f+.112f*std::cos(a*4)),
                           Floater,vec2(x,z)+.5f,.31f);
                }
                for(int j=0;j<count;++j)leaf.tri(centre,1+j,1+(j+1)%count);
                if(!lod){
                    vec3 c=tone*vec3(.834f,.802f,.816f);
                    vec3 a(-.667f,.053f,-.03f),b(-.317f,.026f,0);
                    vec3 z(.0f,.003f,.012f);
                    auto v0=leaf.v(a-z,Y,c,Floater,{-.166f,.458f},.31f);
                    leaf.v(a+z,Y,c,Floater,{-.166f,.482f},.31f);
                    leaf.v(b+z,Y,c,Floater,{.183f,.512f},.31f);
                    leaf.v(b-z,Y,c,Floater,{.183f,.488f},.31f);
                    leaf.quad(v0,v0+1,v0+2,v0+3);
                }
                g.levels.push_back({std::move(leaf.mesh),lod?11.f:0.f,lod?49.f:11.f,false});
            }
        }
        // Tangled streaks and clear gaps, with denser bands where a
        // return current collects the windfall at a sheltered shore.
        auto scatter=[&](vec2 lo,vec2 hi,float spacing,float abundance){
            for(float z=lo.y;z<hi.y;z+=spacing)for(float x=lo.x;x<hi.x;x+=spacing){
                Seed r(salt({x,z},417029u));
                float dx=r(),dz=r();
                vec2 q(x+dx*spacing,z+dz*spacing);
                if(bankDistance(q)>-.61f)continue;
                float thread=std::sin(.308f*q.x-.674f*q.y+.689f*std::sin(.44f*q.y));
                float band=.464f+.252f*thread+.253f*std::sin(.381f*q.x+.217f*q.y);
                float near=1.f-smoothstep(4.f,29.f,-bankDistance(q));
                if(r()>abundance*(.161f+.816f*band+.146f*near))continue;
                int count=r()<band*.556f?2+r.index(3):1;
                for(int j=0;j<count;++j){
                    vec2 p=q;
                    if(j){
                        float s=r(-1.241f,1.263f);
                        p+=vec2(s,s*.41f+r(-.42f,.42f));
                    }
                    if(bankDistance(p)>-.62f||ground(p)>-.056f)continue;
                    int k=r()<.54f?0:r()<.35f?1:2;
                    float scale=r(.064f,.16f)*(k==1?.931f:1.f);
                    auto turn=angleAxis(r(0,tau),Y);
                    float value=r(),age=r(),phase=r();
                    kinds[k].instances.push_back({{p.x,0,p.y,scale},
                        {turn.x,turn.y,turn.z,turn.w},{value,phase,age,65+k}});
                }
            }
        };
        scatter({-1558,-966},{-1260,-583},2.487f,1.f);
        for(auto& g:kinds)world.groups.push_back(std::move(g));
        // Folded leaf fragments and seed husks accumulate in the
        // pockets behind the bends of the service float and at the
        // north-west landing. Very small pieces drop out much earlier
        // than a full plane leaf, even with a narrow lens.
        Group seeds;
        seeds.radius=.976f;
        Pen bits;
        vec3 husk(.367f,.231f,.114f);
        bits.blade({-.429f,.022f,0},{.557f,.056f,0},{.015f,0,.166f},Y,husk,Floater,.78f);
        bits.blade({-.341f,.029f,0},{.239f,.025f,.192f},{-.025f,.006f,.126f},
            unit(Y+.177f*vec3(0,0,1)),husk*.924f,Floater,.78f);
        seeds.levels.push_back({std::move(bits.mesh),0.f,42.7f,false});
        auto catchment=[&](vec2 centre,vec2 a,vec2 half,int attempts,float size){
            a=unit(a);
            Seed r(salt(centre,591173u));
            for(int j=0;j<attempts;++j){
                float s=r(-1.f,1.f),t=r(-1.f,1.f);
                vec2 q=centre+half.x*s*a+half.y*t*perp(a);
                if(s*s+t*t>r(.501f,1.111f)||bankDistance(q)>-1.1f)continue;
                float row=.492f+.347f*std::sin(1.13f*q.x-2.9f*q.y)+.172f*std::sin(1.345f*q.x-.371f*q.y);
                if(row<r(-.373f,.771f))continue;
                int count=r()<.64f?1:2+r.index(4);
                float scale=r(.424f,1.461f)*size,colour=r(.13f,.91f);
                for(int k=0;k<count;++k){
                    vec2 p=q;
                    if(k>0){
                        float offset=r(-.22f,.218f);
                        p+=vec2(offset,offset*.44f+r(-.029f,.035f));
                    }
                    if(ground(p)>-.056f)continue;
                    auto turn=angleAxis(r(0,tau),Y);
                    float radius=scale*r(.391f,1.09f);
                    float value=r(.657f,1.064f)*colour,part=r(),phase=r();
                    seeds.instances.push_back({{p.x,0,p.y,radius},{turn.x,turn.y,turn.z,turn.w},
                        {value,phase,part,68}});
                }
            }
        };
        catchment({-1422.9f,-713.1f},{28.07f,-5.25f},{24,13},5800,.039f);
        catchment({-1433.7f,-739.1f},{12.87f,27.65f},{30,13},4200,.053f);
        catchment({-1450.8f,-781.3f},{.6f,-.82f},{32,24},3981,.071f);
        world.groups.push_back(std::move(seeds));
    }
