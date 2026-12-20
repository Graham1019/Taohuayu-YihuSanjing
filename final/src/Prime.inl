// Prime the driver, not the world. Some drivers translate a linked program
// lazily, keyed by VAO layout, MSAA and framebuffer formats. A cold first
// draw used to stop the pavilion camera while the lake was being fetched.
// Only the linked programs are retained. No geographic data is read here.
void Renderer::primePipelines(const Frame& first,const Garden& garden,const Wind& breeze){
    auto& r=*impl;
    const bool eco=r.eco;
    const int samples=r.msaa;
    Frame f=first;
    f.width=64;f.height=36;f.pointer={};f.hideSelection=true;
    f.passage.x=-1.f;
    auto setup=[&](bool low){
        GLint limit=0;glGetIntegerv(GL_MAX_SAMPLES,&limit);
        r.eco=low;r.msaa=low?0:(samples? samples:std::min(4,int(limit)));
        r.hdr.release();
    };
    // Cache both render-target formats for K. Keep the live shadow map
    // and quality settings unchanged. No frame is presented or timed here.
    try{
        for(bool low:{false,true}){
            setup(low);r.render(f,garden,breeze,nullptr);
        }
        wl::World tiny;
        tiny.leaves.assign(64,255);tiny.noise.assign(64,148);
        auto triangle=[](wl::Kind kind,bool light){
            wl::Batch b;
            for(vec3 p:{vec3(-1,0,0),vec3(0,1,0),vec3(1,0,0)}){
                Vertex v;v.p=p;v.kind=float(kind);v.part=0;v.n=vec3(0,0,1);
                b.mesh.vertices.push_back(v);
                if(light)b.lamplight.push_back(0);
            }
            b.mesh.indices={0,1,2};return b;
        };
        for(auto kind:{wl::Stone,wl::Foliage}){
            tiny.model.batches.push_back(triangle(kind,false));
            tiny.model.batches.push_back(triangle(kind,true));
            wl::Group g;g.levels.push_back(triangle(kind,false));
            g.instances.emplace_back();tiny.model.groups.push_back(std::move(g));
        }
        tiny.model.lampCentres.emplace_back(.1f,.2f,0.f,.64f);
        tiny.model.roots.emplace_back(0,0,.25f,3.f);
        tiny.driftBase=2;tiny.model.groups.resize(5);
        tiny.weather.set(1,0,true);
        f.season=vec4(0,0,0,1);f.camera.look({0,.85f,2},{0,.45f,0},60);
        f.place=Place::WestLake;f.west=&tiny;
        r.west=std::make_unique<WestGPU>(r.directory);
        auto& sample=*r.west;
        sample.priming=true;
        while(!sample.pump(tiny,4096)){}
        for(bool low:{false,true}){
            setup(low);r.render(f,garden,breeze,nullptr);
        }
        glFinish();
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("invalid graphics pipeline probe");
        auto cache=std::make_unique<WestGPU>(r.directory);
        cache->solid=std::move(sample.solid);
        cache->boundary=std::move(sample.boundary);
        cache->foliage=std::move(sample.foliage);
        cache->sprigs=std::move(sample.sprigs);
        cache->depth=std::move(sample.depth);
        cache->leafDepth=std::move(sample.leafDepth);
        cache->sky=std::move(sample.sky);
        cache->water=std::move(sample.water);
        cache->rain=std::move(sample.rain);
        cache->aerosol=std::move(sample.aerosol);
        cache->puddles=std::move(sample.puddles);
        cache->diffusion=std::move(sample.diffusion);
        cache->lamps.program=std::move(sample.lamps.program);
        cache->rootField.program=std::move(sample.rootField.program);
        r.west=std::move(cache);
    }catch(...){
        r.west.reset();
        r.eco=eco;r.msaa=samples;r.hdr.release();
        throw;
    }
    r.eco=eco;r.msaa=samples;r.hdr.release();
}
