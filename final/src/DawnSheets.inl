// Premultiplied, coverage-fitted layers for the registered deciduous
// redwoods. Upload complete rows within the same staging budget as geometry.
// The separate sampler targets keep all legacy texture units intact.
struct DawnSheets {
    GLuint leaves=0,bark=0;
    int mip=0,row=0;
    size_t offset=0;
    ~DawnSheets(){glDeleteTextures(1,&leaves);glDeleteTextures(1,&bark);}
    void begin(bool prime){
        constexpr auto target=GL_TEXTURE_2D_ARRAY;
        auto allocate=[&](GLuint& name,int side,int depth,int levels,bool repeat){
            glGenTextures(1,&name);glBindTexture(target,name);
            std::array<uint32_t,wl::sprayLayers> sample{};
            sample.fill(0xff80ff94u);
            for(int j=0;j<(prime?1:levels);++j){
                int n=prime?1:(side>>j);
                glTexImage3D(target,j,GL_RGBA8,n,n,depth,0,GL_RGBA,GL_UNSIGNED_BYTE,
                             prime?sample.data():nullptr);
            }
            glTexParameteri(target,GL_TEXTURE_WRAP_S,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
            glTexParameteri(target,GL_TEXTURE_WRAP_T,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
            glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            if(!repeat||prime)glTexParameteri(target,GL_TEXTURE_MAX_LEVEL,prime?0:levels-1);
        };
        allocate(leaves,wl::spraySide,wl::sprayLayers,wl::sprayMips,false);
        allocate(bark,wl::cortexSide,wl::cortexLayers,1,true);
        glBindTexture(target,0);
        if(prime)offset=wl::shootBytes();
    }
    bool transfer(std::vector<unsigned char>& src,size_t& budget){
        if(offset==wl::shootBytes())return true;
        if(src.size()!=wl::shootBytes())throw std::runtime_error("Missing shoot texture levels");
        constexpr auto target=GL_TEXTURE_2D_ARRAY;
        while(budget&&mip<=wl::sprayMips){
            bool trunk=mip==wl::sprayMips;
            int n=trunk?wl::cortexSide:(wl::spraySide>>mip);
            size_t bytes=size_t(n)*4;
            int count=int(std::min<size_t>(n-row%n,std::max<size_t>(1,budget/bytes)));
            glBindTexture(target,trunk?bark:leaves);
            glTexSubImage3D(target,trunk?0:mip,0,row%n,row/n,n,count,1,
                            GL_RGBA,GL_UNSIGNED_BYTE,src.data()+offset);
            offset+=count*bytes;row+=count;
            budget-=std::min(budget,count*bytes);
            if(row==n*(trunk?wl::cortexLayers:wl::sprayLayers)){
                if(trunk)glGenerateMipmap(target);
                ++mip;row=0;
            }
        }
        glBindTexture(target,0);
        if(offset!=src.size())return false;
        std::vector<unsigned char>().swap(src);
        return true;
    }
    void bind()const{
        glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,leaves);
        glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,bark);
    }
};
