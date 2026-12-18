    // The plane beside the Beishan seat. +X points toward the Inner Lake.
    // Its low gnarled scaffold and the high arching leader carry different
    // generations of lateral growth. Every fine branch starts on a knot,
    // so the silhouette survives leaf fall and the shadow and mirror passes.
    struct WinterPlane : Sapling {
        explicit WinterPlane(int quality):Sapling(Overhang,quality) { bark=vec3(.211f,.194f,.185f); }

        // The dry heads stay on after leaf fall. Alternate singles and
        // pairs, carried on a single wiry stalk. The upward-facing facets
        // of each hanging head take the same dusting as the parent wood.
        void seedBall(vec3 tip,Seed r) {
            vec3 windward=direction(r(0,tau));
            int count=r.index(3)==0?2:1;
            float length=r(.108f,.251f);
            vec3 a=tip;
            for(int j=0;j<count;++j) {
                vec3 c=a+windward*r(.007f,.042f)-Y*(j?.069f:length);
                float size=r(.021f,.0295f);
                vec3 tint=vec3(.314f,.188f,.111f)*r(.68f,1.19f);
                stem(a,c,.004f,.0029f,bark,Trunk);
                if(lod==0) {
                    constexpr int n=4;
                    uint32_t u=v(c+Y*size,Y,tint,Trunk,{},size);
                    v(c-Y*size,-Y,tint*.63f,Trunk,{},size);
                    for(int k=0;k<n;++k) {
                        auto d=direction(k*tau/n);
                        auto e=direction((k+.5f)*tau/n);
                        v(c+size*(d*.927f+Y*.412f),d+Y*.42f,tint,Trunk,{},size);
                        v(c+size*(e*.913f-Y*.46f),e-Y*.56f,tint*.811f,Trunk,{},size);
                    }
                    for(int k=0;k<n;++k) {
                        uint32_t m=u+2+k*2,l=u+2+((k+1)%n)*2;
                        tri(u,m,l);
                        tri(m,l,m+1);tri(m+1,l,l+1);
                        tri(u+1,m+1,l+1);
                    }
                }else{
                    stem(c-size*Y,c+size*Y,size,size,tint);
                }
                a=c;
            }
        }

        // A swept cap, occasionally curling just past a branch's widest
        // point. Both outer edges end inside the wood. Each strip takes
        // one snow identity, so melting cannot split a triangle.
        template<size_t N>
        void rime(const std::array<vec3,N>& path,float base,float tip) {
            float h=fract(dot(abs(path.front()+path.back()),vec3(.434f,.774f,.255f)));
            int steps=base>.048f?6:base>.023f?4:2;
            uint32_t last=0;
            for(size_t i=0;i<N;++i) {
                vec3 p=path[i],d=unit(path[std::min(N-1,i+1)]-path[i?i-1:0]);
                vec3 axis=unit(cross(d,Y),vec3(0,0,1)),up=cross(axis,d);
                float t=float(i)/(N-1);
                float radius=mix(tip,base,std::pow(1.f-t,.78f));
                float puff=.876f+.126f*std::sin(9.1f*p.x+16.f*p.z)+.077f*std::cos(31.f*p.y);
                float depth=std::min(.063f,.691f*radius+.012f)*puff*std::max(.32f,up.y);
                float tilt=.22f*std::sin(4.63f*p.x+3.47f*p.z);
                auto row=uint32_t(mesh.vertices.size());
                for(int j=0;j<=steps;++j) {
                    float a=2.f*j/steps-1.f;
                    float angle=a*1.956f+tilt;
                    float across=std::sin(angle),above=std::cos(angle);
                    vec3 normal=unit(axis*across+up*above);
                    bool hem=j==0||j==steps;
                    float outer=hem?.81f*radius:radius+.327f*depth;
                    float rise=hem?0.f:depth*(.371f+.629f*std::max(0.f,above));
                    vec3 color=mix(vec3(.713f,.808f,.927f),vec3(.962f,.986f,1.03f),.5f+.5f*above);
                    auto k=v(p+outer*normal,normal+up*.21f,color,TwigSnow,{rise,t},h);
                    if(i&&j)quad(last+j-1,last+j,k,k-1);
                }
                last=row;
            }
        }

        // Transport a narrow strip through a bend. Its plane is chosen
        // from the shoot itself, independent of the observer. The fringe
        // is a few millimetres across, too small for a tube at this LOD.
        void filament(vec3 p,vec3 q,vec3 tip,float radius) {
            vec3 d=unit(tip-p);
            vec3 side=tangent(d),other=cross(d,side);
            float spin=dot(q,vec3(7.344f,2.925f,1.763f));
            vec3 width=side*std::cos(spin)+other*std::sin(spin);
            vec3 normal=cross(d,width);
            auto pair=[&](vec3 a,float r) {
                auto i=v(a-r*width,normal-width*.37f,bark,Trunk,{},r);
                v(a+r*width,normal+width*.37f,bark,Trunk,{},r);
                return i;
            };
            auto a=pair(p,radius),b=pair(q,radius*.73f),c=pair(tip,radius*.334f);
            quad(a,b,b+1,a+1);quad(b,c,c+1,b+1);
        }
        void shoot(vec3 p,vec3 d,float length,Seed r) {
            vec3 side=unit(cross(d,Y),vec3(0,0,1));
            vec3 tip=p+d*length;
            float yaw=r(-.122f,.13f),rise=r(-.082f,.105f);
            vec3 q=mix(p,tip,.46f)+length*(side*yaw+Y*rise);
            bool extra=!r.index(3);
            if(lod==0)filament(p,q,tip,.0062f);
            else stem(p,tip,.0073f,.0031f,bark,Trunk,-1,1);
            if(extra) {
                float turn=r(-.51f,.48f),slope=r(-.34f,.352f);
                vec3 spur=q+length*(d*.463f+side*turn+Y*slope);
                if(!lod)stem(q,spur,.0043f,.0018f,bark,Trunk,-1,1);
            }
            int interval=tip.x>2.11f&&tip.y>4.28f?4:8;
            if(!r.index(interval))seedBall(lod==0?q:tip,Seed(r.next()));
        }

        // Branchlets bear close leaves in the warm seasons. The spring
        // opening and winter dormancy use the existing plane-tree shader.
        void twig(vec3 root,vec3 dir,float span,Seed r) {
            vec3 side=unit(cross(dir,Y),vec3(0,0,1));
            float bend=r(-.16f,.16f),rise=r(-.12f,.14f);
            vec3 q=root+span*(.417f*dir+side*bend+Y*rise);
            vec3 tip=root+span*dir;
            auto path=smoothPath(std::array<vec3,3>{root,q,tip});
            if(lod==0) {
                for(int i=0;i<4;++i)stem(path[i],path[i+1],.014f-.00189f*i,.01211f-.00189f*i,bark);
                if(dir.y>-.387f)rime(path,.014f,.00644f);
            }else{
                stem(root,q,.015f,.01f,bark);
                stem(q,tip,.01f,.006f,bark);
            }
            if(!r.index(3))seedBall(tip,Seed(r.next()));
            int twigs=tip.y>4.62f&&tip.x>2.122f?6:4;
            for(int i=0;i<twigs;i++) {
                auto base=lod==0?path[std::min(4,i+1)]:i<2?q:tip;
                float turn=(i%2?-1.f:1.f)*r(.21f,1.13f);
                vec3 axis=lod==0&&i<4?unit(path[i+1]-path[i]):dir;
                vec3 out=unit(axis*.827f+turn*side+r(-.936f,.952f)*Y);
                float extent=r(.261f,.533f);
                Seed seed(r.next());
                if(lod==0||i%2==0)shoot(base,out,extent,seed);
            }
            vec3 out=unit(.68f*dir+Y*r(.123f,.916f));
            vec3 crown=tip+out*r(.354f,.646f);
            vec3 normal=unit(out+Y);
            float tone=r(.711f,1.063f);
            float roll=r(-.76f,.772f);
            auto width=unit(side+roll*Y);
            float scale=r(.464f,.854f);
            int tile=r.index(2);
            spray(q,crown,width*scale,Y*.055f,normal,vec3(tone),GoldLeaf,tile,r(),lod==0?2:1,1);
        }

        // Each extension carries staggered spurs, some lifting skyward
        // and others bowed by the weight of old fruit and snow.
        void lateral(vec3 a,vec3 tip,float radius,Seed r) {
            vec3 d=unit(tip-a),side=unit(cross(d,Y),vec3(0,0,1));
            float length=distance(a,tip);
            float bow=r(-.052f,.183f);
            float turn=r(-.166f,.16f);
            vec3 p=mix(a,tip,.323f)+length*(Y*bow+side*turn);
            float rise=bow+r(-.07f,.06f),bend=turn+r(-.089f,.09f);
            vec3 q=mix(a,tip,.613f)+length*(Y*rise+side*bend);
            std::array<vec3,4> path{a,p,q,tip};
            if(lod==0) {
                auto spine=smoothPath(path);
                branch(spine,radius,.009f,4,bark);
                rime(spine,radius,.009f);
            }else if(lod==1) {
                branch(path,radius,.011f,3,bark);
                rime(path,radius,.011f);
            }else {
                if(lod==2) {
                    stem(a,q,radius,.023f,bark);
                    stem(q,tip,.023f,.013f,bark);
                    for(float sign:{-1.f,1.f}) {
                        auto split=tip+.514f*d+side*(.44f*sign)+Y*r(-.26f,.47f);
                        stem(tip,split,.018f,.008f,bark,Trunk,-1,1);
                    }
                }else stem(a,tip,radius,.019f,bark,Trunk,-1,1);
                vec3 top=tip+.836f*d+Y*.159f;
                vec3 base=lod==2?q:mix(a,tip,.47f);
                spray(base,top,(side+Y*.372f)*1.452f,Y*.144f,Y,vec3(.9f),GoldLeaf,8,r(),1,1);
                return;
            }
            for(int k=0;k<6;++k) {
                int j=k<2?1:k<4?2:3;
                vec3 along=unit(path[j]-path[j-1]);
                float sign=(k%2?-1.f:1.f);
                float yaw=sign*r(.27f,.923f);
                float height=r(-.677f,.847f);
                vec3 dart=unit(along*.652f+side*yaw+Y*height);
                float extent=r(.441f,.876f);
                twig(path[j],dart,extent,Seed(r.next()));
            }
        }

        template<size_t N>
        void limb(const std::array<vec3,N>& path,float r,float end,float reach,unsigned seed) {
            if(lod==0) {
                auto curve=smoothPath(smoothPath(path));
                branch(curve,r,end,r>.105f?10:7,bark);
                rime(curve,r,end);
            }else if(lod==1) {
                auto curve=smoothPath(path);
                branch(curve,r,end,5,bark);
                rime(curve,r,end);
            }else{
                for(size_t j=1;j<N;++j) {
                    float a=float(j-1)/(N-1),b=float(j)/(N-1);
                    stem(path[j-1],path[j],mix(r,end,a),mix(r,end,b),bark);
                }
            }
            Seed r2(seed);
            for(size_t i=1;i<N;++i) {
                auto d=unit(path[i]-path[i-1]);
                auto side=unit(cross(d,Y),vec3(0,0,1));
                for(int j=0;j<(i+2>=N?2:1);++j) {
                    float sign=(i+j)%2?-1.f:1.f;
                    float slope=r2(-.669f,.859f);
                    float angle=r2(.39f,1.31f)*sign;
                    vec3 out=unit(.883f*d+side*angle+Y*slope);
                    float len=r2(.733f,1.331f)*reach;
                    float thick=r2(.024f,.042f);
                    lateral(path[i],path[i]+out*len,thick,Seed(r2.next()));
                }
            }
        }

        Mesh crown() {
            if(lod>=4)return grow();
            root();
            // Leave room for the long lake-facing arms below the sunlit
            // crown. The back and the upper limbs continue above the road.
            s.branchStart=.492f;
            s.radius*=.793f;
            s.trunk*=.62f;
            s.limbs=7;
            spreading();
            limb(std::array<vec3,7>{shaftAt(2.423f),{.11f,2.812f,.2f},{.49f,3.33f,.181f},
                 {.86f,3.72f,.107f},{1.35f,3.86f,-.166f},{1.97f,3.833f,-.372f},
                 {2.47f,3.541f,-.624f}},.081f,.021f,.837f,53438);
            limb(std::array<vec3,5>{shaftAt(2.68f),{.313f,3.218f,-.625f},{.77f,3.61f,-1.281f},
                 {1.224f,3.751f,-2.105f},{1.873f,3.684f,-2.928f}},.051f,.019f,.913f,831917);
            std::array<vec3,7> arch{shaftAt(4.181f),{.16f,4.724f,.231f},{.78f,5.423f,.16f},
                 {1.266f,5.997f,.193f},{1.973f,6.566f,.54f},{2.659f,6.966f,.688f},
                 {3.102f,7.187f,1.008f}};
            limb(arch,.103f,.026f,1.279f,32411);
            limb(std::array<vec3,6>{shaftAt(3.779f),{.19f,4.518f,-.516f},{.853f,5.412f,-.968f},
                 {1.619f,5.957f,-1.436f},{2.774f,6.303f,-1.59f},{3.71f,5.961f,-1.793f}},
                 .071f,.027f,1.306f,99824);
            std::array<vec3,8> leader{shaftAt(6.811f),{.579f,7.417f,-.374f},{1.195f,8.16f,-.287f},
                 {2.445f,8.736f,-.148f},{3.524f,9.082f,.258f},{4.921f,8.897f,.528f},
                 {5.715f,8.537f,.986f},{6.496f,8.21f,1.428f}};
            limb(leader,.109f,.025f,1.163f,43174);
            // Selected descending forks along the two broad arches in T04.
            struct Spur {int knot;vec3 tip;float width;unsigned id;};
            constexpr vec3 tassel{5.712f,6.526f,1.17f};
            constexpr Spur low[]={
                {2,{1.879f,4.243f,-.298f},.024f,9268},
                {3,{1.951f,5.32f,-1.57f},.046f,3483},
                {3,{1.982f,5.015f,.729f},.027f,9663},
                {4,{2.563f,5.482f,.074f},.033f,6291},
                {4,{2.263f,4.631f,-.43f},.029f,8439},
                {4,{2.038f,5.011f,-.713f},.026f,14275},
                {5,{3.507f,5.29f,.659f},.043f,1764},
                {5,{2.767f,4.411f,.676f},.026f,8104},
                {5,{3.521f,5.765f,1.217f},.031f,9412},
                {6,{3.714f,5.929f,2.153f},.023f,7879},
                {6,{4.354f,5.217f,-.746f},.035f,5672},
                {6,{3.822f,5.591f,.423f},.026f,2668}
            };
            for(const auto& spur:low)lateral(arch[spur.knot],spur.tip,spur.width,Seed(spur.id));
            constexpr Spur high[]={
                {3,{3.312f,6.239f,.556f},.047f,96752},
                {3,{2.89f,7.46f,-.5f},.027f,46131},
                {4,{4.544f,6.849f,.683f},.043f,31254},
                {4,{4.689f,7.733f,2.339f},.046f,10334},
                {4,{3.113f,6.441f,-.482f},.038f,8902},
                {4,{4.119f,6.642f,.527f},.036f,6901},
                {5,{5.32f,6.631f,.419f},.042f,11991},
                {5,tassel,.037f,62811},
                {5,{4.838f,7.051f,1.063f},.047f,31127},
                {5,{4.577f,6.213f,1.824f},.027f,8393},
                {6,{6.222f,6.119f,.136f},.037f,72811},
                {6,{6.733f,7.134f,2.054f},.031f,82410},
                {6,{5.587f,5.926f,1.09f},.036f,20943},
                {6,{5.652f,5.996f,2.216f},.022f,8921},
                {7,{7.18f,7.612f,1.67f},.027f,76025},
                {7,{6.721f,6.68f,.467f},.027f,89210}
            };
            for(const auto& spur:high)lateral(leader[spur.knot],spur.tip,spur.width,Seed(spur.id));
            if(lod<=1) {
                twig(tassel,unit(vec3(-.451f,-1.138f,.226f)),1.241f,Seed(17981));
                twig(tassel,unit(vec3(.287f,-1.04f,.546f)),1.169f,Seed(19362));
            }
            return std::move(mesh);
        }
    };

    // Attach the winter branches to the same local coordinates as the
    // old scaffold. They share position, wind phase, bounds and all cuts.
    // Keep tangents and studio IDs attached to the original WLM stream.
    Group hangingSpurs() {
        auto& tree=groups[Overhang];
        Group tips;
        if(tree.instances.empty())return tips;
        tips.instances=tree.instances;
        tips.center=tree.center;
        for(size_t i=0;i<tree.levels.size();++i){
            const auto& arm=tree.levels[i];
            Batch cut{loadStudioMesh(world,"botany/rime-"+std::to_string(i)),arm.near,arm.far,arm.casts};
            for(auto& v:cut.mesh.vertices)tree.radius=std::max(tree.radius,length(v.p-tree.center)+.84f);
            tips.levels.push_back(std::move(cut));
        }
        tips.radius=tree.radius;
        return tips;
    }

    // A separate, lighter silhouette for the row behind the seat. Its
    // irregular lower fans reach out over the path from the grass verge.
    // No flat crown substitutes for the wood in winter.
    struct AvenuePlane : Sapling {
        explicit AvenuePlane(int quality):Sapling(LakePlane,quality) {
            // A straighter lower bole stays inside its collision cylinder.
            rng=Seed(71473);
        }
        void fan(const std::array<vec3,6>& arm,float a,Seed growth) {
            vec3 d=unit(arm.back()-arm.front());
            vec3 side=unit(cross(d,Y),vec3(0,0,1));
            const float tone=.69f+.025f*arm[4].y;
            for(int i=0;i<10;++i) {
                int knot=i<2?2:i<4?3:i<7?4:5;
                auto p=arm[knot];
                float turn=(i%2?1.f:-1.f)*growth(.24f,1.32f);
                float lift=growth(-.137f,1.28f);
                if(a<3.12f&&(i==3||i==5||i==8))lift=-.341f;
                vec3 out=unit(d*.611f+side*turn+Y*lift);
                float run=growth(1.15f,2.286f);
                vec3 tip=p+run*out;
                float sway=growth(-.264f,.227f),arch=growth(-.084f,.349f);
                vec3 joint=mix(p,tip,.57f)+side*sway+Y*arch;
                Seed twigs(growth.next());
                if(lod==4&&i%3)continue;
                if(lod==0) {
                    std::array<vec3,3> path{p,joint,tip};
                    branch(path,.043f,.012f,4,bark);
                    snowRidge(path,.043f,.012f);
                }else if(lod<=2) {
                    stem(p,joint,.046f,.029f,bark);
                    stem(joint,tip,.029f,.013f,bark);
                }else{
                    stem(p,tip,.068f,.022f,bark,Trunk,-1,1);
                }
                int count=lod==0?5:lod==1?4:lod==2?3:lod==3?2:1;
                for(int k=0;k<count;++k) {
                    Seed sub(twigs.next());
                    float yaw=k*phyllo+a+sub(-.349f,.472f);
                    vec3 reach=unit(.548f*out+direction(yaw)+Y*sub(-.331f,1.35f));
                    vec3 root=(lod<=2&&k<2)?joint:tip;
                    vec3 head=root+reach*sub(.656f,1.369f);
                    vec3 left=unit(cross(reach,Y),side);
                    if(lod==0) {
                        vec3 q=mix(root,head,.54f)+.117f*left+.146f*Y;
                        stem(root,q,.018f,.013f,bark);
                        stem(q,head,.013f,.007f,bark);
                    }else if(lod<4) {
                        float spread=lod==1?.022f:lod==2?.028f:.045f;
                        stem(root,head,spread,.013f,bark,Trunk,-1,lod<=1?2:1);
                    }
                    Seed ends(sub.next());
                    if(lod<=1) {
                        for(int j=0;j<3;++j) {
                            float sign=j==0?-1.f:j==1?1.f:0.f;
                            vec3 nib=unit(reach+.94f*sign*left+Y*ends(-.957f,.863f));
                            vec3 end=head+nib*ends(.277f,.776f);
                            stem(head,end,.008f,.003f,bark,Trunk,-1,lod?1:2);
                            if(!lod&&j==2)buttonball(end,ends);
                        }
                    }
                    float w=lod==0?.946f:lod==1?1.18f:lod==2?1.411f:lod==3?1.575f:2.282f;
                    vec3 top=head+reach*(.63f*w);
                    vec3 normal=unit(out+Y);
                    auto width=unit(left+Y*sub(-.69f,.79f));
                    int tile=sub.index(2)+(lod<2?0:8);
                    vec3 tint=vec3(.97f,1.f,.91f)*(tone*sub(.787f,1.16f));
                    spray(lod==4?arm[3]:root,top,width*(w*1.136f),Y*.099f,normal,
                          tint,GoldLeaf,tile,sub(),lod==0?2:1,1);
                }
            }
        }
        Mesh crown() {
            root();
            if(lod==4)for(int i=0;i<8;++i) {
                float r=s.trunk*(1.18f-.132f*i);
                stem(main[i],main[i+1],r,r-.132f*s.trunk,bark,Trunk,-1,1);
            }
            // Local endpoints are in metres. Raise the first three leaders
            // above the walking lane and retain the sloping lateral limbs
            // on the underside of the open crown.
            struct Arm {float start;vec3 delta;};
            constexpr Arm arms[]={
                {2.38f,{6.97f,1.85f,.77f}}, {2.68f,{4.13f,2.65f,-4.46f}},
                {2.81f,{-4.38f,2.81f,1.21f}}, {3.08f,{5.4f,3.49f,3.18f}},
                {3.67f,{.78f,3.28f,-4.85f}}, {3.838f,{6.147f,3.66f,-1.27f}},
                {4.63f,{-3.93f,2.72f,-2.813f}}, {5.06f,{-1.588f,3.03f,3.393f}},
                {5.63f,{4.24f,4.09f,2.616f}}, {6.167f,{1.52f,3.124f,-3.75f}},
                {6.801f,{-2.884f,3.88f,-.973f}}, {7.16f,{3.873f,3.72f,-.884f}},
                {7.719f,{.472f,3.75f,3.106f}}, {8.26f,{-1.761f,3.49f,-1.827f}},
                {8.821f,{1.104f,3.578f,-.372f}}
            };
            for(auto& g:arms) {
                auto p=shaftAt(g.start);
                vec3 d=unit(g.delta),side=unit(cross(d,Y));
                float span=length(g.delta);
                float bend=rng(-.171f,.179f);
                std::array<vec3,6> path;
                for(int i=0;i<=5;++i) {
                    float t=i*.2f;
                    float rise=std::sin(pi*t);
                    vec3 delta=rise*(side*bend+Y*(.083f+.035f*std::sin(t*tau)));
                    path[i]=p+g.delta*t+delta*span;
                }
                float width=.186f-.013f*g.start;
                if(lod==0) {
                    auto smooth=smoothPath(path);
                    branch(smooth,width,.037f,6,bark);
                    snowRidge(smooth,width,.037f);
                }else if(lod==1){
                    branch(path,width,.037f,4,bark);
                    snowRidge(path,width,.037f);
                }else {
                    // Keep the same knots for distant laterals as well.
                    for(int j=0;j<5;++j) {
                        float r=mix(width,.047f,j*.2f);
                        float end=mix(width,.047f,(j+1)*.2f);
                        stem(path[j],path[j+1],r,end,bark,Trunk,-1,j==0&&lod<4?2:1);
                    }
                }
                fan(path,g.start,Seed(rng.next()));
            }
            return std::move(mesh);
        }
    };

    void winterBank() {
        // All original groups have transferred to the model. Reuse the
        // now-empty plane slot for placement and collision checks only.
        // Append this avenue at the end, preserving all existing wind seeds.
        auto& avenue=groups[LakePlane];
        avenue=Group{};
        struct Plane { vec2 site;float scale,heading,tint; };
        constexpr Plane sites[]={
            {{117.2f,-1871.6f},1.212f,1.336f,.329f},{{126.2f,-1872.5f},1.261f,1.563f,.537f},
            {{134.6f,-1873.8f},1.395f,1.221f,.226f},{{144.7f,-1874.35f},1.366f,1.729f,.286f},
            {{156.2f,-1875.88f},1.172f,1.262f,.516f},{{168.5f,-1877.3f},1.322f,1.53f,.384f},
            {{181.1f,-1877.85f},1.108f,1.849f,.485f},{{189.15f,-1876.8f},1.277f,1.215f,.637f},
            {{199.3f,-1871.55f},1.071f,1.746f,.519f},{{215.05f,-1861.05f},1.189f,1.448f,.327f},
            {{233.6f,-1830.95f},1.146f,2.937f,.493f},{{246.2f,-1815.20f},1.36f,1.014f,.216f},
            {{250.05f,-1812.4f},1.169f,1.904f,.278f}
        };
        for(auto& i:sites)tree(LakePlane,i.site,i.scale,i.heading,i.tint);
        if(avenue.instances.empty())return;
        for(auto& i:avenue.instances) {
            vec4 p=i.posScale;
            world.roots.emplace_back(p.x,p.z,p.w*lakePlane.trunk,p.w*lakePlane.radius);
        }
        constexpr float far[]={3.52f,12.2f,42.f,217.f,1210.f};
        avenue.center=Y*(lakePlane.height*.5f);
        float r2=0;
        for(int i=0;i<5;++i) {
            Mesh mesh=AvenuePlane(i).crown();
            for(auto& v:mesh.vertices) {
                vec3 d=v.p-avenue.center;
                r2=std::max(r2,dot(d,d));
            }
            avenue.levels.push_back({std::move(mesh),i?far[i-1]:0.f,far[i],i<4});
        }
        avenue.radius=std::sqrt(r2)+.84f;
        world.groups.push_back(std::move(avenue));
    }
