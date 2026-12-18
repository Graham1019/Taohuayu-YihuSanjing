// Stonework. The frame's +v side always faces the reader, including the rear inscription.
void inscription(Site& h,Frame a,float y,float width,float height,int id,Paint field,
                 bool rim=true,float reach=.014f){
    if(rim){
        box(h.m,a,y,width+.052f,height+.052f,.069f,dark);
        box(h.d,a.move(0,.022f),y,width+.017f,height+.02f,.035f,gold);
        reach=.045f;
    }
    field.k=Inscription;field.t=float(id);
    face(h.m,a(-width*.5f,y-height*.5f,reach),a(width*.5f,y-height*.5f,reach),
        a(width*.5f,y+height*.5f,reach),a(-width*.5f,y+height*.5f,reach),field);
}

void ironLight(Site& h,Frame p,float floor,float ht,bool round=false){
    const Paint iron(0x313636,Bronze),cap(0x354447,Bronze);
    float s=ht/4.5f;
    drum(h.m,p.p,floor,floor+3.74f*s,.071f*s,.042f*s,8,iron);
    lathe(h.d,p.p,floor,s,8,cap,{{0,.18f},{.13f,.18f},{.18f,.131f},{.71f,.116f},
        {.84f,.079f},{.9f,.095f},{.94f,.066f}},0);
    auto c=at(p.p,floor+3.83f*s);
    if(floor<5.5f)h.world.pathLights.emplace_back(c,3.83f*s);
    if(round){
        lathe(h.m,p.p,c.y,s,10,Paint(0xffe3b6,Lantern,211),{{-.19f,.09f},{-.09f,.19f},{.04f,.208f},{.17f,.129f},{.21f,.013f}});
        drum(h.m,p.p,c.y-.23f*s,c.y-.14f*s,.071f*s,.16f*s,8,iron);
    }else{
        lathe(h.m,p.p,c.y,s,6,cap,{{-.46f,.046f},{-.34f,.1f},{-.29f,.2f},{-.255f,.168f}},0,pi/6,false);
        drum(h.m,p.p,c.y-.26f*s,c.y+.28f*s,.165f*s,.206f*s,6,lamp,0,pi/6,false);
        lathe(h.m,p.p,c.y,s,6,cap,{{.26f,.25f},{.3f,.26f},{.39f,.125f},{.47f,.063f},
            {.53f,.063f},{.655f,.005f}},1,pi/6,false);
        for(int j=0;j<6;j++){
            auto v=at(unit(j*pi/3+pi/6));
            beam(h.d,c+s*(.164f*v-.255f*up),c+s*(.207f*v+.27f*up),.026f*s,.026f*s,iron,51);
        }
    }
}

void lion(Site& h,Frame a,float y,float s,Paint stone){
    box(h.d,a,y+.015f*s,.28f*s,.065f*s,.28f*s,stone);
    lathe(h.d,a(0,-.035f*s),y,s,7,stone,{{.035f,.096f},{.09f,.125f},{.17f,.082f},
        {.245f,.115f},{.27f,.056f}});
    auto c=a(0,.037f*s);
    lathe(h.d,c,y,s,9,stone,{{.205f,.073f},{.27f,.12f},{.336f,.122f},{.383f,.092f},{.401f,.044f}},2);
    box(h.f,a.move(0,.129f*s),y+.256f*s,.12f*s,.091f*s,.106f*s,stone);
    box(h.f,a.move(0,.184f*s),y+.257f*s,.088f*s,.014f*s,.011f*s,shadow);
    for(float k:{-1.f,1.f}){
        auto paw=a(.076f*s*k,.092f*s);
        drum(h.f,paw,y+.037f*s,y+.183f*s,.033f*s,.042f*s,6,stone);
        box(h.f,a.move(.077f*s*k,.104f*s),y+.054f*s,.09f*s,.056f*s,.076f*s,stone);
        auto eye=a(k*.052f*s,y+.309f*s,.139f*s);
        auto out=at(a.v)*s;
        tube(h.f,eye,eye+out*.016f,.031f*s,.016f*s,6,stone.shade(.75f),2);
        for(int i=0;i<5;i++){
            float t=i*.78f;
            auto p=a(k*(.129f*s)*sinf(t+.09f),y+s*(.284f+.099f*cosf(t*.66f)),.104f*s*cosf(t));
            tube(h.f,p,p+up*.038f*s,.038f*s,.027f*s,6,stone,2);
        }
    }
}

