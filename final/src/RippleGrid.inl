// Vertex positions are evaluated about the current eye in world space.
// Reuse one immutable grid. At altitude, or outside the DEM's water
// footprint, the same four outer vertices cover the complete lake.
struct RippleGrid {
    static constexpr int n=176;
    GLuint vao=0,ebo=0;
    RippleGrid()=default;
    RippleGrid(const RippleGrid&)=delete;
    ~RippleGrid(){
        if(vao)--meshArrays;
        glDeleteVertexArrays(1,&vao);
        glDeleteBuffers(1,&ebo);
    }
    size_t build(){
        static_assert((n+1)*(n+1)<65536&&n%2==0);
        std::vector<GLushort> index;
        index.reserve(6*n*n);
        for(int y=0;y<n;++y)for(int x=0;x<n;++x){
            int a=y*(n+1)+x,b=a+1,c=b+n+1,d=c-1;
            for(int i:{a,b,c,a,c,d})index.push_back(GLushort(i));
        }
        glGenVertexArrays(1,&vao);++meshArrays;
        glGenBuffers(1,&ebo);
        glBindVertexArray(vao);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(index.size()*sizeof(GLushort)),index.data(),GL_STATIC_DRAW);
        glBindVertexArray(0);
        return index.size()*sizeof(GLushort);
    }
    unsigned draw(Shader& program,vec3 eye,GLuint empty,bool chart){
        bool local=eye.y<58.f&&eye.x>-3264.f&&eye.x<1544.f&&eye.z>-2754.f&&eye.z<2424.f&&!chart;
        program.setInt("cells",local?n:0);
        if(local){
            glBindVertexArray(vao);
            glDrawElements(GL_TRIANGLES,6*n*n,GL_UNSIGNED_SHORT,nullptr);
            glBindVertexArray(empty);
            return 2*n*n;
        }
        glBindVertexArray(empty);
        glDrawArrays(GL_TRIANGLES,0,6);
        return 2;
    }
};
