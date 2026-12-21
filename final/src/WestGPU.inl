// Included inside Renderer.cpp's anonymous namespace. All ownership and GL
// submission stay on this context, even when the model is built on another thread.
struct WestUnit {
    static constexpr int passCount=6; // close depth, lake, eye, outer depth, shelter, canopy
    GLuint vao=0,vbo=0,ebo=0,tangents=0,transferField=0,lights=0,streams[passCount]{},views[passCount]{};
    GLsizei count=0;
    vec3 center{},halfBox{};
    float nearD=0,farD=0;
    float exchange=0;
    wl::Visibility detail{false,0,0,0};
    bool casts=false,plants=false,kinetic=false,used=false,reuse=false,shoots=false;
    size_t cursor=0,uploadedTangentBytes=0,courtOffset=0;
    std::vector<wl::Instance> visible,previous[passCount];
    WestUnit()=default;
    WestUnit(const WestUnit&)=delete;
    ~WestUnit(){
        if(vao)--meshArrays;
        for(GLuint name:views)if(name)--meshArrays;
        glDeleteVertexArrays(1,&vao);glDeleteVertexArrays(passCount,views);
        glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ebo);glDeleteBuffers(1,&lights);glDeleteBuffers(1,&tangents);glDeleteBuffers(1,&transferField);glDeleteBuffers(passCount,streams);
    }
    void describeLighting()const{
        glBindBuffer(GL_ARRAY_BUFFER,transferField);
        glEnableVertexAttribArray(10);
        glVertexAttribPointer(10,4,GL_UNSIGNED_BYTE,GL_TRUE,4,nullptr);
        // Attribute 11 shares the transfer VBO. Elsewhere reuse its RGB
        // prefix as a vec3, so GL supplies a defined w=1 (no court field)
        // even immediately after drawing the four-channel courtyard.
        glEnableVertexAttribArray(11);
        glVertexAttribPointer(11,courtOffset?4:3,GL_UNSIGNED_BYTE,GL_TRUE,4,
                              reinterpret_cast<const void*>(courtOffset));
    }
    void describe(GLuint name,GLuint stream){
        glBindVertexArray(name);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        auto attrib=[](int i,int n,int stride,size_t offset){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<const void*>(offset));
        };
        attrib(0,3,sizeof(Vertex),offsetof(Vertex,p));attrib(1,3,sizeof(Vertex),offsetof(Vertex,n));
        attrib(2,2,sizeof(Vertex),offsetof(Vertex,uv));attrib(3,3,sizeof(Vertex),offsetof(Vertex,color));
        attrib(4,2,sizeof(Vertex),offsetof(Vertex,kind));
        if(tangents){
            glBindBuffer(GL_ARRAY_BUFFER,tangents);
            glEnableVertexAttribArray(9);glVertexAttribPointer(9,4,GL_BYTE,GL_TRUE,4,nullptr);
        }
        if(transferField)describeLighting();
        if(stream){
            glBindBuffer(GL_ARRAY_BUFFER,stream);
            static_assert(sizeof(wl::Instance)==3*sizeof(vec4));
            for(int j=0;j<3;++j){attrib(5+j,4,sizeof(wl::Instance),sizeof(vec4)*j);glVertexAttribDivisor(5+j,1);}
        }
    }
    bool upload(wl::Batch& b,size_t& budget){
        auto& m=b.mesh;
        size_t nv=m.vertices.size()*sizeof(Vertex),ni=m.indices.size()*sizeof(unsigned);
        if(nv==0||ni==0)return true;
        if(!vao){
            vec3 lo(1e8f),hi(-1e8f);
            for(const auto& v:m.vertices){
                lo=min(lo,v.p);hi=max(hi,v.p);
                plants=plants||v.kind>=32.f;
                shoots=shoots||(v.kind==38.f&&v.uv.x>=2.f&&v.uv.x<3.f);
                kinetic=kinetic||v.kind==wl::Tabby||v.kind==wl::Bird||v.kind==wl::Hull||v.kind==wl::Fish||v.kind==wl::Observer;
            }
            center=(lo+hi)*.5f;halfBox=(hi-lo)*.5f+vec3(.24f);
            nearD=b.near;farD=b.far;casts=b.casts;count=GLsizei(m.indices.size());
            glGenVertexArrays(1,&vao);++meshArrays;
            glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
            describe(vao,0);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(nv),nullptr,GL_STATIC_DRAW);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(ni),nullptr,GL_STATIC_DRAW);
        }
        glBindVertexArray(vao);
        if(cursor<nv){
            glBindBuffer(GL_ARRAY_BUFFER,vbo);
            size_t n=std::min(budget,nv-cursor);
            glBufferSubData(GL_ARRAY_BUFFER,GLintptr(cursor),GLsizeiptr(n),
                reinterpret_cast<const unsigned char*>(m.vertices.data())+cursor);
            cursor+=n;budget-=n;
        }
        if(cursor>=nv&&budget>0){
            size_t n=std::min(budget,nv+ni-cursor);
            glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,GLintptr(cursor-nv),GLsizeiptr(n),
                reinterpret_cast<const unsigned char*>(m.indices.data())+(cursor-nv));
            cursor+=n;budget-=n;
        }
        if(cursor<nv+ni)return false;
        if(!m.studioTangents.empty()){
            // Later procedural additions to a mixed batch have no tangent.
            // Never resize the vertex format used by the original scenes.
            static_assert(sizeof(glm::i8vec4)==4);
            m.studioTangents.resize(m.vertices.size(),glm::i8vec4(0));
            glGenBuffers(1,&tangents);glBindBuffer(GL_ARRAY_BUFFER,tangents);
            const auto bytes=m.studioTangents.size()*sizeof(glm::i8vec4);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),m.studioTangents.data(),GL_STATIC_DRAW);
            glEnableVertexAttribArray(9);glVertexAttribPointer(9,4,GL_BYTE,GL_TRUE,4,nullptr);
            uploadedTangentBytes=bytes;
            std::vector<glm::i8vec4>().swap(m.studioTangents);
        }
        if(!m.studioLight.empty()){
            glGenBuffers(1,&transferField);glBindBuffer(GL_ARRAY_BUFFER,transferField);
            const auto bytes=m.studioLight.size()*sizeof(glm::u8vec4);
            if(!m.studioCourt.empty()){
                if(m.studioCourt.size()!=m.studioLight.size())
                    throw std::runtime_error("Court lighting does not match vertex count");
                courtOffset=bytes;
                glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(2*bytes),nullptr,GL_STATIC_DRAW);
                glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(bytes),m.studioLight.data());
                glBufferSubData(GL_ARRAY_BUFFER,GLintptr(bytes),GLsizeiptr(bytes),m.studioCourt.data());
            }else glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),m.studioLight.data(),GL_STATIC_DRAW);
            describeLighting();
            uploadedTangentBytes+=bytes+courtOffset;
            std::vector<glm::u8vec4>().swap(m.studioLight);
            std::vector<glm::u8vec4>().swap(m.studioCourt);
        }
        if(!b.lamplight.empty()){
            glGenBuffers(1,&lights);glBindBuffer(GL_ARRAY_BUFFER,lights);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(b.lamplight.size()),b.lamplight.data(),GL_STATIC_DRAW);
            glEnableVertexAttribArray(8);glVertexAttribPointer(8,1,GL_UNSIGNED_BYTE,GL_TRUE,1,nullptr);
            std::vector<unsigned char>().swap(b.lamplight);
        }
        // Model metadata, colliders, CPU height queries and instances survive.
        // The context now owns the only copy of the immutable vertex arrays.
        Mesh{}.vertices.swap(m.vertices);Mesh{}.indices.swap(m.indices);
        return true;
    }
    size_t active(int pass)const{return reuse?previous[pass].size():visible.size();}
    void draw(DrawStats& w,const int pass,bool instances){
        if(!count)return;
        size_t n=instances?active(pass):1;
        if(!n)return;
        if(instances){
            if(!views[pass]){
                glGenVertexArrays(1,&views[pass]);++meshArrays;
                glGenBuffers(1,&streams[pass]);describe(views[pass],streams[pass]);
            }
            auto& prior=previous[pass];
            size_t bytes=n*sizeof(wl::Instance);
            if(!reuse&&(prior.size()!=n||std::memcmp(prior.data(),visible.data(),bytes))){
                glBindBuffer(GL_ARRAY_BUFFER,streams[pass]);
                glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),visible.data(),GL_DYNAMIC_DRAW);
                w.uploaded+=bytes;prior=visible;
            }
            glBindVertexArray(views[pass]);
            glDrawElementsInstanced(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr,GLsizei(n));
            w.instances+=unsigned(n);
        }else{
            glBindVertexArray(vao);
            glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
        }
        ++w.draws;w.triangles+=n*count/3;
    }
};
struct WestLight {
    vec3 zenith{},horizon{},solar{},sky{},scattering{},sun{},wind{};
    float obscured=0,air=0;
    vec4 hours{},climate{};
    const wl::Weather& weather;
    explicit WestLight(const Frame& f):weather(f.west->weather){
        auto w=weather.cover;
        hours=weather.light;
        wind=weather.wind(f.hand);
        sun=weather.sun(f.season);
        climate={w.y,w.z,w.w,weather.wet};
        obscured=dot(w,vec4(0,.994f,.816f,.961f));
        float night=hours.z;
        auto time=[&](vec3 a,vec3 b,vec3 c,vec3 d){return a*hours.x+b*hours.y+c*hours.z+d*hours.w;};
        vec3 grey=time({.27f,.348f,.38f},{.237f,.173f,.21f},{.013f,.027f,.051f},{.282f,.327f,.356f});
        grey*=1.f+.49f*w.w+.138f*w.z;
        zenith=mix(time({.013f,.183f,.306f},{.023f,.039f,.131f},{.001f,.0035f,.016f},{.067f,.176f,.306f}),grey*.598f,obscured);
        horizon=mix(time({.421f,.669f,.712f},{1.14f,.378f,.097f},{.044f,.084f,.154f},{.783f,.545f,.397f}),grey*1.39f,obscured);
        solar=time({1.76f,1.509f,1.177f},{2.687f,1.112f,.457f},{.138f,.222f,.372f},{2.08f,1.267f,.775f})*
            (1.f-obscured*.925f);
        solar*=1.f-smoothstep(.056f,.301f,night)+smoothstep(.723f,.987f,night);
        sky=time({.248f,.346f,.391f},{.171f,.204f,.284f},{.051f,.083f,.135f},{.344f,.36f,.371f});
        sky+=grey*(.87f*obscured+.27f*weather.snow);
        sky*=1.f-obscured*night*.41f;
        scattering=mix(time({.242f,.385f,.438f},{.557f,.25f,.14f},{.032f,.063f,.105f},{.55f,.517f,.493f}),
            grey*1.108f,obscured);
        auto ridge=vec3(.17f,.245f,.314f);
        scattering=mix(scattering,ridge,w.z*(1-night)*.578f);
        air=dot(w,vec4(.000182f,.000581f,.000196f,.000681f))+.000046f*f.season.y;
    }
};
#include "RootLight.inl"
#include "LampFlux.inl"
#include "RippleGrid.inl"
#include "ProbeTextures.inl"
#include "WindWaveTexture.inl"
#include "Swatches.inl"
#include "DawnSheets.inl"
#include "PondFlux.inl"
struct WestGPU {
    wl::RidgeShadow ridge;
    GLuint ridgeDepth=0;
    void landscapeShadow(){
        glGenTextures(1,&ridgeDepth);glBindTexture(GL_TEXTURE_2D,ridgeDepth);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG16F,ridge.width,ridge.rows,0,GL_RG,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    void updateHorizon(const wl::Relief& field,vec3 direction,Work& stats){
        bindMap(12,ridgeDepth);
        if(ridge.advance(field,direction)){
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,ridge.width,ridge.rows,GL_RG,GL_FLOAT,ridge.field.data());
            stats.uploaded+=ridge.field.size()*sizeof(vec2);
        }
    }
    ProbeTextures enclosure;
    WindWaveTexture spectrum;
    Swatches swatches;
    DawnSheets shoots;
    PondFlux caustics;
    RippleGrid rippleGrid;
    RootLight rootField;
    LampFlux lamps;
    Target glowHalf,glowFull;
    std::unique_ptr<Shader> diffusion;
    Path assets;
    std::unique_ptr<Shader> solid,boundary,foliage,sprigs,depth,leafDepth,sky,water,rain,aerosol,puddles;
    Target atmosphere;
    std::vector<std::unique_ptr<WestUnit>> units;
    struct GroupInfo {
        size_t first=0;
        std::vector<unsigned char> previous;
        std::vector<unsigned> active;
        bool dynamic=true;
        unsigned alternate=0; // next coarser mesh of a single crown, zero if absent
    };
    std::vector<GroupInfo> prototypes;
    struct CutKey {mat4 vp{0};vec3 origin{0};mat4 receiver{0},inner{0};vec3 anchor{0};};
    std::array<CutKey,WestUnit::passCount> cuts{};
    vec3 lastEye{0};
    float lastBias=-1,lastShoreBias=-1,lastProjection=-1;
    bool levelsMatch=false;
    std::vector<wl::Batch*> sources;
    size_t next=0,uploaded=0;
    GLuint leaves=0,ink=0,plaques=0,roof=0,roofFBO=0;
    GLuint farShadow=0,farFBO=0,moon=0,clouds=0;
    GLuint frondShadow=0,frondFBO=0;
    static constexpr int frondSize=2048;
    mat4 frondView{1};
    vec3 frondCentre{};
    float frondWeight=0;
    vec3 crownLight{0};
    static constexpr int farMapSize=2304;
    static constexpr int roofSize=1024;
    bool trafficRoof=false;
    vec4 roofBounds{1e6,1e6,1.f/112.f,0};
    int stage=0;
    bool ready=false,priming=false;
    explicit WestGPU(const Path& dir):assets(dir){}
    ~WestGPU(){
        GLuint names[]={leaves,ink,plaques,roof,farShadow,moon,clouds,ridgeDepth,frondShadow};
        GLuint depthTargets[]={roofFBO,farFBO,frondFBO};
        glDeleteTextures(9,names);glDeleteFramebuffers(3,depthTargets);
    }
    static void depthMap(GLuint& image,GLuint& target,int size){
        glGenTextures(1,&image);glBindTexture(GL_TEXTURE_2D,image);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&target);glBindFramebuffer(GL_FRAMEBUFFER,target);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,image,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to prepare secondary shadows");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void roofMap(){
        glGenTextures(1,&roof);glBindTexture(GL_TEXTURE_2D,roof);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,roofSize,roofSize,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&roofFBO);glBindFramebuffer(GL_FRAMEBUFFER,roofFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,roof,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Unable to prepare rain exposure map");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void programs(std::unique_ptr<Shader>& shader,std::string v,std::string f){
        if(shader)return;
        shader=std::make_unique<Shader>(assets/"shaders"/v,assets/"shaders"/f);
        shader->use();
        const char* slots[]={"paper","meadow","moss","dust","shadowMap","behind","zBuffer","mirror","rooftops","foliageMap","epigraphy"};
        for(int i=0;i<11;++i)shader->setInt(slots[i],i);
        shader->setInt("studioSurface",9);
        shader->setInt("shootAtlas",10);
        shader->setInt("boleMap",7);
        shader->setInt("distantShadow",11);
        shader->setInt("ridgeMap",12);
        shader->setInt("groundShade",13);
        shader->setInt("lunarMap",14);
        shader->setInt("frondShadow",14);
        shader->setInt("cloudField",15);
        shader->setInt("mirrorDepth",14);
        shader->setInt("surfaceSpectrum",3);
        shader->setInt("photonSheet",7);
        int volumeSlot=std::string(f)=="westLake.frag"?1:5;
        shader->setInt("skyPages",volumeSlot);
        shader->setInt("skyProbes",volumeSlot+1);
    }
    static GLuint pixels(std::vector<unsigned char>& source,int size,int levels){
        if(source.size()!=unsigned(size*size*4))throw std::runtime_error("Invalid procedural foliage or noise map");
        GLuint name;glGenTextures(1,&name);glBindTexture(GL_TEXTURE_2D,name);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,source.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        std::vector<unsigned char>().swap(source);
        return name;
    }
    static GLuint volume(std::vector<unsigned char>& source,bool prime){
        const int n=prime?4:wl::cloudSide;
        if(prime)source.assign(n*n*n*2,128);
        if(source.size()!=size_t(n*n*n*2))throw std::runtime_error("Invalid cloud volume");
        GLuint texture=0;
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_3D,texture);
        glTexImage3D(GL_TEXTURE_3D,0,GL_RG8,n,n,n,0,GL_RG,GL_UNSIGNED_BYTE,source.data());
        glGenerateMipmap(GL_TEXTURE_3D);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glBindTexture(GL_TEXTURE_3D,0);
        std::vector<unsigned char>().swap(source);
        return texture;
    }
    static GLuint monochrome(std::vector<unsigned char>& texels,int width,int height,bool clampT){
        if(texels.size()!=size_t(width)*height)throw std::runtime_error("Unexpected R8 texture size");
        GLuint name=0;
        glGenTextures(1,&name);
        glBindTexture(GL_TEXTURE_2D,name);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,width,height,0,GL_RED,GL_UNSIGNED_BYTE,texels.data());
        std::vector<unsigned char>().swap(texels);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        if(clampT)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        return name;
    }
    bool pump(wl::World& w,size_t budget){
        if(ready)return true;
        glActiveTexture(GL_TEXTURE0);
        auto registerUnit=[&](wl::Batch& b){
            sources.push_back(&b);
            units.push_back(std::make_unique<WestUnit>());
        };
        switch(stage++){
        case 0:programs(solid,"west.vert","west.frag");break;
        case 1:programs(foliage,"plant.vert","plant.frag");break;
        case 2:programs(depth,"west.vert","westDepth.frag");break;
        case 3:programs(leafDepth,"plant.vert","plantDepth.frag");break;
        case 4:programs(sky,"westSky.vert","westSky.frag");break;
        case 5:programs(water,"westLake.vert","westLake.frag");break;
        case 6:programs(rain,"rain.vert","rain.frag");break;
        case 7:
            if(!priming)plaques=monochrome(w.epigraphy,1024,3072,false);
            roofMap();depthMap(farShadow,farFBO,farMapSize);landscapeShadow();break;
        case 8:leaves=pixels(w.leaves,priming?4:1024,priming?2:5);break;
        case 9:
            ink=pixels(w.noise,priming?4:512,priming?2:9);
            for(auto& b:w.model.batches)registerUnit(b);
            for(auto& g:w.model.groups){
                unsigned j=unsigned(prototypes.size());
                bool dynamic=j>=w.driftBase||j==w.boatGroup||j==w.fishGroup||
                             j==w.catGroup||j==w.birdGroup||j==w.scullGroup||j==w.heronGroup||
                             (w.observerBase&&j>=w.observerBase&&j<w.visitorEnd);
                prototypes.push_back({sources.size(),{},{},dynamic});
                for(auto& b:g.levels)registerUnit(b);
            }
            break;
        case 10:programs(aerosol,"screen.vert","westAir.frag");break;
        case 11:programs(puddles,"screen.vert","westPuddles.frag");break;
        case 12:
            programs(rootField.program,"understory.vert","understory.frag");
            rootField.build();break;
        case 13:
            programs(lamps.program,"lamp.vert","lamp.frag");
            uploaded+=lamps.build(w.model.lampCentres);
            if(!priming)std::cout<<"West Lake luminous cells "<<lamps.count<<std::endl;
            break;
        case 14:
            programs(diffusion,"screen.vert","westGlow.frag");
            break;
        case 15:if(!priming)moon=monochrome(w.lunar,2048,1024,true);break;
        case 16:
            uploaded+=w.cloudNoise.size();
            clouds=volume(w.cloudNoise,priming);
            uploaded+=rippleGrid.build();
            break;
        case 17:enclosure.begin(w.skyVolume,priming);break;
        case 18:spectrum.begin(priming);swatches.begin(priming);break;
        case 19:
            programs(caustics.program,"pondFlux.vert","pondFlux.frag");
            caustics.build();break;
        case 20:programs(boundary,"west.vert","westCut.frag");break;
        case 21:shoots.begin(priming);break;
        case 22:programs(sprigs,"plant.vert","plantSpray.frag");break;
        default:
            const size_t initial=budget;
            if(!swatches.transfer(w.swatches,budget)||budget==0){uploaded+=initial-budget;break;}
            if(!shoots.transfer(w.dawnPixels,budget)||budget==0){uploaded+=initial-budget;break;}
            if(!spectrum.transfer(w.waveNoise,budget)||budget==0){uploaded+=initial-budget;break;}
            if(!enclosure.transfer(w.skyVolume,budget)){uploaded+=initial-budget;break;}
            while(budget&&next<units.size()&&units[next]->upload(*sources[next],budget)){
                uploaded+=units[next]->uploadedTangentBytes;
                ++next;
            }
            uploaded+=initial-budget;
            if(next==units.size()){
                ready=true;
                if(!priming)std::cout<<"West Lake uploaded "<<uploaded<<" bytes in "<<stage<<" stages, "<<units.size()<<" mesh sets"<<std::endl;
            }
            break;
        }
        glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("GL upload rejected");
        return ready;
    }
    mat4 projection{1},sunlight{1},view{1},reflection{1};
    mat4 distantLight{1};vec3 distantOrigin{};
    float biasNear=0,biasFar=0;
    vec3 sunOrigin{},direction{},right{},up{},eye{};
    float tangent=1,aspect=1;
    int shadowSize=0;
    bool eco=false;
    // A high camera can be only a few metres above a mountain. Estimate
    // the first receiver on the centre ray, not a water plane beyond it.
    struct ShadowFocus {vec3 point{0};float weight=0;};
    static ShadowFocus shadowFocus(const wl::World& lake,vec3 eye,vec3 ray){
        const float down=-ray.y;
        if(eye.y<=48.f||down<=.15f)return {};
        const float sea=eye.y/down;
        auto gap=[&](float t){
            vec3 p=eye+ray*t;
            return p.y-std::max(0.f,wl::ground(wl::xz(p)));
        };
        // A grazing ray can alternate between a ridge and a vanishing
        // point far behind it. Near misses on that ridge still receive
        // shadows inside the image. Bound the focus by their clearance.
        const float step=std::max(2.f,sea/240.f);
        float at=sea,last=std::max(gap(0),.01f);
        for(float t=step;t<at;t+=step){
            float d=gap(t);
            if(d<=0){
                at=t-step*(-d/(last-d));
                break;
            }
            at=std::min(at,t+1.8f*d/down);
            last=d;
        }
        // The same mean-height estimates serve the rain pass. Fade
        // beyond a roof's rim, rather than snapping between two floors.
        float t=at;
        for(const auto& roof:lake.model.roofs){
            if(roof.height<24.f||roof.height>=eye.y)continue;
            float hit=(eye.y-roof.height)/down;
            if(hit>=at)continue;
            vec2 d=wl::xz(eye+ray*hit)-roof.center;
            vec2 q=abs(vec2(dot(d,roof.u),dot(d,vec2(-roof.u.y,roof.u.x))))-roof.halfSize;
            float margin=clamp(.37f*(at-hit),1.5f,27.f);
            t=std::min(t,mix(hit,at,smoothstep(.0f,margin,std::max(q.x,q.y))));
        }
        vec3 point=eye+ray*t;
        float weight=smoothstep(48.f,63.f,eye.y)*smoothstep(.15f,.245f,down)*
                     smoothstep(24.f,54.f,point.y);
        return {point,weight};
    }
    void cameras(const Frame& f,int size,const WestLight& d){
        eye=f.camera.eye;
        aspect=float(f.width)/float(f.height);
        direction=f.camera.forward();right=f.camera.right();up=cross(right,direction);
        tangent=tan(radians(f.camera.fov)*.5f);
        projection=perspective(radians(f.camera.fov),aspect,wl::nearClip(eye.y),wl::farClip);
        view=projection*lookAt(vec3(0),direction,vec3(0,1,0));
        reflection=view*scale(mat4(1),vec3(1,-1,1));
        auto focus=shadowFocus(*f.west,eye,direction);
        // Use terrain beneath the eye only for map scale. Looking across
        // a ridge or a roof edge must not resize the near cascade.
        float height=eye.y;
        if(eye.y>80.f&&!f.west->relief.height.empty()){
            float hill=std::min(height,f.west->relief.at(wl::xz(eye)));
            height-=hill*smoothstep(80.f,148.f,hill)*(1.f-smoothstep(52.f,127.f,height-hill));
        }
        // Snapping the origin to whole texels is effective only while
        // their pitch stays fixed. Use the old 51-degree footprint through
        // the tree tops. Restore the height term gradually on ascent.
        // The outer map below still follows the optical reach of the lens.
        const float canopy=tan(radians(51.f)*.5f);
        float rise=max(0.f,height-10)*smoothstep(27.f,65.f,height);
        float width=clamp(42.f+12.f*(canopy-.46f)+.33f*rise,16.f,190.f);
        if(distance(eye,f.west->tea)<2.6f)width=10.5f;
        if(distance(eye,f.west->bell)<6.f)width=16.f;
        float reach=width*2.f+112.f;
        sunOrigin=eye+direction*(width*.47f);
        if(eye.y>64&&direction.y<-.25f)sunOrigin=eye-direction*(eye.y/direction.y);
        if(focus.weight>0)sunOrigin=mix(sunOrigin,focus.point,focus.weight);
        sunlight=ortho(-width,width,-width,width,1.f,2*reach+1)*
            lookAt(d.sun*reach,vec3(0),vec3(0,1,0));
        auto point=sunlight*vec4(-sunOrigin,1);
        for(int i:{0,1})sunlight[3][i]+=std::round(point[i]*.5f*size)*2.f/size-point[i];
        shadowSize=size;biasNear=width/(size*reach);
        // A narrow lens resolves silhouettes several hundred metres ahead.
        // Extend the outer cascade without giving up local texel density.
        float tele=1.f-smoothstep(.105f,.404f,tangent);
        float radius=clamp(169.f+tangent*54+134.f*tele+max(.0f,eye.y-30)*.43f,154.f,565.f);
        float limit=radius*1.72f+42;
        distantOrigin=eye+direction*(.676f*radius);
        if(eye.y>84&&direction.y<-.29f)distantOrigin=eye-direction*(eye.y/direction.y);
        if(focus.weight>0)distantOrigin=mix(distantOrigin,focus.point,focus.weight);
        distantLight=ortho(-radius,radius,-radius,radius,1.f,2*limit+1)*
            lookAt(d.sun*limit,vec3(0),vec3(0,1,0));
        auto p=distantLight*vec4(-distantOrigin,1);
        for(int i:{0,1})distantLight[3][i]+=std::round(p[i]*.5f*farMapSize)*2.f/farMapSize-p[i];
        biasFar=radius/(farMapSize*limit);
    }
    void set(Shader& s,const Frame& f,const WestLight& d,vec3 from,bool mirror){
        s.use();
        const bool isSurface=&s==solid.get()||&s==boundary.get()||&s==foliage.get()||&s==sprigs.get();
        if(isSurface){
            s.setInt("studioView",studioView);
            s.setBool("throughWater",mirror);
        }
        s.setVec3("eye",from);s.setVec3("sun",d.sun);s.setVec3("wind",d.wind);
        s.setVec3("dayAxis",d.weather.dayAxis(f.season));s.setVec3("moonAxis",d.weather.moonAxis());
        s.setVec3("zenith",d.zenith);s.setVec3("horizon",d.horizon);s.setVec3("diffuseSky",d.sky);
        s.setVec3("solar",d.solar);s.setVec3("hazeColor",d.scattering);
        set4(s,"season",f.season);set4(s,"hours",d.hours);set4(s,"climate",d.climate);
        s.setFloat("seconds",f.seconds);s.setFloat("snow",d.weather.snow);
        s.setFloat("night",d.hours.z);s.setFloat("obscured",d.obscured);
        s.setFloat("air",d.air);s.setFloat("haze",d.weather.visibility);
        s.setBool("chart",f.west->chart);s.setBool("study",f.west->grey);s.setBool("economy",eco);
        s.setVec3("rootTile",rootField.tile);
        s.setVec3("walkTile",rootField.nearGround);
        s.setVec3("heelTile",rootField.printTile);
        s.setBool("hasTrail",rootField.hasPrints);
        if(rootField.hasPrints&&isSurface){
            auto& steps=rootField.footprints;
            glUniform4fv(glGetUniformLocation(s.handle(),"shoe[0]"),GLsizei(steps.size()),&steps.front().x);
        }
        s.setVec3("shadowOrigin",sunOrigin);s.setMat4("sunlight",sunlight);
        s.setMat4("distantLight",distantLight);s.setVec3("distantOrigin",distantOrigin);
        s.setFloat("biasNear",biasNear);s.setFloat("biasFar",biasFar);
        set4(s,"ridgeBasis",ridge.basis);
        s.setVec3("lakeViewer",eye);
        // Surface contacts use identical knot heights during the colour,
        // mirror and depth passes. Keep wake and ring ages in one place.
        if(isSurface||&s==depth.get()||&s==leafDepth.get()||&s==water.get()){
            auto& room=*f.west;
            set4(s,"hull",room.boatWake);
            s.setFloat("speed",room.cruise.aboard?room.cruise.speed:0);
            s.setInt("rippleCount",int(room.rings.size()));
            if(!room.rings.empty())glUniform4fv(glGetUniformLocation(s.handle(),"ripples[0]"),
                 GLsizei(room.rings.size()),&room.rings[0].x);
        }
        s.setFloat("poolEnergy",caustics.energy);
        s.setFloat("stepShadow",1.f/float(shadowSize));set4(s,"roofBounds",roofBounds);
        auto strike=wl::strike(f.west->bellAge);
        s.setFloat("bellTime",strike.sinceContact);
        s.setVec3("bellCentre",f.west->bell);
        s.setVec3("hammer",strike.offset);
        s.setVec3("teaCentre",f.west->tea);
        s.setVec3("drift",vec3(vec2(d.weather.gust),float(d.weather.fetch)));
        vec3 warp{1,mirror?-1.f:1.f,1};
        s.setVec3("along",direction*warp);s.setVec3("above",up*warp*tangent);
        s.setVec3("across",right*(aspect*tangent));
    }
    // Calculate once per frame. All passes see the same membership.
    int studioView=std::getenv("WL_INSPECT")?std::atoi(std::getenv("WL_INSPECT")):0;
    bool traceDetails=std::getenv("WL_TRACE_DETAILS")!=nullptr;
    bool canopyDepth=std::getenv("WL_NO_CANOPY_DEPTH")==nullptr;
    bool trimOuter=std::getenv("WL_KEEP_INNER_SHADOW")==nullptr;
    bool sweepShadows=std::getenv("WL_FULL_SHADOW_CUT")==nullptr;
    bool distanceOnly=std::getenv("WL_DISTANCE_ONLY")!=nullptr;
    void architectureLevels(const Frame& f){
        wl::Lens lens{eye,direction,right,up,tangent,aspect,wl::nearClip(eye.y),f.height,eco};
        const auto& batches=f.west->model.batches;
        for(size_t i=0;i<batches.size();++i){
            auto& u=*units[i];const auto& b=batches[i];
            u.detail=wl::detailVisibility(lens,u.center,u.halfBox,u.nearD,u.farD,
                                          distanceOnly?0:b.feature,u.used);
            u.used=u.detail.keep;
        }
    }
    // Override only registered, static trees. Cull by the same outer
    // limit as the parent batch and retain its instance order. Reuse
    // these assignments across all passes until the lens changes.
    std::vector<wl::CrownLevel> inlet;
    void chooseCrowns(const wl::Model& model,float projection){
        inlet.clear();
        if(distanceOnly)return;
        for(const auto& rule:model.crownRanges){
            auto& meta=prototypes[rule.group];
            if(meta.dynamic)throw std::runtime_error("Moving crown in a static planting");
            auto& old=meta.previous[rule.instance];
            if(old==255){inlet.push_back({255,0});continue;}
            const auto& g=model.groups[rule.group];
            const auto& x=g.instances[rule.instance];
            float d=distance(eye,instanceCentre(g,x))*projection/x.posScale.w;
            auto choice=wl::crownLevel(d,rule.limits,rule.width);
            inlet.push_back(choice);
            old=static_cast<unsigned char>(choice.level);
            if(choice.coarse>0){
                auto it=std::lower_bound(meta.active.begin(),meta.active.end(),rule.instance);
                if(it==meta.active.end()||*it!=rule.instance)throw std::runtime_error("Missing active crown");
                meta.active.erase(it);
            }
        }
    }
    // Keep coplanar ties in planting order within each set. Submit the
    // individual near crowns first so their covered samples can reject
    // expensive sprays behind them. Never move the mirror, shadow,
    // static detail or window passes. This is independent of LOD.
    bool foregroundFirst=std::getenv("WL_KEEP_PLANT_ORDER")==nullptr;
    std::vector<size_t> plantOrder,background;
    void orderPlants(const wl::Model& model){
        plantOrder.clear();
        if(!foregroundFirst)return;
        background.clear();
        for(size_t j=0;j<model.groups.size();++j){
            const auto& g=model.groups[j];
            bool near=false;
            if(g.projected&&g.instances.size()==1){
                const auto& x=g.instances[0];
                near=x.info.w>=33.f&&x.info.w<=39.f&&distance(eye,instanceCentre(g,x))<38.f;
            }
            auto& list=near?plantOrder:background;
            for(size_t k=0;k<g.levels.size();++k){
                auto slot=prototypes[j].first+k;
                if(units[slot]->plants)list.push_back(slot);
            }
        }
        if(!plantOrder.empty())plantOrder.insert(plantOrder.end(),background.begin(),background.end());
    }
    void chooseLevels(const Frame& frame){
        auto& groups=frame.west->model.groups;
        float lensBias=clamp(tangent/.472f,.35f,1.247f)*(eco?1.36f:1.f);
        float shoreBias=wl::instanceBias(tangent,frame.height,eco);
        float projection=wl::projectionFactor(tangent,frame.height,eco);
        levelsMatch=eye==lastEye&&lastBias==lensBias&&lastShoreBias==shoreBias&&lastProjection==projection;
        lastEye=eye;lastBias=lensBias;lastShoreBias=shoreBias;lastProjection=projection;
        for(unsigned j=0;j<groups.size();++j){
            auto& g=groups[j];auto& meta=prototypes[j];
            if(levelsMatch&&!meta.dynamic)continue;
            meta.active.clear();
            auto first=frame.west->observerBase;
            if(first&&j>=first&&j<frame.west->visitorEnd&&(!frame.west->visitors||frame.west->chart))continue;
            auto& old=meta.previous;
            old.resize(g.instances.size(),255);
            if(g.levels.empty())continue;
            if(meta.alternate){
                units[meta.first+meta.alternate-1]->exchange=0;
                units[meta.first+meta.alternate]->exchange=0;
                meta.alternate=0;
            }
            bool extend=g.lensReach>0&&!distanceOnly;
            float bias=extend?shoreBias:lensBias;
            float maxD=wl::instanceCut(g.levels.back().far,extend?g.lensReach:0,bias);
            for(size_t i=0;i<g.instances.size();++i){
                auto& b=g.instances[i].posScale;
                vec3 pos=vec3(b);
                float dx=pos.x-eye.x,dz=pos.z-eye.z;
                float r=g.radius*b.w;
                if(dx*dx+dz*dz>(maxD+r)*(maxD+r)){old[i]=255;continue;}
                auto delta=eye-pos;
                float d=std::max(.0f,length(delta)-r);
                if(g.projected&&!distanceOnly){
                    float range=length(eye-instanceCentre(g,g.instances[i]));
                    if(g.overhang.w>0){
                        auto tip=instancePoint(vec3(g.overhang),g.instances[i]);
                        range=wl::overhangRange(range,length(eye-tip),g.overhang.w*b.w);
                    }
                    d=range*projection/std::max(.001f,b.w);
                }else if(g.levels.size()>1||extend)d*=bias;
                // The old broad crowns change the extent and orientation of
                // whole sprays between rings. Give each covered sample to
                // exactly one of the two models through a short overlap.
                if(g.lodBlend>0&&!distanceOnly&&g.instances.size()==1){
                    old[i]=255;
                    for(unsigned level=0;level<g.levels.size();++level){
                        auto& src=g.levels[level];
                        float next=wl::coarseFraction(d,src.far,level+1<g.levels.size()?g.lodBlend:0);
                        if(next>=1)continue;
                        old[i]=static_cast<unsigned char>(level);
                        meta.active.push_back(unsigned(i));
                        if(next>0){
                            meta.alternate=level+1;
                            units[meta.first+level]->exchange=-next;
                            units[meta.first+level+1]->exchange=next;
                        }
                        break;
                    }
                    continue;
                }
                auto lod=old[i];
                if(lod<g.levels.size()&&d>=g.levels[lod].near*.961f&&d<g.levels[lod].far*1.039f){
                    meta.active.push_back(unsigned(i));continue;
                }
                old[i]=255;
                for(unsigned level=0;level<g.levels.size();++level){
                    auto& b=g.levels[level];
                    if(d>=b.near&&d<b.far){
                        old[i]=static_cast<unsigned char>(level);
                        meta.active.push_back(unsigned(i));break;
                    }
                }
            }
        }
        if(!levelsMatch){
            chooseCrowns(frame.west->model,projection);
            orderPlants(frame.west->model);
        }
    }
    static vec3 instancePoint(vec3 local,const wl::Instance& x){
        vec3 t=vec3(x.rotation);
        vec3 c=local+2.f*cross(t,cross(t,local)+x.rotation.w*local);
        return vec3(x.posScale)+c*x.posScale.w;
    }
    static vec3 instanceCentre(const wl::Group& g,const wl::Instance& x){
        return instancePoint(g.center,x);
    }
    // A standard 84 m cascade covers many needles with one texel. Only
    // the small, individually modelled branch gets another depth interval.
    // Use the chosen LOD and the regular wind/season vertex path. Keeping
    // the projection fixed to the tree avoids camera-relative swimming.
    void branchDepth(const Frame& frame,const WestLight& d,DrawStats& stats){
        frondWeight=0;
        if(eco||priming||frame.west->chart||frame.west->grey)return;
        auto& groups=frame.west->model.groups;
        const Frustum mainCut(view);
        const Frustum mirrorCut(reflection);
        auto reflected=eye*vec3(1,-1,1);
        const auto projection=wl::projectionFactor(tangent,frame.height,eco);
        for(size_t j=0;j<groups.size();++j){
            auto& g=groups[j];
            if(g.contactRadius<=0||g.shelter)continue;
            auto& meta=prototypes[j];
            for(unsigned i:meta.active){
                const auto lod=meta.previous[i];
                const auto& x=g.instances[i];
                auto& u=*units[meta.first+lod];
                if(!u.count||!u.plants||!u.casts||lod>=2)continue;
                const auto centre=instanceCentre(g,x);
                const float radius=x.posScale.w*g.contactRadius;
                float depth=distance(eye,centre)*projection/x.posScale.w;
                float weight=1.f-smoothstep(1.66f,4.74f,depth);
                if(weight<=0||(!mainCut.intersects(centre-eye,radius)&&
                               !mirrorCut.intersects(centre-reflected,radius)))continue;
                frondWeight=weight;
                frondCentre=centre;
                frondView=ortho(-radius,radius,-radius,radius,.25f,4.25f)*
                          lookAt(d.sun*2.25f,vec3(0),vec3(0,1,0));
                // The moon texture uses this unit between the two foliage
                // draws. Restore it before drawing either sky.
                bindMap(14,0);
                if(!frondShadow)depthMap(frondShadow,frondFBO,frondSize);
                glBindFramebuffer(GL_FRAMEBUFFER,frondFBO);
                glViewport(0,0,frondSize,frondSize);
                glClear(GL_DEPTH_BUFFER_BIT);
                set(*leafDepth,frame,d,centre,false);
                leafDepth->setMat4("vp",frondView);
                leafDepth->setVec3("origin",centre);
                leafDepth->setBool("instanced",true);
                // Slot four is reserved for the precipitation pass on
                // solid shelters. Plants never participate in that pass.
                u.reuse=false;u.visible.assign(1,x);
                u.draw(stats,4,true);
                bindMap(14,moon?moon:ink);
                if(traceDetails)std::cout<<"Local shoot shadow "<<u.count/3
                                         <<" triangles, weight "<<weight<<" width "<<2*radius<<'\n';
                return;
            }
        }
    }
    // Two surveyed stands fill the same narrow field of view. Keep their
    // light-space pixel footprint fixed during zooms. The near branch
    // already has its own finer projection and takes precedence.
    static constexpr vec3 inletStand{-1636.9f,8.63f,-837.2f};
    static constexpr vec3 landingStand{-1657.8f,14.66f,-901.f};
    // Semiaxes in east, up and south. Both include wind at the crown tips.
    static constexpr vec3 canopyScale{15.5f,20.7f,22.5f};
    void crownDepth(const Frame& frame,const WestLight& d,DrawStats& stats,GLuint empty){
        crownLight=vec3(0);
        if(!canopyDepth||priming||frondWeight>0||frame.west->chart||frame.west->grey)return;
        const auto lens=1.f-smoothstep(.231f,.395f,tangent);
        if(lens<=0)return;
        const Frustum direct(view),mirror(reflection);
        const auto factor=wl::projectionFactor(tangent,frame.height,eco);
        const float nearTree=smoothstep(24.f,58.f,distance(eye,landingStand));
        auto amount=[&](vec3 point){
            if(!direct.intersects(point-eye,canopyScale.z)&&
               !mirror.intersects(point-eye*vec3(1,-1,1),canopyScale.z))return 0.f;
            float range=distance(eye,point);
            return nearTree*smoothstep(61.f,94.f,range)*
                   (1.f-smoothstep(48.f,95.f,range*factor));
        };
        crownLight.x=lens*amount(inletStand);
        crownLight.y=lens*amount(landingStand);
        if(crownLight.x==0&&crownLight.y==0)return;
        // The half-distance (33.7 m) plus the longest semi-axis
        // (22.5 m) fits the 58 m radius in every sun direction.
        const vec3 centre=(inletStand+landingStand)*.5f;
        constexpr float radius=58.f,reach=381.f;
        frondCentre=centre;
        frondView=ortho(-radius,radius,-radius,radius,1.f,2.f*reach+1.f)*
                  lookAt(d.sun*(reach+1.f),vec3(0),vec3(0,1,0));
        crownLight.z=radius/(reach*frondSize);
        bindMap(14,0);
        if(!frondShadow)depthMap(frondShadow,frondFBO,frondSize);
        glBindFramebuffer(GL_FRAMEBUFFER,frondFBO);
        glViewport(0,0,frondSize,frondSize);
        const auto previous=stats.triangles;
        auto draws=stats.draws;
        submit(frame,d,stats,5,frondView,centre,empty);
        bindMap(14,moon?moon:ink);
        if(traceDetails)std::cout<<"Local canopy shadow "<<stats.triangles-previous
                                 <<" triangles, draws "<<stats.draws-draws<<" weight "<<crownLight.x
                                 <<" / "<<crownLight.y<<" width "<<2*radius<<'\n';
    }
    template<class Draw>
    static void exchangeCrown(float weight,Shader& program,int samples,Draw draw){
        // Work on coverage, before the ordinary opaque depth test. No
        // colour blending, extra offscreen surfaces or GL 4 requirements.
        const auto slots=wl::lodSamples(weight,samples);
        if(samples>1)glEnable(GL_SAMPLE_MASK);
        if(slots.fixed){
            if(samples>1)glSampleMaski(0,slots.fixed);
            draw();
        }
        if(slots.split){
            if(samples>1)glSampleMaski(0,slots.split);
            program.setFloat("lodExchange",slots.fraction);
            draw();
            program.setFloat("lodExchange",0);
        }
        if(samples>1){
            glSampleMaski(0,~0u);
            glDisable(GL_SAMPLE_MASK);
        }
    }
    void submit(const Frame& frame,const WestLight& d,DrawStats& stats,int pass,const mat4& vp,vec3 origin,GLuint empty,
                int samples=1,int rasterSamples=0) {
        bool msaa=samples>1;
        const bool roofPass=pass==4,casting=pass==0||pass==3||pass==5||roofPass,flip=pass==1;
        const Frustum cut(vp);
        const bool check=sweepShadows&&casting&&!roofPass;
        const bool outer=check&&(pass==3||pass==5)&&trimOuter;
        const auto inner=outer?wl::InnerShadow(eye,sunlight,sunOrigin):wl::InnerShadow();
        const bool fit=check&&pass==5&&trimOuter;
        const wl::CanopyFootprint footprint(canopyScale,d.sun);
        auto reachesCrown=[&](vec3 p,float radius,vec3 box){
            return (crownLight.x>0&&footprint.reaches(p-inletStand,radius,box))||
                   (crownLight.y>0&&footprint.reaches(p-landingStand,radius,box));
        };
        // The two landscape shadow maps feed the main image, the mirrored image and
        // the aerial integral. Include refraction at depth, wind excursions,
        // PCF radii and displaced rays from the wet stone of the vaults.
        const auto receivers=check?wl::ShadowReceivers(eye,view,d.sun,eco?4.8f:10.f):wl::ShadowReceivers();
        auto& model=frame.west->model;
        if(!casting)glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        else glClear(GL_DEPTH_BUFFER_BIT);

        if(!roofPass){
            // Reuse only the identical cut of fixed instance transforms.
            // All shaders still run, including wind, lighting and seasons.
            // Actors, loose leaves and contact effects always rebuild.
            auto& key=cuts[pass];
            bool same=levelsMatch&&key.vp==vp&&key.origin==origin&&(!check||key.receiver==view);
            if(outer)same=same&&key.inner==sunlight&&key.anchor==sunOrigin;
            key={vp,origin,view,sunlight,sunOrigin};
            for(size_t j=0;j<model.groups.size();++j){
                auto& meta=prototypes[j];
                const auto& group=model.groups[j];
                for(size_t k=0;k<group.levels.size();k++){
                    auto& u=*units[meta.first+k];
                    u.reuse=same&&!meta.dynamic;
                    u.visible.clear();
                }
                if(same&&!meta.dynamic)continue;
                for(unsigned k:meta.active){
                    auto lod=meta.previous[k];
                    WestUnit& unit=*units[meta.first+lod];
                    if(!unit.count||(casting&&!unit.casts))continue;
                    const auto& x=group.instances[k];float scale=x.posScale.w;
                    vec3 p=group.shelter||group.projected?instanceCentre(group,x):vec3(x.posScale)+group.center*scale;
                    float r=group.radius*scale+.38f;
                    if(flip&&p.y+r<0)continue;
                    if(!cut.intersects(p-origin,r)||(check&&!receivers.possible(p,r)))continue;
                    if(fit&&!reachesCrown(p,r,vec3(0)))continue;
                    if(!meta.dynamic&&inner.covers(p,r))continue;
                    unit.visible.push_back(x);
                    if(meta.alternate){
                        auto& other=*units[meta.first+meta.alternate];
                        if(other.count&&(!casting||other.casts))other.visible.push_back(x);
                    }
                }
            }
        }
        const size_t panes=frame.west->windowGroup?prototypes.at(frame.west->windowGroup).first:units.size();
        // Optional per-prototype trace, after both the lens and frustum
        // cuts. Keep the existing static-detail records unchanged.
        if(traceDetails&&!roofPass){
            for(size_t j=0;j<model.groups.size();++j){
                const auto& g=model.groups[j];
                const auto& meta=prototypes[j];
                for(size_t k=0;k<g.levels.size();++k){
                    const auto& level=g.levels[k];
                    if(!level.label)continue;
                    const auto& u=*units[meta.first+k];
                    size_t selected=0;
                    for(auto i:meta.active)selected+=meta.previous[i]==k;
                    if(meta.alternate&&meta.alternate==k)++selected;
                    const size_t n=u.count?u.active(pass):0;
                    std::cout<<"instance-detail "<<level.label<<" pass="<<pass
                        <<" far="<<level.far<<" total="<<g.instances.size()
                        <<" selected="<<selected<<" submitted="<<n
                        <<" triangles="<<n*(u.count/3)<<" exchange="<<u.exchange<<'\n';
                }
            }
        }
        // Transfer no per-object uniforms. Keep the same level of detail
        // in the mirror and depth passes.
        for(int family=0;family<(roofPass?1:2);++family){
            Shader& shader=*(family?(casting?leafDepth:foliage):(casting?depth:(flip?boundary:solid)));
            auto prepare=[&](Shader& program){
                set(program,frame,d,origin,flip);
                program.setMat4("vp",vp);program.setVec3("origin",origin);
                program.setBool("instanced",false);
                if(!family)program.setFloat("detailWeight",1.f);
                if(family&&!casting){
                    program.setBool("shootAA",msaa);
                    program.setMat4("frondView",frondView);
                    program.setVec3("frondCentre",frondCentre);
                    program.setFloat("frondWeight",frondWeight);
                    program.setVec3("crownLight",crownLight);
                    if(crownLight.z>0){
                        program.setVec3("inletStand",inletStand);
                        program.setVec3("landingStand",landingStand);
                        program.setVec3("canopyScale",canopyScale);
                    }
                    bindMap(14,frondWeight>0||crownLight.z>0?frondShadow:farShadow);
                }
                if(roofPass)program.setFloat("snow",0);
            };
            prepare(shader);
            // Keep the opaque main pass free of discard. Use one copy of
            // the exact same material and light code on the reflection
            // plane and on partial detail batches. Preserve draw order.
            bool prepared=false;
            Shader* bound=&shader;
            float coverage=1;
            for(size_t j=0;j<model.batches.size();++j){
                WestUnit& u=*units[j];
                if(int(u.plants)!=family||!u.count||(casting&&!u.casts))continue;
                if(flip&&u.center.y+u.halfBox.y<0)continue;
                const auto& b=model.batches[j];
                bool trace=traceDetails&&b.label&&pass==2;
                if(!u.used&&!trace)continue;
                vec3 p=u.center-origin;
                bool intersects=true;
                for(auto plane:cut.planes)if(dot(plane,vec4(p,1)) < -dot(abs(vec3(plane)),u.halfBox)){
                    intersects=false;break;
                }
                if(trace)std::cout<<"detail "<<b.label<<" far="<<u.farD<<" depth="<<u.detail.depth
                    <<" px="<<u.detail.pixels<<" selected="<<u.used<<" submitted="<<(u.used&&intersects)
                    <<" triangles="<<u.count/3<<" coverage="<<u.detail.coverage<<'\n';
                if(!u.used||!intersects)continue;
                if(fit&&!reachesCrown(u.center,0.f,u.halfBox))continue;
                if(check&&(!receivers.possible(u.center,length(u.halfBox))||
                           (!u.kinetic&&inner.covers(u.center,length(u.halfBox)))))continue;
                if(!family&&u.detail.coverage!=coverage){
                    coverage=u.detail.coverage;
                    auto* wanted=(!casting&&!flip&&coverage<1)?boundary.get():&shader;
                    if(bound!=wanted){
                        if(wanted!=&shader&&!prepared){prepare(*wanted);prepared=true;}
                        else wanted->use();
                        bound=wanted;
                    }
                    bound->setFloat("detailWeight",coverage);
                }
                u.draw(stats,pass,false);
            }
            if(bound!=&shader)shader.use();
            else if(coverage<1)shader.setFloat("detailWeight",1.f);
            if(roofPass){
                // The cached rain depth rectangle is wider than the camera
                // frustum and remains valid across lens changes. Use the
                // first solid level of opaque stationary groups in the cut.
                shader.setBool("instanced",true);
                size_t blockers=0;
                for(size_t j=0;j<model.groups.size();++j){
                    const auto& g=model.groups[j];
                    if(!g.shelter||g.levels.empty())continue;
                    auto& rock=*units[prototypes[j].first];
                    if(rock.plants||!rock.count)continue;
                    rock.reuse=false;rock.visible.clear();
                    for(const auto& x:g.instances){
                        if(cut.intersects(instanceCentre(g,x)-origin,g.radius*x.posScale.w+.04f))
                            rock.visible.push_back(x);
                    }
                    blockers+=rock.visible.size();
                    rock.draw(stats,pass,true);
                }
                stats.visible+=unsigned(blockers);
                if(traceDetails)std::cout<<"West Lake rain blockers "<<blockers<<'\n';
            }
            if(roofPass&&trafficRoof){
                // The windscreen and wheels fit below this opaque shell. It
                // participates in precipitation occlusion while visible.
                auto bus=frame.west->coachGroup;
                const auto& g=model.groups[bus];
                if(cut.intersects(vec3(g.instances.front().posScale)+g.center-origin,g.radius)){
                    auto& body=*units[prototypes.at(bus).first+1];
                    body.reuse=false;body.visible=g.instances;
                    shader.setBool("instanced",true);
                    body.draw(stats,pass,true);
                }
            }
            if(!roofPass){
                shader.setBool("instanced",true);
                // Writing a sample mask can affect early depth tests and
                // interpolation on unrelated leaves. Specialise only the
                // batches with the fitted redwood atlas, preserving order.
                const bool grid=family&&pass==2&&samples==4&&rasterSamples==4;
                bool sprigsReady=false;
                Shader* current=&shader;
                auto instanceProgram=[&](const WestUnit& u)->Shader&{
                    auto* wanted=grid&&(u.shoots||priming)?sprigs.get():&shader;
                    if(wanted!=current){
                        if(wanted==sprigs.get()&&!sprigsReady){
                            prepare(*wanted);
                            wanted->setBool("instanced",true);
                            sprigsReady=true;
                        }else wanted->use();
                        current=wanted;
                    }
                    return *current;
                };
                const bool ordered=family&&pass==2&&!plantOrder.empty();
                const size_t first=model.batches.size();
                const size_t amount=ordered?plantOrder.size():units.size()-first;
                for(size_t i=0;i<amount;++i){
                    const size_t j=ordered?plantOrder[i]:first+i;
                    WestUnit& u=*units[j];
                    if(int(u.plants)!=family||j==panes)continue;
                    if(!u.active(pass)){u.previous[pass].clear();continue;}
                    stats.visible+=unsigned(u.active(pass));
                    auto& drawing=instanceProgram(u);
                    if(msaa&&u.shoots)glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                    if(u.exchange!=0)exchangeCrown(u.exchange,drawing,samples,[&]{u.draw(stats,pass,true);});
                    else u.draw(stats,pass,true);
                    if(msaa&&u.shoots)glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                }
                // A transitioning tree reuses the very same vertex / index
                // buffers. Attributes 5..7 are disabled on the static VAO,
                // so supply the one transform as generic attribute values.
                if(family){
                    bool constants=false;
                    for(size_t i=0;i<inlet.size();++i){
                        auto choice=inlet[i];
                        if(!traceDetails&&choice.coarse==0)continue;
                        const auto& rule=model.crownRanges[i];
                        const auto& g=model.groups[rule.group];
                        const auto& x=g.instances[rule.instance];
                        auto first=prototypes[rule.group].first;
                        vec3 p=g.shelter||g.projected?instanceCentre(g,x):vec3(x.posScale)+g.center*x.posScale.w;
                        float radius=g.radius*x.posScale.w+.38f;
                        bool visible=(!flip||p.y+radius>=0)&&cut.intersects(p-origin,radius)&&
                                     (!check||receivers.possible(p,radius))&&
                                     (!fit||reachesCrown(p,radius,vec3(0)))&&!inner.covers(p,radius);
                        for(unsigned k=0;k<g.levels.size();++k){
                            auto& u=*units[first+k];
                            bool main=k==choice.level;
                            bool alt=k==choice.level+1&&choice.coarse>0;
                            bool shown=(main||alt)&&visible&&(!casting||u.casts)&&u.count;
                            float exchange=alt?choice.coarse:main?-choice.coarse:0.f;
                            if(traceDetails){
                                float limit=k<4?rule.limits[k]:g.levels[k].far;
                                std::cout<<"instance-detail "<<rule.label<<" pass="<<pass
                                    <<" far="<<limit<<" total=1 selected="<<int(main||alt)
                                    <<" submitted="<<int(shown)<<" triangles="<<(shown?u.count/3:0)
                                    <<" exchange="<<exchange<<'\n';
                            }
                            if(!shown||exchange==0)continue;
                            auto& program=instanceProgram(u);
                            glBindVertexArray(u.vao);
                            glVertexAttrib4fv(5,&x.posScale[0]);
                            glVertexAttrib4fv(6,&x.rotation[0]);
                            glVertexAttrib4fv(7,&x.info[0]);
                            constants=true;
                            ++stats.visible;
                            if(msaa&&u.shoots)glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                            exchangeCrown(exchange,program,samples,[&]{
                                u.draw(stats,pass,false);
                                ++stats.instances;
                            });
                            if(msaa&&u.shoots)glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                        }
                    }
                    if(constants)for(unsigned k=5;k<=7;++k)glVertexAttrib4f(k,0,0,0,1);
                }
            }
        }

        if(!casting){
            bindMap(14,moon?moon:ink);
            set(*sky,frame,d,origin,flip);
            glBindVertexArray(empty);glDrawArrays(GL_TRIANGLES,0,3);
            ++stats.draws;++stats.triangles;
            if(panes<units.size()&&units[panes]->active(pass)){
                // A convex shell. Paint the exiting ray first, followed by the
                // entrance. The reflection has the opposite winding. Blend
                // radiance only, never the two independent picking channels.
                auto& glazing=*units[panes];
                stats.visible+=unsigned(glazing.active(pass));
                (flip?boundary:solid)->use();
                glEnablei(GL_BLEND,0);
                glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ZERO);
                glEnable(GL_CULL_FACE);
                glCullFace(flip?GL_BACK:GL_FRONT);glazing.draw(stats,pass,true);
                glCullFace(flip?GL_FRONT:GL_BACK);glazing.draw(stats,pass,true);
                glCullFace(GL_BACK);glDisable(GL_CULL_FACE);
                glDisablei(GL_BLEND,0);
                glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
                glBindVertexArray(empty);
            }
            if(lamps.count&&!frame.west->grey&&!frame.west->chart&&(d.hours.x<.9999f||priming)){
                set(*lamps.program,frame,d,origin,flip);
                int width=flip?(eco?frame.width/3:frame.width*2/3):frame.width;
                int height=flip?(eco?frame.height/3:frame.height*2/3):frame.height;
                lamps.render(stats,vp,vec3(std::max(1,width),std::max(1,height),.5f/tangent),flip);
            }
        }
    }
    void bloom(Work& work,Target& source,Target& quarter){
        // Do not disturb the depth or identity inputs of the display pass.
        glActiveTexture(GL_TEXTURE1);
        glowHalf.init(quarter.w,quarter.h,0,true,false);
        glowFull.init(quarter.w,quarter.h,0,true,false);
        auto filter=[&](Target& output,int step,GLuint fine,GLuint previous){
            output.bind();diffusion->setInt("stepIndex",step);
            bindMap(5,fine);bindMap(7,previous);
            glDrawArrays(GL_TRIANGLES,0,3);
            ++work.draws;++work.triangles;
        };
        diffusion->use();
        filter(quarter,0,source.image,source.image);
        filter(glowHalf,1,source.image,quarter.image);
        filter(glowFull,2,quarter.image,glowHalf.image);
        bindMap(5,source.image);bindMap(7,glowFull.image);
    }
    void waterPass(const Frame& f,const WestLight& d,Work& w,GLuint empty,Target& hdr,Target& opaque,Target& mirror){
        hdr.resolveTo(opaque);hdr.bind();
        bindMap(5,opaque.image);bindMap(6,opaque.depth);bindMap(7,mirror.image);bindMap(14,mirror.depth);
        if(d.weather.wet>.027f&&!f.west->grey&&!f.west->chart&&!eco&&eye.y<145.f){
            set(*puddles,f,d,eye,false);
            puddles->setFloat("nearClip",wl::nearClip(eye.y));puddles->setFloat("farClip",wl::farClip);
            glBindVertexArray(empty);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDrawArrays(GL_TRIANGLES,0,3);
            glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
            const GLenum attachments[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,attachments);++w.draws;++w.triangles;
        }
        set(*water,f,d,eye,false);
        spectrum.bind();
        auto& room=*f.west;
        water->setMat4("vp",view);
        water->setVec3("axisX",right);water->setVec3("axisY",up);
        water->setFloat("nearClip",wl::nearClip(eye.y));water->setFloat("farClip",wl::farClip);
        auto array=[&](const char* name,const char* counter,int count,const vec4* data){
            water->setInt(counter,count);
            if(count)glUniform4fv(glGetUniformLocation(water->handle(),name),count,&data->x);
        };
        if(!priming){
            // One moored workboat, six background skiffs. Send only their
            // transforms, never displaced camera-space silhouettes.
            const auto& craft=room.model.groups[room.scullGroup].instances;
            std::array<vec4,7> nearby{};
            std::array<vec4,7> stroke{};
            int n=0;
            for(const auto& b:craft){
                vec2 p=wl::xz(vec3(b.posScale));
                if(n>=int(nearby.size())||length(p-wl::xz(eye))>645.f)continue;
                float s=b.rotation.y,c=b.rotation.w;
                nearby[n]=vec4(p,1-2*s*s,-2*s*c);
                stroke[n++]=b.info;
            }
            array("passing[0]","boats",n,nearby.data());
            array("stroke[0]","boats",n,stroke.data());
        }
        std::array<vec4,16> koi{};
        int count=0;
        if(distance(wl::xz(eye),room.shoal)<54)
            for(auto r:room.finMarks)koi[count++]=r;
        for(auto r:room.contacts)if(count<16)koi[count++]=r;
        array("shoal[0]","koiCount",count,koi.data());
        glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        w.waterFaces=rippleGrid.draw(*water,eye,empty,room.chart);
        glDisable(GL_STENCIL_TEST);
        w.triangles+=w.waterFaces;w.draws++;
        bindMap(5,0);bindMap(6,0);bindMap(7,0);bindMap(14,0);
        const int steam=distance(eye,room.tea)<6.f?144:0;
        const int drips=(d.climate.x>.001f||d.climate.w>.10f)&&d.climate.z<.87f?4096:0;
        if((d.climate.x>.001f||d.climate.z>.001f||steam||drips)&&!room.grey&&!room.chart){
            // Transparent precipitation is explicitly excluded from ID,
            // stencil and depth. A drop crossing the spout cannot select it.
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            set(*rain,f,d,eye,false);
            rain->setVec3("across",right);rain->setVec3("above",up);rain->setMat4("vp",view);
            int drops=d.climate.x>.001f?(eco?12400:22500):0;
            int flakes=d.climate.z>.001f?(eco?18600:30900):0;
            rain->setInt("drops",drops);
            rain->setInt("drips",drips);
            rain->setInt("precipitation",drops+flakes);
            rain->setFloat("lens",1.f/tangent);
            glDrawArrays(GL_TRIANGLES,0,(drops+flakes+steam+drips)*6);
            glDisable(GL_BLEND);glDepthMask(GL_TRUE);
            const GLenum slots[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,slots);
            w.flakes=drops+flakes;w.triangles+=(w.flakes+unsigned(steam+drips))*2;
            w.eaveDrops=unsigned(drips);w.vapor=unsigned(steam);w.draws++;
        }
    }
    void shafts(const Frame& f,Work& w){
        // The resolved depth includes the lake. Do not integrate a second
        // optical path underneath a reflective water surface.
        bindMap(12,0);
        int ratio=eco?4:3;
        atmosphere.init(std::max(1,(f.width+ratio-1)/ratio),std::max(1,(f.height+ratio-1)/ratio),0,true,false);
        atmosphere.bind();bindMap(12,ridgeDepth);
        set(*aerosol,f,WestLight(f),eye,false);
        aerosol->setFloat("nearClip",wl::nearClip(eye.y));
        aerosol->setFloat("farClip",wl::farClip);
        glDrawArrays(GL_TRIANGLES,0,3);++w.draws;++w.triangles;
        bindMap(12,atmosphere.image);
    }
    template<class Mark>
    void draw(const Frame& frame,Work& work,Mark mark,Target& hdr,Target& opaque,Target& mirror,
              GLuint shadowFBO,GLuint shadow,GLuint empty,const GLuint* textures,bool cheap,int size){
        const WestLight day(frame);
        eco=cheap;
        cameras(frame,size,day);
        frame.west->flutter(eye,frame.seconds,frame.season,frame.hand);
        work.drift=frame.west->aloft;work.fallen=frame.west->down+frame.west->afloat;
        if(frame.hideSelection){
            // A photograph may be opened in a fresh process. Start its
            // hysteresis bands from the lens rather than the prior visitor
            // path, and place the exposure tile at the same origin on replay.
            lastBias=-1;
            for(auto& meta:prototypes)meta.previous.clear();
            for(auto& unit:units)unit->used=false;
            roofBounds.x=roofBounds.y=1e6f;
        }
        architectureLevels(frame);
        chooseLevels(frame);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
        rootField.bind(false);
        rootField.update(frame,work);
        updateHorizon(frame.west->relief,day.sun,work);
        rootField.bind(true);bindMap(14,moon?moon:ink);
        glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_3D,clouds);
        bindMap(0,ink);for(int i=1;i<=3;++i)bindMap(i,textures[i]);
        // The top-down depth pass suppresses displacement. Keep a
        // complete, non-feedback texture bound for its vertex sampler.
        bindMap(4,0);bindMap(8,ink);bindMap(9,leaves);bindMap(10,plaques?plaques:ink);swatches.bind();
        shoots.bind();
        bool shelter=frame.west->coachGroup&&frame.west->visitors&&!frame.west->chart;
        if((day.climate.w>.002f||day.climate.x>.002f||day.climate.z>.002f||day.weather.snow>.002f)&&
           (distance(vec2(roofBounds),wl::xz(eye))>18||trafficRoof!=shelter)){
            trafficRoof=shelter;
            // 96 complete height texels per step. At the old 12 m step
            // the data would slide by a fraction of a texel when rebuilt.
            constexpr float jump=112.f*96.f/roofSize;
            roofBounds.x=round(eye.x/jump)*jump;roofBounds.y=round(eye.z/jump)*jump;
            glBindFramebuffer(GL_FRAMEBUFFER,roofFBO);glViewport(0,0,roofSize,roofSize);
            mat4 plan=ortho(-56.f,56.f,-56.f,56.f,0.f,576.f)*lookAt(vec3(0),vec3(0,-1,0),vec3(0,0,-1));
            submit(frame,day,work,4,plan,vec3(roofBounds.x,512,roofBounds.y),empty);
        }
        bindMap(8,roof);
        glBindFramebuffer(GL_FRAMEBUFFER,shadowFBO);glViewport(0,0,size,size);
        submit(frame,day,work,0,sunlight,sunOrigin,empty);
        bindMap(11,0);
        glBindFramebuffer(GL_FRAMEBUFFER,farFBO);glViewport(0,0,farMapSize,farMapSize);
        submit(frame,day,work,3,distantLight,distantOrigin,empty);
        bindMap(11,farShadow);
        branchDepth(frame,day,work);
        crownDepth(frame,day,work,empty);
        work.shadows=work.draws;work.shadowTriangles=work.triangles;mark(0);
        bindMap(4,shadow);bindMap(8,roof);
        // In the geometry passes slot 7 is free. In the water pass
        // it returns to the mirror. The texture is never its own input.
        bindMap(7,0);spectrum.bind();
        caustics.render(day.sun,day.wind,day.obscured,frame.camera.eye.y,frame.seconds,
                        !eco&&!frame.west->grey&&!frame.west->chart,work,empty);
        bindMap(7,caustics.tile);
        enclosure.bind(5,true);
        mirror.bind();submit(frame,day,work.reflected,1,reflection,eye*vec3(1,-1,1),empty);
        work.reflectW=mirror.w;work.reflectH=mirror.h;mark(1);
        hdr.bind();submit(frame,day,work.mainPass,2,view,eye,empty,work.samples,hdr.rasterSamples);
        auto& m=work.mainPass;auto& r=work.reflected;
        work.draws+=m.draws+r.draws;work.uploaded+=m.uploaded+r.uploaded;
        work.triangles+=m.triangles+r.triangles;work.visible=m.visible;
        work.instances+=m.instances+r.instances;mark(2);
        rootField.bind(false);bindMap(14,0);
        glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_3D,0);
        enclosure.bind(5,false);
        enclosure.bind(1,true);
        waterPass(frame,day,work,empty,hdr,opaque,mirror);
        enclosure.bind(1,false);
        mark(3);
    }
};
