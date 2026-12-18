// At the two oblique T-junctions, cut the tiles, rafters and gable against
// the side of the central bay. Their ends are housed in the timber header.
void attachImprintRoof(Mesh& dst,const Mesh& src,Frame hall,float side){
    auto distance=[&](const Vertex& v){return glm::dot(xz(v.p)-hall.p,hall.u)*side-6.56f;};
    constexpr std::uint32_t unused=~0u;
    std::vector<std::uint32_t> map(src.vertices.size(),unused);
    for(std::size_t i=0;i<src.indices.size();i+=3){
        // A thin sliver may vanish at float precision near the mitre. Keep
        // its vertices local until the triangle passes the area test.
        Vertex polygon[4];
        std::uint32_t indexOf[4]={unused,unused,unused,unused};
        std::uint32_t clipped[4]={unused,unused,unused,unused};
        auto emit=[&](int j){
            auto& id=indexOf[j]==unused?clipped[j]:map[indexOf[j]];
            if(id==unused){
                id=std::uint32_t(dst.vertices.size());
                dst.vertices.push_back(polygon[j]);
            }
            return id;
        };
        int count=0;
        for(int j=0;j<3;j++){
            auto index=src.indices[i+j];
            const auto& a=src.vertices[index];
            const auto& b=src.vertices[src.indices[i+(j+1)%3]];
            float d=distance(a),e=distance(b);
            if(d>=0){
                indexOf[count]=index;
                polygon[count++]=a;
            }
            if((d<0&&e>0)||(d>0&&e<0)){
                float t=d/(d-e);
                polygon[count++]={glm::mix(a.p,b.p,t),glm::normalize(glm::mix(a.n,b.n,t)),
                                      glm::mix(a.uv,b.uv,t),glm::mix(a.color,b.color,t),a.kind,a.part};
            }
        }
        for(int j=2;j<count;j++){
            auto n=glm::cross(polygon[j-1].p-polygon[0].p,polygon[j].p-polygon[0].p);
            if(glm::dot(n,n)>1.e-15f)dst.indices.insert(dst.indices.end(),{emit(0),emit(j-1),emit(j)});
        }
    }
}
void imprintJoin(Site& h,Frame f,Frame wing,float k,float y,float top){
    Site roof(h.world);
    RoofFinish hip{tile,ridge,beams,.611f,.826f};
    hip.sealRidge=true;
    xieshan(roof,wing,y+2.983f,7.994f,5.415f,1.437f,hip);
    attachImprintRoof(h.s,roof.s,f,k);
    attachImprintRoof(h.m,roof.m,f,k);
    attachImprintRoof(h.d,roof.d,f,k);
    attachImprintRoof(h.f,roof.f,f,k);
    Frame lintel=f.move(6.565f*k,0).rotate(k*.5f*pi);
    float low=y+2.632f;
    box(h.s,lintel,.5f*(low+top),6.275f,top-low+.1f,.217f,dark);
    box(h.m,lintel,low+.025f,6.29f,.182f,.298f,beams);
    box(h.m,lintel,low+.25f,6.215f,.057f,.245f,beams);
    box(h.m,lintel,top-.46f,6.247f,.141f,.276f,beams);
    box(h.m,lintel.move(0,.186f),top-.095f,6.35f,.111f,.354f,dark);
    for(int i=-3;i<=3;i++){
        auto panel=lintel.move(.804f*i,.119f);
        float u=.5f*(low+.262f+top-.542f);
        float height=top-low-.93f;
        box(h.d,panel,u,.751f,height,.034f,beams.shade(.78f));
        for(float s:{-1.f,1.f}){
            box(h.d,panel.move(.332f*s,.015f),u,.03f,height-.08f,.038f,beams);
            box(h.d,panel.move(0,.011f),u+s*(height*.5f-.046f),.671f,.03f,.038f,beams);
        }
    }
}

