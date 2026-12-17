// Jingci's relief is cut along the sloping stone, with the dragon's head at
// the upper landing. The shallow ridges share the walk surface orientation.
void cloudDragon(Site& h,Frame f){
    const Paint bed(0x76736a),shadow(0x565550),silvery(0xa7a59b),shine(0xb6b4a7),aged(0x8f8e86);
    const float grade=(6.536f-5.437f)/4.534f;
    const vec3 N=glm::normalize(up-at(f.v)*grade),X=at(f.u),Z=glm::normalize(at(f.v)+up*grade);
    auto panel=[&](vec2 p,float height){return f(p.x,5.437f+grade*p.y,-15.151f+p.y)+height*N;};
    for(float k:{-1.f,1.f}){
        plank(h.m,panel({.788f*k,.08f},.045f),panel({.788f*k,4.42f},.045f),.029f,.033f,shadow,31);
        plank(h.m,panel({.831f*k,.067f},.051f),panel({.831f*k,4.443f},.051f),.048f,.038f,silvery,31);
    }
    plank(h.m,panel({0,.079f},.027f),panel({0,4.439f},.027f),1.579f,.074f,bed,31);
    // Semicircular relief sections are embedded into the slab along their
    // lower edges. Darker sloping flanks accent the eye-level grazing light.
    auto carving=[&](Mesh& mesh,auto path,int n,float width,float taper,float lift,Paint paint){
        auto base=std::uint32_t(mesh.vertices.size());
        for(int i=0;i<=n;i++){
            float t=float(i)/n;
            vec2 p=path(t),d=glm::normalize(turn(path(t+.002f)-path(t-.002f)));
            float r=width*glm::mix(1.f,taper,t);
            for(int k=0;k<4;k++){
                float s=pi*k/3;
                vec2 q=p+d*(r*cosf(s));
                vec3 normal=N*sinf(s)+(X*d.x+Z*d.y)*cosf(s);
                vec3 vertex=panel(q,lift+.55f*r*sinf(s));
                auto color=paint.c*(.735f+.28f*sinf(s));
                mesh.vertices.push_back({vertex,normal,q,color,paint.k,paint.t});
                if(i>0&&k>0){
                    auto j=base+4*(i-1)+k-1;
                    mesh.indices.insert(mesh.indices.end(),{j,j+1,j+5,j,j+5,j+4});
                }
            }
        }
    };
    auto cloud=[&](vec2 c,float r,float t0,float sign,float rise=.061f){
        carving(h.d,[&](float t){
            return c+unit(t0+t*sign*7.963f)*r*(1-.895f*t);
        },11,r*.263f,.443f,rise,aged);
    };
    // Short linked billows of different scales fill the ground. Stagger
    // the two scrolls on each mass with a small rising stem between them.
    for(int j=0;j<9;j++)for(int i=0;i<3;i++){
        int seed=i*64+j;
        float side=(i+j)%2?1.f:-1.f;
        vec2 c((i-1)*.451f+.123f*(noise(seed)-.5f),
               .474f+.427f*j+.193f*(noise(seed+353)-.5f));
        float radius=.104f+.077f*noise(2971+seed);
        vec2 a=c-vec2(.071f*side,.046f),b=c+vec2(.114f*side,.082f);
        cloud(a,radius,.571f,side);
        cloud(b,.603f*radius,.33f,-side);
        carving(h.d,[&](float t){
            return glm::mix(a,b,t)+vec2(.031f*side,.11f)*sinf(4.118f*t);
        },5,.023f,.292f,.067f,aged);
    }
    for(float sign:{-1.f,1.f}){
        // Rising waves at the foot of the slab.
        for(int i=0;i<5;i++){
            carving(h.d,[&](float t){return vec2(sign*.758f*t,.123f+.026f*i+.089f*sq(t));},
                    9,.024f,.417f,.069f,silvery);
        }
        // Horns grow outward from behind the forehead and bifurcate.
        carving(h.d,[&](float t){return vec2(sign*(.092f+.518f*t),3.966f+.317f*t+.04f*sinf(t*pi));},
                11,.067f,.19f,.087f,shine);
        for(int i=0;i<2;i++)
            carving(h.d,[&](float t){return vec2(sign*(.264f+.153f*i+.036f*t),4.086f+.086f*i+.177f*t);},
                    4,.042f,.16f,.083f,silvery);
        for(int j=0;j<3;j++){
            carving(h.d,[&](float t){
                return vec2(sign*(.076f+.517f*t),3.873f-.098f*j+.132f*sinf(t*5.183f));
            },16,.04f,.093f,.097f,silvery);
        }
        cloud({.528f*sign,3.703f},.148f,1.374f,sign,.088f);
    }
    auto spine=[](float t){
        return vec2(.013f+.382f*sinf(13.22f*t)+.137f*sinf(7.28f*t),
                    3.738f-3.087f*t+.094f*sinf(18.35f*t));
    };
    carving(h.d,spine,68,.153f,.176f,.077f,aged);
    // Two rows of staggered scales wrap across the back. A serrated dorsal
    // fin follows the outer edge rather than the centreline of the carving.
    for(int i=1;i<41;i++){
        float t=i/42.f,scale=1-.814f*t;
        vec2 n=glm::normalize(turn(spine(t+.003f)-spine(t-.003f)));
        for(float k:{-1.f,1.f}){
            carving(h.f,[&](float v){
                float x=2*v-1;
                return spine(t-.008f*sq(x)+.004f*k)+.061f*scale*(x+k)*n;
            },4,.014f*scale,.816f,.077f+.068f*scale,silvery);
        }
        auto p=panel(spine(t)+n*(.079f*scale),.09f+.049f*scale);
        auto q=panel(spine(t+.018f)+n*(.082f*scale),.082f+.034f*scale);
        auto tail=panel(spine(t+.022f)+n*(.178f*scale),.075f);
        tri(h.f,p,q,tail,shine);
        tri(h.f,p,tail,p-.042f*N,aged);
    }
    // Limbs emerge at the shoulder and rear hips. Hooked claws and a second
    // sweeping line at the elbow point back towards the pearl.
    for(int j=0;j<4;j++){
        const float stations[]={.104f,.274f,.579f,.818f};
        float t=stations[j],k=j%2?-1.f:1.f;
        vec2 p=spine(t),q(.553f*k,p.y-(j<2?.396f:.328f));
        auto leg=[&](float u){
            return glm::mix(p,q,u)+vec2(-.178f*k,.081f)*sinf(1.67f*pi*u)*(1-u);
        };
        carving(h.d,leg,10,.081f,.523f,.09f,silvery);
        carving(h.f,[&](float u){return leg(u*.84f)+vec2(.042f*k,.083f*u);},
                7,.03f,.12f,.098f,shine);
        for(int i=-1;i<=1;i++){
            carving(h.d,[&](float v){
                return q+vec2(k*(.152f*i*v-.082f*sinf(v*4.43f)),-.144f*sinf(v*2.16f));
            },6,.036f,.16f,.078f,shine);
        }
    }
    // A swept fan catches the last turn of the tail.
    for(int i=-2;i<=2;i++)
        carving(h.d,[&](float t){
            return spine(.976f)+vec2(.224f*t+.085f*i*t-.107f*sinf(5.32f*t),-.342f*t);
        },8,.026f,.127f,.084f,silvery);
    auto bead=[&](vec2 v,float r,float base,float ht,Paint paint){
        vec3 p=panel(v,base);
        tube(h.d,p,p+N*ht,r,.769f*r,10,paint,2);
    };
    bead({0,3.901f},.209f,.071f,.084f,aged);
    for(float k:{-1.f,1.f}){
        bead({k*.088f,3.947f},.061f,.137f,.059f,shine);
        bead({k*.088f,3.947f},.027f,.194f,.013f,shadow);
        carving(h.d,[&](float v){return vec2(k*(.017f+.204f*v),3.968f+.16f*v);},
                6,.048f,.337f,.154f,shine);
        carving(h.d,[&](float v){return vec2(k*(.014f+.151f*v),3.785f+.087f*sq(v));},
                6,.034f,.414f,.148f,silvery);
        carving(h.d,[&](float v){return vec2(k*(.027f+.153f*v),3.611f+.183f*sq(v));},
                6,.051f,.49f,.107f,aged);
        for(int j=0;j<3;j++){
            carving(h.d,[&](float v){return vec2(k*(.058f+.159f*v+.061f*j),
                    3.728f+.182f*v-.374f*v*v);},7,.033f,.166f,.119f,silvery);
        }
    }
    bead({0,3.801f},.109f,.157f,.031f,silvery);
    for(float k:{-1.f,1.f})bead({k*.046f,3.772f},.019f,.182f,.011f,shadow);
    vec2 pearl(-.062f,3.126f);
    bead(pearl,.123f,.072f,.048f,silvery);
    bead(pearl,.097f,.119f,.024f,shine);
    for(float k:{-1.f,1.f}){
        carving(h.d,[&](float t){
            return pearl+vec2(k*(.173f-.132f*sq(t)),.162f*t+.123f*sinf(2.65f*t));
        },7,.029f,.19f,.073f,aged);
    }
}