// Six cap profiles after the field survey. Lion, cloud, pomegranate, lotus, double lotus and wave.
void postCap(Site& h,Frame a,float y,float s,int style,Paint stone){
    box(h.d,a,y+.018f*s,.303f*s,.04f*s,.303f*s,stone.shade(1.027f),31);
    float t=atan2f(a.u.y,a.u.x)+pi*.25f;
    if(style==0){lion(h,a,y+.031f*s,s,stone);return;}
    if(style==1){
        lathe(h.d,a.p,y,s,8,stone,{{.03f,.109f},{.105f,.143f},{.207f,.139f},{.264f,.107f},
            {.29f,.06f}},2,t);
        for(int i=0;i<4;i++){
            auto a0=Frame(a.p,unit(t+i*pi*.5f));
            for(int k=0;k<7;k++){
                auto p=[&](float r){return a0(s*.059f*cosf(r),y+s*(.171f+.069f*sinf(r)),s*(.143f-.005f*r));};
                beam(h.f,p(k*.82f),p((k+1)*.82f),.032f*s,.032f*s,stone,51);
            }
        }
    }else if(style==2){
        lathe(h.d,a.p,y,s,10,stone,{{.029f,.138f},{.1f,.086f},{.145f,.114f},{.213f,.128f},
            {.267f,.116f},{.31f,.062f},{.338f,.038f},{.36f,.059f}},2,t);
        for(int j=0;j<9;j++){
            auto d=unit(t+tau*j/9);
            tube(h.f,at(a.p+d*(.113f*s),y+.13f*s),at(a.p+d*(.127f*s),y+.237f*s),
                .012f*s,.01f*s,5,stone.shade(.87f));
        }
    }else if(style==3||style==4){
        if(style==3)lathe(h.d,a.p,y,s,8,stone,{{.03f,.15f},{.09f,.129f},{.16f,.094f},{.195f,.117f},
            {.264f,.113f}},2,t,false);
        else lathe(h.d,a.p,y,s,8,stone,{{.031f,.123f},{.083f,.166f},{.155f,.148f},{.193f,.164f},
            {.285f,.123f}},2,t,false);
        int rows=style==3?1:2;
        for(int row=0;row<rows;row++)for(int k=0;k<16;k++){
            float r=t+(k+.5f*row)*tau/16,v=.056f+.113f*row;
            auto p=a.p+unit(r)*s*(style==3?.115f:.151f);
            auto d=turn(unit(r))*.026f*s;
            auto q=at(p+unit(r)*.013f*s,y+s*(v+.045f));
            auto lo=at(p-unit(r)*s*.007f,y+s*v),hi=at(p-unit(r)*s*.025f,y+s*(v+.09f));
            tri(h.f,lo,q-at(d),q,stone);
            tri(h.f,q-at(d),hi,q,stone.shade(1.04f));
            tri(h.f,hi,q+at(d),q,stone.shade(.91f));
            tri(h.f,lo,q,q+at(d),stone);
        }
    }else{
        int n=style==5?2:1;
        for(int i=0;i<n;i++){
            auto v=y+s*(.03f+i*.143f);
            lathe(h.d,a.p,v,s,4,stone,{{.0f,.197f},{.057f,.156f},{.111f,.202f},{.137f,.211f}},
                2,t,false);
            if(style==5)for(int k=0;k<4;k++){
                auto f=a.rotate(k*pi*.5f);
                for(int j=-2;j<=2;j++){
                    float x=.047f*j*s;
                    beam(h.f,f(x-.009f*s,v,.139f*s),f(x+.009f*s,v+.057f*s,.11f*s),
                        .019f*s,.019f*s,stone.shade(.88f),51);
                    beam(h.f,f(x+.009f*s,v+.057f*s,.11f*s),f(x-.009f*s,v+.11f*s,.147f*s),
                        .019f*s,.019f*s,stone.shade(.88f),51);
                }
            }
        }
        box(h.d,a,y+s*(n*.143f+.055f),.31f*s,.051f*s,.31f*s,stone);
    }
}

struct Arch {
    Frame f;
    float half,w,r,base,crown,spring,flat,camber=.21f;
    // Circular arch under a shallow stone crown and two near-linear approaches.
    float deck(float x)const{
        float u=std::max(0.f,(fabsf(x)-flat)/(half-flat));
        return crown-(crown-base)*std::min(1.f,u*(1+camber-camber*u));
    }
    float soffit(float x,float dr=0)const{
        return spring+std::sqrt(std::max(0.f,sq(r+dr)-x*x));
    }
};

