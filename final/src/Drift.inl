// Seasonal accents are kinematic, distinct from the dynamic spring petals.
// Evaluate once and reuse these world-space instances for both views.
struct Drift {
    Batch snow,leaves;
    std::vector<Inst> crystals,flutter;
    std::size_t resting=0;
    Drift(){
        auto blade=makeLeaf(1);
        for(auto& v:blade.vertices){
            v.kind=Fallen;
            v.p.x-=.067f;
            v.p.y*=.42f;
        }
        leaves.load(blade);
        Mesh flake;
        // Small faceted, closed ice grains. No camera-facing screen overlay.
        for(vec3 p:{vec3(0,.74f,0),vec3(0,-.74f,0),vec3(-1,0,0),vec3(1,0,0),vec3(0,0,1),vec3(0,0,-1)})
            flake.vertices.push_back({p,normalize(p),{},vec3(.95f,.976f,1),Flake,0});
        flake.indices={0,2,4,0,4,3,0,3,5,0,5,2,1,4,2,1,3,4,1,5,3,1,2,5};
        snow.load(flake);
    }
    void prepare(const Frame& f,const Garden& g){
        crystals.clear();flutter.clear();resting=0;
        if(!g.island)return;
        auto& scene=*g.island;
        float t=f.seconds;
        vec3 wind=f.hand;
        auto random=[](unsigned seed){
            seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
            return float(seed>>8)*(1.f/16777216.f);
        };
        if(f.season.z>.005f){
            for(const auto& a:scene.autumnFloor)if(a.bloom.z<=f.season.z)flutter.push_back(a);
            resting=flutter.size();
            for(unsigned i=0;i<97;i++){
                float seed=random(21*i+3);
                if(seed>f.season.z)continue;
                vec3 p;
                if(i%3==0&&!g.layout.leaves.empty())
                    p=vec3(g.layout.leaves[(i*239+11)%g.layout.leaves.size()].posScale);
                else{
                    const auto& tree=scene.plants[i%3==1?0:1][0].posScale;
                    float a=i*2.39996f,r=2.73f*std::sqrt(random(i*137));
                    p=vec3(tree)+vec3(std::cos(a)*r-(i%3==1?1.1f:0.f),tree.w*(2.93f+1.14f*seed)+(i%3==1?1.66f:0.f),std::sin(a)*r);
                }
                float phase=6.28318f*random(i*17+5);
                float u=fract(t*(.082f+.048f*seed)+phase);
                float a=phase+u*20.f;
                float height=p.y;
                p+=u*(vec3(-1.18f+.57f*std::sin(a),-height-.4f,.68f*std::cos(a*.77f))+.16f*wind);
                float gap=p.y-std::max(.02f,scene.surface(p.x,p.z));
                if(gap<=.012f)continue;
                float size=(.57f+.54f*seed)*smoothstep(0.f,.09f,u)*smoothstep(.012f,.19f,gap);
                auto leaf=instance(p,size,angleAxis(a,vec3(0,1,0))*angleAxis(.52f*std::sin(a)+u*12.5f,vec3(1,0,0)));
                leaf.bloom.z=seed;flutter.push_back(leaf);
            }
        }
        if(f.season.w>.005f)for(unsigned i=0;i<6900;++i){
            auto k=i*8;
            float seed=random(k+2);
            if(seed>f.season.w)continue;
            float u=fract(t*(.044f+seed*.032f)+random(k+1));
            float phase=t*(.66f+seed*.6f)+random(k+5)*6.28318f;
            vec3 p((random(k+3)-.5f)*65.f,(1-u)*17.f,(random(k+4)-.5f)*54.f);
            p+=vec3(.24f*std::cos(phase)-u*2.4f,0,.31f*std::sin(phase*.89f))+wind*(.08f+.15f*seed);
            float gap=p.y-std::max(.01f,scene.surface(p.x,p.z));
            if(gap<.01f)continue;
            float r=mix(.005f,.023f,seed*seed)*smoothstep(.01f,.21f,gap)*smoothstep(.01f,.10f,u);
            if(r>.0005f)crystals.push_back(instance(p,r));
        }
    }
    void draw(DrawStats& w,bool shadow){
        leaves.draw(w,flutter);
        if(!shadow)snow.draw(w,crystals);
    }
};
