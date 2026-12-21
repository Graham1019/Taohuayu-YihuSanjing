    // JY-02. The rail, steps, ditch and terrain belong to the summit
    // architecture. Keep the vegetation beyond the swept trail, even on
    // the inside of a turn and at the transition to the final flight.
    void ridgeFloor(){
        const auto nodes=trail::points();
        auto centre=trail::center();
        vec2 landing=trail::site(-3.906f,-.29f);
        auto distanceTo=[](vec2 p,vec2 a,vec2 b){
            vec2 span=b-a;
            return distance(p,a+span*clamp(dot(p-a,span)/dot(span,span),0.f,1.f));
        };
        auto clear=[&](vec2 p,float pad){
            for(size_t i=1;i<nodes.size();++i){
                float loss=i==nodes.size()-1?1.44f:1.17f;
                if(distanceTo(p,nodes[i-1],nodes[i])<loss+.022f+pad)return false;
            }
            if(distanceTo(p,nodes[5],landing)<1.462f+pad ||
               distanceTo(p,landing,centre)<1.462f+pad)return false;
            return !occupied(p,.048f+pad);
        };
        // Independent seed for every patch and every plant. No consumption
        // of the grove-wide generator, and no new trees or colliders.
        auto insert=[&](EdgeForm kind,vec2 p,float size,float direction){
            bool dry=kind==FoldedLeaf||kind==DryLeaf;
            bool lace=kind==SwordFern||kind==FanFern;
            float extent=dry?.083f:lace?.458f:kind==Basal?.194f:.301f;
            if(!clear(p,extent*size+(dry?0.f:.048f)))return;
            vec3 up=slope(p,dry?.063f:.184f);
            if(up.y<.847f||!room(p,dry?.347f:.471f))return;
            float y=ground(p);
            if(dry){
                // Omit leaves that would bridge a sharp triangle edge.
                for(int k=0;k<6;++k){
                    vec2 d=spin(direction+k*pi/3.f)*(.068f*size);
                    float gap=ground(p+d)-y+dot(flat(up),d)/up.y;
                    if(std::abs(gap)>.0022f)return;
                }
            }else{
                y-=.0026f*size;
                up=unit(mix(Y,up,lace?.58f:.841f));
            }
            place(Rush,p,y,size,direction,-1.f,-8.f,up);
            auto& g=groups[Rush].instances;
            margin[kind].instances.push_back(g.back());
            g.pop_back();
        };
        // Trace each shallow hummock on the real terrain. Keep the
        // perimeter buried on the steeper side of each shaded patch.
        std::array<Pen,4> humus;
        auto mulch=[&](vec2 p,vec2 u,float a,float b,float cast){
            if(!clear(p,.103f))return;
            const vec2 v=perp(u);
            Seed r(salt(p,71431u));
            auto& pen=humus[clamp(int((p.y-2434.f)/12.f),0,3)];
            vec3 dark=mix(vec3(.175f,.122f,.083f),vec3(.132f,.193f,.073f),cast);
            float height=r(.011f,.024f);
            auto centreId=pen.v(lift(p,ground(p)+height),slope(p,.157f),dark,Grass);
            constexpr int n=19;
            for(int j=0;j<n;++j){
                vec2 k=spin(tau*j/n);
                float variance=r(.651f,1.367f);
                vec2 d=(u*(a*k.x)+v*(b*k.y))*variance;
                // Bound by a disc entirely outside the protected strip.
                for(int h=0;h<8&&!clear(p,length(d)+.053f);++h)d*=.754f;
                if(!clear(p,length(d)+.053f))d=unit(d)*.038f;
                float spread=r(.384f,.72f);
                for(int h=0;h<3;++h){
                    float radius=h==0?spread*.55f:h==1?spread:1.f;
                    vec2 q=p+d*radius;
                    vec3 normal=slope(q,.143f);
                    float z=h==2?r(-.018f,-.011f):height*r(.31f,1.033f);
                    // Match geo::soil() highland colour where the lip
                    // disappears into the ground, including its large motifs.
                    float relief=std::sin(q.x*.018f+q.y*.012f)*std::sin(q.y*.027f-q.x*.011f);
                    float detail=std::sin(q.x*.34f-q.y*.14f)*std::sin(q.y*.46f+q.x*.21f);
                    vec3 turf=vec3(.17f,.247f,.145f)*(1.f+.033f*detail+.061f*relief);
                    float loss=clamp(radius*1.588f+r(-.381f,.08f),0.f,1.f);
                    vec3 pigment=mix(dark*r(.804f,1.134f),turf,loss);
                    pen.v(lift(q,ground(q)+z),normal,pigment,Grass);
                }
            }
            for(int j=0;j<n;++j){
                auto s=centreId+1+3*j,t=centreId+1+3*((j+1)%n);
                pen.tri(centreId,s,t);
                pen.quad(s,s+1,t+1,t);
                pen.quad(s+1,s+2,t+2,t+1);
            }
        };
        // Brittle fragments gather along the drip line, smaller specimens
        // near the worn path. Planting a single mirrored hedge along each
        // curb would hide the slope. Large shrubs belong to trunk aprons.
        auto drift=[&](vec2 p,vec2 u,float reach,float width,float rate,bool bush){
            Seed rng(salt(p,78211473u));
            if(bush){
                float scale=rng(.514f,1.34f);
                if(clear(p,scale*1.24f)&&room(p,.66f)){
                    float angle=rng(0,tau),hue=rng(.029f,.676f);
                    place(BankShrub,p,ground(p)-.062f*scale,scale,angle,hue);
                }
            }
            bool ferns=rng()<.471f;
            float turn=rng(0,tau),mixing=rng(.017f,.381f);
            int plants=int(rate*(ferns?13.f:26.f));
            int scraps=int(rate*rng(8.f,27.f));
            float cast=.367f+.301f*std::sin(p.x*2.13f-p.y*.743f);
            mulch(p,u,reach*1.062f,width*1.357f,cast);
            for(int k=0;k<plants+scraps;++k){
                float x=rng(-1,1),z=rng(-1,1);
                float vigour=1.f-.581f*x*x-.447f*z*z;
                if(vigour<.21f)continue;
                vec2 q=p+u*(reach*x)+perp(u)*(width*(z+.336f*std::sin(3.83f*x+turn)));
                if(k>=plants){
                    float size=rng(.612f,1.156f),angle=turn+rng(-2.54f,1.126f);
                    bool lance=rng()<.597f;
                    // Snag on the rough apron or settle at the margin.
                    // The compacted crown of the hummock is kept bare.
                    if(x*x+z*z>.342f)insert(lance?DryLeaf:FoldedLeaf,q,size,angle);
                    continue;
                }
                float size=rng(.694f,1.593f)*(.411f+.698f*vigour),angle=rng(0,tau);
                if(ferns&&k%3==0){
                    insert(rng()<.467f?SwordFern:FanFern,q,size*.841f,angle);
                }else{
                    insert(rng()<mixing?Basal:Shaded,q,size,angle);
                }
            }
        };
        for(size_t i=1;i<nodes.size();++i){
            auto u=unit(nodes[i]-nodes[i-1]);
            float run=distance(nodes[i],nodes[i-1]);
            for(float side:{-1.f,1.f}){
                Seed patch(salt(nodes[i],side>0?189936u:198747u));
                for(float j=.3f;j<run+.8f;j+=patch(.524f,2.423f)){
                    float y=patch(1.534f,3.93f);
                    vec2 p=nodes[i-1]+u*j+perp(u)*(side*y);
                    float width=patch(.537f,1.893f),reach=patch(.424f,1.723f),rate=patch(.476f,1.897f);
                    drift(p,u,reach,width,rate,false);
                    if(patch()<.774f){
                        vec2 q=p+perp(u)*(side*patch(1.456f,6.678f));
                        float scale=patch(.871f,1.519f);
                        drift(q,perp(u),1.17f,1.451f,scale,patch()<.688f);
                    }
                }
            }
        }
        // Crossing patches reach into the woodland. Eddy-like drifts
        // run obliquely over the slope away from the linear tread.
        Seed wild(7351379u);
        for(int k=0;k<94;++k){
            vec2 p;
            p.x=wild(-825.f,-790.f);
            p.y=wild(2436.f,2485.6f);
            float angle=.623f*std::sin(1.3f*p.x+.738f*p.y)+.791f;
            auto u=spin(angle);
            float scale=wild(.641f,1.542f);
            float reach=wild(.714f,2.141f);
            bool thicket=wild()<.582f&&(p.x< -796.2f||p.y<2473.1f);
            drift(p,u,reach,scale,scale,thicket);
            if(thicket&&wild()<.635f){
                float depth=wild(.686f,1.384f);
                drift(p-u*depth,perp(u),scale*.543f,.426f,.527f,true);
            }
        }
        // Follow the original bole registry, keeping the lookout's view
        // open on the river side and a porous lower canopy on the ridge.
        std::vector<vec2> bases;
        for(const auto& item:trees){
            for(vec2 p:item.second)if(p.x>=-832.f&&p.x<=-785.f&&p.y>=2430.f&&p.y<=2489.f)
                bases.push_back(p);
        }
        std::sort(bases.begin(),bases.end(),[](vec2 a,vec2 b){return a.x!=b.x?a.x<b.x:a.y<b.y;});
        for(vec2 p:bases){
            float gap=99.f;
            for(size_t i=1;i<nodes.size();++i)
                gap=std::min(gap,distanceTo(p,nodes[i-1],nodes[i]));
            if(gap>16.38f)continue;
            mulch(p,spin(1.31f),1.37f,1.574f,.197f);
            Seed stem(salt(p,384619u));
            int count=4+stem.index(5);
            for(int k=0;k<count;++k){
                auto out=spin(phyllo*k+stem(-.31f,.41f));
                vec2 q=p+out*stem(.813f,2.269f);
                float size=stem(.713f,1.413f);
                bool leaf=stem()<.712f && (q.x< -796.2f||q.y<2475.1f);
                drift(q,perp(out),1.17f,.596f,size,leaf);
            }
        }
        // A thinner patch of sunlit sedges and pinnae on the exposed
        // fall line beyond the southern stone drain. No upright shrubs.
        struct SitePatch {float x,z,bearing,run,width,density;};
        constexpr SitePatch brow[]={
            {-4.85f,2.34f,.45f,1.024f,.571f,1.28f},
            {-3.15f,3.33f,.83f,1.621f,.633f,1.431f},
            {-4.57f,4.74f,1.08f,1.566f,.829f,1.621f},
            {-1.33f,4.15f,-.71f,1.93f,.668f,1.361f},
            {1.53f,3.72f,1.58f,1.593f,.854f,1.96f},
            {-1.21f,5.87f,1.68f,1.703f,.798f,1.23f},
            {-7.13f,2.03f,.591f,1.603f,.678f,1.87f},
            {-8.61f,2.94f,.9f,2.157f,1.144f,1.92f},
            {-9.97f,1.79f,.7f,1.327f,.981f,1.361f},
            {-12.67f,-.36f,-.36f,1.846f,.861f,1.971f},
            {-10.98f,.991f,1.736f,1.411f,.647f,1.594f},
            {-5.264f,-3.387f,.613f,.864f,.587f,1.248f}};
        for(auto p:brow)
            drift(trail::site(p.x,p.z),spin(p.bearing),p.run,p.width,p.density,false);
        for(auto& pen:humus)if(!pen.mesh.vertices.empty())
            world.add(std::move(pen.mesh),0,54.f,false);
    }