// Dress a sloped panel. Physical stone blocks over a mortar bed keep the silhouette solid at distance.
void masonry(Site& h,const Arch& b,float k,int seed,float radius,float step,Paint stone){
    // A dressed block has its own unit square. Use it across each
    // sloping face to follow the cut edges, independent of world axes.
    stone.t=58;
    int n=0;
    for(float y=-.29f;y<b.crown-.2f;y+=step){
        float from=0;
        if(y<b.spring)from=radius;
        else if(y<b.spring+radius)from=sqrtf(sq(radius)-sq(y-b.spring));
        for(float sign:{-1.f,1.f}){
            float x=from;
            if(from>0&&y+step>b.spring){
                float endY=std::min(y+step-.015f,b.spring+radius);
                float endX=sqrtf(std::max(0.f,sq(radius)-sq(endY-b.spring)));
                float z=k*(b.w+.018f);
                float h0=std::min(y+step-.015f,b.deck(from)-.15f);
                float h1=std::min(y+step-.015f,b.deck(endX)-.15f);
                if(h1>endY+.005f){
                    face(h.d,b.f(sign*from,y,z),b.f(sign*endX,endY,z),b.f(sign*endX,h1,z),
                        b.f(sign*from,h0,z),stone.shade(.97f));
                }else if(h0>y+.027f)tri(h.d,b.f(sign*from,y,z),b.f(sign*endX,h1,z),
                    b.f(sign*from,h0,z),stone.shade(.936f));
            }
            while(x<b.half-.02f){
                int key=seed+n++;
                float end=std::min(b.half,x+(.61f+.72f*noise(key*7))*step*3.0f);
                float y0=std::min(y+step-.015f,b.deck(x)-.15f);
                float y1=std::min(y+step-.015f,b.deck(end)-.15f);
                if(y0<=y+.021f)break;
                y1=std::max(y+.013f,y1);
                float z=k*(b.w+.012f+.025f*noise(key+37));
                float a=sign*(x+.008f),d=sign*(end-.009f);
                auto p=b.f(a,y,z),q=b.f(d,y,z),r=b.f(d,y1,z),s=b.f(a,y0,z);
                Paint tint=stone.shade((.84f+.28f*noise(key))*(y<.1f?.62f:y<.5f?.81f:1));
                if(sign==k)face(h.d,p,q,r,s,tint,.91f,1);
                else face(h.d,q,p,s,r,tint,.91f,1);
                // Mortar grooves are visible only from low grazing angles.
                vec3 offset=at(b.f.v)*(-k*.042f);
                face(h.f,r,s,s+offset,r+offset,tint.shade(.94f));
                face(h.f,p,p+offset,s+offset,s,tint.shade(.83f));
                x=end;
            }
        }
    }
}

