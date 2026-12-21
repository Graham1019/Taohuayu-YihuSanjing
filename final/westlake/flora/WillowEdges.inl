    // Liulang. Low, broad slabs beside the eastern row of whitewashed
    // willows. Each shoulder and toe follows the bed rather than the road.
    Group roadside;
    void willowEdges(){
        using namespace willowLane;
        const vec2 u=unit(endPoint-origin),v=perp(u);
        auto plan=[&](float x,float z){return origin+u*x+v*z;};
        auto local=[&](vec4 p){
            vec2 d=vec2(p.x,p.z)-origin;
            return vec2(dot(d,u),dot(d,v));
        };
        // Retain the established plants and the random sequence of the
        // surrounding park. The small old edging stones become gravel.
        for(auto form:{MossRock,Hedge,Tussock,Sward})for(auto& a:groups[form].instances){
            auto p=local(a.posScale);
            if(p.x<start||p.x>end+3.f)continue;
            Seed r(salt(vec2(a.posScale.x,a.posScale.z),235447u));
            if(form==MossRock){
                if(p.y<2.49f||p.y>2.74f)continue;
                a.posScale.w*=r(.213f,.482f);
                a.posScale.y=ground(plan(p.x,p.y))-.063f*a.posScale.w;
            }else if(p.y>2.19f&&p.y<4.38f)a.posScale.w*=r(.291f,.534f);
            else if(p.y< -2.2f&&p.y> -6.01f)a.posScale.w*=r(.431f,.747f);
        }
        Pen rocks;
        // Local long radius, cross radius and exposed height, in metres.
        // The gaps leave room for the buttresses and the low shrubs.
        struct Slab {float x,z,a,b,h,angle;};
        constexpr Slab slabs[]={
            {1.36f,2.66f,.41f,.29f,.23f,-.1f},{2.17f,2.66f,.32f,.34f,.18f,.37f},
            {3.76f,2.69f,.58f,.36f,.36f,-.19f},{5.1f,2.66f,.55f,.31f,.24f,.07f},
            {7.35f,2.68f,.46f,.36f,.28f,-.25f},{9.44f,2.63f,.33f,.28f,.29f,.48f},
            {10.33f,2.77f,.56f,.46f,.44f,.21f},{13.51f,2.73f,.76f,.41f,.33f,.11f},
            {14.7f,2.64f,.36f,.31f,.31f,-.63f},{17.56f,2.64f,.51f,.29f,.33f,.26f},
            {18.41f,2.63f,.29f,.28f,.17f,.47f},{20.88f,2.69f,.73f,.38f,.34f,-.17f},
            {22.57f,2.71f,.53f,.36f,.32f,.29f},{25.71f,2.65f,.64f,.34f,.32f,-.13f},
            {26.96f,2.63f,.49f,.31f,.24f,-.28f},{28.99f,2.66f,.43f,.43f,.33f,.19f},
            {29.79f,2.54f,.21f,.24f,.121f,.19f},{30.93f,2.74f,.63f,.49f,.436f,-.17f},
            {33.71f,2.68f,.52f,.42f,.34f,.27f},{34.61f,2.65f,.37f,.32f,.15f,-.33f},
            {38.49f,2.73f,.71f,.43f,.35f,-.14f},{39.42f,2.64f,.26f,.23f,.22f,.11f},
            {42.43f,2.79f,.61f,.42f,.37f,.39f},{45.19f,2.65f,.48f,.31f,.26f,-.29f}
        };
        for(auto s:slabs){
            auto center=plan(s.x,s.z);
            Seed r(salt(center,384629u));
            float phase=r(0,tau),slope=r(-.168f,.137f);
            vec2 ex=spin(s.angle),ez=perp(ex);
            float tone=r();
            vec3 cool=mix(vec3(.401f,.416f,.513f),vec3(.482f,.467f,.491f),tone);
            // Split grey stone, partly buried at the toe. A narrow seam,
            // a few fractured corners and a worn plane break the upper rim.
            constexpr int n=18;
            constexpr float layers[][2]={{-.33f,.74f},{.132f,.89f},{.383f,.987f},
                {.619f,1.f},{.824f,.913f},{.949f,.767f},{.993f,.456f}};
            float bevel=r(.54f,.949f);
            for(int k=0;k<7;++k){
                auto first=uint32_t(rocks.mesh.vertices.size());
                float t=layers[k][0];
                for(int j=0;j<n;++j){
                    float a=tau*j/n;
                    vec2 p=spin(a);
                    p=sign(p)*pow(abs(p),vec2(bevel));
                    float cut=std::sin(3*a+phase)+.47f*std::sin(7*a-1.91f*t+phase);
                    float split=smoothstep(.21f,.89f,std::sin(4*a+phase+1.126f*t));
                    float crack=k==2||k==4?split:0.f;
                    p*=layers[k][1]*(.961f+.098f*cut-.126f*crack+r(-.051f,.045f));
                    vec2 d=ex*s.a*(p.x+.187f*t)+ez*s.b*(p.y-.045f*t);
                    vec2 point=plan(s.x+d.x,std::max(edge+.019f,s.z+d.y));
                    float h=t+(p.x*slope+.082f*cut+.087f*p.y)*(k<5?1.f:.66f)+r(-.035f,.039f);
                    vec2 outward=unit(u*d.x+v*d.y);
                    vec3 normal=unit(lift(outward)+Y*(k<3?.055f:k==3?.319f:k==4?.631f:k==5?1.35f:4.87f));
                    float shade=(.474f+.613f*clamp(h,0.f,1.f))*r(.768f,1.198f);
                    float lichen=.754f*smoothstep(.38f,1.13f,-cut+.47f*p.y-.37f*t);
                    vec3 c=mix(cool,vec3(.237f,.298f,.183f),lichen)*shade;
                    rocks.v(lift(point,ground(point)+h*s.h),normal,c*(1.f-.314f*crack),Moss);
                }
                if(k)for(unsigned j=0;j<n;++j){
                    auto i=first+j,m=first+(j+1)%n;
                    rocks.quad(i-n,i,m,m-n);
                }
            }
            auto cap=rocks.v(lift(center,ground(center)+1.033f*s.h),Y,cool*1.077f,Moss);
            for(unsigned i=0;i<n;++i)rocks.tri(cap,cap-n+i,cap-n+(i+1)%n);
            world.roots.emplace_back(center,.25f*s.b,-s.a);
        }
        // Retain the cut facets along the broken edge while softening
        // the weathered face of each slab.
        Pen dressed;
        auto& ix=rocks.mesh.indices;
        for(size_t i=0;i<ix.size();i+=3){
            auto& a=rocks.mesh.vertices[ix[i]];
            auto& b=rocks.mesh.vertices[ix[i+1]];
            auto& c=rocks.mesh.vertices[ix[i+2]];
            vec3 cut=unit(cross(b.p-a.p,c.p-a.p));
            auto add=[&](const auto& p){return dressed.v(p.p,p.n+.927f*cut,p.color,Moss);};
            auto first=add(a);add(b);add(c);
            dressed.tri(first,first+1,first+2);
        }
        world.add(std::move(dressed.mesh),0,93.f);
        willowClumps();
        willowGravel();
    }

    // Use the same evergreen species as the clipped bushes elsewhere,
    // but keep these little understorey crowns low, broad and cool.
    void willowClumps(){
        using namespace willowLane;
        auto& g=roadside;
        g.center=.332f*Y;
        constexpr float cuts[]={0.f,3.4f,12.4f,51.f};
        for(int lod=0;lod<3;++lod){
            auto m=Border(ClippedBush,lod).grow();
            for(auto& vertex:m.vertices){
                vertex.p.y*=.664f;
                vertex.n=unit(vertex.n*vec3(1,1.f/.664f,1));
                if(vertex.kind!=Trunk)vertex.color*=vec3(.416f,.513f,.837f);
                g.radius=std::max(g.radius,length(vertex.p-g.center)+.157f);
            }
            g.levels.push_back({std::move(m),cuts[lod],cuts[lod+1],lod<2});
        }
        vec2 u=unit(endPoint-origin),v=perp(u);
        auto bush=[&](float x,float z,float size){
            vec2 p=origin+u*x+v*z;
            if(!room(p,.469f*size)||occupied(p,.27f))return;
            Seed r(salt(p,851249u));
            float phase=r(0,pi);
            g.instances.push_back({{p.x,ground(p)-.034f,p.y,size},{0,sin(phase),0,cos(phase)},
                                   {r(),r(),0,Live}});
            world.roots.emplace_back(p,.171f*size,-.768f*size);
        };
        Seed r(497738u);
        for(float x=.36f;x<end+2;x+=r(.476f,.966f)){
            float z=r(3.319f,3.672f),size=r(.436f,.776f);
            bush(x,z,size);
        }
        for(float x:{2.3f,6.3f,8.5f,12.7f,16.7f,18.9f,20.1f,23.3f,24.5f,25.f,26.46f,
                     27.52f,28.46f,29.57f,30.06f,31.79f,32.69f,33.14f,35.23f,36.19f,
                     36.91f,37.42f,37.8f,40.55f,41.24f,41.81f,43.17f,44.27f}){
            float z=r(2.816f,3.048f),size=r(.392f,.598f);
            bush(x,z,size);
        }
    }

    // Washed chips sit in the soil beside the paired narrow courses.
    // Bound each footprint clear of the paving, including its bevel.
    void willowGravel(){
        using namespace willowLane;
        Pen grit;
        vec2 u=unit(endPoint-origin),v=perp(u);
        Seed r(535457u);
        for(int i=0;i<2;++i)for(float sign:{-1.f,1.f}){
            auto bed=courses[i];
            // A shallow bed of packed aggregate fans out irregularly
            // from each course. Bury the ragged outer lip in the soil.
            Seed s(3961u+1561u*i+(sign<0?8131u:0u));
            constexpr int steps=168;
            for(int j=0;j<=steps;++j){
                float x=mix(start,end,j/float(steps));
                float z=bed.center+sign*bed.halfWidth;
                float depth=s(.089f,.183f);
                bool between=(i==0)==(sign<0);
                if(!between)depth+=.221f+.169f*std::sin(1.52f*x+z);
                float grain=s(.671f,1.338f);
                vec3 shade=mix(vec3(.293f,.276f,.259f),vec3(.416f,.443f,.487f),s())*grain;
                for(int k=0;k<3;++k){
                    float run=k==0?.01f:k==1?.579f*depth:depth;
                    vec2 q=origin+x*u+(z+sign*run)*v;
                    float h=k==0?.0019f:k==1?s(.003f,.006f):-.004f;
                    auto ix=grit.v(lift(q,ground(q)+h),Y,shade*(k==0?.724f:k==1?1.f:.837f),Moss);
                    if(j&&k)grit.quad(ix-4,ix-3,ix,ix-1);
                }
            }
            for(int j=0;j<671;++j){
                float x=r(start+.08f,end-.08f);
                float pull=r();
                float z=bed.center+sign*(bed.halfWidth+.056f+.373f*pull*pull);
                float length=r(.021f,.078f),width=length*r(.46f,.96f),angle=r(0,pi);
                if(clearance(z)<length+.009f||!room(origin+u*x+v*z,.25f))continue;
                vec2 p=origin+u*x+v*z,axis=spin(angle);
                vec3 c=mix(vec3(.224f,.211f,.238f),vec3(.579f,.591f,.644f),r());
                float h=ground(p),size=.003f+r(.256f,.408f)*width;
                // A short tilted ridge and a ragged, buried perimeter.
                auto tip=grit.v(lift(p+.37f*length*axis,h+size),Y,c,Moss);
                grit.v(lift(p-.31f*length*axis,h+size*r(.713f,1.186f)),Y,c*.88f,Moss);
                for(int k=0;k<6;++k){
                    vec2 d=spin(k*tau/6+r(-.193f,.193f));
                    vec2 off=(axis*d.x*length+perp(axis)*d.y*width)*r(.764f,1.f);
                    grit.v(lift(p+off,h-.002f),Y+.79f*lift(unit(off)),c*r(.513f,.963f),Moss);
                }
                for(int k=0;k<6;++k){
                    auto a=tip+2+k,b=tip+2+(k+1)%6;
                    grit.tri(k<2||k==5?tip:tip+1,a,b);
                    if(k==1||k==4)grit.tri(tip,tip+1,b);
                }
            }
        }
        world.add(std::move(grit.mesh),0,39.f,false);
    }
