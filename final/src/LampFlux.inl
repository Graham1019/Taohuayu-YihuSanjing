// Preserve sub-pixel lanterns at the lake's scale. Lamps are sampled
// from the model, and the same field is projected from both eyes. One
// additive draw per lit view, without touching depth, film or identity.
struct LampFlux {
    GLuint vao=0,vbo=0;
    GLsizei count=0;
    std::unique_ptr<Shader> program;
    ~LampFlux(){
        if(vao)--meshArrays;
        glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
    }
    size_t build(const std::vector<vec4>& samples){
        count=GLsizei(samples.size());
        if(!count)return 0;
        size_t bytes=samples.size()*sizeof(vec4);
        glGenVertexArrays(1,&vao);++meshArrays;glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),samples.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(vec4),nullptr);
        glVertexAttribDivisor(0,1);
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);
        return bytes;
    }
    void render(DrawStats& stats,const mat4& vp,vec3 viewport,bool flip){
        program->setMat4("vp",vp);
        program->setVec3("screen",viewport);
        if(!flip)glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
        glBindVertexArray(vao);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,count);
        glDisable(GL_BLEND);glDepthMask(GL_TRUE);
        if(!flip){
            const GLenum slots[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,slots);
        }
        stats.instances+=unsigned(count);stats.triangles+=2u*unsigned(count);++stats.draws;
    }
};
