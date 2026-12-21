// Included in Renderer::Impl. Opt in for a separate diagnostic run only.
// Driver queries synchronize work. Never use this run for frame statistics.
// The byte columns describe GL data stores, not device memory or a peak.
const bool auditLake=std::getenv("WL_GL_INVENTORY")!=nullptr;
unsigned auditFrames=0;
void snapshotLake(){
    const auto& lakeWorld=*west;
    GLint previousArray=0,previousRender=0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&previousArray);
    glGetIntegerv(GL_RENDERBUFFER_BINDING,&previousRender);
    struct Counters{size_t bytes=0,count=0;};
    Counters geometry,index,tangents,indirect,lamps,streams,fixed;
    auto store=[](GLuint id,Counters& group){
        if(!id||!glIsBuffer(id))return;
        glBindBuffer(GL_ARRAY_BUFFER,id);
        GLint64 n=0;
        glGetBufferParameteri64v(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&n);
        if(n>0){group.bytes+=size_t(n);++group.count;}
    };
    for(const auto& unit:lakeWorld.units){
        store(unit->vbo,geometry);store(unit->ebo,index);
        store(unit->tangents,tangents);store(unit->transferField,indirect);
        store(unit->lights,lamps);
        for(auto id:unit->streams)store(id,streams);
    }
    store(lakeWorld.rippleGrid.ebo,fixed);
    store(lakeWorld.rootField.vbo,fixed);
    store(lakeWorld.lamps.vbo,fixed);
    glBindBuffer(GL_ARRAY_BUFFER,GLuint(previousArray));
    auto report=[](const std::string& name,const Counters& group){
        std::cout<<"WL_STORE buffer "<<name<<' '<<group.count<<" 0 0 0 0 0 0 0 "<<group.bytes<<'\n';
    };
    report("vertices",geometry);report("indices",index);report("tangents",tangents);
    report("indirect",indirect);report("window_light",lamps);report("instance_streams",streams);
    report("water_root_lamp",fixed);
    auto image=[](const std::string& name,const char* type,int level,int w,int h,int d,
                  int samples,int channels,int format){
        const auto bytes=(uint64_t(w)*h*d*samples*channels+7)/8;
        std::cout<<"WL_STORE "<<type<<' '<<name<<" 1 "<<level<<' '<<w<<' '<<h<<' '<<d<<' '
                 <<samples<<' '<<channels<<' '<<format<<' '<<bytes<<'\n';
    };
    auto texture=[&](const std::string& name,GLuint id,GLenum t=GL_TEXTURE_2D){
        if(!id||!glIsTexture(id))return;
        GLint previous=0;
        glGetIntegerv(t==GL_TEXTURE_2D?GL_TEXTURE_BINDING_2D:
                      t==GL_TEXTURE_3D?GL_TEXTURE_BINDING_3D:GL_TEXTURE_BINDING_2D_ARRAY,&previous);
        glBindTexture(t,id);
        int level=0;
        auto query=[&](GLenum flag){
            GLint value=0;
            glGetTexLevelParameteriv(t,level,flag,&value);
            return value;
        };
        for(;;++level){
            int w=query(GL_TEXTURE_WIDTH);
            if(!w)break;
            int h=query(GL_TEXTURE_HEIGHT),d=t==GL_TEXTURE_2D?1:query(GL_TEXTURE_DEPTH);
            int bits=query(GL_TEXTURE_RED_SIZE)+query(GL_TEXTURE_GREEN_SIZE)+query(GL_TEXTURE_BLUE_SIZE)+
                     query(GL_TEXTURE_ALPHA_SIZE)+query(GL_TEXTURE_DEPTH_SIZE)+query(GL_TEXTURE_STENCIL_SIZE);
            image(name,"texture",level,w,h,d,1,bits,query(GL_TEXTURE_INTERNAL_FORMAT));
            if(w<=1&&h<=1&&(t!=GL_TEXTURE_3D||d<=1))break;
        }
        glBindTexture(t,GLuint(previous));
    };
    auto attachment=[&](const std::string& name,GLuint id,bool tex){
        if(tex){texture(name,id);return;}
        if(!id||!glIsRenderbuffer(id))return;
        glBindRenderbuffer(GL_RENDERBUFFER,id);
        auto q=[](GLenum flag){
            GLint value=0;
            glGetRenderbufferParameteriv(GL_RENDERBUFFER,flag,&value);
            return value;
        };
        int bits=q(GL_RENDERBUFFER_RED_SIZE)+q(GL_RENDERBUFFER_GREEN_SIZE)+q(GL_RENDERBUFFER_BLUE_SIZE)+
            q(GL_RENDERBUFFER_ALPHA_SIZE)+q(GL_RENDERBUFFER_DEPTH_SIZE)+q(GL_RENDERBUFFER_STENCIL_SIZE);
        image(name,"renderbuffer",0,q(GL_RENDERBUFFER_WIDTH),q(GL_RENDERBUFFER_HEIGHT),1,
              std::max(1,q(GL_RENDERBUFFER_SAMPLES)),bits,q(GL_RENDERBUFFER_INTERNAL_FORMAT));
    };
    auto target=[&](const std::string& name,const Target& t){
        attachment(name,t.image,t.texture);attachment(name+"_depth",t.depth,t.texture);
        attachment(name+"_id",t.coverage,t.texture);
    };
    texture("branches",lakeWorld.leaves);
    texture("redwood_feathers",lakeWorld.shoots.leaves,GL_TEXTURE_2D_ARRAY);
    texture("redwood_bark_bed",lakeWorld.shoots.bark,GL_TEXTURE_2D_ARRAY);
    texture("paper",lakeWorld.ink);
    texture("calligraphy",lakeWorld.plaques);
    texture("moon",lakeWorld.moon);
    texture("clouds",lakeWorld.clouds,GL_TEXTURE_3D);
    texture("spectrum",lakeWorld.spectrum.frames,GL_TEXTURE_2D_ARRAY);
    texture("swatches",lakeWorld.swatches.array,GL_TEXTURE_2D_ARRAY);
    texture("sky_pages",lakeWorld.enclosure.pages,GL_TEXTURE_3D);
    texture("sky_probes",lakeWorld.enclosure.probes,GL_TEXTURE_3D);
    texture("near_shadows",shadow);texture("distant_shadows",lakeWorld.farShadow);
    if(lakeWorld.frondShadow)texture("shoot_shadows",lakeWorld.frondShadow);
    texture("roof",lakeWorld.roof);texture("ridge",lakeWorld.ridgeDepth);
    texture("canopy",lakeWorld.rootField.map,GL_TEXTURE_2D_ARRAY);
    texture("pond",lakeWorld.caustics.tile);
    for(int i=0;i<4;++i)texture("shared_"+std::to_string(i),maps[i]);
    texture("shelter",shelter);
    target("hdr",hdr);target("scene",scene);target("mirror",mirror);target("veil",veil);
    target("first_pick",selection[0]);target("second_pick",selection[1]);
    target("glow_half",lakeWorld.glowHalf);target("glow_full",lakeWorld.glowFull);
    target("air",lakeWorld.atmosphere);
    glBindRenderbuffer(GL_RENDERBUFFER,GLuint(previousRender));
    const auto error=glGetError();
    if(error)throw std::runtime_error("OpenGL inventory failed, error "+std::to_string(error));
    std::cout<<"WL_STORE_END"<<std::endl;
}
