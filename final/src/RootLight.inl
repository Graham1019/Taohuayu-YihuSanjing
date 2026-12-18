// World-space visibility and contact. Three independently snapped layers
// let a 128 m canopy cache share a sampler with 32 m pedestrian occlusion
// and 12.8 m of heel / toe detail. Camera translation never moves a mark.
struct RootLight {
    static constexpr int resolution=1024;
    GLuint map=0,fbo=0,vao=0,vbo=0;
    std::unique_ptr<Shader> program;
    vec3 tile{1e6f,1e6f,1.f/128.f},nearGround{1e6f,1e6f,1.f/32.f},printTile{1e6f,1e6f,1.f/12.8f};
    bool visitors=false,hasPrints=false;
    struct Stamp {vec4 place,orientation,paint;};
    std::vector<Stamp> stamps;
    std::vector<vec4> footprints;
    ~RootLight(){
        if(vao)--meshArrays;
        glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
        glDeleteTextures(1,&map);glDeleteFramebuffers(1,&fbo);
    }
    void bind(bool sample)const{
        glActiveTexture(GL_TEXTURE13);
        glBindTexture(GL_TEXTURE_2D_ARRAY,sample?map:0);
    }
    void build(){
        static_assert(sizeof(Stamp)==3*sizeof(vec4));
        glGenTextures(1,&map);bind(true);
        const auto t=GL_TEXTURE_2D_ARRAY;
        glTexImage3D(t,0,GL_RGBA16F,resolution,resolution,3,0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(t,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(t,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,map,0,0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to cache diffuse contact");
        glBindFramebuffer(GL_FRAMEBUFFER,0);bind(false);glActiveTexture(GL_TEXTURE0);
        glGenVertexArrays(1,&vao);++meshArrays;glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        for(unsigned i=0;i<3;++i){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,4,GL_FLOAT,GL_FALSE,sizeof(Stamp),reinterpret_cast<void*>(i*sizeof(vec4)));
            glVertexAttribDivisor(i,1);
        }
        glBindVertexArray(0);
    }
    void drawLayer(Work& work,int layer,vec3 projection){
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,map,0,layer);
        glViewport(0,0,resolution,resolution);
        const float zero[4]={};
        glClearBufferfv(GL_COLOR,0,zero);
        if(stamps.empty())return;
        program->use();program->setVec3("tile",projection);program->setInt("layer",layer);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        auto bytes=stamps.size()*sizeof(Stamp);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),stamps.data(),GL_STREAM_DRAW);
        glDisable(GL_DEPTH_TEST);
        if(layer==2)glDisable(GL_BLEND);
        else{
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE,layer?GL_ONE_MINUS_SRC_ALPHA:GL_ONE);
        }
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,GLsizei(stamps.size()));
        glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
        glBindVertexArray(0);
        ++work.draws;work.triangles+=2*stamps.size();
        work.instances+=stamps.size();work.uploaded+=bytes;
    }
    void shade(const wl::World& lake){
        auto add=[&](vec3 p,vec2 u,vec2 size,float strength,float grade=0.f,float power=2.f){
            stamps.push_back({vec4(wl::xz(p),size),vec4(u,p.y,grade),{strength,power,0,0}});
        };
        if(!visitors||!lake.observerBase)return;
        for(unsigned j=lake.observerBase;j<lake.windowGroup;++j){
            for(const auto& b:lake.model.groups[j].instances){
                auto p=vec3(b.posScale);
                if(distance(wl::xz(p),vec2(nearGround))>30.f)continue;
                vec4 q=b.rotation;
                vec3 axis=vec3(1-2*(q.y*q.y+q.z*q.z),2*(q.x*q.y+q.w*q.z),2*(q.x*q.z-q.w*q.y));
                vec2 u=normalize(wl::xz(axis));
                if(j==lake.coachGroup){
                    // Diffuse exclusion by the chassis plus the four contact
                    // patches. The printed height follows the surveyed grade.
                    float grade=axis.y/length(wl::xz(axis));
                    add(p,u,{4.98f,1.86f},.973f,grade,6.f);
                    for(float x:{-2.276f,2.276f})for(float z:{-.99f,.99f})
                        add(p+axis*x+wl::at(vec2(-u.y,u.x)*z,0),u,{.517f,.413f},.925f,grade);
                    continue;
                }
                if(j>=lake.observerBase+wl::World::observerKinds){
                    add(p,u,{1.23f,.361f},.314f);
                    for(float x:{-.638f,.641f})add(p+axis*x,u,{.224f,.167f},.69f);
                    continue;
                }
                int kind=int(j-lake.observerBase);
                float k=b.posScale.w;
                vec2 right(-u.y,u.x);
                const float along[]={-.103f,-.052f,.044f,.058f,-.022f};
                const float apart[]={.152f,.113f,.087f,.113f,.087f};
                add(p,u,vec2(.624f,.648f)*k,.436f);
                for(float s:{-1.f,1.f}){
                    auto heel=wl::xz(p)+k*s*(along[kind]*u+apart[kind]*right);
                    auto toe=normalize(u+right*(.173f*s));
                    add(wl::at(heel,p.y),toe,vec2(.254f,.127f)*k,.966f,0,2.28f);
                }
            }
        }
    }
    void update(const Frame& frame,Work& work){
        auto xz=wl::xz(frame.camera.eye);
        auto& lake=*frame.west;
        if(frame.hideSelection||distance(vec2(tile),xz)>16.f){
            tile=vec3(round(xz/16.f)*16.f,tile.z);
            stamps.clear();
            for(const auto& root:lake.model.roots){
                if(std::abs(root.x-tile.x)<80.f&&std::abs(root.y-tile.y)<80.f)
                    stamps.push_back({root,{},{}});
            }
            work.rootStamps=unsigned(stamps.size());
            for(const auto& l:lake.model.pathLights){
                if(std::abs(l.x-tile.x)<76.f&&std::abs(l.z-tile.y)<76.f)
                    stamps.push_back({{l.x,l.z,-l.w,0.f},{},{}});
            }
            drawLayer(work,0,tile);
        }
        const bool people=lake.visitors&&!lake.chart;
        if(frame.hideSelection||distance(vec2(nearGround),xz)>4.f||people!=visitors){
            visitors=people;
            nearGround=vec3(round(xz/4.f)*4.f,nearGround.z);
            stamps.clear();shade(lake);
            drawLayer(work,1,nearGround);
        }
        // An empty layer is cleared once, not on every dry frame.
        if(hasPrints||!lake.trail.stamps.empty()||printTile.x>900000.f){
            printTile=vec3(round(xz/1.6f)*1.6f,printTile.z);
            stamps.clear();
            footprints.clear();
            if(!lake.chart)for(auto& foot:lake.trail.stamps){
                vec2 p=wl::xz(foot.p);
                if(distance(p,vec2(printTile))>9.5f)continue;
                // This small layer only indexes the shoe transform. Shade
                // the actual contours at screen resolution on the pavement.
                footprints.emplace_back(p,foot.axis);
                float index=float(footprints.size())*foot.side;
                stamps.push_back({{p,.178f,.087f},{foot.axis,foot.p.y,0.f},
                                  {index,foot.pressure,foot.moisture,0.f}});
            }
            hasPrints=!stamps.empty();
            drawLayer(work,2,printTile);
        }
    }
};