void barrel(Site& h,const Arch& b,Paint stone,float scale){
    int segments=25;
    auto vault=shadow;
    vault.t=60;
    float reveal=.414f*scale,lip=.044f*scale;
    // At long telephoto ranges a centimetre-scale mortar recess would fight the stone faces.
    float bed=b.half>30?.141f:.042f;
    // For water-return light, interpolate the depth below the deck
    // through the opening and distance along the intrados, in metres.
    auto barrelUV=[&](Mesh& m,size_t begin,float theta0,float theta1){
        for(size_t i=begin;i<m.vertices.size();i++){
            auto& v=m.vertices[i];
            v.uv.x=dot(xz(v.p)-b.f.p,b.f.v)/b.w;
            v.uv.y=b.r*glm::mix(theta0,theta1,v.uv.y);
        }
    };
    // The visible intrados, radial stones and side walls share the same circular spring.
    for(int i=0;i<segments;i++){
        float l=pi*i/segments,r=pi*(i+1)/segments;
        float a=b.r*cosf(l),d=b.r*cosf(r),y0=b.spring+b.r*sinf(l),y1=b.spring+b.r*sinf(r);
        float x0=(b.r+reveal)*cosf(l),x1=(b.r+reveal)*cosf(r);
        float h0=y0+reveal*sinf(l),h1=y1+reveal*sinf(r);
        auto mat=stone.shade(.95f+.16f*noise(i+8));
        auto first=h.s.vertices.size();
        face(h.s,b.f(a,y0,-b.w),b.f(a,y0,b.w),b.f(d,y1,b.w),b.f(d,y1,-b.w),vault);
        barrelUV(h.s,first,l,r);
        for(float k:{-1.f,1.f}){
            float z=k*b.w;
            float back=z-k*bed;
            face(h.s,b.f(x0,h0,back),b.f(x1,h1,back),b.f(x1,b.deck(x1)-.09f,back),b.f(x0,b.deck(x0)-.09f,back),
                stone.shade(.78f),.83f,1);
            face(h.s,b.f(x0,h0,z),b.f(x1,h1,z),b.f(x1,h1,back),b.f(x0,h0,back),mat);
            face(h.s,b.f(a,y0,z),b.f(d,y1,z),b.f(x1,h1,z),b.f(x0,h0,z),mat);
            auto point=[&](float t,float dr,float shift){
                return b.f(cosf(t)*(b.r+dr),b.spring+sinf(t)*(b.r+dr),z+k*shift);
            };
            float e=.009f/b.r,off=lip*(.85f+.23f*noise(i+73));
            auto p=point(l+e,-.008f,off),q=point(r-e,-.008f,off);
            auto s=point(l+e,reveal,off),u=point(r-e,reveal,off);
            auto voussoir=mat;
            voussoir.t=59;
            face(h.m,p,q,u,s,voussoir);
            face(h.m,p,q,point(r-e,0,0),point(l+e,0,0),mat.shade(.75f));
            face(h.m,u,s,point(l+e,reveal,0),point(r-e,reveal,0),mat);
            face(h.d,p,s,point(l+e,reveal,0),point(l+e,0,0),mat.shade(.72f));
            face(h.d,q,u,point(r-e,reveal,0),point(r-e,0,0),mat.shade(.65f));
            if(i==segments/2){
                auto middle=b.f.face(0,z+k*(lip+.056f),k);
                box(h.d,middle,b.spring+b.r+reveal*.49f,.42f*scale,.344f*scale,.134f*scale,stone);
                auto center=middle(0,b.spring+b.r+reveal*.49f,.066f*scale);
                tube(h.d,center,center+at(middle.v)*(.054f*scale),.133f*scale,.125f*scale,12,mat,2);
            }
        }
        int courses=std::max(2,int(2*b.w/.85f));
        float row=2*b.w/courses;
        for(int j=0;j<courses;j++){
            auto point=[&](float t,float z){
                auto rad=b.r-.012f;
                return b.f(cosf(t)*rad,b.spring+sinf(t)*rad,z);
            };
            float z=-b.w+j*row+.009f,z1=z+row-.018f;
            float light=.52f+.34f*fabsf((z+row*.5f)/b.w);
            auto soffit=stone.shade(light*(.94f+.15f*noise(13*i+j)));
            soffit.t=60;
            auto start=h.d.vertices.size();
            face(h.d,point(l+.003f,z),point(l+.003f,z1),point(r-.003f,z1),point(r-.003f,z),
                soffit);
            barrelUV(h.d,start,l+.003f,r-.003f);
        }
        float mid=.5f*(a+d);
        h.roof(b.f.move(mid,0),fabsf(a-d)+.012f,2*b.w,b.soffit(mid));
    }
    if(b.spring>-.36f)for(float i:{-1.f,1.f}){
        float x=b.r*i;
        face(h.s,b.f(x,-.45f,-b.w),b.f(x,-.45f,b.w),b.f(x,b.spring,b.w),b.f(x,b.spring,-b.w),shadow);
        for(float k:{-1.f,1.f}){
            float z=k*b.w;
            face(h.s,b.f(x,-.45f,z),b.f(x+i*reveal,-.45f,z),b.f(x+i*reveal,b.spring,z),b.f(x,b.spring,z),stone.shade(.72f));
        }
        if(b.spring>0)for(float y=0;y<b.spring-.025f;y+=.32f){
            float ht=std::min(b.spring-y,.31f);
            box(h.m,b.f.move(x+i*reveal*.5f,0),y+ht*.5f,reveal+.035f,ht,b.w*2+.1f,
                stone.shade(.72f+std::min(.25f,.34f*y)),31);
        }
    }
    for(float i:{-1.f,1.f}){
        float x=(b.r+reveal)*i;
        for(float k:{-1.f,1.f}){
            float z=k*(b.w-bed);
            int n=b.half>30?12:4;
            for(int j=0;j<n;j++){
                float p=x+(b.half*i-x)*float(j)/n,q=x+(b.half*i-x)*float(j+1)/n;
                face(h.s,b.f(p,-.45f,z),b.f(q,-.45f,z),b.f(q,b.deck(q)-.086f,z),b.f(p,b.deck(p)-.086f,z),stone.shade(.78f),.64f,1);
            }
            // Masonry emits *both* approaches of a facing. Emit it
            // once per bank, not once per abutment.
            if(i>0)masonry(h,b,k,k>0?81:339,b.r+reveal,.328f*scale,stone);
        }
        auto wallCenter=b.f.move(i*(b.half+b.r)*.5f,0);
        // The abutment is solid, while the clear interval is wide enough for a boat.
        h.wall(b.f(i*b.r,-b.w),b.f(i*b.r,b.w),.024f,-1,b.deck(i*b.r));
        for(float k:{-1.f,1.f})h.wall(b.f(i*b.r,k*b.w),b.f(i*b.half,k*b.w),.036f,-1,b.base+.04f);
        box(h.m,wallCenter,-.06f,b.half-b.r,.235f,b.w*2+.115f,moss,31);
    }
}


