    // Ground layer below the avenue trees. Each island of grass has its own
    // stream so a new kerb or tree pit cannot move another specimen. No
    // additional collision bodies or plant prototypes are needed.
    void verges() {
        enum Site { Causeway, WillowWalk, Gate };
        const vec2 bridge=anchor("yadi"),axis=spans[3].axis;
        const vec2 start(575.94f,379.38f),walk=unit(vec2(540.06f,337.52f)-start);
        const vec2 hall(-70.55f,1484.96f),east=unit(templeEast),south=perp(east);
        // The forecourt pavers follow the underlying slope. They are a
        // thin finish, not separate walking decks. Trim only clumps whose
        // spread reaches a slab, preserving both tree pits and every seed.
        auto paved=[&](vec2 p,float pad) {
            float u=dot(p-hall,east),v=dot(p-hall,south);
            if(std::abs(u)>9.72f+pad||v< -35.299f-pad||v> -29.229f+pad)return false;
            if(v< -34.085f-pad && u> -3.786f+pad && u< -1.626f-pad)return false;
            if(v> -30.443f+pad && u< -7.56f-pad)return false;
            return true;
        };
        for(Form f:{Sward,Tussock,Hedge}) {
            auto& row=groups[f].instances;
            row.erase(std::remove_if(row.begin(),row.end(),[&](const Instance& plant) {
                auto& b=plant.posScale;
                return paved({b.x,b.z},.083f+(f==Hedge?.964f:.414f)*b.w);
            }),row.end());
        }
        std::array<Pen,10> beds;
        auto bed=[&](Site s,vec2 p)->Pen& {
            if(s==Gate)return beds[9];
            if(s==WillowWalk)return beds[6+clamp(int(dot(p-start,walk)/17.f),0,2)];
            return beds[clamp(int((-dot(p-bridge,axis)-18.f)/23.f),0,5)];
        };
        std::vector<vec3> lining;
        for(auto& rock:groups[MossRock].instances) {
            vec2 p(rock.posScale.x,rock.posScale.z);
            vec2 d=p-start;
            if(dot(d,walk)>-3.f && dot(d,walk)<52.f && std::abs(dot(d,perp(walk)))<7.6f)
                lining.emplace_back(p,.471f*rock.posScale.w);
        }
        auto clear=[&](Site s,vec2 p,float pad) {
            if(s==Causeway) {
                // A lantern's stone foot is broader than its iron post.
                float x=dot(p-bridge,axis)+28.f;
                float z=std::abs(dot(p-bridge,perp(axis)));
                if(std::abs(z-4.766f)<.384f+pad && std::abs(std::remainder(x,36.71f))<.384f+pad)
                    return false;
            }
            if(s==Gate && paved(p,pad+.081f))return false;
            if(occupied(p,pad)||pathDistance(p)<pad+(s==Causeway?.382f:.076f))return false;
            if(s==WillowWalk)for(auto& stone:lining) {
                vec2 d=p-vec2(stone);
                float limit=stone.z+pad;
                if(dot(d,d)<limit*limit)return false;
            }
            return bankDistance(p)>.55f+pad && ground(p)>.52f;
        };
        auto at=[](vec2 p,float h){return lift(p,ground(p)+h);};

        // The mottled soil under a buttress feathers into the lawn. Probe
        // every rim vertex against the terrain, burying the irregular lip.
        auto hummock=[&](Site s,vec2 p,vec2 radii,float angle,bool root) {
            if(!clear(s,p,.11f))return;
            Seed r(salt(p,7318479u));
            Pen& a=bed(s,p);
            int sides=root?17:9;
            float h=root?.022f:r(.028f,.061f);
            vec3 c=root?vec3(.112f,.124f,.066f):vec3(.273f,.383f,.119f)*r(.748f,1.083f);
            vec3 edge=root?vec3(.286f,.369f,.167f):c*.591f;
            vec2 u=spin(angle),v=perp(u);
            auto first=a.v(at(p,h),Y,c,Grass);
            for(int j=0;j<sides;++j) {
                vec2 offset=spin(j*tau/sides)*radii;
                vec2 d=(u*offset.x+v*offset.y)*r(.751f,1.177f);
                float inner=r(.389f,.693f);
                for(int k=0;k<8;++k) {
                    if(clear(s,p+d,.016f)&&clear(s,p+d*inner,.016f))break;
                    d*=.683f;
                }
                vec2 q=p+d*inner;
                vec3 n=unit(Y+lift(unit(d))*(root?.065f:.389f));
                vec3 mid=mix(c,edge,r(.272f,.619f))*r(.811f,1.122f);
                a.v(at(q,h*r(.49f,.921f)),n,mid,Grass);
                a.v(at(p+d,-r(.007f,.021f)),n,edge,Grass);
            }
            for(int j=0;j<sides;++j) {
                auto b=first+1+2*j,e=first+1+2*((j+1)%sides);
                a.tri(first,b,e);a.quad(b,b+1,e+1,e);
            }
        };
        // A few low split twigs caught in the grass at the drip line.
        auto twig=[&](Site s,vec2 p,float angle) {
            if(!clear(s,p,.283f))return;
            Pen& a=bed(s,p);
            vec2 run=spin(angle)*.178f,side=perp(run);
            vec3 knot=at(p,.016f),wood(.285f,.207f,.122f);
            a.branch(std::array<vec3,3>{at(p-run,.003f),knot,at(p+run+side*.23f,.004f)},
                     .011f,.003f,3,wood,Timber);
            a.stem(knot,at(p+run*.53f-side*.57f,.009f),.005f,.002f,wood,Timber);
        };
        // Small pale heads and straw seed cups, grouped in the tallest
        // tussocks. Shared turf pigment follows the seasonal ground tint.
        auto florets=[&](Site s,vec2 p) {
            if(!clear(s,p,.232f))return;
            Seed r(salt(p,76833u));
            Pen& a=bed(s,p);
            vec3 tint=mix(vec3(.947f,.768f,.388f),vec3(.798f,.813f,.724f),r());
            int count=3+r.index(4);
            for(int k=0;k<count;++k) {
                float angle=k*phyllo;
                vec2 q=p+spin(angle)*r(.037f,.131f);
                vec3 tip=at(q,r(.103f,.182f));
                a.stem(at(mix(p,q,.51f),-.018f),tip,.0035f,.0014f,vec3(.296f,.379f,.119f),Grass);
                vec3 style=unit(Y+.54f*direction(angle));
                vec3 x=Pen::tangent(style),z=cross(style,x);
                float radius=r(.012f,.023f);
                auto base=a.v(tip,style,vec3(.613f,.407f,.075f),Grass);
                for(int j=0;j<5;++j) {
                    vec2 d=spin(angle+j*tau/5.f);
                    vec3 out=d.x*x+d.y*z,across=cross(style,out);
                    vec3 end=tip+radius*(out+.336f*style);
                    auto edge=a.v(end-.43f*radius*across,style-.362f*out,tint,Grass);
                    a.v(end+.43f*radius*across,style-.362f*out,tint,Grass);
                    a.tri(base,edge,edge+1);
                }
            }
        };

        // Form ragged drifts of Ophiopogon with finer grass tapering
        // towards the mown edges. Leave bare soil between neighbouring drifts.
        auto drift=[&](Site s,vec2 p,vec2 along,float reach,float depth,float height,int count) {
            Seed r(salt(p,9135721u));
            vec2 out=perp(along);
            float bend=r(-.48f,.47f);
            float hue=r(.047f,.661f);
            for(int k=0;k<count;++k) {
                float u=r(-1,1),v=r(-1,1),weight=1.f-.61f*u*u-.283f*v*v;
                vec2 q=p+along*(u*reach)+out*((v+.41f*std::sin(u*4.f)+bend*u)*depth);
                float size=height*(.342f+.717f*weight)*r(.736f,1.223f);
                float turn=r(0,tau),tint=hue+r(-.177f,.187f);
                Form f=r()<.309f?Tussock:Sward;
                float margin=(s==Causeway?.331f:f==Tussock?.397f:.368f)*size;
                if(!clear(s,q,margin)||!room(q,.237f))continue;
                vec3 up=slope(q,.19f);
                if(up.y<.959f)continue;
                place(f,q,ground(q)-.008f*size,size,turn,clamp(tint,.014f,.957f),0,up);
            }
        };

        // The track kinks slightly south of Yadi. Use its own centreline,
        // keeping the stone coping and both rows of chain posts exposed.
        for(auto& t:paths()) {
            if(t.route!=1)continue;
            vec2 u=unit(t.b-t.a);
            float lo=dot(bridge-t.a,axis),rate=dot(u,axis);
            if(std::abs(rate)<.85f)continue;
            float a=(lo-149.f)/rate,b=(lo-21.f)/rate;
            if(a>b)std::swap(a,b);
            a=std::max(.0f,a);b=std::min(distance(t.b,t.a),b);
            for(float side:{-1.f,1.f}) {
                vec2 across=side*perp(u);
                Seed r(salt(t.a+across,9925483u));
                for(float i=a+.71f;i<b;i+=r(1.178f,3.119f)) {
                    vec2 q=t.a+i*u+across*(t.width*.5f+r(.544f,1.149f));
                    float stretch=r(.475f,1.775f),depth=r(.154f,.483f);
                    float height=r(.485f,.974f);
                    drift(Causeway,q,u,stretch,depth,height,int(11.7f*stretch)+3);
                    if(r()<.27f)florets(Causeway,q);
                    if(r()<.26f)twig(Causeway,q+across*.413f,yaw(u)+r(-.55f,.53f));
                }
            }
        }
        // Yadi's south landing opens onto two bays of grass. Broken bands
        // leave a view of the water and enough room for the bridge wings.
        for(float side:{-1.f,1.f}) {
            vec2 across=side*perp(axis);
            Seed r(side<0?711607u:33325u);
            for(int j=0;j<8;++j) {
                float offset=r(3.69f,7.93f);
                vec2 q=bridge-(12.315f+j*1.327f+r(-.589f,.524f))*axis+offset*across;
                vec2 u=unit(across+r(-.78f,.63f)*axis);
                float span=r(.873f,1.895f),height=r(.747f,1.292f);
                drift(Causeway,q,u,span,.448f,height,19);
                if(j%3)florets(Causeway,q+u*.206f);
                if(j%3==1)hummock(Causeway,q,{.336f,.151f},yaw(u),false);
            }
        }
        // T05. The west side has fine grass close to the path. On the
        // opposite side low tufts tuck behind the existing stone edging.
        for(float side:{-1.f,1.f}) {
            vec2 across=side*perp(walk);
            Seed r(side<0?149113u:993161u);
            for(float x=1.f;x<48.1f;x+=r(.977f,2.241f)) {
                vec2 q=start+x*walk+across*(side<0?r(2.448f,2.921f):r(2.927f,3.423f));
                float reach=r(.576f,1.516f),depth=r(.213f,.576f);
                drift(WillowWalk,q,walk,reach,depth,r(.723f,1.106f),side<0?18:11);
                if(r()<.238f)florets(WillowWalk,q);
                if(r()<.411f)twig(WillowWalk,q+across*.441f,r(0,tau));
            }
        }
        for(float side:{-1.f,1.f}) {
            Seed r(side<0?87413u:139111u);
            for(int i=0;i<22;++i) {
                float u=r(5.131f,10.93f),v=r(-28.81f,-23.79f);
                vec2 p=hall+side*u*east+v*south;
                float reach=r(.516f,1.18f),height=r(.714f,1.239f);
                drift(Gate,p,east,reach,.373f,height,15);
                if(i%4==0)florets(Gate,p);
            }
        }

        // The shade, moss and leaf piles follow the actual trunks. Restrict
        // the survey to the two roadside rows and the entrance court.
        for(Form f:{Peach,Streamer,Willow,Forecourt,Camphor,Avenue,Yellow,Elder}) {
            for(auto& tree:groups[f].instances) {
                vec2 p(tree.posScale.x,tree.posScale.z);
                Site s;
                if(p.x< -980.f && p.y> -142.f && p.y<2.f) {
                    vec2 d=p-bridge;
                    if(dot(d,axis)>-10.1f||dot(d,axis)<-151.f||std::abs(dot(d,perp(axis)))>9.66f)continue;
                    s=Causeway;
                } else if(p.x>528.f&&p.x<590.f&&p.y>322.f&&p.y<391.f) {
                    vec2 d=p-start;
                    if(dot(d,walk)<-.23f||dot(d,walk)>47.8f||std::abs(dot(d,perp(walk)))>7.02f)continue;
                    s=WillowWalk;
                } else if(std::abs(dot(p-hall,east))<13.f && std::abs(dot(p-hall,south)+29.f)<7.1f)s=Gate;
                else continue;
                if(!clear(s,p,.163f))continue;
                Seed r(salt(p,11372307u));
                float radius=shapeOf(f).trunk*tree.posScale.w;
                float angle=r(0,tau),span=radius*1.544f+r(.347f,.678f);
                hummock(s,p,{span,span*.84f},angle,true);
                int count=s==Causeway?3:2;
                for(int j=0;j<count;++j) {
                    vec2 d=spin(angle+j*phyllo);
                    vec2 q=p+d*(radius*1.31f+r(.113f,.348f));
                    float reach=r(.327f,.788f),size=r(.651f,1.189f);
                    drift(s,q,perp(d),reach,.218f,size,s==Causeway?8:5);
                    float minor=r(.081f,.214f);
                    hummock(s,q,{1.713f*minor,minor},yaw(d)+1.1f,false);
                    if(!j) {
                        float scale=r(.493f,.919f);
                        if(clear(s,q,.742f*scale))under(Litter,q,scale,angle);
                    }
                }
            }
        }
        for(auto& a:beds)world.add(std::move(a.mesh),0,43.f,false);
    }