// T10 shows seven flower centres linked by stepped openwork, with the central
// blossom extending slightly below its neighbours. The small petals are inferred.
void imprintFret(Site& h,Frame f,float y,float w,int bay){
    Paint walnut=beams.shade(.69f);
    auto rail=[&](float x,float a,float u,float b,float z=.0f){
        float dx=fabsf(u-x),dy=fabsf(b-a);
        box(h.d,f.move(.5f*(x+u),z),y+.5f*(a+b),dx+.029f,dy+.029f,
            dx>dy?.036f:.042f,walnut);
    };
    bool centre=bay==0;
    int n=centre?3:2;
    float centres[3]={centre?-1.654f:-.65f-.536f*bay,centre?0.f:.65f-.536f*bay,1.654f};
    box(h.m,f,y+.601f,w,.098f,.089f,walnut);
    for(int i=0;i<n;i++){
        float x=centres[i],r=.178f,low=centre&&i==1?.029f:.115f,high=.483f;
        for(float k:{-1.f,1.f}){
            float z=x+r*k;
            rail(z,low,z,high);
            rail(x+.085f*k,high,x+.085f*k,.576f);
            auto inner=f.move(x,0);
            for(float side:{-1.f,1.f}){
                float right=k*r*.87f,top=side*(high-low)*.436f,v=.5f*(high+low);
                vec3 a=inner(right*.128f,y+v,0),b=inner(right*.844f,y+v+top*.213f,0);
                vec3 c=inner(right*.489f,y+v+top*.728f,0),d=inner(0,y+v+top*.977f,0);
                vec3 e=inner(right*.987f,y+v+top*.954f,0);
                vec3 g=inner(right*.368f,y+v+top*.248f,-.003f);
                vec3 l=inner(right*.121f,y+v+top*.536f,.003f);
                vec3 m=inner(right*.852f,y+v+top*.668f,0);
                for(auto p:{std::pair{a,b},std::pair{b,c},std::pair{c,d},std::pair{c,e},
                            std::pair{a,c},std::pair{g,l},std::pair{l,d},std::pair{b,m},std::pair{m,e}})
                    beam(h.f,p.first,p.second,.023f,.015f,walnut,51);
            }
        }
        rail(x-r,low,x+r,low);rail(x-r,high,x+r,high);
        float level=y+.5f*(low+high);
        tube(h.d,f(x,level,-.022f),f(x,level,.022f),.04f,.04f,8,walnut,3,pi/8,false);
    }
    for(int i=0;i<=n;i++){
        bool edge=i==0||i==n;
        float a=i==0?-w*.5f:centres[i-1]+.178f,b=i==n?w*.5f:centres[i]-.178f;
        float m=.5f*(a+b),span=b-a;
        for(float k:{-1.f,1.f}){
            float t=k*span,p=m+t*.5f;
            bool post=edge&&((i==0&&k<0)||(i==n&&k>0));
            rail(p,.372f,m+.24f*t,.372f);
            rail(m+.24f*t,.372f,m+.24f*t,.489f);
            rail(m+.24f*t,.489f,m,.489f);
            rail(p,.218f,m+.093f*t,.218f);
            rail(m+.093f*t,.218f,m+.093f*t,.329f);
            rail(m+.093f*t,.329f,m,.329f);
            if(post||(centre&&((i==1&&k>0)||(i==2&&k<0)))){
                rail(p,.019f,m+.137f*t,.019f);
                rail(m+.137f*t,.019f,m+.137f*t,.119f);
                rail(m+.137f*t,.119f,m+.244f*t,.119f);
                rail(m+.244f*t,.119f,m+.244f*t,.212f);
                if(post)rail(p,.019f,p,.588f);
            }
        }
        rail(m,.329f,m,.57f);
    }
}
void imprintSeat(Site& h,Frame p,float y,float w){
    auto f=p.move(0,-.279f);
    auto wood=beams.shade(.78f);
    box(h.m,f,y+.416f,w,.079f,.562f,wood);
    box(h.d,f.move(0,-.275f),y+.419f,w+.013f,.041f,.059f,beams);
    box(h.m,f.move(0,-.183f),y+.084f,w,.094f,.163f,wood);
    box(h.m,f.move(0,.191f),y+.085f,w,.081f,.121f,wood);
    int count=std::max(1,int(std::round(w/.405f)));
    float d=w/count;
    for(int j=0;j<=count;j++){
        auto leg=f.move(-.5f*w+d*j,-.177f);
        box(h.m,leg,y+.212f,.074f,.383f,.117f,wood,15);
        box(h.d,leg.move(0,.371f),y+.212f,.074f,.383f,.101f,wood,15);
        if(j==count)continue;
        auto a=leg.move(.5f*d,-.033f);
        for(float k:{-1.f,1.f}){
            box(h.d,a.move(.266f*d*k,0),y+.271f,.032f,.166f,.048f,wood);
            box(h.d,a.move(.207f*d*k,0),y+.191f,.078f,.036f,.044f,wood);
        }
        box(h.d,a,y+.341f,d*.577f,.039f,.064f,wood);
        box(h.d,a.move(0,.009f),y+.262f,.052f,.126f,.07f,wood);
    }
    h.wall(p(-w*.5f,0),p(w*.5f,0),.071f,y,y+.456f);
    h.wall(f(-w*.46f,-.058f),f(w*.46f,-.058f),.222f,y,y+.456f);
}
void imprintBalustrade(Site& h,Frame a,float y){
    Paint stone(0x737671,Stone);
    constexpr float posts[]={-7.7695f,-5.064f,-2.81f,-1.01f,1.01f,2.81f,5.064f,7.7695f};
    h.wall(a(posts[0],0),a(posts[7],0),.087f,y,y+.671f);
    box(h.s,a,y+.158f,15.539f,.312f,.206f,stone.shade(.85f));
    box(h.s,a,y+.586f,15.539f,.101f,.171f,stone);
    box(h.m,a,y+.311f,15.539f,.05f,.228f,stone);
    for(int i=0;i<8;i++){
        auto p=a.move(posts[i],0);
        box(h.m,p,y+.337f,.189f,.686f,.21f,stone,31);
        box(h.d,p,y+.672f,.232f,.063f,.233f,stone);
        lion(h,p,y+.705f,.625f,stone);
        if(i==7)continue;
        float w=posts[i+1]-posts[i];
        int spans=w>2.16f?3:2;
        for(int j=0;j<spans;j++){
            auto q=p.move(w*(j+.5f)/spans,0);
            box(h.d,q,y+.524f,.459f,.057f,.135f,stone);
            box(h.d,q,y+.475f,.267f,.05f,.121f,stone);
            for(float k:{-1.f,1.f})
                box(h.d,q.move(k*.156f,0),y+.494f,.073f,.043f,.107f,stone);
        }
    }
}
