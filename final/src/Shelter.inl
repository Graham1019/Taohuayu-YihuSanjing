// Short-range sky visibility baked in the island's horizontal plane.
// The two channels store the walkable stratum / rock envelope and the
// fraction of cosine-weighted sky hidden above it. The main shadow map
// independently handles the roof, swaying branches and the changing sun.
void bakeShelter(GLuint texture,const Scene* scene){
    constexpr int w=576,h=384;
    constexpr float pitch=1.f/12;
    glBindTexture(GL_TEXTURE_2D,texture);
    if(!scene){
        vec2 flat(0);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG16F,1,1,0,GL_RG,GL_FLOAT,&flat);
    }else{
        std::vector<vec2> pixels(w*h);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            float u=(x+.5f-w/2)*pitch,v=(y+.5f-h/2)*pitch;
            // Above 6.46 m we would incorrectly treat a canopy/eave as a platform.
            pixels[y*w+x]={scene->surface(u,v,6.46f),0.f};
        }
        // Four horizons at increasing radii along twelve azimuths. Precompute
        // offsets, so that baking is independent of later camera or season changes.
        struct Offset {int x,y;float inv;};
        Offset rays[12][4];
        for(int j=0;j<12;++j){
            float a=6.2831853f*j/12;
            int i=0;
            for(float r:{2.f,5.f,11.f,23.f}){
                int x=int(std::round(std::cos(a)*r)),y=int(std::round(std::sin(a)*r));
                rays[j][i++]={x,y,1.f/(pitch*std::sqrt(float(x*x+y*y)))};
            }
        }
        for(int y=23;y<h-23;++y)for(int x=23;x<w-23;++x){
            auto& here=pixels[y*w+x];
            if(here.x<-.95f)continue;
            float occ=0;
            for(const auto& ray:rays){
                float slope=0;
                for(auto q:ray)slope=std::max(slope,(pixels[(y+q.y)*w+x+q.x].x-here.x-.023f)*q.inv-.076f);
                occ+=slope*slope/(1.f+slope*slope);
            }
            here.y=occ*(1.f/12.f);
        }
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG16F,w,h,0,GL_RG,GL_FLOAT,pixels.data());
    }
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