void flankRail(Site& h,Frame f,float side){
    const Paint block(0x88847d),post(0x888276),lip(0xa8a194);
    auto point=[&](float t,float y){
        return f(4.224f*side,5.437f+1.099f*t+y,-15.151f+4.534f*t);
    };
    auto rail=[&](float level,float width,float depth,Paint finish){
        plank(h.m,point(.198f,level),point(.981f,level),width,depth,finish);
    };
    rail(.572f,.139f,.116f,post);
    rail(.631f,.145f,.046f,lip);
    rail(.173f,.183f,.127f,block);
    for(float t:{.224f,.978f}){
        vec3 p=point(t,0);
        auto ff=Frame(xz(p),f.u);
        box(h.m,ff,p.y+.363f,.224f,.779f,.231f,post);
        for(int i=0;i<3;i++)
            box(h.d,ff,p.y+.717f+i*.071f,.265f,.053f,.278f,i==1?lip:block);
        box(h.d,ff,p.y+.894f,.211f,.053f,.223f,post);
    }
    // Longitudinal raked panels between the square balusters.
    for(int i=0;i<4;i++){
        float t=.224f+.1885f*(i+.5f);
        auto p=point(t,.398f);
        auto ff=Frame(xz(p),f.u);
        box(h.d,ff,p.y,.093f,.357f,.119f,block);
        for(float k:{-1.f,1.f}){
            auto q=point(t+.066f*k,.51f);
            beam(h.d,p-up*.078f,q,.093f,.068f,post);
        }
    }
    // The lower scroll turns down to a drum at the last step.
    auto center=point(.145f,.296f);
    auto axis=side*at(f.u);
    tube(h.m,center-axis*.12f,center+axis*.12f,.228f,.229f,14,block,3);
    for(float s:{-1.f,1.f}){
        auto v=center+axis*(.117f*s);
        tube(h.d,v,v+axis*(.029f*s),.183f,.16f,14,lip,2);
        tube(h.d,v+axis*(.029f*s),v+axis*(.045f*s),.123f,.117f,14,post,2);
    }
    h.wall(xz(point(.136f,0)),xz(point(.993f,0)),.105f,5.437f,7.408f);
}

