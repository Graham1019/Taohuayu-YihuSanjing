// Array layers have independent repeating mip chains. Slot 9 is shared with
// sampler2D foliageMap, which is only active in the separate plant programs.
struct Swatches {
    GLuint array=0;
    int layer=0;
    ~Swatches(){glDeleteTextures(1,&array);}
    void begin(bool prime){
        glGenTextures(1,&array);
        glBindTexture(GL_TEXTURE_2D_ARRAY,array);
        const int n=prime?1:wl::swatchSide;
        std::array<uint32_t,wl::swatchCount> neutral{};
        neutral.fill(0x80b58080u);
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,n,n,wl::swatchCount,0,
                     GL_RGBA,GL_UNSIGNED_BYTE,prime?neutral.data():nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        if(prime)layer=wl::swatchCount;
        glBindTexture(GL_TEXTURE_2D_ARRAY,0);
    }
    bool transfer(std::vector<unsigned char>& src,size_t& budget){
        if(layer==wl::swatchCount)return true;
        constexpr size_t bytes=4*wl::swatchSide*wl::swatchSide;
        if(src.size()!=bytes*wl::swatchCount)throw std::runtime_error("Missing Cycles swatches");
        auto n=std::min<size_t>(wl::swatchCount-layer,std::max<size_t>(1,budget/bytes));
        glBindTexture(GL_TEXTURE_2D_ARRAY,array);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,layer,wl::swatchSide,wl::swatchSide,GLsizei(n),
                        GL_RGBA,GL_UNSIGNED_BYTE,src.data()+bytes*layer);
        layer+=int(n);
        if(layer==wl::swatchCount){
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            std::vector<unsigned char>().swap(src);
        }
        glBindTexture(GL_TEXTURE_2D_ARRAY,0);
        budget-=std::min(budget,n*bytes);
        return layer==wl::swatchCount;
    }
    void bind(){glActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D_ARRAY,array);}
};
