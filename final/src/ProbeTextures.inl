// Sparse visibility field. The pages and probes share no sampler units
// with other targets in a single shader. Slice the upload to the same
// per-frame staging budget as the scene, then release both host buffers.
struct ProbeTextures {
    using Grid=wl::SkyVolume;
    GLuint pages=0,probes=0;
    int zPage=0,zProbe=0;
    ~ProbeTextures(){
        glDeleteTextures(1,&pages);glDeleteTextures(1,&probes);
    }
    static void allocate(GLuint& name,int w,int h,int d,bool table,const void* data=nullptr){
        glGenTextures(1,&name);glBindTexture(GL_TEXTURE_3D,name);
        glTexImage3D(GL_TEXTURE_3D,0,table?GL_R16UI:GL_RGBA8,w,h,d,0,
                     table?GL_RED_INTEGER:GL_RGBA,table?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE,data);
        GLint filter=table?GL_NEAREST:GL_LINEAR;
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,filter);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,filter);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
    }
    void begin(const Grid& v,bool prime){
        if(prime){
            uint32_t zero=0;
            allocate(pages,1,1,1,true,&zero);allocate(probes,1,1,1,false,&zero);
            zPage=Grid::depth;
        }else{
            if(v.planes<=0||v.grid.empty()||v.data.empty())
                throw std::runtime_error("Missing sky probes");
            allocate(pages,Grid::width,Grid::height,Grid::depth,true);
            allocate(probes,Grid::plane,Grid::plane,v.planes,false);
        }
        glBindTexture(GL_TEXTURE_3D,0);
    }
    bool transfer(Grid& v,size_t& budget){
        if(zPage<Grid::depth){
            constexpr int slice=Grid::width*Grid::height;
            int n=std::min(Grid::depth-zPage,std::max(1,int(budget/(2*slice))));
            glBindTexture(GL_TEXTURE_3D,pages);
            glTexSubImage3D(GL_TEXTURE_3D,0,0,0,zPage,Grid::width,Grid::height,n,
                            GL_RED_INTEGER,GL_UNSIGNED_SHORT,v.grid.data()+zPage*slice);
            glBindTexture(GL_TEXTURE_3D,0);
            zPage+=n;budget-=std::min(budget,size_t(n*2*slice));
            if(zPage==Grid::depth)std::vector<uint16_t>().swap(v.grid);
            else return false;
        }
        if(zProbe<v.planes){
            constexpr int slice=Grid::plane*Grid::plane*4;
            if(!budget)return false;
            int n=std::min(v.planes-zProbe,std::max(1,int(budget/slice)));
            glBindTexture(GL_TEXTURE_3D,probes);
            glTexSubImage3D(GL_TEXTURE_3D,0,0,0,zProbe,Grid::plane,Grid::plane,n,
                            GL_RGBA,GL_UNSIGNED_BYTE,v.data.data()+zProbe*slice);
            glBindTexture(GL_TEXTURE_3D,0);
            zProbe+=n;budget-=std::min(budget,size_t(n*slice));
            if(zProbe==v.planes)std::vector<unsigned char>().swap(v.data);
            else return false;
        }
        return true;
    }
    void bind(int index,bool on){
        glActiveTexture(GL_TEXTURE0+index);glBindTexture(GL_TEXTURE_3D,on?pages:0);
        glActiveTexture(GL_TEXTURE0+index+1);glBindTexture(GL_TEXTURE_3D,on?probes:0);
    }
};
