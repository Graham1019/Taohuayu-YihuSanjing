// Local span geometry comes from the edited Blender masters. Keep the
// reference axis, boat lane, walkway and rain blocker driven by one profile.
constexpr const char* spanKeys[]={"yingbo","suolan","wangshan","yadi","dongpu","kuahong","jindai","duan"};
constexpr const char* spanTrace[]={"bridge.yingbo","bridge.suolan","bridge.wangshan","bridge.yadi",
                                  "bridge.dongpu","bridge.kuahong","bridge.jindai","bridge.duan"};
constexpr const char* postTrace[]={"bridge.yingbo.cap","bridge.suolan.cap","bridge.wangshan.cap",
                                  "bridge.yadi.cap","bridge.dongpu.cap","bridge.kuahong.cap"};

void studioBase(Site& h,const Frame& f,const std::string& path){
    for(auto layer:std::initializer_list<std::pair<const char*,Mesh*>>{
                {"s",&h.s},{"m",&h.m},{"d",&h.d},{"f",&h.f}})
        appendStudio(h.world,*layer.second,path+layer.first,f(0,0,0),f.u);
}

void spanCollision(Site& h,const Arch& b,float scale){
    int n=std::max(7,int(ceilf(b.half/(2.3f*scale))));
    for(float k:{-1.f,1.f}){
        for(int j=0;j<=n;++j){
            float x0=j==0?0.f:b.flat+(b.half-b.flat)*float(j-1)/n;
            float x1=b.flat+(b.half-b.flat)*float(j)/n;
            float y0=b.deck(x0),y1=b.deck(x1);
            h.floor(b.f.move(k*(x0+x1)*.5f,0),x1-x0+.004f,b.w*2,
                    (y0+y1)*.5f,k*(y1-y0)/(x1-x0));
        }
        h.wall(b.f(k*b.r,-b.w),b.f(k*b.r,b.w),.024f,-1,b.deck(b.r));
        for(float e:{-1.f,1.f})
            h.wall(b.f(k*b.r,e*b.w),b.f(k*b.half,e*b.w),.036f,-1,b.base+.04f);
    }
    for(int j=0;j<96;++j){
        float x0=b.r*cosf(pi*j/96),x1=b.r*cosf(pi*(j+1)/96);
        float x=(x0+x1)*.5f;
        h.roof(b.f.move(x,0),fabsf(x0-x1)+.005f,2*b.w,b.soffit(x)-.008f);
    }
}

void suBridge(Site& h,const Arch& b,int id,float limit){
    const std::string path=std::string("bridges/")+spanKeys[id]+"-";
    studioBase(h,b.f,path);
    spanCollision(h,b,1.f);
    constexpr float left=.94f;
    const int n=std::max(1,int(std::round((limit-left)/1.9f)));
    const float gap=(limit-left)/n;
    auto station=[&](int j){return j<0?-left+(j+1)*gap:left+j*gap;};
    // The main shape remains in the static sun / sky-probe geometry.
    // Two independent groups share the 55 mm Cycles contact bake. Small
    // friezes now cull per post and use the active lens on all passes.
    Group raised,incised;
    raised.center=incised.center=vec3(0,.227f,0);
    raised.radius=incised.radius=.338f;
    raised.lensReach=224.f;
    incised.lensReach=88.f;
    raised.levels.push_back({loadStudioMesh(h.world,path+"cd"),0,58,true,{},0,postTrace[id]});
    incised.levels.push_back({loadStudioMesh(h.world,path+"cf"),0,23,false,{},0,postTrace[id]});
    for(float side:{-1.f,1.f}){
        float z=side*(b.w-.035f);
        const vec2 along=-side*b.f.u;
        const float halfAngle=-.5f*atan2f(along.y,along.x);
        const vec4 rotation(0,sinf(halfAngle),0,cosf(halfAngle));
        // Both centre panels have their own outward and walkway-side
        // surfaces. Keep the script right-to-left on either facing.
        for(float direction:{-1.f,1.f}){
            appendStudio(h.world,h.m,path+"rim",b.f(0,b.crown,z),b.f.u*direction);
            appendStudio(h.world,h.d,path+"script",b.f(0,b.crown,z),b.f.u*direction);
        }
        for(int j=-n-1;j<=n;++j){
            const float x=station(j),y=b.deck(x);
            const vec3 cap=b.f(x,y+.912f,z);
            // Head faces the deck. The cross-axis flip is a proper rotation.
            appendStudio(h.world,h.m,path+"cm",cap,along);
            raised.instances.push_back({vec4(cap,1),rotation,vec4(0)});
            incised.instances.push_back({vec4(cap,1),rotation,vec4(0)});
            if(j==n)continue;
            float q=station(j+1),t=b.deck(q);
            h.wall(b.f(x,z),b.f(q,z),.111f,std::min(y,t)-.05f,std::max(y,t)+.854f);
        }
        for(float sign:{-1.f,1.f})
            h.wall(b.f(sign*limit,z),b.f(sign*b.half,z),.123f,b.base-.07f,b.deck(limit)+.27f);
    }
    h.world.groups.push_back(std::move(raised));
    h.world.groups.push_back(std::move(incised));
}