// Curved pierced spandrel beneath a guard stone.
void cloud(Site& h,Frame a,float y,float height,float width,Paint stone,bool simple=false){
    auto p=[&](float x,float u,float z){return a(x*width,y+height*u,z);};
    float d=.062f;
    constexpr float base[][2]={{0,.2f},{.12f,.23f},{.21f,.145f},{.40f,.16f},
        {.53f,.26f},{.72f,.36f},{.83f,.465f},{1,.5f}};
    for(float k:{-1.f,1.f}){
        int last=0;
        for(int i=1;i<8;i++)if(!simple||i==3||i==7){
            float t=base[last][0],s=base[i][0],x=k*base[last][1],u=k*base[i][1];
            for(float side:{-d,d})face(h.d,p(0,t,side),p(x,t,side),p(u,s,side),p(0,s,side),stone);
            face(h.d,p(x,t,-d),p(x,t,d),p(u,s,d),p(u,s,-d),stone);
            last=i;
        }
    }
}

enum class GardenStone { Standard, Lotus, Sunset, Willow };

// Worn granite of the little footbridge in the oriole grove. Split the
// original planar courses in two, with a staggered joint in each half.
// All cuts are coplanar and retain the common bridge snow coordinates.
void willowGranite(Mesh& mesh,vec3 p,vec3 q,vec3 inner,vec3 outer,int seed){
    float split=.408f+.216f*noise(seed);
    for(int j=0;j<2;++j){
        vec3 a=glm::mix(inner,outer,j?split:0.f);
        vec3 b=glm::mix(inner,outer,j?1.f:split);
        vec3 n=glm::normalize(glm::cross(b-a,q-p));
        float value=noise(seed*37+j+113);
        vec3 stone=glm::mix(vec3(.312f,.345f,.393f),vec3(.371f,.388f,.384f),value);
        vec3 stain(.193f,.234f,.161f);
        auto first=std::uint32_t(mesh.vertices.size());
        constexpr float rows[]={0,.039f,.961f,1};
        constexpr float cols[]={0,.018f,.982f,1};
        for(int r=0;r<4;++r)for(int c=0;c<4;++c){
            float s=cols[c],t=rows[r];
            vec3 x=glm::mix(p,q,t)+glm::mix(a,b,s);
            float edge=(r==0||r==3||c==0||c==3)?.727f:1.f;
            float wear=noise(seed*383+r*11+c+j*16);
            float moss=j*s*s*(.307f+.584f*wear);
            vec3 tone=glm::mix(stone,stain,moss)*edge*(.938f+.121f*wear);
            auto k=first+4*r+c;
            mesh.vertices.push_back({x,n,{s,t},tone,Paving,-1});
            if(r&&c)mesh.indices.insert(mesh.indices.end(),{k-5,k-4,k,k,k-1,k-5});
        }
    }
}

// Low garden rails have squared ends. Dressed arrises catch a narrow glint,
// leaving the sides of the stone considerably darker than the coping.
void squareCoping(Site& h,Frame f,float y,float width,Paint mat){
    float r=width*.5f;
    for(int i=0;i<4;i++){
        auto s=f.rotate(i*pi*.5f);
        face(h.d,s(-r,y-.004f,r),s(r,y-.004f,r),s(r-.016f,y+.015f,r-.016f),
            s(.016f-r,y+.015f,r-.016f),mat.shade(1.061f));
    }
    box(h.d,f,y+.011f,width-.032f,.008f,width-.032f,mat.shade(1.09f),16);
}

