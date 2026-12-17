// Included inside Renderer.cpp's anonymous namespace. All ownership and GL
// submission stay on this context, even when the model is built on another thread.
struct WestUnit {
    GLuint vao=0,vbo=0,ebo=0,streams[3]{},views[3]{};
    GLsizei count=0;
    vec3 center{},halfBox{};
    float nearD=0,farD=0;
    bool casts=false,plants=false,kinetic=false,used=false;
    size_t cursor=0;
    std::vector<wl::Instance> visible,previous[3];
    WestUnit()=default;
    WestUnit(const WestUnit&)=delete;
    ~WestUnit(){
        if(vao)--meshArrays;
        for(GLuint name:views)if(name)--meshArrays;
        glDeleteVertexArrays(1,&vao);glDeleteVertexArrays(3,views);
        glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ebo);glDeleteBuffers(3,streams);
    }
    void describe(GLuint name,GLuint stream){
        glBindVertexArray(name);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        auto attrib=[](int i,int n,int stride,size_t offset){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<const void*>(offset));
        };
        attrib(0,3,sizeof(Vertex),offsetof(Vertex,p));attrib(1,3,sizeof(Vertex),offsetof(Vertex,n));
        attrib(2,2,sizeof(Vertex),offsetof(Vertex,uv));attrib(3,3,sizeof(Vertex),offsetof(Vertex,color));
        attrib(4,2,sizeof(Vertex),offsetof(Vertex,kind));
        if(stream){
            glBindBuffer(GL_ARRAY_BUFFER,stream);
            static_assert(sizeof(wl::Instance)==3*sizeof(vec4));
            for(int j=0;j<3;++j){attrib(5+j,4,sizeof(wl::Instance),sizeof(vec4)*j);glVertexAttribDivisor(5+j,1);}
        }
    }
    bool upload(wl::Batch& b,size_t& budget){
        auto& m=b.mesh;
        size_t nv=m.vertices.size()*sizeof(Vertex),ni=m.indices.size()*sizeof(unsigned);
        if(nv==0||ni==0)return true;
        if(!vao){
            vec3 lo(1e8f),hi(-1e8f);
            for(const auto& v:m.vertices){
                lo=min(lo,v.p);hi=max(hi,v.p);
                plants=plants||v.kind>=32.f;
                kinetic=kinetic||v.kind==wl::Bird||v.kind==wl::Hull||v.kind==wl::Fish;
            }
            center=(lo+hi)*.5f;halfBox=(hi-lo)*.5f+vec3(.24f);
            nearD=b.near;farD=b.far;casts=b.casts;count=GLsizei(m.indices.size());
            glGenVertexArrays(1,&vao);++meshArrays;
            glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
            describe(vao,0);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(nv),nullptr,GL_STATIC_DRAW);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(ni),nullptr,GL_STATIC_DRAW);
        }
        glBindVertexArray(vao);
        if(cursor<nv){
            glBindBuffer(GL_ARRAY_BUFFER,vbo);
            size_t n=std::min(budget,nv-cursor);
            glBufferSubData(GL_ARRAY_BUFFER,GLintptr(cursor),GLsizeiptr(n),
                reinterpret_cast<const unsigned char*>(m.vertices.data())+cursor);
            cursor+=n;budget-=n;
        }
        if(cursor>=nv&&budget>0){
            size_t n=std::min(budget,nv+ni-cursor);
            glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,GLintptr(cursor-nv),GLsizeiptr(n),
                reinterpret_cast<const unsigned char*>(m.indices.data())+(cursor-nv));
            cursor+=n;budget-=n;
        }
        if(cursor<nv+ni)return false;
        // Model metadata, colliders, CPU height queries and instances survive.
        // The context now owns the only copy of the immutable vertex arrays.
        Mesh{}.vertices.swap(m.vertices);Mesh{}.indices.swap(m.indices);
        return true;
    }
    void draw(DrawStats& w,const int pass,bool instances){
        if(!count)return;
        size_t n=instances?visible.size():1;
        if(!n)return;
        if(instances){
            if(!views[pass]){
                glGenVertexArrays(1,&views[pass]);++meshArrays;
                glGenBuffers(1,&streams[pass]);describe(views[pass],streams[pass]);
            }
            auto& prior=previous[pass];
            size_t bytes=n*sizeof(wl::Instance);
            if(prior.size()!=n||std::memcmp(prior.data(),visible.data(),bytes)){
                glBindBuffer(GL_ARRAY_BUFFER,streams[pass]);
                glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),visible.data(),GL_DYNAMIC_DRAW);
                w.uploaded+=bytes;prior=visible;
            }
            glBindVertexArray(views[pass]);
            glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr,GLsizei(n));
            w.instances+=unsigned(n);
        }else{
            glBindVertexArray(vao);
            glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
        }
        ++w.draws;w.triangles+=n*count/3;
    }
};
struct WestLight {
    vec3 zenith{},horizon{},solar{},sky{},scattering{},sun{},wind{};
    float obscured=0,air=0;
    vec4 hours{},climate{};
    const wl::Weather& weather;
    explicit WestLight(const Frame& f):weather(f.west->weather){
        auto w=weather.cover;
        hours=weather.light;
        wind=weather.wind(f.hand);
        sun=weather.sun();
        climate={w.y,w.z,w.w,weather.wet};
        obscured=dot(w,vec4(0,.994f,.816f,.961f));
        float night=hours.z;
        auto time=[&](vec3 a,vec3 b,vec3 c,vec3 d){return a*hours.x+b*hours.y+c*hours.z+d*hours.w;};
        vec3 grey=time({.374f,.498f,.547f},{.246f,.181f,.213f},{.015f,.029f,.052f},{.438f,.37f,.374f});
        grey*=1.f+.32f*w.w+.21f*w.z;
        zenith=mix(time({.033f,.172f,.371f},{.053f,.062f,.184f},{.002f,.0065f,.023f},{.117f,.258f,.401f}),grey*.598f,obscured);
        horizon=mix(time({.709f,.866f,.89f},{1.266f,.492f,.206f},{.074f,.123f,.18f},{1.024f,.652f,.456f}),grey*1.39f,obscured);
        solar=time({2.38f,2.09f,1.72f},{2.986f,1.179f,.461f},{.17f,.257f,.451f},{2.286f,1.372f,.836f})*
            (1.f-obscured*.925f);
        sky=time({.429f,.556f,.673f},{.394f,.309f,.379f},{.061f,.094f,.172f},{.483f,.478f,.52f});
        sky+=grey*(.74f*obscured+.24f*weather.snow);
        sky*=1.f-obscured*night*.41f;
        scattering=mix(time({.357f,.536f,.667f},{.663f,.351f,.291f},{.044f,.077f,.126f},{.702f,.676f,.673f}),
            grey*1.348f,obscured);
        air=dot(w,vec4(.000218f,.000768f,.000386f,.000941f))+.000046f*f.season.y;
    }
};
struct WestGPU {
    Path assets;
    std::unique_ptr<Shader> solid,foliage,depth,leafDepth,sky,water,rain;
    std::vector<std::unique_ptr<WestUnit>> units;
    struct GroupInfo {
        size_t first=0;
        std::vector<unsigned char> previous;
    };
    std::vector<GroupInfo> prototypes;
    std::vector<wl::Batch*> sources;
    size_t next=0,uploaded=0;
    GLuint leaves=0,ink=0,plaques=0,roof=0,roofFBO=0;
    static constexpr int roofSize=1024;
    vec4 roofBounds{1e6,1e6,1.f/112.f,0};
    int stage=0;
    bool ready=false;
    explicit WestGPU(const Path& dir):assets(dir){}
    ~WestGPU(){
        GLuint names[]={leaves,ink,plaques,roof};
        glDeleteTextures(4,names);glDeleteFramebuffers(1,&roofFBO);
    }
    void roofMap(){
        glGenTextures(1,&roof);glBindTexture(GL_TEXTURE_2D,roof);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,roofSize,roofSize,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&roofFBO);glBindFramebuffer(GL_FRAMEBUFFER,roofFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,roof,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to prepare rain exposure map");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void programs(std::unique_ptr<Shader>& shader,std::string v,std::string f){
        shader=std::make_unique<Shader>(assets/"shaders"/v,assets/"shaders"/f);
        shader->use();
        const char* slots[]={"paper","meadow","moss","dust","shadowMap","behind","zBuffer","mirror","rooftops","foliageMap","epigraphy"};
        for(int i=0;i<11;++i)shader->setInt(slots[i],i);
    }
    static GLuint pixels(std::vector<unsigned char>& source,int size,int levels){
        if(source.size()!=unsigned(size*size*4))throw std::runtime_error("Invalid procedural foliage or noise map");
        GLuint name;glGenTextures(1,&name);glBindTexture(GL_TEXTURE_2D,name);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,source.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        std::vector<unsigned char>().swap(source);
        return name;
    }
    bool pump(wl::World& w,size_t budget){
        if(ready)return true;
        glActiveTexture(GL_TEXTURE0);
        auto registerUnit=[&](wl::Batch& b){
            sources.push_back(&b);
            units.push_back(std::make_unique<WestUnit>());
        };
        switch(stage++){
        case 0:programs(solid,"west.vert","west.frag");break;
        case 1:programs(foliage,"plant.vert","plant.frag");break;
        case 2:programs(depth,"west.vert","westDepth.frag");break;
        case 3:programs(leafDepth,"plant.vert","plantDepth.frag");break;
        case 4:programs(sky,"westSky.vert","westSky.frag");break;
        case 5:programs(water,"westLake.vert","westLake.frag");break;
        case 6:programs(rain,"rain.vert","rain.frag");break;
        case 7:plaques=texture(assets/"plaques.png");roofMap();break;
        case 8:leaves=pixels(w.leaves,1024,5);break;
        case 9:
            ink=pixels(w.noise,512,9);
            for(auto& b:w.model.batches)registerUnit(b);
            for(auto& g:w.model.groups){
                prototypes.push_back({sources.size(),{}});
                for(auto& b:g.levels)registerUnit(b);
            }
            break;
        default:
            const size_t initial=budget;
            while(budget&&next<units.size()&&units[next]->upload(*sources[next],budget))++next;
            uploaded+=initial-budget;
            if(next==units.size()){
                ready=true;
                std::cout<<"West Lake uploaded "<<uploaded<<" bytes in "<<stage<<" stages, "<<units.size()<<" mesh sets"<<std::endl;
            }
            break;
        }
        glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("GL upload rejected");
        return ready;
    }
    mat4 projection{1},sunlight{1},view{1},reflection{1};
    vec3 sunOrigin{},direction{},right{},up{},eye{};
    float tangent=1,aspect=1;
    int shadowSize=0;
    bool eco=false;
    void cameras(const Frame& f,int size,const WestLight& d){
        eye=f.camera.eye;
        aspect=float(f.width)/float(f.height);
        direction=f.camera.forward();right=f.camera.right();up=cross(right,direction);
        tangent=tan(radians(f.camera.fov)*.5f);
        projection=perspective(radians(f.camera.fov),aspect,wl::nearClip(eye.y),wl::farClip);
        view=projection*lookAt(vec3(0),direction,vec3(0,1,0));
        reflection=view*scale(mat4(1),vec3(1,-1,1));
        float width=clamp(42.f+12.f*(tangent-.46f)+.33f*max(0.f,eye.y-10),16.f,190.f);
        if(distance(eye,f.west->tea)<2.6f)width=10.5f;
        if(distance(eye,f.west->bell)<6.f)width=16.f;
        float reach=width*2.f+112.f;
        sunOrigin=eye+direction*(width*.47f);
        if(eye.y>64&&direction.y<-.25f)sunOrigin=eye-direction*(eye.y/direction.y);
        sunlight=ortho(-width,width,-width,width,1.f,2*reach+1)*
            lookAt(d.sun*reach,vec3(0),vec3(0,1,0));
        auto point=sunlight*vec4(-sunOrigin,1);
        for(int i:{0,1})sunlight[3][i]+=std::round(point[i]*.5f*size)*2.f/size-point[i];
        shadowSize=size;
        lastSun=d.sun;
    }
    vec3 lastSun{};
    void set(Shader& s,const Frame& f,const WestLight& d,vec3 from,bool mirror){
        s.use();
        s.setVec3("eye",from);s.setVec3("sun",d.sun);s.setVec3("wind",d.wind);
        s.setVec3("zenith",d.zenith);s.setVec3("horizon",d.horizon);s.setVec3("diffuseSky",d.sky);
        s.setVec3("solar",d.solar);s.setVec3("hazeColor",d.scattering);
        set4(s,"season",f.season);set4(s,"hours",d.hours);set4(s,"climate",d.climate);
        s.setFloat("seconds",f.seconds);s.setFloat("snow",d.weather.snow);
        s.setFloat("night",d.hours.z);s.setFloat("obscured",d.obscured);
        s.setFloat("air",d.air);s.setFloat("haze",d.weather.visibility);
        s.setBool("study",f.west->grey);s.setBool("economy",eco);
        s.setVec3("shadowOrigin",sunOrigin);s.setMat4("sunlight",sunlight);
        s.setFloat("stepShadow",1.f/float(shadowSize));set4(s,"roofBounds",roofBounds);
        s.setFloat("bellTime",f.west->bellAge);
        vec3 warp{1,mirror?-1.f:1.f,1};
        s.setVec3("along",direction*warp);s.setVec3("above",up*warp*tangent);
        s.setVec3("across",right*(aspect*tangent));
    }
    void chooseLevels(const Frame& frame){
        auto& groups=frame.west->model.groups;
        float lensBias=clamp(tangent/.472f,.35f,1.247f)*(eco?1.36f:1.f);
        for(unsigned j=0;j<groups.size();++j){
            auto& g=groups[j];auto& meta=prototypes[j];
            auto& old=meta.previous;
            old.resize(g.instances.size(),255);
            if(g.levels.empty())continue;
            float maxD=g.levels.back().far;
            for(size_t i=0;i<g.instances.size();++i){
                auto& b=g.instances[i].posScale;
                vec3 pos=vec3(b);
                float dx=pos.x-eye.x,dz=pos.z-eye.z;
                float r=g.radius*b.w;
                if(dx*dx+dz*dz>(maxD+r)*(maxD+r)){old[i]=255;continue;}
                auto delta=eye-pos;
                float d=std::max(.0f,length(delta)-r);
                if(g.levels.size()>1)d*=lensBias;
                auto lod=old[i];
                if(lod<g.levels.size()&&d>=g.levels[lod].near*.961f&&d<g.levels[lod].far*1.039f)continue;
                old[i]=255;
                for(unsigned level=0;level<g.levels.size();++level){
                    auto& b=g.levels[level];
                    if(d>=b.near&&d<b.far){old[i]=static_cast<unsigned char>(level);break;}
                }
            }
        }
    }
    void submit(const Frame& frame,const WestLight& d,DrawStats& stats,int pass,const mat4& vp,vec3 origin,GLuint empty) {
        const bool roofPass=pass==3,casting=pass==0||roofPass,flip=pass==1;
        const Frustum cut(vp);
        auto& model=frame.west->model;
        if(!casting)glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        else glClear(GL_DEPTH_BUFFER_BIT);
        if(flip)glEnable(GL_CLIP_DISTANCE0);
        if(!roofPass){
            for(size_t j=0;j<model.groups.size();++j){
                auto& meta=prototypes[j];
                const auto& group=model.groups[j];
                for(size_t k=0;k<group.levels.size();k++)units[meta.first+k]->visible.clear();
                for(size_t k=0;k<group.instances.size();++k){
                    auto lod=meta.previous[k];
                    if(lod==255)continue;
                    WestUnit& unit=*units[meta.first+lod];
                    if(casting&&!unit.casts)continue;
                    const auto& x=group.instances[k];float scale=x.posScale.w;
                    vec3 p=vec3(x.posScale)+group.center*scale;
                    float r=group.radius*scale+.38f;
                    if(flip&&p.y+r<0)continue;
                    if(cut.intersects(p-origin,r))unit.visible.push_back(x);
                }
            }
        }
        // Transfer no per-object uniforms. One program per family, with the
        // exact same level of detail in the mirror and depth passes.
        for(int family=0;family<(roofPass?1:2);++family){
            Shader& shader=*(family?(casting?leafDepth:foliage):(casting?depth:solid));
            set(shader,frame,d,origin,flip);
            shader.setMat4("vp",vp);shader.setVec3("origin",origin);
            shader.setBool("instanced",false);
            if(roofPass)shader.setFloat("snow",0);
            for(size_t j=0;j<model.batches.size();++j){
                WestUnit& u=*units[j];
                if(int(u.plants)!=family||!u.count||(casting&&!u.casts))continue;
                if(flip&&u.center.y+u.halfBox.y<0)continue;
                vec2 delta=max(abs(wl::xz(eye-u.center))-wl::xz(u.halfBox),vec2(0));
                float dist=length(delta);
                float bias=u.used?1.032f:1.f;
                if(dist<u.nearD||dist>=u.farD*bias){u.used=false;continue;}
                u.used=true;
                vec3 p=u.center-origin;
                bool intersects=true;
                for(auto plane:cut.planes)if(dot(plane,vec4(p,1)) < -dot(abs(vec3(plane)),u.halfBox)){
                    intersects=false;break;
                }
                if(intersects)u.draw(stats,pass,false);
            }
            if(!roofPass){
                shader.setBool("instanced",true);
                for(size_t j=model.batches.size();j<units.size();++j){
                    WestUnit& u=*units[j];
                    if(int(u.plants)!=family||u.visible.empty())continue;
                    stats.visible+=unsigned(u.visible.size());
                    u.draw(stats,pass,true);
                }
            }
        }
        if(flip)glDisable(GL_CLIP_DISTANCE0);
        if(!casting){
            set(*sky,frame,d,origin,flip);
            glBindVertexArray(empty);glDrawArrays(GL_TRIANGLES,0,3);
            ++stats.draws;++stats.triangles;
        }
    }
    void waterPass(const Frame& f,const WestLight& d,Work& w,GLuint empty,Target& hdr,Target& opaque,Target& mirror){
        hdr.resolveTo(opaque);hdr.bind();
        bindMap(5,opaque.image);bindMap(6,opaque.depth);bindMap(7,mirror.image);
        set(*water,f,d,eye,false);
        auto& room=*f.west;
        water->setMat4("vp",view);
        water->setVec3("axisX",right);water->setVec3("axisY",up);
        water->setFloat("nearClip",wl::nearClip(eye.y));water->setFloat("farClip",wl::farClip);
        set4(*water,"hull",room.boatWake);
        water->setFloat("speed",room.cruise.aboard?room.cruise.speed:0);
        auto array=[&](const char* name,const char* counter,int count,const vec4* data){
            water->setInt(counter,count);
            if(count)glUniform4fv(glGetUniformLocation(water->handle(),name),count,&data->x);
        };
        array("ripples[0]","rippleCount",int(room.rings.size()),room.rings.data());
        std::array<vec4,12> koi{};
        int count=0;
        if(distance(wl::xz(eye),room.shoal)<54)for(auto& a:room.fish){
            float age=std::fmod(f.seconds+a.phase,2.34f);
            if(a.depth<.18f&&age<1.73f&&count<12)koi[count++]=vec4(a.p-a.v*age,age,1.-(a.depth-.12f)*9.f);
        }
        array("shoal[0]","koiCount",count,koi.data());
        glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glBindVertexArray(empty);glDrawArrays(GL_TRIANGLES,0,6);
        glDisable(GL_STENCIL_TEST);
        w.waterFaces=2;w.triangles+=2;w.draws++;
        bindMap(5,0);bindMap(6,0);bindMap(7,0);
        if((d.climate.x>.001f||d.climate.z>.001f)&&!room.grey){
            // Transparent precipitation is explicitly excluded from ID,
            // stencil and depth. A drop crossing the spout cannot select it.
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            set(*rain,f,d,eye,false);
            rain->setVec3("across",right);rain->setVec3("above",up);rain->setMat4("vp",view);
            int drops=d.climate.x>.001f?(eco?12400:22500):0;
            int flakes=d.climate.z>.001f?(eco?18600:30900):0;
            rain->setInt("drops",drops);
            glDrawArrays(GL_TRIANGLES,0,(drops+flakes)*6);
            glDisable(GL_BLEND);glDepthMask(GL_TRUE);
            const GLenum slots[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,slots);
            w.flakes=drops+flakes;w.triangles+=w.flakes*2;w.draws++;
        }
    }
    template<class Mark>
    void draw(const Frame& frame,Work& work,Mark mark,Target& hdr,Target& opaque,Target& mirror,
              GLuint shadowFBO,GLuint shadow,GLuint empty,const GLuint* textures,bool cheap,int size){
        const WestLight day(frame);
        eco=cheap;
        cameras(frame,size,day);
        chooseLevels(frame);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
        bindMap(0,ink);for(int i=1;i<=3;++i)bindMap(i,textures[i]);
        bindMap(4,0);bindMap(8,0);bindMap(9,leaves);bindMap(10,plaques);
        if((day.climate.w>.002f||day.climate.x>.002f||day.climate.z>.002f||day.weather.snow>.002f)&&
           distance(vec2(roofBounds),wl::xz(eye))>18){
            roofBounds.x=round(eye.x/12.f)*12.f;roofBounds.y=round(eye.z/12.f)*12.f;
            glBindFramebuffer(GL_FRAMEBUFFER,roofFBO);glViewport(0,0,roofSize,roofSize);
            mat4 plan=ortho(-56.f,56.f,-56.f,56.f,0.f,576.f)*lookAt(vec3(0),vec3(0,-1,0),vec3(0,0,-1));
            submit(frame,day,work,3,plan,vec3(roofBounds.x,512,roofBounds.y),empty);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,shadowFBO);glViewport(0,0,size,size);
        submit(frame,day,work,0,sunlight,sunOrigin,empty);
        work.shadows=work.draws;work.shadowTriangles=work.triangles;mark(0);
        bindMap(4,shadow);bindMap(8,roof);
        mirror.bind();submit(frame,day,work.reflected,1,reflection,eye*vec3(1,-1,1),empty);
        work.reflectW=mirror.w;work.reflectH=mirror.h;mark(1);
        hdr.bind();submit(frame,day,work.mainPass,2,view,eye,empty);
        auto& m=work.mainPass;auto& r=work.reflected;
        work.draws+=m.draws+r.draws;work.uploaded+=m.uploaded+r.uploaded;
        work.triangles+=m.triangles+r.triangles;work.visible=m.visible;
        work.instances+=m.instances+r.instances;mark(2);
        waterPass(frame,day,work,empty,hdr,opaque,mirror);
        mark(3);
    }
};
