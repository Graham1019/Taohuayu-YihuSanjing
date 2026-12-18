// Colour and silhouette of an excursion coach seen beyond the parapet in
// _K1A1526. A fictional livery and saloon, no recorded line or manufacturer.
// X points to the driver, Y is normal to the sloping road, Z is starboard.
// One rigid pose carries the tyres, seats, body, roof and window envelope.
struct LakesideCoach : SkiffTool {
    const vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
    const vec3 ink{.084f,.097f,.116f},rubber{.133f,.144f,.146f},felt{.128f,.211f,.232f};
    const vec3 green{.073f,.667f,.524f},teal{.051f,.434f,.397f},red{.935f,.291f,.192f};
    const vec3 cream{1,.942f,.801f},steel{.574f,.618f,.627f},gilt{.951f,.682f,.314f};
    const vec3 seat{.116f,.326f,.462f},wine{.564f,.173f,.16f};
    bool fine;
    explicit LakesideCoach(bool detail):fine(detail){kind=Coach;}
    vec3 panel(float x)const{return x>0?green:red;}
    void block(vec3 p,vec3 whd,vec3 c){
        box(p,X*whd.x*.5f,Y*whd.y*.5f,Z*whd.z*.5f,c);
    }
    static constexpr float axle=2.276f;
    void tyre(float side,float x){
        int n=fine?40:16;
        vec3 o(x,.411f,.99f*side);
        auto z=Z*side;
        auto ring=[&](float a,float r){return r*(std::sin(a)*X-std::cos(a)*Y);};
        cloth({{o-z*.119f,X*.281f,Y*.281f,rubber*.71f},{o-z*.117f,X*.372f,Y*.372f,rubber*.914f},
               {o-z*.092f,X*.411f,Y*.411f,ink},{o+z*.092f,X*.411f,Y*.411f,ink},
               {o+z*.117f,X*.371f,Y*.371f,rubber},{o+z*.121f,X*.286f,Y*.286f,rubber*.85f},
               {o+z*.107f,X*.253f,Y*.253f,ink}},n);
        rod(o+z*.095f,o+z*.113f,.252f,.255f,steel*.596f,n);
        rod(o+z*.113f,o+z*.129f,.244f,.226f,steel,n);
        rod(o+z*.129f,o+z*.151f,.114f,.102f,steel*1.316f,n/2);
        if(!fine)return;
        for(int i=0;i<10;++i){
            auto v=o+z*.128f+ring(i*tau/10,.17f);
            rod(v,v+.002f*z,.036f,.033f,ink,9);
            auto p=o+z*.156f+ring((i+.5f)*tau/10,.086f);
            rod(p-.027f*z,p,.014f,.013f,steel*.776f,6);
        }
        for(float r:{.323f,.341f,.227f}){
            cord(n,.003f,r<.25f?steel*1.34f:rubber*.776f,[&](float t){
                return o+z*(r<.25f?.128f:.12f)+ring(t*tau,r);
            },4);
        }
        for(int i=0;i<n;++i){
            auto p=o+ring((i+.5f)*tau/n,.411f);
            // Keep every tread clear of the exact tangent at bottom centre.
            if(p.y<.086f)continue;
            vec3 a=ring((i+.56f)*tau/n,1);
            box(p,a*.005f,cross(a,Z)*.004f,z*.094f,rubber*.75f);
        }
    }
    void chassis(){
        block({0,.444f,0},{7.991f,.331f,1.573f},ink);
        block({0,.929f,0},{8.061f,.12f,2.299f},felt*.668f);
        for(float x:{-axle,axle}){
            rod({x,.411f,-1.058f},{x,.411f,1.058f},.118f,.118f,ink,10);
            for(float s:{-1.f,1.f}){
                tyre(s,x);
                float z=s*1.127f;
                int n=fine?21:10;
                auto arch=[&](float t,float r){
                    float a=mix(0.f,3.14159f,t);
                    return vec3(x+r*std::cos(a),.411f+r*std::sin(a),z);
                };
                for(int i=0;i<n;++i){
                    auto a=arch(float(i)/n,.49f),b=arch(float(i+1)/n,.49f);
                    auto high=[&](vec3 p){return vec3(p.x,.983f,z);};
                    auto rim=vec3(0,0,.036f*s);
                    face(a+rim,b+rim,high(b)+rim,high(a)+rim,panel(x));
                    face(a-rim,b-rim,b+rim,a+rim,ink);
                }
                cord(n,.035f,rubber,[&](float t){return arch(t,.49f)+s*.038f*Z;},fine?7:4);
                for(float direction:{-1.f,1.f})
                    block({x+.545f*direction,.65f,z},{.11f,.69f,.079f},panel(x));
            }
        }
        // Real wheel wells, with a floor above them and recessed treads.
        for(float s:{-1.f,1.f}){
            float z=1.127f*s;
            for(float span:{-1.f,1.f}){
                vec3 dye=panel(span);
                block({span*.873f,.65f,z},{1.746f,.686f,.078f},dye);
                block({span*3.418f,.65f,z},{1.224f,.686f,.078f},dye);
                block({span*2.019f,1.118f,z},{4.038f,.284f,.078f},dye);
                for(float u:{.871f,3.418f})
                    block({span*u,.328f,1.172f*s},{u<1?1.721f:1.19f,.073f,.019f},ink);
            }
        }
    }
    void shell(){
        // Soft roof corners, a separate air-conditioning pod, two fan wells.
        for(float s:{-1.f,1.f}){
            vec3 dye=panel(s);
            block({s*2.017f,2.614f,0},{4.034f,.301f,2.341f},dye);
            block({s*2.013f,2.779f,0},{4.026f,.054f,2.274f},cream);
            block({s*2.018f,2.838f,0},{4.036f,.078f,2.102f},dye);
            for(float j:{-1.f,1.f}){
                auto a=vec3(s*.001f,2.772f,j*1.067f);
                rod(a,a+s*4.f*X,.105f,.105f,dye,fine?12:7);
            }
            // Rounded quarter pillars. The four panes meet behind these.
            for(float end:{-1.f,1.f}){
                vec3 p(4.015f*end,0,1.015f*s);
                rod(p+.31f*Y,p+2.718f*Y,.15f,.15f,panel(end),fine?20:8);
                rod(p+2.717f*Y,p+2.858f*Y,.15f,.043f,panel(end),fine?20:8);
                rod(p+.44f*Y,p+.551f*Y,.154f,.154f,ink,10);
                block({end*4.007f,1.57f,1.104f*s},{.167f,2.303f,.138f},panel(end));
                block({end*4.114f,1.57f,.987f*s},{.107f,2.341f,.115f},ink);
            }
            for(float x:{-3.684f,-2.463f,-1.146f,.27f,1.523f,2.806f,3.926f}){
                block({x,1.861f,1.143f*s},{.069f,1.225f,.059f},ink);
                block({x,2.681f,1.174f*s},{.011f,.152f,.009f},panel(x)*.54f);
            }
            for(float h:{1.284f,2.462f})
                block({0,h,s*1.149f},{7.953f,.079f,.056f},ink);
            block({-3.864f,1.873f,s*1.126f},{.398f,1.19f,.09f},red);
            block({-2.601f,1.45f,s*1.141f},{2.155f,.295f,.051f},ink);
            block({-2.601f,1.423f,s*1.171f},{2.155f,.233f,.012f},red);
            block({0,2.721f,s*1.17f},{7.998f,.027f,.014f},cream);
            if(fine){
                for(float x:{-3.624f,-2.937f,-1.313f,1.856f,2.447f}){
                    block({x,2.231f,s*1.14f},{.018f,.46f,.038f},ink);
                }
                for(float x:{-3.328f,2.211f}){
                    block({x,2.046f,s*1.142f},{x<0?.69f:1.305f,.031f,.032f},ink);
                }
                block({-3.426f,.772f,1.168f*s},{1.092f,.521f,.014f},wine);
                for(int i=0;i<9;++i)
                    block({-3.426f,.559f+.052f*i,1.18f*s},{1.064f,.027f,.04f},red);
                for(float x:{-3.701f,-1.502f,1.515f,3.863f})
                    block({x,.445f,1.181f*s},{.101f,.036f,.01f},gilt);
            }
        }
        // Starboard plug doors. Step glass and frames are individually inset.
        for(float x:{3.378f,-.453f}){
            float w=x>0?1.152f:1.312f;
            block({x,.771f,1.177f},{w,.937f,.017f},ink);
            for(float s:{-1.f,1.f}){
                block({x+s*w*.25f,.74f,1.192f},{w*.43f,.738f,.013f},felt);
                block({x+s*w*.5f,1.85f,1.16f},{.053f,1.232f,.077f},ink);
                block({x+s*w*.433f,1.041f,1.20f},{.04f,.148f,.022f},steel*.573f);
            }
            block({x,1.86f,1.159f},{.049f,1.222f,.071f},ink);
        }
        for(float x:{-1.091f,.216f,2.806f,3.948f})
            block({x,1.861f,1.123f},{.041f,1.24f,.04f},steel*.489f);
        block({1.083f,2.956f,0},{2.817f,.169f,1.822f},cream*.936f);
        block({1.083f,3.041f,0},{2.681f,.073f,1.679f},cream);
        block({-3.126f,2.903f,0},{.78f,.092f,.819f},cream*.913f);
        if(!fine)return;
        block({-3.126f,2.948f,0},{.681f,.038f,.726f},felt);
        for(float x:{.472f,1.715f}){
            rod({x,3.078f,0},{x,3.087f,0},.509f,.51f,steel,22);
            rod({x,3.087f,0},{x,3.089f,0},.484f,.483f,ink,22);
            rod({x,3.09f,0},{x,3.138f,0},.084f,.081f,steel,10);
            for(int j=0;j<16;++j){
                vec3 a(std::cos(tau*j/16),0,std::sin(tau*j/16));
                rod({x,3.113f,0},vec3(x,3.089f,0)+a*.493f,.009f,.008f,steel,5);
            }
            for(float r:{.189f,.31f,.41f})
                cord(22,.007f,steel,[&](float t){return vec3(x+r*std::sin(t*tau),3.108f, r*std::cos(t*tau));},4);
        }
    }
    void fascia(){
        for(float sign:{-1.f,1.f}){
            bool front=sign>0;
            vec3 dye=panel(sign);
            float height=front?.977f:1.803f;
            block({4.04f*sign,(height+.32f)*.5f,0},{.23f,height-.32f,2.012f},dye);
            block({4.121f*sign,2.595f,0},{.093f,.362f,2.027f},ink);
            block({4.059f*sign,2.768f,0},{.149f,.097f,2.037f},dye);
            block({4.143f*sign,height,0},{.05f,.084f,1.974f},ink);
            block({4.15f*sign,.426f,0},{.093f,.19f,2.074f},ink);
            block({4.151f*sign,.309f,0},{.125f,.088f,2.065f},dye);
            block({4.212f*sign,.496f,0},{.031f,.114f,.362f},teal);
            block({4.216f*sign,.51f,0},{.031f,.041f,.273f},cream*.821f);
            for(float s:{-1.f,1.f}){
                block({4.147f*sign,.694f,.832f*s},{.043f,.234f,.301f},ink);
                for(int i=0;i<2;++i){
                    kind=Lantern;
                    vec3 p(4.169f*sign,.691f,(.893f-.133f*i)*s);
                    rod(p,p+X*(sign*.033f),.062f,.056f,front?(i?cream:gilt):(i?gilt:red),fine?13:6);
                    kind=Coach;
                }
                if(!front){
                    block({-4.159f,1.377f,.921f*s},{.026f,.462f,.092f},wine);
                    block({-4.167f,1.463f,.922f*s},{.021f,.081f,.081f},gilt);
                }
            }
            if(!fine)continue;
            // Two small gilded peaks above a water line instead of a route logo.
            for(float s:{-1.f,1.f}){
                vec3 tip(sign*4.171f,2.67f,.078f*s);
                for(float z:{-.072f,.183f})
                    rod(tip,{tip.x,2.534f,z*s},.012f,.006f,gilt,5);
                for(float h:{2.514f,2.549f})
                    rod({tip.x,h,s*.192f},{tip.x,h,s*.276f},.006f,.009f,cream,5);
            }
            if(!front){
                for(int i=0;i<10;++i)
                    block({-4.159f,.773f+i*.06f,0},{.022f,.027f,1.274f},ink);
            }
        }
        for(float s:{-1.f,1.f}){
            vec3 attach(4.01f,2.483f,1.059f*s),joint(4.349f,2.387f,1.33f*s);
            rod(attach,joint,.046f,.036f,ink,7);
            rod(joint,joint-Y*.272f,.034f,.022f,ink,7);
            block(joint-Y*.352f,{.083f,.336f,.163f},ink);
            block(joint-Y*.352f-X*.041f,{.019f,.313f,.14f},steel);
        }
        if(!fine)return;
        for(float s:{-1.f,1.f}){
            part=s<0?11:12;
            vec3 pivot(4.189f,.986f,.45f*s+.112f);
            rod(pivot,pivot+vec3(0,.427f,-.393f),.018f,.011f,ink,6);
            rod(pivot+vec3(0,.141f,-.265f),pivot+vec3(0,.971f,-.571f),.015f,.01f,ink,5);
            part=0;
        }
    }
    void cabin(){
        for(float s:{-1.f,1.f}){
            block({0,2.421f,.433f*s},{7.529f,.041f,.067f},cream);
            rod({-3.481f,2.263f,.398f*s},{3.112f,2.263f,.398f*s},.016f,.016f,gilt,7);
            for(int i=0;i<8;++i){
                float x=-3.272f+.787f*i;
                // Leave the rear exit and an open space for pushchairs.
                if(s>0&&i>=3&&i<6)continue;
                block({x,1.161f,.708f*s},{.181f,.368f,.327f},rubber);
                block({x,1.364f,.708f*s},{.481f,.104f,.722f},seat*.66f);
                for(float j:{-1.f,1.f}){
                    float z=.708f*s+j*.193f;
                    block({x-.219f,1.614f,z},{.096f,.612f,.357f},seat*.79f);
                    block({x-.247f,1.867f,z},{.104f,.137f,.261f},teal);
                    if(!fine)continue;
                    block({x-.186f,1.676f,z},{.072f,.374f,.312f},seat);
                    rod({x-.211f,1.638f,z+.134f},{x+.155f,1.638f,z+.134f},.027f,.024f,rubber,6);
                }
                if(i%2)rod({x,1.022f,.385f*s},{x,2.466f,.385f*s},.021f,.021f,gilt,7);
                if(!fine)continue;
                vec3 top(x+.193f,2.263f,.398f*s),a=top-Y*.181f;
                rod(top,a,.011f,.011f,ink,5);
                cord(12,.013f,gilt,[&](float t){
                    return a+X*(.061f*std::sin(t*tau))+Y*(.058f*std::cos(t*tau)-.061f);
                },5);
            }
        }
        // A partition and grab rails, a ticket reader and a steering wheel.
        block({2.77f,1.489f,-.667f},{.085f,.974f,.881f},felt);
        block({3.229f,1.343f,-.623f},{.462f,.129f,.538f},ink);
        block({3.011f,1.613f,-.623f},{.107f,.743f,.523f},ink);
        block({3.832f,1.228f,-.523f},{.57f,.487f,.944f},ink);
        rod({3.448f,1.259f,.274f},{3.448f,2.448f,.274f},.027f,.027f,gilt,8);
        block({3.448f,1.586f,.327f},{.093f,.228f,.124f},ink);
        if(fine){
            block({3.448f,1.617f,.391f},{.072f,.117f,.004f},green);
            rod({3.773f,1.35f,-.61f},{3.601f,1.548f,-.61f},.037f,.028f,ink,8);
            cord(22,.016f,rubber,[&](float t){
                return vec3(3.601f,1.548f,-.61f)+vec3(.131f,.117f,0)*std::cos(t*tau)+Z*(.177f*std::sin(t*tau));
            },7);
        }
    }
    void livery(){
        // A paper boat below five folded lotus petals. The artwork is all
        // cut geometry. A white outline and thin shadow survive a long lens.
        float z=-1.189f;
        auto strip=[&](float left,float right,float y,float h,vec3 color){
            block({.5f*(left+right),y,z},{right-left,h,.006f},color);
        };
        for(int i=0;i<3;++i){
            float v=1.216f-.046f*i;
            strip(-3.71f+.19f*i,-1.13f-.17f*i,v,.015f,cream);
            strip(1.08f+.12f*i,3.79f-.26f*i,v,.015f,cream);
        }
        auto flat=[&](float x,float y,float h){return vec3(x,y,z-h);};
        face(flat(-1.51f,.644f,.004f),flat(-.927f,.439f,.004f),
             flat(.724f,.439f,.004f),flat(1.463f,.716f,.004f),cream);
        for(int i=-2;i<=2;++i){
            float a=.434f*i;
            vec3 tip(std::sin(a),std::cos(a),0),side(tip.y,-tip.x,0);
            float size=1.221f-.097f*std::abs(i);
            for(int j:{-1,1}){
                auto start=flat(.19f*i,.726f,.009f+.003f*(2-std::abs(i)));
                vec3 color=j<0?cream:mix(cream,gilt,.377f);
                int steps=fine?12:4;
                auto section=[&](int k){
                    float t=float(k)/steps;
                    vec3 p=start+tip*(size*t);
                    return std::make_pair(p,p+side*(j*.212f*std::sin(t*3.14159f)));
                };
                for(int k=0;k<steps;++k){
                    auto p=section(k),q=section(k+1);
                    vec3 a=p.first,b=q.first,c=q.second,d=p.second;
                    if(!k)std::swap(a,c);
                    auto tri=[&](vec3 l,vec3 m,vec3 n){
                        vec3 u=cross(m-l,n-l);
                        if(dot(u,u)<1.e-12f)return;
                        if(u.z>0)std::swap(m,n);
                        auto first=vertex(l,-Z,color);
                        vertex(m,-Z,color);vertex(n,-Z,color);
                        this->m.indices.insert(this->m.indices.end(),{first,first+1,first+2});
                    };
                    tri(a,b,c);tri(a,c,d);
                }
                // One shared rib along the seam of the two painted halves.
                if(fine&&j<0)rod(start+tip*.038f-.003f*Z,start+tip*size-.003f*Z,.012f,.003f,teal,6);
            }
        }
        if(!fine)return;
        for(int k=0;k<7;++k){
            float h=.5f+.063f*k;
            strip(-1.655f,-1.357f+k*.037f,h,.021f,gilt);
            strip(1.332f-.009f*k,1.646f,h,.019f,cream);
        }
    }
    Mesh body(){
        chassis();shell();fascia();cabin();livery();
        return std::move(m);
    }
    Mesh windows(){
        // Planes of a convex envelope. CCW winding viewed from outside
        // allows the two passes to do back before front without a sort.
        kind=Glazing;
        vec3 dark(.106f,.182f,.214f);
        for(float s:{-1.f,1.f}){
            vec3 p(0,1.871f,1.127f*s),x=X*(3.955f*s),y=.594f*Y;
            face(p-x-y,p+x-y,p+x+y,p-x+y,dark);
            float h=s>0?.975f:1.78f;
            vec3 z=Z*(.986f*s),q(4.139f*s,h,0),j=(2.451f-h)*Y;
            face(q-z,q-z+j,q+z+j,q+z,dark);
        }
        return std::move(m);
    }
};