void archRail(Site& h,const Arch& b,int id,Paint mat,float extent,float scale,
              GardenStone style=GardenStone::Standard){
    bool low=id>=6||id<0;
    bool pond=style==GardenStone::Lotus||style==GardenStone::Sunset;
    float left=.94f*scale,ht=(low?.654f:.846f)*scale;
    int n=std::max(1,int(std::round((extent-left)/(low?2.13f:1.9f))));
    float gap=(extent-left)/n;
    auto station=[&](int j){return j<0?-left+(j+1)*gap:left+j*gap;};
    for(float k:{-1.f,1.f}){
        float z=k*(b.w-.035f*scale);
        for(int j=-n-1;j<=n;j++){
            float x=station(j),y=b.deck(x);
            auto post=b.f.face(x,z,k);
            float pw=(low?.206f:.255f)*scale,ph=(low?.718f:.912f)*scale;
            if(j==n||j==-n-1)pw*=1.18f;
            box(h.m,post,y+ph*.5f,pw,ph,pw,mat);
            if(pond){
                squareCoping(h,post,y+ph,pw,mat);
                box(h.d,post,y+ph-.076f,pw+.012f,.018f,pw+.012f,mat.shade(.82f));
            }else if(!low||j==-1||j==0||j==-n-1||j==n)
                postCap(h,post,y+ph,low?.69f*scale:scale,id,mat);
            else box(h.d,post,y+ph+.024f*scale,pw+.038f*scale,.057f*scale,pw+.038f*scale,mat);
            box(h.d,post,y+.076f*scale,pw+.05f*scale,.152f*scale,pw+.05f*scale,mat);
            if(style==GardenStone::Willow){
                box(h.d,post,y+.138f,pw+.033f,.018f,pw+.033f,Paint(0x4c5242));
                box(h.d,post,y+ph-.045f,pw+.016f,.027f,pw+.016f,mat.shade(.82f));
            }
            if(j==n)continue;
            float end=station(j+1),top=b.deck(end);
            auto bar=[&](Mesh& mesh,float rise,float depth,float height,Paint col){
                plank(mesh,b.f(x,y+rise*scale,z),b.f(end,top+rise*scale,z),depth*scale,height*scale,col,51);
            };
            h.wall(b.f(x,z),b.f(end,z),.105f*scale,std::min(y,top)-.05f,std::max(y,top)+ht);
            bar(h.s,low?.588f:.777f,pond?.201f:.162f,pond?.162f:.138f,mat);
            bar(h.m,.108f,.183f,.204f,mat.shade(.86f));
            if(style==GardenStone::Willow){
                bar(h.d,.624f,.187f,.037f,mat.shade(1.121f));
                bar(h.d,.537f,.173f,.026f,mat.shade(.719f));
                bar(h.d,.181f,.198f,.036f,Paint(0x535849));
            }
            if(pond){
                bar(h.d,.634f,.218f,.037f,mat.shade(1.08f));
                bar(h.d,.195f,.201f,.031f,mat.shade(.936f));
                if(style==GardenStone::Lotus)
                    bar(h.m,.429f,.177f,.255f,mat.shade(.938f));
            }
            if(style==GardenStone::Sunset){
                // A down-facing recess in the rail, following the grade over
                // the arch. Keep both the lamp and the dark hood below the stone.
                auto p=b.f(x,y+.495f*scale,z),q=b.f(end,top+.495f*scale,z);
                plank(h.d,p,q,.119f,.029f,shadow,51);
                vec3 shift=at(b.f.v*.049f*k,-.021f);
                plank(h.d,p+shift,q+shift,.036f,.039f,Paint(0xffbb61,Lantern),51);
            }
            bool solid=(j==-1&&id>=0)||id==1||id==2||id==4;
            if(solid){
                bar(h.m,low?.367f:.458f,.122f,low?.347f:.55f,mat.shade(.89f));
                bar(h.d,.232f,.142f,.038f,mat);
                bar(h.d,low?.477f:.675f,.142f,.038f,mat);
                auto center=b.f.move((x+end)*.5f,z);
                if(j==-1){
                    int number=id==6?26:id==7?16:id==8?24:10+id;
                    for(float side:{-1.f,1.f}){
                        Frame field=center.face(0,.066f*scale*side,side);
                        inscription(h,field,y+(low?.367f:.46f)*scale,
                            (low?1.12f:1.38f)*scale,(low?.268f:.394f)*scale,number,mat.shade(.906f),false,.012f);
                    }
                }else{
                    for(float side:{-1.f,1.f}){
                        auto q=b.f((x+end)*.5f,.5f*(y+top)+.45f*scale,z+side*.064f*scale);
                        auto out=at(b.f.v)*side*scale;
                        tube(h.f,q,q+out*.024f,.129f*scale,.098f*scale,8,mat,2);
                        for(float dir:{-1.f,1.f})for(int i=0;i<6;i++){
                            auto wave=[&](float t){
                                return q+at(b.f.u)*(dir*scale*(.095f+.078f*t))+out*.009f+
                                    up*(.042f*dir*sinf(t*1.4f)*scale+dir*(top-y)*t*.045f);
                            };
                            beam(h.f,wave(float(i)),wave(i+1.f),.032f,.021f,mat,51);
                        }
                    }
                }
            }else{
                int count=low&&id>=0?3:pond?0:1;
                for(int i=0;i<count;i++){
                    float t=float(i+1)/(count+1),u=x+(end-x)*t,v=y+(top-y)*t;
                    Frame p=b.f.move(u,z);
                    box(h.m,p,v+.346f*scale,.145f*scale,(low?.35f:.51f)*scale,.116f*scale,mat,15);
                    if(!low)cloud(h,p,v+.194f*scale,.532f*scale,.738f*scale,mat);
                }
            }
        }
    }
}