// A flower boss in cast bronze, on each of the two open gates.
void lotusBoss(Site& h,Frame f,float y,float r){
    const Paint bronze(0x815e42,Bronze),light(0xba895c,Bronze),recess(0x674932,Bronze);
    auto p=f(0,y,0);
    auto normal=at(f.v);
    tube(h.m,p,p+.083f*normal,r,r,20,bronze,3);
    tube(h.d,p+.082f*normal,p+.096f*normal,.938f*r,.898f*r,20,recess,2);
    auto point=[&](float theta,float radius,float depth){
        return p+r*radius*(at(f.u)*cosf(theta)+up*sinf(theta))+normal*depth;
    };
    for(int k=0;k<8;k++){
        float theta=tau*k/8;
        vec3 tip=point(theta,.859f,.132f),root=point(theta,.061f,.136f);
        for(float side:{-1.f,1.f}){
            vec3 a=point(theta+.247f*side,.386f,.105f);
            vec3 b=point(theta+.321f*side,.683f,.109f);
            vec3 ridge=point(theta,.568f,.16f);
            tri(h.d,root,a,ridge,light);
            tri(h.d,ridge,a,b,bronze);
            tri(h.d,ridge,b,tip,light);
            tri(h.d,tip,b,point(theta,.852f,.089f),bronze);
            tri(h.d,root,point(theta,.142f,.094f),a,bronze);
        }
        tube(h.f,point(theta,.966f,.076f),point(theta,.966f,.094f),.011f,.008f,6,light,2);
    }
    tube(h.d,p+.097f*normal,p+.164f*normal,.214f*r,.167f*r,12,light,2);
}