void sunsetBridge(Site& h,const Arch& b){
    studioBase(h,b.f,"bridges/changqiao-");
    spanCollision(h,b,.76f);
    // The arch and both low wings now share the same setback. This puts
    // the end posts at the exact stations used by gardenWalk.
    constexpr float a=.94f*.76f;
    const float m=.5f*(a+b.half);
    const float stations[]={-b.half,-m,-a,a,m,b.half};
    for(float side:{-1.f,1.f}){
        const float z=side*(b.w-.108f);
        for(int i=0;i<5;i++){
            const float x=stations[i],q=stations[i+1];
            const float y=b.deck(x),t=b.deck(q);
            h.wall(b.f(x,z),b.f(q,z),.10f,std::min(y,t)-.05f,std::max(y,t)+.641f);
        }
    }
}

// At each end of the 120 m deck the bank fans out, leaving the outermost
// metre of paving unsupported. The four splayed returns span this recess.
// They belong to the bank, leaving the span frame and waterway intact.
void duanLandings(Site& h,const Arch& b){
    Mesh bank;
    constexpr float reach=1.376f,fall=.011f;
    const Paint edging(0x6b6a6a), flags(0x595d61,Stone,64.f+b.w), base(0x706567);
    for(float end:{-1.f,1.f})for(float side:{-1.f,1.f}){
        const float inner=b.w-1.115f,rail=b.w-.035f;
        auto level=[&](float t){return b.base-t*fall/reach;};
        auto point=[&](float t,float z,float y){return b.f(end*(b.half+t),level(t)+y,side*z);};
        auto quad=[&](vec3 p,vec3 q,vec3 r,vec3 s,Paint c){
            if(end!=side)std::swap(q,s);
            auto first=bank.vertices.size();
            face(bank,p,q,r,s,c);
            for(auto j=first;j<bank.vertices.size();++j){
                auto& v=bank.vertices[j];
                vec2 d=xz(v.p)-b.f.p;
                float x=dot(d,b.f.u),z=dot(d,b.f.v);
                if(std::abs(v.n.y)>.59f)v.uv={x,z};
                else v.uv={std::abs(dot(xz(v.n),b.f.u))>.7f?z:x,v.p.y};
                if(c.t>64&&v.n.y<.8f)v.part=-1;
            }
        };
        // Chamfer the uprights and leading edge in section.
        auto course=[&](float a,float t,float lo,float hi,float foot,float y0,float y1,
                        float bevel,Paint c,bool first=true,bool last=true){
            auto row=[&](float x,float top){
                return std::array<vec3,6>{point(x,lo,foot),point(x,hi,foot),
                    point(x,hi,top-bevel),point(x,hi-bevel,top),
                    point(x,lo+bevel,top),point(x,lo,top-bevel)};
            };
            auto p=row(a,y0),q=row(t,y1);
            for(int i=0;i<6;++i){
                int j=(i+1)%6;
                quad(p[i],q[i],q[j],p[j],i==0?c.shade(.77f):c);
            }
            if(first){quad(p[0],p[1],p[2],p[5],c);quad(p[5],p[2],p[3],p[4],c);}
            if(last){quad(q[0],q[5],q[2],q[1],c);quad(q[5],q[4],q[3],q[2],c);}
        };
        // The lowest bed goes below the actual bank face. The visible
        // joints are backed by a continuous stone core, including in snow.
        course(-.013f,reach,inner,b.w-.012f,-1.37f,-.012f,-.012f,.006f,base.shade(.78f));
        for(int j=0;j<3;++j){
            float top=-.204f-.388f*j;
            float joint=j==1?.452f:.884f;
            float lip=b.w+.009f+.006f*j;
            course(.002f,joint-.004f,b.w-.048f,lip,top-.384f,top,top,.008f,base.shade(.93f+.046f*j));
            course(joint+.004f,reach,b.w-.048f,lip,top-.384f,top,top,.007f,base.shade(1.07f-.054f*j));
        }
        course(.002f,reach,b.w-.247f,b.w+.096f,-.217f,-.137f,-.137f,.009f,edging.shade(.77f));
        course(.002f,reach,b.w-.241f,b.w+.148f,-.147f,.026f,.022f,.017f,edging);
        constexpr float joint=.677f;
        // A continuous, shallow threshold ties the corners to the slightly
        // crowned dyke. Six dressed stones cross the footpath at each end.
        if(side>0){
            course(.001f,joint-.001f,-inner+.001f,inner-.001f,-.095f,-.009f,-.013f,.003f,base);
            h.floor(b.f.move(end*(b.half+.5f*joint),0),joint,2*inner,b.base,.0f);
        }
        for(int j=0;j<3;++j){
            course(.002f,joint-.004f,inner*j/3+.003f,inner*(j+1)/3-.003f,
                   -.065f,.006f,.012f,.006f,flags.shade(.97f+.025f*j));
        }
        course(.002f,joint-.004f,inner,b.w-.243f,-.065f,.006f,.006f,.006f,flags);
        course(joint+.004f,reach,inner,b.w-.243f,-.065f,.006f,.006f,.006f,flags.shade(.972f));
        // Lower the return into a short toe. The tall part has the same
        // setback as the parapet. The tip is lower than a normal stride.
        constexpr float stations[]={.003f,.212f,.44f,.828f,1.104f,reach};
        constexpr float heights[]={.268f,.266f,.219f,.112f,.063f,.031f};
        for(int j=0;j<5;++j){
            float a=stations[j],t=stations[j+1];
            course(a,t,rail-.128f,rail+.128f,-.021f,heights[j],heights[j+1],
                   .017f,edging.shade(.878f),j==0,j==4);
            if(heights[j]>.11f)
                h.wall(b.f(end*(b.half+a),side*rail),b.f(end*(b.half+t),side*rail),
                       .122f,b.base-.07f,level(a)+heights[j]);
        }
        const float width=b.w-inner;
        h.floor(b.f.move(end*(b.half+.5f*reach),side*(inner+.5f*width)),
                reach,width,level(.5f*reach),-end*fall/reach);
    }
    h.world.add(std::move(bank),0,495,true,0,"bank.duan");
}

