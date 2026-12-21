// Context-bound targets used only by Renderer.cpp.
struct Target {
    GLuint fbo=0,image=0,depth=0,coverage=0;
    GLint rasterSamples=0;
    int w=0,h=0;
    bool texture=false,pairEnabled=false;
    Target()=default;
    Target(const Target&)=delete;
    void release(){
        if(texture){glDeleteTextures(1,&image);glDeleteTextures(1,&depth);}
        else{glDeleteRenderbuffers(1,&image);glDeleteRenderbuffers(1,&depth);}
        if(texture)glDeleteTextures(1,&coverage);
        else glDeleteRenderbuffers(1,&coverage);
        pairEnabled=false;coverage=0;glDeleteFramebuffers(1,&fbo);
        fbo=image=depth=0;w=h=0;rasterSamples=0;
    }
    ~Target(){release();}
    void init(int width,int height,int samples,bool tex,bool needZ=true,bool ids=false){
        if(w==width&&h==height)return;
        release();
        w=width;h=height;texture=tex;
        glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        auto add=[&](GLuint& id,bool z) {
            GLenum slot=z?GL_DEPTH_STENCIL_ATTACHMENT:GL_COLOR_ATTACHMENT0;
            GLenum fmt=z?GL_DEPTH24_STENCIL8:GL_RGBA16F;
            if(tex){
                glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
                glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,z?GL_DEPTH_STENCIL:GL_RGBA,z?GL_UNSIGNED_INT_24_8:GL_HALF_FLOAT,nullptr);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,z?GL_NEAREST:GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,z?GL_NEAREST:GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                glFramebufferTexture2D(GL_FRAMEBUFFER,slot,GL_TEXTURE_2D,id,0);
            }else{
                glGenRenderbuffers(1,&id);glBindRenderbuffer(GL_RENDERBUFFER,id);
                if(samples)glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,fmt,w,h);
                else glRenderbufferStorage(GL_RENDERBUFFER,fmt,w,h);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER,slot,GL_RENDERBUFFER,id);
            }
        };
        add(image,false);if(needZ)add(depth,true);
        glReadBuffer(GL_COLOR_ATTACHMENT0);glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if(ids){
            if(tex){
                glGenTextures(1,&coverage);glBindTexture(GL_TEXTURE_2D,coverage);
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
                for(auto p:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,p,GL_NEAREST);
                for(auto p:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,p,GL_CLAMP_TO_EDGE);
                glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,coverage,0);
            }else{
                glGenRenderbuffers(1,&coverage);glBindRenderbuffer(GL_RENDERBUFFER,coverage);
                if(samples)glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,GL_RGBA8,w,h);
                else glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_RENDERBUFFER,coverage);
            }
            const GLenum slots[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,slots);
            pairEnabled=true;
        }
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Incomplete HDR, reflection or resolve framebuffer");
        // A multisample renderbuffer can round the requested count up.
        // Query once with the completed target bound, including after resize.
        if(samples&&!tex)glGetIntegerv(GL_SAMPLES,&rasterSamples);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void bind()const{
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);
    }
    // The draw-buffer choice lives on the multisample FBO, including
    // across resizes, a lake colour resolve and reflection passes.
    void pairOutput(bool requested){
        if(pairEnabled==requested)return;
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        const GLenum slots[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
        glDrawBuffers(requested?2:1,slots);pairEnabled=requested;
    }
    void resolveTo(const Target& dest)const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,dest.fbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT,GL_NEAREST);
    }
    void resolveIds(const Target& dest)const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,dest.fbo);
        glReadBuffer(GL_COLOR_ATTACHMENT1);glDrawBuffer(GL_COLOR_ATTACHMENT1);
        glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glReadBuffer(GL_COLOR_ATTACHMENT0);glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
};
void bindMap(unsigned unit,GLuint id){
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,id);
}
void set4(Shader& s,const char* name,vec4 v){
    glUniform4fv(glGetUniformLocation(s.handle(),name),1,&v.x);
}
void environment(Shader& s,const Frame& f,const Daylight& d,bool island){
    set4(s,"season",f.season);s.setBool("island",island);
    s.setVec3("sun",f.sun);s.setVec3("beam",d.beam);s.setVec3("zenith",d.zenith);
    s.setVec3("horizon",d.horizon);s.setVec3("scatter",d.scatter);
    s.setVec3("lakeTint",d.lake);s.setVec3("absorption",d.absorption);
    s.setVec3("skyFill",d.skyFill);s.setVec3("groundFill",d.groundFill);
    s.setFloat("haze",f.mist?d.haze:0);s.setFloat("breeze",d.breeze);
    s.setFloat("seconds",f.seconds);s.setVec3("hand",f.hand);
}
struct LakeGrid {
    GLuint vao=0,vbo=0,ebo=0;
    GLsizei n=0;
    void release(){
        glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ebo);
        vao=vbo=ebo=0;n=0;
    }
    void build(bool eco) {
        release();
        // A fixed high density lake by the shore. Stretch only the exterior
        // rings so no patch seam follows a moving camera.
        int half=eco?106:169;
        std::vector<float> axis;
        for(int i=-half-50;i<=half+50;++i){
            int offset=std::abs(i)-half;
            float q=offset<=0?23.8f*std::abs(i)/half:23.8f+.17f*offset+.0029f*offset*offset*offset;
            axis.push_back(i<0?-q:q);
        }
        auto len=unsigned(axis.size());
        std::vector<vec2> xz;
        std::vector<unsigned> indices;
        for(unsigned j=0;j<len;++j)for(unsigned i=0;i<len;++i) {
            auto k=j*len+i;
            xz.emplace_back(axis[i],axis[j]);
            if(i+1<len&&j+1<len)indices.insert(indices.end(),{k,k+len,k+len+1,k,k+len+1,k+1});
        }
        n=GLsizei(indices.size());
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(xz.size()*sizeof(vec2)),xz.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indices.size()*sizeof(unsigned)),indices.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(vec2),nullptr);
        glBindVertexArray(0);
    }
    ~LakeGrid(){release();}
};
