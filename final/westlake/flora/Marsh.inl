    // The Blender specimens share the existing waterline pivot,
    // growth phase and tilt with the rest of the lake. Keep their groups
    // separate from the catalogue used by the avenue and the petal emitters.
    enum MarshForm {
        Coin, Wave, Twist, Bowl, Lean, Shield, Parasol, Rags, Husk, Crook, Snap,
        Roll, Pink, Wisp, Flax, Gnarl, Reedbed, SpentCap, MatureCap, MarshCount
    };
    std::array<Group,MarshCount> marsh;
    void shootMarsh(MarshForm spec,Form type,vec2 p,float scale,float turn,
                    float tint=-1,vec3 axis=Y) {
        place(type,p,0,scale,turn,tint,0,axis);
        auto& source=groups[type].instances;
        marsh[spec].instances.push_back(source.back());
        source.pop_back();
    }
    void spentLeaf(Form type,vec2 p,float scale,float turn,float tint) {
        Seed leaf(salt(p,9542));
        auto spec=type==ReedStem?(leaf()<.67f?Crook:Snap):
                  type==Shredded?(leaf()<.53f?Rags:Parasol):Husk;
        shootMarsh(spec,type,p,scale,turn,tint);
    }
    void youngLeaf(vec2 p,float scale,float angle) {
        Seed root(salt(p,6719));
        vec3 axis=unit(Y+direction(angle-.56f)*root(-.18f,.206f));
        shootMarsh(root()<.44f?Twist:Wave,PadRise,p,scale,angle,-1,axis);
    }
    void tallLeaf(vec2 p,float height,float angle,float tint) {
        Seed root(salt(p,1375));
        vec3 axis=unit(Y+direction(angle+.47f)*root(-.139f,.172f));
        float habit=root()+.128f*std::sin(.911f*p.x+.477f*p.y);
        auto spec=habit<.271f?Bowl:habit<.628f?Lean:Shield;
        shootMarsh(spec,PadRise,p,height/1.272f,angle,tint,axis);
    }
    void lotusLeaves() {
        constexpr const char* keys[]={"float","wave","twist","bowl","lean","shield",
                                     "parasol","rags","husk","crook","snap","bud","pink",
                                     "wisp","flax","gnarl","reedbed","spentcap","maturecap"};
        static_assert(sizeof(keys)/sizeof(*keys)==MarshCount);
        constexpr float ranges[][5]={{5.8f,15.f,43.f,126.f,418.f},
                                     {8.2f,22.f,48.f,148.f,427.f},
                                     {4.21f,13.4f,41.f,109.f,418.f},
                                     {9.8f,23.f,54.f,149.f,418.f},
                                     {3.7f,8.4f,27.f,93.f,330.f},
                                     {4.18f,9.6f,22.f,61.f,290.f}};
        for(int j=0;j<MarshCount;++j) {
            auto& g=marsh[j];
            if(g.instances.empty())continue;
            bool tall=j>=Bowl&&j<=Shield, straw=j>=Wisp&&j<=Reedbed, cap=j>=SpentCap;
            bool dry=(j>=Parasol&&j<=Snap)||straw;
            auto& thresholds=ranges[cap?5:straw?4:tall?1:dry?2:j==Pink?3:0];
            g.center=Y*(cap?.444f:tall?.693f:j==Pink?.512f:j==Coin?.025f:dry?.36f:.293f);
            float r2=0.f;
            for(int i=0;i<5;++i) {
                auto m=loadStudioMesh(world,std::string("botany/")+keys[j]+"-"+std::to_string(i));
                for(const auto& v:m.vertices) {
                    vec3 d=v.p-g.center;
                    r2=std::max(r2,dot(d,d));
                }
                g.levels.push_back({std::move(m),i?thresholds[i-1]:0.f,thresholds[i],i<3});
            }
            // The extra space includes the old stem bend and wind response.
            g.radius=std::sqrt(r2)+(dry?.413f:.29f);
            world.groups.push_back(std::move(g));
        }
    }
    // Aerial evidence shows the eastern crossing above a clear channel and
    // scattered leaves outside both ends. On the west inlet two larger
    // rhizome beds wrap round the steps. The arch spandrels, landing boards
    // and reflections stay clear. Coordinates here are estimates in metres.
    void bridgePads() {
        auto patch=[&](bool east,vec2 center,vec2 half,float density) {
            const vec2 a=east?vec2(-1653.4306f,-871.7632f):vec2(-1764.4691f,-881.277f);
            const vec2 u=unit(east?vec2(7.1995f,36.5472f):vec2(2.903f,16.76f));
            for(float x=-half.x;x<half.x;x+=.526f)
            for(float y=-half.y;y<half.y;y+=.579f) {
                Seed bud(salt(center+vec2(x,y),123569));
                vec2 d{x+bud(-.198f,.182f),y+bud(-.209f,.19f)};
                vec2 q=center+d;
                float fringe=length(d/half);
                float open=.826f+.143f*std::sin(.631f*q.x+.331f*q.y);
                if(fringe>open||bud()>density*(1.f-.48f*fringe))continue;
                float width=std::abs(q.y);
                if(width<(east?2.48f:2.79f)||(std::abs(q.x)<4.28f&&width<5.38f))continue;
                vec2 p=a+u*q.x+perp(u)*q.y;
                if(bankDistance(p)>-.489f||occupied(p,.933f)||ground(p)>-.08f)continue;
                float angle=bud(0,tau);
                if(bud()<(east?.869f:.647f))shootMarsh(Coin,Pads,p,bud(.79f,1.31f),angle);
                else youngLeaf(p,bud(.632f,.996f),angle);
                if(!east&&bud()<.328f)
                    spentLeaf(bud()<.63f?ReedStem:Dry,p,bud(.48f,.93f),angle+.314f,bud(.086f,.859f));
            }
        };
        patch(true,{-16.4f,-4.1f},{3.47f,2.21f},.829f);
        patch(true,{16.8f,4.37f},{3.18f,1.96f},.76f);
        patch(false,{3.9f,-7.4f},{7.73f,4.8f},.921f);
        patch(false,{7.3f,6.47f},{6.13f,3.59f},.947f);
    }