void brokenBridge(Site& h,const Arch& b){
    const std::string path="bridges/duan-";
    studioBase(h,b.f,path);
    spanCollision(h,b,1.f);
    duanLandings(h,b);
    // 23 low solid sections per side. The road, lamp bases and pedestrians
    // retain the original axis and grades. No outward name on the river face.
    constexpr float left=.94f,limit=25.f,gap=(limit-left)/11;
    auto station=[&](int j){return j<0?-left+(j+1)*gap:left+j*gap;};
    for(float side:{-1.f,1.f}){
        const float z=side*(b.w-.035f);
        const vec3 origin=b.f(0,b.crown,z);
        appendStudio(h.world,h.m,path+"rim",origin,-side*b.f.u);
        appendStudio(h.world,h.d,path+"script",origin,-side*b.f.u);
        for(int j=-12;j<11;++j){
            const float x=station(j),q=station(j+1),y=b.deck(x),t=b.deck(q);
            h.wall(b.f(x,z),b.f(q,z),.11f,std::min(y,t)-.05f,std::max(y,t)+.619f);
        }
        for(float sign:{-1.f,1.f}){
            h.wall(b.f(sign*limit,z),b.f(sign*b.half,z),.123f,b.base-.07f,b.deck(limit)+.27f);
            const float x=11.5f*sign;
            auto p=b.f.move(x,z-side*.33f);
            ironLight(h,p,b.deck(x),4.48f);
            h.wall(p.p,p.p,.18f*4.48f/4.5f,b.deck(x),b.deck(x)+4);
        }
    }
}
