// North-shore park seat. The section is surveyed in local (lakeward, up)
// coordinates so the cast sides, timber and snow share the same profile.
void beishanSeat(Site& h,Frame a,float y,bool foreground=false){
    const Paint iron(0x232525,Bronze),wood(0x74392a,Timber,221),rail(0x843629,Lacquer,221);
    constexpr float half=.832f;
    auto slat=[&](vec2 p,vec2 q,float thick,Paint material){
        const vec2 dir=glm::normalize(q-p),n=turn(dir);
        float e=std::min(.0065f,.25f*thick),r=.5f*thick;
        vec2 ring[]={p+n*(r-e),p+dir*e+n*r,q-dir*e+n*r,q+n*(r-e),
                     q-n*(r-e),q-dir*e-n*r,p+dir*e-n*r,p-n*(r-e)};
        auto pt=[&](int i,float side){return a(side*half,y+ring[i].y,ring[i].x);};
        for(int i=0;i<8;i++){
            int j=(i+1)%8;
            face(h.m,pt(i,-1),pt(j,-1),pt(j,1),pt(i,1),material.shade(i==5?.7f:1.f));
            if(i>0&&i<7)for(float k:{-1.f,1.f})
                tri(h.m,pt(0,k),pt(k<0?i:j,k),pt(k<0?j:i,k),material.shade(.82f));
        }
    };
    const vec2 pan[]={{-.174f,.398f},{-.093f,.392f},{-.009f,.394f},
                      {.076f,.402f},{.159f,.416f},{.234f,.419f},{.256f,.387f}};
    const vec2 back[]={{-.184f,.413f},{-.186f,.506f},{-.199f,.596f},
                       {-.219f,.686f},{-.253f,.771f}};
    for(int i=0;i<6;i++){
        vec2 p=pan[i],q=pan[i+1];
        auto inset=glm::normalize(q-p)*(i==5?.0007f:.0027f);
        slat(p+inset,q-inset,.034f,wood.shade(.96f+.082f*noise(i)));
    }
    for(int i=0;i<4;i++){
        vec2 p=back[i],q=back[i+1];
        auto inset=glm::normalize(q-p)*.0027f;
        slat(p+inset,q-inset,.029f,wood.shade(.81f+.107f*noise(i+6)));
    }
    for(float k:{-1.f,1.f}){
        auto f=a.move(k*(half-.073f),0);
        // A swept cast section keeps the curved supports continuous at the elbows.
        auto casting=[&](Mesh& mesh,float w,float r,Paint paint,std::initializer_list<vec2> path){
            constexpr int n=6;
            vec3 last[n];
            for(auto t=path.begin();t!=path.end();++t){
                auto b=t==path.begin()?*t:*(t-1),c=t+1==path.end()?*t:*(t+1);
                auto normal=turn(glm::normalize(c-b));
                vec3 curr[n];
                for(int j=0;j<n;j++){
                    vec2 uv=unit(j*tau/n);
                    auto p=*t+normal*(r*uv.y);
                    curr[j]=f(uv.x*w,y+p.y,p.x);
                }
                for(int j=0;j<n;j++){
                    int u=(j+1)%n;
                    if(t!=path.begin())face(mesh,last[j],last[u],curr[u],curr[j],paint);
                    if(j>0&&j<n-1){
                        if(t==path.begin())tri(mesh,curr[0],curr[u],curr[j],paint);
                        if(t+1==path.end())tri(mesh,curr[0],curr[j],curr[u],paint);
                    }
                }
                std::copy_n(curr,n,last);
            }
        };
        casting(h.m,.029f,.025f,iron,{{-.282f,.752f},{-.25f,.689f},{-.224f,.594f},
            {-.214f,.503f},{-.212f,.398f},{-.198f,.366f},{-.166f,.352f},
            {-.089f,.347f},{.006f,.351f},{.147f,.372f},{.232f,.378f}});
        for(float side:{-1.f,1.f}){
            casting(h.m,.028f,.026f,iron,{{side*.219f,.015f},{side*.211f,.102f},
                {side*.192f,.207f},{side*.162f,.293f},{side*.124f,.356f}});
            drum(h.d,f(0,.219f*side),y-.005f,y+.027f,.042f,.033f,8,iron,2);
            if(foreground){
                casting(h.d,.013f,.012f,iron,{{side*.177f,.25f},{side*.139f,.272f},
                    {side*.105f,.295f},{side*.086f,.291f},{side*.08f,.277f},
                    {side*.091f,.269f},{side*.103f,.274f}});
                tube(h.d,f(k*.02f,y+.328f,.143f*side),f(k*.037f,y+.328f,.143f*side),
                     .017f,.012f,8,bronze,2);
            }
        }
        casting(h.m,.021f,.019f,iron,{{-.224f,.562f},{-.128f,.603f},{-.023f,.626f},
            {.08f,.629f},{.149f,.609f},{.181f,.583f},{.188f,.552f},
            {.175f,.523f},{.15f,.508f},{.131f,.513f}});
        casting(h.m,.037f,.023f,rail,{{-.207f,.588f},{-.135f,.616f},{-.03f,.641f},
            {.051f,.645f},{.116f,.634f},{.169f,.611f},{.189f,.585f}});
        if(foreground){
            for(int i=0;i<4;i++){
                auto p=.5f*(back[i]+back[i+1]);
                tube(h.d,f(0,y+p.y,p.x-.011f),f(0,y+p.y,p.x-.059f),.009f,.009f,7,iron,2);
                tube(h.d,f(0,y+p.y,p.x+.012f),f(0,y+p.y,p.x+.018f),.011f,.008f,7,bronze,2);
            }
        }
    }
    // Four closed patches accumulate on the wooden profile. Each vertex
    // carries its offset from the bare seat in the unused albedo attribute.
    // Their bases recede into the slats as the ground reservoir drains.
    if(foreground){
        auto pad=[&](Frame base,float len,float radius,float roll,int divisions,auto rest){
            auto& mesh=h.d;
            constexpr int count=18;
            std::uint32_t last=0;
            for(int i=0;i<=divisions;++i){
                float u=2.f*i/divisions-1.f;
                float hem=.27f+.73f*std::sqrt(glm::clamp((1.f-std::abs(u))*len/roll,0.f,1.f));
                auto start=std::uint32_t(mesh.vertices.size());
                for(int j=0;j<count;++j){
                    float theta=tau*j/count;
                    float across=std::cos(theta),above=std::sin(theta);
                    float width=radius*across*hem;
                    float x=u*len;
                    float drift=.916f+.072f*std::sin(26.f*x+width*6.f)+.035f*std::cos(width*48.f+7.f*x);
                    // Vertical and horizontal roundovers are deliberately
                    // different: the wide seat has a gently domed top.
                    float crown=std::copysign(std::pow(std::abs(above),.66f),above);
                    float lip=crown*roll*hem*(crown<0?.346f:drift);
                    float height=rest(x,width);
                    auto outer=base(x,y+height+lip,width);
                    auto dry=base(x*.976f,y+height-.014f,width*.764f);
                    vec3 normal=at(base.v*(across/radius)+base.u*(u*(1-hem)/roll),above/roll);
                    auto color=vec3(.5f)+(outer-dry)*4.f;
                    mesh.vertices.push_back({outer,glm::normalize(normal),{x,width},color,float(Snowdrift),0});
                }
                for(int j=0;j<count;++j){
                    int k=(j+1)%count;
                    if(i)mesh.indices.insert(mesh.indices.end(),
                        {last+j,start+j,last+k,last+k,start+j,start+k});
                }
                if(i==0||i==divisions)for(int j=1;j<count-1;j++){
                    unsigned a0=start+j,b0=a0+1;
                    if(!i)std::swap(a0,b0);
                    mesh.indices.insert(mesh.indices.end(),{start,a0,b0});
                }
                last=start;
            }
        };
        pad(a.move(0,.026f),.848f,.231f,.097f,36,
            [](float,float s){return .414f+.052f*s+.33f*s*s;});
        pad(a.move(0,-.252f),.849f,.053f,.084f,42,
            [](float,float z){return .765f-.051f*z;});
        for(float k:{-1.f,1.f}){
            pad(a.move((half-.073f)*k,-.012f).rotate(pi*.5f),.204f,.041f,.057f,14,
                [](float s,float){
                    float t=s-.036f;
                    return .662f-1.28f*t*t;
                });
        }
    }
    h.wall(a(-half+.046f,0),a(half-.046f,0),.237f,y,y+.779f);
}