void stoneBridge(Site& h,const Span& span,int id,float height,float extend=0,
                 GardenStone style=GardenStone::Standard){
    const bool su=id>=0&&id<6,bai=id==6||id==7,xi=id==8;
    float s=id<0?.76f:1;
    float radius=span.clear*.5f;
    Arch b{Frame(span.center,span.axis),span.length*.5f+extend,span.width*.5f,radius,span.y,
           height+(id<0?.49f:xi?.846f:.815f),height-radius,xi?2.45f:.97f*s,xi?-.21f:.21f};
    Paint stone=xi?Paint(0x9a8b78):su?Paint(0xaba194):Paint(0x928d81);
    Paint rail=su?Paint(0xb8b9af):xi?Paint(0xb7ada0):Paint(0xa4a49e);
    if(style==GardenStone::Lotus){stone=Paint(0x6a6a61);rail=Paint(0x50554e);}
    if(style==GardenStone::Sunset){stone=Paint(0x79776e);rail=Paint(0x666762);}
    if(style==GardenStone::Willow){stone=Paint(0x545954);rail=Paint(0x686963);}
    barrel(h,b,stone,s);
    auto deckUV=[&](Mesh& mesh,std::size_t first){
        // Reserve the paving coordinates for snow wear rather than
        // restarting the imprint at the joints of the individual blocks.
        for(auto i=first;i<mesh.vertices.size();i++){
            auto& v=mesh.vertices[i];
            if(v.kind!=Paving&&v.kind!=Stone)continue;
            vec2 d=xz(v.p)-b.f.p;
            v.uv={glm::dot(d,b.f.u),glm::dot(d,b.f.v)};
            v.part=64+b.w;
        }
    };
    auto baseFirst=h.s.vertices.size(),tilesFirst=h.d.vertices.size();
    int n=std::max(7,int(ceilf(b.half/(2.3f*s))));
    for(float k:{-1.f,1.f})for(int j=0;j<=n;j++){
        float start=j==0?0:b.flat+(b.half-b.flat)*float(j-1)/n;
        float end=b.flat+(b.half-b.flat)*float(j)/n;
        float x=k*start,x1=k*end,lo=b.deck(start),hi=b.deck(end),len=end-start;
        auto p=b.f(x,lo,0),q=b.f(x1,hi,0);
        // Split slope exactly at each slab. The collision surface and render mesh coincide.
        h.floor(b.f.move((x+x1)*.5f,0),len+.004f,b.w*2,(lo+hi)*.5f,(hi-lo)/(x1-x));
        plank(h.s,p-up*.084f,q-up*.084f,b.w*2+.22f*s,.168f,
            style==GardenStone::Standard?(bai?slate:ash):stone.shade(.89f),51);
        for(float side:{-1.f,1.f}){
            vec3 margin=at(b.f.v)*(side*(b.w-.116f*s));
            plank(h.m,p+margin-up*.026f,q+margin-up*.026f,.499f*s,.105f,rail,51);
            plank(h.m,p+margin-up*.118f,q+margin-up*.118f,.613f*s,.101f,stone,51);
            if(xi||bai)plank(h.d,p+margin-up*.183f,q+margin-up*.183f,.58f*s,.054f,
                Paint(0xc99b67,Bronze),51);
        }
        // Transverse cut-stone paving, with an irregular joint at the centre of each row.
        int rows=std::max(2,int(len/.47f));
        for(int r=0;r<rows;r++){
            float l=(r+.018f)/rows,t=(r+.982f)/rows;
            auto p0=glm::mix(p,q,l)+up*.008f,p1=glm::mix(p,q,t)+up*.008f;
            float side=b.w-.36f*s;
            float mid=(noise(r+j*11)-.5f)*side*.366f;
            for(float m:{-1.f,1.f}){
                vec3 a=at(b.f.v)*(mid+.009f*m),d=at(b.f.v)*(side*m);
                if(style==GardenStone::Willow)
                    willowGranite(h.d,p0,p1,a,d,1001+int(k)*233+j*41+r*7+int(m));
                else face(h.d,p0+a,p0+d,p1+d,p1+a,slate.shade(.912f+.12f*noise(j*31+r*2+int(m))));
            }
        }
    }
    deckUV(h.s,baseFirst);deckUV(h.d,tilesFirst);
    float limit=su?span.length*.5f:bai?25.f:xi?23.72f:b.half;
    if(xi){
        for(float k:{-1.f,1.f}){
            float z=k*(b.w-.033f);
            for(int i=-16;i<=16;i++){
                float x0=(i-.5f)*limit/16.5f,x1=(i+.5f)*limit/16.5f;
                auto p=b.f(x0,b.deck(x0),z),q=b.f(x1,b.deck(x1),z);
                plank(h.s,p+.152f*up,q+.152f*up,.185f,.339f,stone.shade(1.03f));
                plank(h.m,p-up*.026f,q-up*.026f,.465f,.107f,Paint(0xcaa684));
                box(h.m,b.f.move(x0,z),p.y+.237f,.117f,.47f,.235f,rail);
                h.wall(xz(p),xz(q),.092f,std::min(p.y,q.y)-.034f,std::max(p.y,q.y)+.432f);
                if(!i)for(float side:{-1.f,1.f})inscription(h,b.f.face(0,z+side*.098f,side),
                    b.crown+.168f,1.163f,.29f,24,stone,false,.006f);
            }
        }
    }else archRail(h,b,id,rail,limit,s,style);
    if(su||bai||xi)for(float k:{-1.f,1.f})for(float side:{-1.f,1.f}){
        float z=side*(b.w-.035f);
        // Ramp margin. The Liang- and Qing-style dressed rail ends above the abutment.
        float a=k*limit,d=k*b.half;
        plank(h.m,b.f(a,b.deck(a)+.13f,z),b.f(d,b.base+.12f,z),.246f,.274f,rail);
        h.wall(b.f(a,z),b.f(d,z),.123f,b.base-.07f,b.deck(a)+.27f);
        if(!su){
            float x=(xi?13.17f:11.5f)*k;
            auto p=b.f.move(x,z-side*.33f);
            ironLight(h,p,b.deck(x),xi?4.55f:4.48f);
            h.wall(p.p,p.p,.117f,b.deck(x),b.deck(x)+4);
        }
    }
}
void causeways(Model& model){
    constexpr float openings[]={3.42f,3.48f,3.85f,3.54f,3.87f,3.97f,3.43f,3.50f,3.21f};
    for(size_t i=0;i<spans.size();i++){
        Site h(model);
        stoneBridge(h,spans[i],int(i),openings[i],i<6?8.55f:0);
        // Kuahong's dressed west face is still individually legible
        // in a long lens across Yue Lake. Keep the grooves near-only.
        h.finish(2950,465,i==5?204:133,23);
    }
    Site h(model);
    stoneBridge(h,{anchor("xiling"),{.6796f,.7336f},47.45f,8.5f,7.4f,1.06f},8,openings[8],11.45f);
    h.finish(2950,525,355,25);
}

#include "SpringAvenue.inl"
