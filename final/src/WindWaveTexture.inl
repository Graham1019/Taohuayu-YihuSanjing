// Wind-wave normals. Adjacent frames share a mip chain *layout*, not
// a mip calculation: averaging across time smears crests in distant water.
struct WindWaveTexture {
    GLuint frames=0;
    int layer=0;
    ~WindWaveTexture(){glDeleteTextures(1,&frames);}
    void begin(bool prime){
        glGenTextures(1,&frames);glBindTexture(GL_TEXTURE_2D_ARRAY,frames);
        const int n=prime?1:wl::waveSide, count=prime?1:wl::waveFrames;
        uint32_t zero=0x80808080u;
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RG8,n,n,count,0,
                     GL_RG,GL_UNSIGNED_BYTE,prime?&zero:nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        if(prime)layer=wl::waveFrames;
        glBindTexture(GL_TEXTURE_2D_ARRAY,0);
    }
    bool transfer(std::vector<unsigned char>& src,size_t& budget){
        if(layer==wl::waveFrames)return true;
        constexpr size_t bytes=2*wl::waveSide*wl::waveSide;
        if(src.size()!=bytes*wl::waveFrames)throw std::runtime_error("Missing wave spectrum");
        int n=int(std::min<size_t>(wl::waveFrames-layer,std::max<size_t>(1,budget/bytes)));
        glBindTexture(GL_TEXTURE_2D_ARRAY,frames);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,layer,wl::waveSide,wl::waveSide,n,
                        GL_RG,GL_UNSIGNED_BYTE,src.data()+bytes*layer);
        layer+=n;
        if(layer==wl::waveFrames){
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            std::vector<unsigned char>().swap(src);
        }
        glBindTexture(GL_TEXTURE_2D_ARRAY,0);
        budget-=std::min(budget,n*bytes);
        return layer==wl::waveFrames;
    }
    void bind(){glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D_ARRAY,frames);}
};
