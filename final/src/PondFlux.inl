// A small periodic density field, with padded, repeated edges, shared
// by mirror and main views. Regenerated in the same time domain as the
// spectrum. No screen history, replay state or per-frame CPU readback.
struct PondFlux {
    static constexpr int span=198,source=244;
    GLuint fbo=0,tile=0;
    std::unique_ptr<Shader> program;
    float energy=0;
    ~PondFlux(){
        glDeleteTextures(1,&tile);
        glDeleteFramebuffers(1,&fbo);
    }
    void build(){
        glGenTextures(1,&tile);
        glBindTexture(GL_TEXTURE_2D,tile);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,span,span,0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tile,0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Cannot allocate caustic density map");
    }
    void render(vec3 sun,vec3 wind,float obscured,float height,float age,bool on,Work& stats,GLuint empty){
        energy=on?(1.f-obscured)*smoothstep(.038f,.125f,sun.y)*(1.f-smoothstep(45.f,121.f,height)):0.f;
        if(energy<=.001f){energy=0;return;}
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,span,span);
        const float zero[4]={};
        glClearBufferfv(GL_COLOR,0,zero);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glBindVertexArray(empty);program->use();
        program->setVec3("sun",sun);
        program->setVec3("wind",wind);
        program->setFloat("seconds",age);
        glDrawArrays(GL_POINTS,0,3*source*source);++stats.draws;
        glDisable(GL_PROGRAM_POINT_SIZE);
        glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
    }
};
