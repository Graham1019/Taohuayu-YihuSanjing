// A snapped, local diffuse-visibility cache, in world metres. Direct light
// and mirror geometry continue to use the actual light-space depth maps.
// RGB stores root contact, evergreen cover, and deciduous cover respectively.
// Alpha shares this ground projection with low garden lamps.
struct RootLight {
    static constexpr int resolution=1024;
    GLuint map=0,fbo=0,vao=0,vbo=0;
    std::unique_ptr<Shader> program;
    vec3 tile{1000000.f,1000000.f,1.f/128.f};
    std::vector<vec4> stamps;

    ~RootLight(){
        if(vao)--meshArrays;
        glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
        glDeleteTextures(1,&map);glDeleteFramebuffers(1,&fbo);
    }
    void build(){
        glGenTextures(1,&map);glBindTexture(GL_TEXTURE_2D,map);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,resolution,resolution,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,map,0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to cache diffuse root shade");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glGenVertexArrays(1,&vao);++meshArrays;glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(vec4),nullptr);
        glVertexAttribDivisor(0,1);glBindVertexArray(0);
    }
    void update(const Frame& frame,Work& work){
        auto xz=wl::xz(frame.camera.eye);
        if(!frame.hideSelection&&distance(vec2(tile),xz)<=16.f)return;
        tile=vec3(round(xz/16.f)*16.f,tile.z);
        stamps.clear();
        // Once per tile change. Extra margin exceeds the largest crown.
        for(const auto& root:frame.west->model.roots){
            if(std::abs(root.x-tile.x)<80.f&&std::abs(root.y-tile.y)<80.f)
                stamps.push_back(root);
        }
        work.rootStamps=unsigned(stamps.size());
        for(const auto& lamp:frame.west->model.pathLights){
            if(std::abs(lamp.x-tile.x)<76.f&&std::abs(lamp.z-tile.y)<76.f)
                stamps.emplace_back(lamp.x,lamp.z,-lamp.w,0.f);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,resolution,resolution);
        const float zero[4]={};
        glClearBufferfv(GL_COLOR,0,zero);
        if(stamps.empty())return;
        program->use();program->setVec3("tile",tile);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        auto bytes=stamps.size()*sizeof(vec4);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),stamps.data(),GL_STREAM_DRAW);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,GLsizei(stamps.size()));
        glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
        glBindVertexArray(0);
        ++work.draws;work.triangles+=2*stamps.size();
        work.instances+=stamps.size();work.uploaded+=bytes;
    }
};
