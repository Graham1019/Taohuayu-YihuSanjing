#include "Renderer.hpp"
#include "West.hpp"
#include "Detail.hpp"
#include "ShadowReceivers.hpp"
#include <cstdlib>
#include "Shader.h"
#include "Arbor.hpp"
#include "Egret.hpp"
#include "Environment.hpp"
#include "Lake.hpp"
#include "Pavilion.hpp"
#include <chrono>
#include <stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <cstddef>
#include <cstring>

namespace grove {
namespace {
using namespace glm;
using Path=std::filesystem::path;
#include "GardenTargets.inl"
#include "Shelter.inl"
struct Frustum {
    std::array<vec4,6> planes;
    explicit Frustum(mat4 vp){
        mat4 t=transpose(vp);
        for(int i=0;i<6;++i){
            vec4 p=t[3]+t[i/2]*(i%2?-1.f:1.f);
            planes[i]=p/length(vec3(p));
        }
    }
    bool intersects(vec3 p,float radius)const{
        for(auto plane:planes) if(dot(plane,vec4(p,1)) < -radius)return false;
        return true;
    }
};

// The application owns one GL context. Count actual live mesh VAOs, including
// lazily allocated per-view instance arrays and the scale-test blocks.
unsigned meshArrays=0;
struct Batch {
    GLuint vao=0,vertices=0,indices=0,stream=0;
    // Main, shadow and reflected frusta have different membership. A VAO
    // for each view holds the same vertex/index buffers, and its own
    // instance data. The dynamic path remains available for forest stress
    // runs and the --stream control.
    struct Resident {
        GLuint vao=0,buffer=0;
        std::vector<Inst> previous;
        ~Resident(){
            if(vao){glDeleteVertexArrays(1,&vao);--meshArrays;}
            if(buffer)glDeleteBuffers(1,&buffer);
        }
    };
    Resident views[3];
    GLsizei indexCount=0;
    Batch()=default;
    Batch(const Batch&)=delete;
    ~Batch(){
        if(vao)--meshArrays;
        glDeleteVertexArrays(1,&vao);
        GLuint names[]{vertices,indices,stream};
        glDeleteBuffers(3,names);
    }
    void load(const Mesh& m) {
        if(m.indices.empty()||m.indices.size()%3)throw std::runtime_error("Invalid mesh");
        if(!vao) {
            glGenVertexArrays(1,&vao);++meshArrays;
            glGenBuffers(1,&vertices);glGenBuffers(1,&indices);glGenBuffers(1,&stream);
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vertices);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(m.vertices.size()*sizeof(Vertex)),m.vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(m.indices.size()*sizeof(std::uint32_t)),m.indices.data(),GL_STATIC_DRAW);
        indexCount=GLsizei(m.indices.size());
        describe(vao,stream);
    }
    void describe(GLuint array,GLuint instances) const {
        glBindVertexArray(array);
        glBindBuffer(GL_ARRAY_BUFFER,vertices);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
        auto attrib=[](unsigned i,int n,std::size_t offset,int stride) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<const void*>(offset));
        };
        attrib(0,3,offsetof(Vertex,p),sizeof(Vertex));attrib(1,3,offsetof(Vertex,n),sizeof(Vertex));
        attrib(2,2,offsetof(Vertex,uv),sizeof(Vertex));attrib(3,3,offsetof(Vertex,color),sizeof(Vertex));
        attrib(4,2,offsetof(Vertex,kind),sizeof(Vertex));
        static_assert(sizeof(Inst)==4*sizeof(vec4));
        glBindBuffer(GL_ARRAY_BUFFER,instances);
        for(unsigned i=0;i<4;++i){
            attrib(5+i,4,i*sizeof(vec4),sizeof(Inst));glVertexAttribDivisor(5+i,1);
        }
        glBindVertexArray(0);
    }
    void submit(DrawStats& w,const std::vector<Inst>& data,int slot){
        if(data.empty()){
            if(slot>=0)views[slot].previous.clear();
            return;
        }
        if(slot<0){draw(w,data);return;}
        auto& s=views[slot];
        if(!s.vao){
            glGenVertexArrays(1,&s.vao);++meshArrays;
            glGenBuffers(1,&s.buffer);
            describe(s.vao,s.buffer);
        }
        glBindVertexArray(s.vao);
        // Compare all attributes, including flower masks. Changes in order,
        // season, pose or replay cannot reuse stale GPU bytes.
        auto bytes=data.size()*sizeof(Inst);
        if(data.size()!=s.previous.size()||std::memcmp(data.data(),s.previous.data(),bytes)!=0){
            glBindBuffer(GL_ARRAY_BUFFER,s.buffer);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(bytes),data.data(),GL_DYNAMIC_DRAW);
            w.uploaded+=bytes;
            s.previous=data;
        }
        issue(w,data.size());
    }
    void repeat(DrawStats& w,int slot)const{
        const auto& stored=views[slot];
        if(stored.previous.empty())return;
        glBindVertexArray(stored.vao);
        issue(w,stored.previous.size());
    }
    void deform(const Mesh& m){
        if(!vao||m.indices.size()!=std::size_t(indexCount)){load(m);return;}
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vertices);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(m.vertices.size()*sizeof(Vertex)),m.vertices.data(),GL_STREAM_DRAW);
        // The wing poses share one topology. The index buffer remains resident.
        glBindVertexArray(0);
    }
    void draw(DrawStats& w,const Inst* items,std::size_t count)const{
        if(!count)return;
        glBindVertexArray(vao);
        if(items){
            glBindBuffer(GL_ARRAY_BUFFER,stream);
            glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(count*sizeof(Inst)),items,GL_STREAM_DRAW);
            w.uploaded+=count*sizeof(Inst);
        }
        issue(w,count);
    }
    void issue(DrawStats& w,std::size_t count)const{
        glDrawElementsInstanced(GL_TRIANGLES,indexCount,GL_UNSIGNED_INT,nullptr,GLsizei(count));
        w.draws++; w.triangles+=std::uint64_t(indexCount/3)*count;w.instances+=unsigned(count);
    }
    void draw(DrawStats& w,const std::vector<Inst>& data)const{draw(w,data.data(),data.size());}
};

#include "Drift.inl"
// A block is invalidated on changes in culling, scale, replay or wind eligibility.
// The CPU release sampler rejects horizontal distances above 25 m. Only whole
// crowns beyond that bound can reuse their mask bytes across successive frames.
constexpr unsigned blockSize=48;
struct FarBlock {
    Batch petals,leaves;
    std::uint64_t saved=0, visible=0, epoch=0;
    unsigned numFlowers=0,numLeaves=0;
    bool dirty=false;
    void setup(){petals.load(makeFlower(2));leaves.load(makeLeaf(2));}
    void prepare(std::uint64_t current){
        dirty=visible!=saved||current!=epoch;
        saved=visible;epoch=current;
    }
    void submit(DrawStats& work,const Layout& l,unsigned first,bool flower,std::vector<Inst>& scratch) {
        if(!visible)return;
        auto& count=flower?numFlowers:numLeaves;
        const auto& data=flower?l.flowers:l.leaves;
        if(dirty){
            scratch.clear();
            for(unsigned bit=0;bit<blockSize;++bit)if(visible&(1ull<<bit)){
                auto& t=l.trees[first+bit];
                auto start=data.begin()+(flower?t.first:t.leafFirst);
                scratch.insert(scratch.end(),start,start+(flower?t.count:t.leafCount));
            }
            count=unsigned(scratch.size());
        }
        (flower?petals:leaves).draw(work,dirty?scratch.data():nullptr,count);
    }
};

GLuint texture(const Path& p){
    int w=0,h=0,b=0;
    auto* pixels=stbi_load(p.u8string().c_str(),&w,&h,&b,3);
    if(!pixels)throw std::runtime_error("Missing texture: "+p.u8string());
    GLuint tex;
    glGenTextures(1,&tex); glBindTexture(GL_TEXTURE_2D,tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return tex;
}
#include "WestGPU.inl"
float dist2(vec3 a,vec3 b){auto d=a-b;return dot(d,d);}
}
struct Renderer::Impl {
    Path directory;
    std::unique_ptr<WestGPU> west;
    Shader surface,depth,sky,water,glow,finish,pickShader;
    Target hdr,scene,mirror,veil,selection[2];
    // When porcelain cannot be in frame there is a single binary set:
    // the same per-sample stone coverage as the previously accepted build.
    // Never use an averaged ordinal for a multiple-object frame.
    float potSpan=0;
    bool pendingIds=false;
    void loadPot(const Mesh& m){
        teapot.load(m);
        const auto centre=potCenter();potSpan=0;
        for(const auto& v:m.vertices)potSpan=std::max(potSpan,length(v.p-centre));
        potSpan+=.01f;
    }
    void ensureIds(){
        if(!pendingIds)return;
        hdr.resolveIds(scene);
        pendingIds=false;
    }
    int cursorIndex=0;
    bool hasSelection=false,groveReady=false,isletReady=false;
    std::uint64_t selectedEpoch=0;
    Place active=Place::Islet;
    Batch groveSoil;
#ifdef CG_PORTAL_TEST
    bool failStage=false,forceDual=false;
#endif
    LakeGrid lake;
    int msaa;
    Batch arbor[plantKinds],distant[plantKinds],flush[3],architecture,teapot,cliffs,islandSoil;
    Drift drift;
    Batch egret[2];
    std::array<Inst,2> flight{};
    std::vector<Inst> farPlants;
    Batch wood[prototypes][3],blossom[3],blade[3],grass[2],rocks,litter,soil,stone,petal[5][2],pines,hedges,herbs;
    std::vector<Inst> trees[prototypes][3],flowers[3],leaves[3],tufts[2],stones,petals,hills,brush,beds;
    std::vector<Inst> detached[5][2];
    std::vector<std::unique_ptr<FarBlock>> cache[3];
    std::vector<Inst> scratch;
    // Only the immutable ground cover may replay a culling decision. The
    // wind, lighting, season and clock remain shader inputs every frame.
    // No matching by tolerance: a lens or a single matrix entry can move
    // an instance across a frustum plane. Never store transient petals here.
    struct GroundView {
        bool ready=false,eco=false;
        mat4 vp{1};
        vec3 eye{};
        bool hit(const mat4& next,vec3 from,bool cheap){
            if(ready&&vp==next&&eye==from&&eco==cheap)return true;
            ready=true;vp=next;eye=from;eco=cheap;
            return false;
        }
    } ground[3];
    void setupBlocks(const Garden& g){
        for(auto& v:ground)v.ready=false;
        for(auto& list:cache){
            list.clear();
            auto count=(g.layout.trees.size()+blockSize-1)/blockSize;
            for(std::size_t j=0;j<count;++j){
                list.push_back(std::make_unique<FarBlock>());
                list.back()->setup();
            }
        }
    }
    GLuint maps[4]{},shelter=0,shadow=0,fbo=0,empty=0;
    int size;
    bool eco,reuse;
    Impl(const Path& folder,const Garden& g,const Mesh& stele,bool economical,bool cacheEnabled,int samples):
        directory(folder),surface(folder/"shaders/garden.vert",folder/"shaders/garden.frag"),
        depth(folder/"shaders/garden.vert",folder/"shaders/depth.frag"),
        sky(folder/"shaders/sky.vert",folder/"shaders/sky.frag"),
        water(folder/"shaders/lake.vert",folder/"shaders/lake.frag"),
        glow(folder/"shaders/screen.vert",folder/"shaders/veil.frag"),
        finish(folder/"shaders/screen.vert",folder/"shaders/finish.frag"),
        pickShader(folder/"shaders/screen.vert",folder/"shaders/selection.frag"),msaa(samples),
        size(economical?1536:3072),eco(economical),reuse(cacheEnabled) {
        GLint limit=0;glGetIntegerv(GL_MAX_SAMPLES,&limit);
        msaa=std::min(int(limit),samples);
        active=g.island?Place::Islet:Place::Stress;
        glClearColor(0,0,0,1);
        for(auto& p:selection)p.init(1,1,0,true,false);
        pickShader.use();pickShader.setInt("coverage",10);pickShader.setInt("history",9);
        lake.build(eco);
        water.use();water.setInt("behind",5);water.setInt("zBuffer",6);water.setInt("mirror",7);water.setInt("shadowMap",4);
        glow.use();glow.setInt("hdr",5);
        finish.use();finish.setInt("hdr",5);finish.setInt("coverage",10);finish.setInt("zBuffer",6);finish.setInt("veil",7);finish.setInt("selection",9);finish.setInt("shafts",12);
        for(int i=0;i<3;++i){
            for(unsigned j=0;j<prototypes;++j)wood[j][i].load(g.shapes[j].wood[i]);
            blossom[i].load(makeFlower(i));blade[i].load(makeLeaf(i));flush[i].load(makeFlush(i));
        }
        for(int i=0;i<2;++i)grass[i].load(makeTuft(i));
        pines.load(makePine());hedges.load(makeHedge());herbs.load(makeHerbs());
        rocks.load(makeRock());litter.load(makePetal(1));
        for(int part=0;part<5;++part)for(int lod=0;lod<2;++lod)
            petal[part][lod].load(makePetal(lod,part));
        (g.island?islandSoil:soil).load(g.soil);stone.load(stele);
        for(int i=0;i<plantKinds;i++)arbor[i].load(makeArbor(i));
        for(int i=0;i<plantKinds;++i)distant[i].load(makeArbor(i,true));
        if(g.island){architecture.load(g.island->pavilion);loadPot(g.island->pot);cliffs.load(g.island->granite);}
        setupBlocks(g);
        glGenVertexArrays(1,&empty);
        glActiveTexture(GL_TEXTURE0);
        glGenTextures(1,&shelter);bakeShelter(shelter,g.island.get());
        maps[0]=texture(folder/"textures/sky/sky_panorama.jpg");
        for(int i=1;i<4;++i)maps[i]=texture(folder/"textures/grass"/("grass_0"+std::to_string(i)+".jpg"));
        glGenFramebuffers(1,&fbo);
        glGenTextures(1,&shadow);glBindTexture(GL_TEXTURE_2D,shadow);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadow,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Shadow target incomplete");
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        surface.use();surface.setInt("shadowMap",4);surface.setInt("shelter",8);
        surface.setInt("meadow",1);surface.setInt("moss",2);surface.setInt("dust",3);
        surface.setFloat("shadowTexel",1.f/size);
        sky.use();sky.setInt("panorama",0);
        glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
        glEnable(GL_MULTISAMPLE);
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Unable to stage initial landscape");
        isletReady=bool(g.island);
    }
    ~Impl(){
        glDeleteVertexArrays(1,&empty);glDeleteTextures(4,maps);glDeleteTextures(1,&shelter);glDeleteTextures(1,&shadow);
        glDeleteFramebuffers(1,&fbo);
    }
    void pass(const Frame& f,const Garden& g,const Wind& wind,const mat4& vp,DrawStats& w,bool casting,bool mirrored) {
        auto& s=casting?depth:surface;
        auto& layout=g.layout;
        s.use();s.setMat4("vp",vp);s.setFloat("seconds",f.seconds);s.setFloat("bloomClock",f.bloom);s.setVec3("hand",f.hand);
        s.setBool("clipLake",mirrored);
        Frustum frustum(vp);
        for(auto& group:trees)for(auto& set:group)set.clear();
        for(auto& set:flowers)set.clear();
        for(auto& set:leaves)set.clear();
        // Cull crowns once. When a tree overlaps a threshold, each attachment
        // picks its own detail level so the whole crown cannot pop at once.
        const float closeCut=mirrored?.82f:eco?1.16f:1.92f, mid=mirrored?8.f:eco?8.5f:14.f;
        auto addRange=[&](const std::vector<Inst>& src,unsigned first,unsigned count,std::vector<Inst>* bins,float distance,float radius){
            if(distance>mid+radius){
                bins[2].insert(bins[2].end(),src.begin()+first,src.begin()+first+count);
                return;
            }
            for(unsigned i=first;i<first+count;++i){
                auto& inst=src[i];
                vec3 p(inst.posScale);
                if(!frustum.intersects(p,.52f))continue;
                float sq=dist2(f.camera.eye,p);
                float offset=.88f+.22f*inst.bloom.z;
                int lod=sq<closeCut*closeCut*offset&&!casting?0:(sq<mid*mid*offset?1:2);
                if(casting&&sq>25.f)lod=2;
                bins[lod].push_back(inst);
            }
        };
        int channel=casting?1:mirrored?2:0;
        int slot=g.island&&reuse?channel:-1;
        auto& blocks=cache[channel];
        for(auto& block:blocks)block->visible=0;
        for(unsigned id=0;id<layout.trees.size();++id) {
            const auto& tree=layout.trees[id];
            if(!frustum.intersects(tree.center,tree.radius))continue;
            float d=length(tree.center-f.camera.eye);
            int lod=d<6.f&&!casting?0:(d<(eco?12.f:20.f)?1:2);
            if(!casting){w.visible++;w.wood[lod]++;}
            trees[tree.model][lod].push_back(tree.pose);
            vec3 delta=tree.center-f.camera.eye;
            float safe=25.1f+tree.radius;
            if(!g.island&&delta.x*delta.x+delta.z*delta.z>safe*safe) {
                blocks[id/blockSize]->visible|=1ull<<(id%blockSize);
                continue;
            }
            addRange(layout.flowers,tree.first,tree.count,flowers,d,tree.radius);
            addRange(layout.leaves,tree.leafFirst,tree.leafCount,leaves,d,tree.radius);
        }
        s.setInt("mode",0);
        const Inst identity=instance();
        if(g.island){
            if(frustum.intersects({2.f,4.7f,-1.f},8.1f)){
                architecture.draw(w,&identity,1);
                if(!casting)s.setBool("pot",true);
                teapot.draw(w,&identity,1);
                if(!casting)s.setBool("pot",false);
            }
            cliffs.draw(w,&identity,1);
            for(int j=0;j<2;++j)if(frustum.intersects(vec3(flight[j].posScale),1.36f))
                egret[j].draw(w,&flight[j],1);
            constexpr float bounds[]{10.f,6.f,6.f,1.95f,1.64f,1.1f,1.35f,.63f,2.18f,1.36f,.98f};
            for(int j=0;j<plantKinds;++j){
                if(j==7&&f.season.y<.001f)continue;
                if(j==6&&f.season.w>.998f)continue;
                scratch.clear();farPlants.clear();
                for(auto& a:g.island->plants[j]){
                    float r=bounds[j]*a.posScale.w;
                    if(!frustum.intersects(vec3(a.posScale)+vec3(0,.29f*r,0),r))continue;
                    vec3 centre(a.posScale);
                    // The shadow and the mirror use the same camera-side LOD decision.
                    vec3 observer=f.camera.eye;observer.y=std::abs(observer.y);
                    bool small=(j>=5&&j<=8)||j==10;
                    float cut=small?(eco?10.f:13.f)*a.posScale.w+5.f:(eco?18.f:26.f)*a.posScale.w+9.f;
                    if(distant[j].vao&&dist2(centre,observer)>cut*cut)farPlants.push_back(a);
                    else scratch.push_back(a);
                }
                w.foliage[0]+=unsigned(scratch.size());w.foliage[1]+=unsigned(farPlants.size());
                arbor[j].submit(w,scratch,slot);
                distant[j].submit(w,farPlants,slot);
            }
        }
        if(frustum.intersects(vec3(layout.stone.posScale)+vec3(0,1.5f,0),2.f))stone.draw(w,&layout.stone,1);
        s.setInt("mode",1);
        for(unsigned i=0;i<prototypes;++i)for(int j=0;j<3;++j)wood[i][j].submit(w,trees[i][j],slot);
        s.setInt("mode",2);
        for(int i=0;i<3;++i){
            blossom[i].submit(w,flowers[i],slot);
            if(!casting)w.flowers[i]=unsigned(flowers[i].size());
        }
        for(unsigned i=0;i<blocks.size();++i){
            auto& b=*blocks[i];b.prepare(wind.generation());
            if(!reuse)b.dirty=true; // A/B control: identical grouping, explicit re-upload.
            b.submit(w,layout,i*blockSize,true,scratch);
            if(!casting&&b.visible)w.flowers[2]+=b.numFlowers;
        }
        s.setInt("mode",3);
        for(int i=0;i<3;++i){
            blade[i].submit(w,leaves[i],slot);
            if(!casting)w.leaves[i]=unsigned(leaves[i].size());
        }
        for(unsigned i=0;i<blocks.size();++i){
            auto& b=*blocks[i];b.submit(w,layout,i*blockSize,false,scratch);
            if(!casting&&b.visible)w.leaves[2]+=b.numLeaves;
        }
        if(g.island&&f.season.y+f.season.z>.002f){
            s.setInt("mode",8);
            for(int i=0;i<3;++i){
                flush[i].submit(w,flowers[i],slot);w.flush[i]=unsigned(flowers[i].size());
            }
        }
        s.setInt("mode",4);
        for(auto& shapes:detached)for(auto& level:shapes)level.clear();
        for(const auto& bladePose:wind.particles()){
            float d2=dist2(f.camera.eye,vec3(bladePose.posScale));
            int lod=d2<closeCut*closeCut*(.88f+.22f*bladePose.bloom.z)&&!casting?0:1;
            detached[unsigned(bladePose.misc.w)][lod].push_back(bladePose);
        }
        for(int part=0;part<5;++part)for(int lod=0;lod<2;++lod)
            petal[part][lod].draw(w,detached[part][lod]);
        if(!casting||g.island) {
            if(slot>=0&&ground[slot].hit(vp,f.camera.eye,eco)){
                s.setInt("mode",0);
                rocks.repeat(w,slot);pines.repeat(w,slot);hedges.repeat(w,slot);
                s.setInt("mode",5);
                for(auto& batch:grass)batch.repeat(w,slot);
                herbs.repeat(w,slot);
                s.setInt("mode",6);litter.repeat(w,slot);
            }else{
                for(auto& x:tufts)x.clear();
                stones.clear();petals.clear();hills.clear();brush.clear();beds.clear();
                for(auto& a:g.pines)if(frustum.intersects(vec3(a.posScale),a.posScale.w*1.1f))hills.push_back(a);
                for(auto& a:g.hedges)if(frustum.intersects(vec3(a.posScale),a.posScale.w*1.4f))brush.push_back(a);
                for(auto& a:g.herbs)if((g.island||dist2(vec3(a.posScale),f.camera.eye)<185.f)&&frustum.intersects(vec3(a.posScale),.31f*a.posScale.w+.015f))beds.push_back(a);
                for(auto& a:g.grass){
                    vec3 p(a.posScale);float d=dist2(p,f.camera.eye);
                    if((!g.island&&d>(eco?100.f:289.f))||!frustum.intersects(p,.38f*a.posScale.w+.015f))continue;
                    tufts[d<(eco?14.f:48.f)?0:1].push_back(a);
                }
                for(auto& a:g.rocks)if(frustum.intersects(vec3(a.posScale),1.07f*a.posScale.w))stones.push_back(a);
                for(auto& a:g.litter)if(frustum.intersects(vec3(a.posScale),.08f))petals.push_back(a);
                s.setInt("mode",0);
                rocks.submit(w,stones,slot);pines.submit(w,hills,slot);hedges.submit(w,brush,slot);
                s.setInt("mode",5);
                for(int i=0;i<2;++i)grass[i].submit(w,tufts[i],slot);
                herbs.submit(w,beds,slot);
                s.setInt("mode",6);
                litter.submit(w,petals,slot);
            }
            if(g.island){
                s.setInt("mode",0);drift.draw(w,casting);
            }
        }else{
            s.setInt("mode",0);
            if(frustum.intersects({0,1,0},22)){
                rocks.draw(w,g.rocks);
                if(f.camera.eye.y<8&&!eco){
                    s.setInt("mode",5);
                    herbs.draw(w,g.herbs);grass[1].draw(w,g.grass);
                }
            }
        }
        // The opaque island occludes much of the terrain. Allow early depth
        // testing to reject hidden soil before evaluating the texture blend.
        if(!casting||g.island){
            s.setInt("mode",0);
            (g.island?islandSoil:active==Place::Grove?groveSoil:soil).draw(w,&identity,1);
        }
    }
    void prepareTargets(const Frame& f,bool island){
        hdr.init(f.width,f.height,msaa,false,true,true);
        scene.init(f.width,f.height,0,true,true,true);
        if(!eco)veil.init(std::max(1,f.width/4),std::max(1,f.height/4),0,true,false);
        if(island)mirror.init(std::max(1,eco?f.width/3:f.width*2/3),std::max(1,eco?f.height/3:f.height*2/3),0,true);
    }
    void drawWorld(const Frame& f,const Garden& g,const Wind& wind,const mat4& view,const mat4& light,
                   const Daylight& day,DrawStats& w,bool mirrored){
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        surface.use();
        surface.setVec3("eye",f.camera.eye);surface.setMat4("sunlight",light);
        // Only the brief incision response is world-space (also reflected).
        float t=f.passage.x;
        float pulse=t<0.f?0.f:(.34f+.66f*smoothstep(0.f,.115f,t))*(1.f-smoothstep(.13f,.61f,t));
        surface.setFloat("stonePulse",f.teaPassage?0.f:pulse);surface.setBool("groveArt",f.place==Place::Grove);
        surface.setBool("pigment",f.pigment);surface.setBool("transmission",f.transmission);
        environment(surface,f,day,bool(g.island));
        if(mirrored){glFrontFace(GL_CW);glEnable(GL_CLIP_DISTANCE0);}
        pass(f,g,wind,view,w,false,mirrored);
        if(mirrored){glFrontFace(GL_CCW);glDisable(GL_CLIP_DISTANCE0);}
        sky.use();sky.setMat4("inverseVP",inverse(view));sky.setVec3("eye",f.camera.eye);
        environment(sky,f,day,bool(g.island));sky.setBool("groveArt",f.place==Place::Grove);
        glBindVertexArray(empty);glDrawArrays(GL_TRIANGLES,0,3);w.draws++;w.triangles++;
    }
    void drawLake(const Frame& f,const Wind& wind,const Daylight& day,const mat4& view,const mat4& reflect,const mat4& light,Work& w){
        hdr.resolveTo(scene); // Opaque colour and depth now immutable while the lake is drawn.
        hdr.bind();
        bindMap(5,scene.image);bindMap(6,scene.depth);bindMap(7,mirror.image);
        water.use();environment(water,f,day,true);
        water.setVec3("eye",f.camera.eye);water.setMat4("vp",view);
        water.setMat4("inverseVP",inverse(view));water.setMat4("mirrorVP",reflect);
        water.setMat4("sunlight",light);
        auto& pulses=wind.ripples();
        water.setInt("ringCount",int(pulses.size()));
        if(!pulses.empty())glUniform4fv(glGetUniformLocation(water.handle(),"rings[0]"),GLsizei(pulses.size()),&pulses[0].x);
        // A tap on an occluding leaf or rock must not reach the lake behind it.
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS,1,0xff);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glBindVertexArray(lake.vao);glDrawElements(GL_TRIANGLES,lake.n,GL_UNSIGNED_INT,nullptr);
        glDisable(GL_STENCIL_TEST);
        w.waterFaces=unsigned(lake.n/3);w.draws++;w.triangles+=w.waterFaces;
        bindMap(5,0);bindMap(6,0);bindMap(7,0);
    }
    void display(const Frame& f,const Daylight& day,Work& w){
        const bool selecting=f.pointer&&f.place!=Place::Stress&&!f.hideSelection&&f.passage.x<0;
        hdr.resolveTo(scene);
        // A click can arrive before the next mouse motion. Keep the exact
        // just-drawn attachment available for a lazy probe on that frame.
        pendingIds=hdr.pairEnabled;
        if(selecting||(f.passage.x>=0.f&&f.passage.x<.76f))ensureIds();
        bindMap(10,hdr.pairEnabled?scene.coverage:scene.image);
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(empty);
        bindMap(5,scene.image);bindMap(6,scene.depth);
        const bool inspecting=f.west&&west->studioView!=0;
        const bool localAir=f.west&&!inspecting&&!f.west->grey&&f.camera.eye.y<138.f;
        if(localAir)west->shafts(f,w);
        else bindMap(12,scene.image);
        if(selecting){
            int next=1-cursorIndex;
            selection[next].bind();pickShader.use();
            pickShader.setBool("stoneOnly",!hdr.pairEnabled);
            bindMap(9,selection[cursorIndex].image);
            bool carry=hasSelection&&!f.resetSelection&&selectedEpoch==f.sceneEpoch;
            set4(pickShader,"probe",{float(f.pointer.x),float(f.pointer.y),f.uiSeconds,carry?1.f:0.f});
            glDrawArrays(GL_TRIANGLES,0,3);++w.draws;++w.triangles;
            cursorIndex=next;selectedEpoch=f.sceneEpoch;
        }
        if(!f.deliver||f.printBox.z)hasSelection=selecting;
        bindMap(9,selection[cursorIndex].image);
        if(!eco&&f.west&&!inspecting){
            west->bloom(w,scene,veil);
        }else if(!eco&&!inspecting){
            veil.bind();glow.use();
            glDrawArrays(GL_TRIANGLES,0,3);++w.draws;++w.triangles;
            bindMap(7,veil.image);
        }else{
            // The economical branch skips bloom. Keep its inactive sampler
            // complete on drivers that validate the whole linked program.
            bindMap(7,scene.image);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,f.deliver);glViewport(0,0,f.width,f.height);
        finish.use();finish.setFloat("exposure",inspecting?1.f:day.exposure*f.exposure);
        finish.setFloat("tangentY",std::tan(radians(f.camera.fov)*.5f));
        finish.setBool("economical",eco||inspecting);finish.setFloat("focus",f.focus);finish.setFloat("aperture",inspecting?0.f:f.aperture);
        finish.setFloat("nearD",f.west?wl::nearClip(f.camera.eye.y):f.camera.eye.y>18?.16f:.018f);
        finish.setFloat("farD",f.west?wl::farClip:std::max(430.f,f.camera.eye.y*4.6f));
        set4(finish,"season",f.season);
        if(f.west){
            const auto& sky=f.west->weather;
            set4(finish,"lakeLight",sky.light);
            set4(finish,"lakeCover",sky.cover);
            finish.setBool("neutral",inspecting||f.west->grey||f.west->chart);
        }
        set4(finish,"passage",f.passage);
        finish.setBool("lakeBloom",f.west!=nullptr);
        finish.setBool("hasAir",localAir);
        finish.setBool("allowHover",selecting);
        finish.setBool("stoneOnly",!hdr.pairEnabled);
        finish.setBool("showCinnabar",f.pigment&&f.place!=Place::WestLake);finish.setBool("tea",f.teaPassage);
        finish.setFloat("pixelScale",f.pixelScale);
        glDrawArrays(GL_TRIANGLES,0,3);++w.draws;++w.triangles;
        bindMap(12,0);bindMap(10,0);bindMap(9,0);bindMap(5,0);bindMap(6,0);bindMap(7,0);glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(0);glEnable(GL_DEPTH_TEST);
    }
#include "LakeInventory.inl"
    Work render(const Frame& f,const Garden& g,const Wind& wind,const unsigned* queries) {
        using timer=std::chrono::steady_clock;
        Work w;w.samples=msaa;w.shadowSize=size;
        auto begin=timer::now();
        auto mark=[&](int i){
            if(queries&&i<4){
                glEndQuery(GL_TIME_ELAPSED);
                glBeginQuery(GL_TIME_ELAPSED,queries[i+1]);
            }
            auto now=timer::now();w.stages[i]=std::chrono::duration<double,std::milli>(now-begin).count();begin=now;
        };
        prepareTargets(f,bool(g.island)||f.west);
        // A conservative sphere enclosing every vertex of the static pot.
        // Mirror visibility never contributes to the interaction target.
        const bool dual=f.west||(g.island&&Frustum(f.camera.matrix(float(f.width)/f.height)).intersects(potCenter(),potSpan));
#ifdef CG_PORTAL_TEST
        hdr.pairOutput(dual||forceDual);
#else
        hdr.pairOutput(dual);
#endif
        auto day=daylight(f.season);
        if(f.west){
            if(!west||!west->ready)throw std::runtime_error("West Lake not staged");
            west->draw(f,w,mark,hdr,scene,mirror,fbo,shadow,empty,maps,eco,size);
            day.exposure=1;
            display(f,day,w);mark(4);
            if(auditLake&&!west->priming&&++auditFrames==8)snapshotLake();
            return w;
        }
        drift.prepare(f,g);
        if(g.island){
            flight=egrets(f.seconds,f.hand,f.season);
            for(int i=0;i<2;++i){
                auto b=makeEgret(flight[i].misc.x,flight[i].misc.y);
                egret[i].deform(b);
                w.flightBytes+=unsigned(b.vertices.size()*sizeof(Vertex));
            }
        }
        w.flakes=unsigned(drift.crystals.size());w.fallen=unsigned(drift.resting);
        w.drift=unsigned(drift.flutter.size()-drift.resting);
        auto view=f.camera.matrix(float(f.width)/f.height);
        auto reflect=view*scale(mat4(1.f),vec3(1,-1,1));
        float extent=f.camera.fov<40?5.5f:13.f;
        const vec3 dir=f.camera.forward();
        float ahead=extent*.56f;
        if(dir.y<-.12f&&f.camera.eye.y>5.f) {
            ahead=std::clamp((2.f-f.camera.eye.y)/dir.y,7.28f,500.f);
            extent=std::max(extent,.87f*ahead);
        }
        vec3 focus=f.camera.eye+dir*ahead;
        focus.y=clamp(focus.y,1.f,5.f);
        if(g.island){
            focus={0.f,2.7f,0.f};extent=22.7f;
            // Inspection lights use a close projection to resolve the incision,
            // independent of the normal camera-independent island cascade.
            if(f.inspection==1&&length(f.camera.eye-vec3(g.layout.stone.posScale))<6.f){
                focus=vec3(g.layout.stone.posScale)+vec3(0,1.65f,0);extent=3.1f;
            }
        }
        vec3 up=std::abs(f.sun.y)>.96f?vec3(0,0,1):vec3(0,1,0);
        float reach=std::max(8.f,extent*1.65f);
        mat4 light=ortho(-extent,extent,-extent,extent,1.f,2*reach+3)*lookAt(focus+f.sun*reach,focus,up);
        vec4 anchor=light*vec4(0,0,0,1);
        light[3].x+=(std::round(anchor.x*size*.5f)*2.f/size-anchor.x);
        light[3].y+=(std::round(anchor.y*size*.5f)*2.f/size-anchor.y);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);
        bindMap(4,0);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,size,size);
        glClear(GL_DEPTH_BUFFER_BIT);
        depth.use();environment(depth,f,day,bool(g.island));
        pass(f,g,wind,light,w,true,false);
        w.shadows=w.draws;w.shadowTriangles=w.triangles;
        mark(0);
        bindMap(4,shadow);bindMap(8,shelter);
        for(int i=0;i<4;++i)bindMap(i,maps[i]);
        if(g.island){
            Frame flipped=f;
            flipped.camera.eye.y=-flipped.camera.eye.y;
            mirror.bind();
            drawWorld(flipped,g,wind,reflect,light,day,w.reflected,true);
            w.reflectW=mirror.w;w.reflectH=mirror.h;
        }
        mark(1);
        hdr.bind();
        drawWorld(f,g,wind,view,light,day,w.mainPass,false);
        auto& m=w.mainPass;
        w.visible=m.visible;
        for(int i=0;i<3;++i){w.wood[i]=m.wood[i];w.flowers[i]=m.flowers[i];w.leaves[i]=m.leaves[i];}
        w.draws+=w.reflected.draws+m.draws;w.uploaded+=w.reflected.uploaded+m.uploaded;
        w.triangles+=w.reflected.triangles+m.triangles;
        mark(2);
        if(g.island)drawLake(f,wind,day,view,reflect,light,w);
        mark(3);
        display(f,day,w);mark(4);
        return w;
    }

};
Renderer::Renderer(const Path& p,const Garden& g,const Mesh& stele,bool economical,bool cache,int samples):impl(std::make_unique<Impl>(p,g,stele,economical,cache,samples)){}
Renderer::~Renderer()=default;
Work Renderer::draw(const Frame& f,const Garden& g,const Wind& w,const unsigned* query){return impl->render(f,g,w,query);}
#ifdef CG_PORTAL_TEST
void Renderer::failNextGroveStage(){impl->groveReady=false;impl->failStage=true;}
#endif
#include "Prime.inl"
bool Renderer::stageWest(wl::World& world,unsigned bytes){
    if(!impl->west)impl->west=std::make_unique<WestGPU>(impl->directory);
    return impl->west->pump(world,bytes);
}
void Renderer::cancelWest(){impl->west.reset();}
void Renderer::prepareWorld(const Garden& g,Place place){
    auto& r=*impl;
    // A generated VAO name alone does not prove that its storage was
    // uploaded. A failed allocation must not make a later retry skip work.
    if(place==Place::WestLake)return;
    if(place==Place::Stress)r.soil.load(g.soil);
    else if(place==Place::Grove){
        if(!r.groveReady)r.groveSoil.load(g.soil);
#ifdef CG_PORTAL_TEST
        if(r.failStage){r.failStage=false;throw std::runtime_error("Injected failure after staging terrain");}
#endif
    }else if(!r.isletReady){
        glActiveTexture(GL_TEXTURE0);bakeShelter(r.shelter,g.island.get());
        r.islandSoil.load(g.soil);
        r.architecture.load(g.island->pavilion);r.loadPot(g.island->pot);r.cliffs.load(g.island->granite);
    }
    if(glGetError()!=GL_NO_ERROR){
        while(glGetError()!=GL_NO_ERROR){}
        throw std::runtime_error("Unable to stage landscape");
    }
    if(place==Place::Islet)r.isletReady=true;
    if(place==Place::Grove)r.groveReady=true;
}
void Renderer::activate(const Garden& g,Place place){
    auto& r=*impl;
    if((place==Place::WestLake&&(!r.west||!r.west->ready))||
       (place==Place::Grove&&!r.groveReady)||(place==Place::Islet&&!r.isletReady))
        throw std::logic_error("Unprepared landscape");
    // Both art worlds need exactly one block. Scale sweeps own their
    // temporary extra blocks only while active. No reallocation on return.
    const auto n=(g.layout.trees.size()+blockSize-1)/blockSize;
    if(r.cache[0].size()!=n)r.setupBlocks(g);
    else for(auto& list:r.cache)for(auto& block:list){
        block->saved=block->visible=block->epoch=0;
    }
    for(auto& view:r.ground)view.ready=false;
    r.active=place;r.hasSelection=false;
}
unsigned Renderer::residentBlocks()const{
    unsigned n=0;for(const auto& list:impl->cache)n+=unsigned(list.size());return n;
}
unsigned Renderer::meshArrays()const{return grove::meshArrays;}
unsigned Renderer::selectionMap()const{
    return impl->hasSelection?impl->selection[impl->cursorIndex].image:0;
}
glm::vec4 Renderer::selectionSample()const{
    vec4 p(0);
    if(selectionMap()){
        glBindFramebuffer(GL_READ_FRAMEBUFFER,impl->selection[impl->cursorIndex].fbo);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,&p.x);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    }
    return p;
}
#ifdef CG_PORTAL_TEST
std::vector<glm::u8vec2> Renderer::identities() const{
    impl->ensureIds();
    auto& t=impl->scene;
    std::vector<glm::u8vec2> ids(size_t(t.w)*t.h);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,t.fbo);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    if(impl->hdr.pairEnabled){
        glReadBuffer(GL_COLOR_ATTACHMENT1);
        glReadPixels(0,0,t.w,t.h,GL_RG,GL_UNSIGNED_BYTE,ids.data());
        glReadBuffer(GL_COLOR_ATTACHMENT0);
    }else{
        std::vector<glm::vec4> colors(ids.size());
        glReadPixels(0,0,t.w,t.h,GL_RGBA,GL_FLOAT,colors.data());
        for(size_t i=0;i<ids.size();++i)ids[i]={std::uint8_t((1.f-colors[i].a)*255.f+.5f),0};
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    return ids;
}
void Renderer::forceDualTest(bool force){impl->forceDual=force;}
bool Renderer::dualCoverage() const{return impl->hdr.pairEnabled;}
bool Renderer::pendingCoverage() const{return impl->pendingIds;}
#endif
Pick Renderer::pick(Pixel p)const{
    const auto& t=impl->scene;
    if(!p||p.x>=t.w||p.y>=t.h||!t.fbo)return Pick::None;
    impl->ensureIds();
    glBindFramebuffer(GL_READ_FRAMEBUFFER,t.fbo);
    // Only a discrete press/release requests a CPU result. Use the exact
    // pixel and the same half-coverage rule as the GPU hover probe.
    vec4 v(0);
    if(impl->hdr.pairEnabled){
        glReadBuffer(GL_COLOR_ATTACHMENT1);
        glReadPixels(p.x,p.y,1,1,GL_RGBA,GL_FLOAT,&v.x);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
    }else{
        vec4 rgba(0);
        glReadPixels(p.x,p.y,1,1,GL_RGBA,GL_FLOAT,&rgba.x);
        v.r=1.f-rgba.a;
    }
    GLubyte water=0;
    if(impl->active==Place::Islet||impl->active==Place::WestLake)
        glReadPixels(p.x,p.y,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&water);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    if(impl->active==Place::WestLake){
        // Never classify an interpolated object number. The unchanged RG
        // channels carry book and pot. At an equal split there is no winner.
        float rg=std::max(v.r,v.g), ba=std::max(v.b,v.a);
        if(ba>=.5f&&ba>=rg){
            if(ba==rg||v.b==v.a)return Pick::None;
            return v.b>v.a?Pick::Bell:Pick::Striker;
        }
    }
    if(impl->active!=Place::Stress){
        if(v.r>=.5f&&v.r>v.g)return impl->active==Place::WestLake?Pick::Book:Pick::Stone;
        if(v.g>=.5f&&v.g>v.r)return Pick::Teapot;
    }
    return water==1?Pick::Lake:Pick::Sky;
}
void Renderer::setQuality(bool economical,int samples){
    auto& r=*impl;
    r.hasSelection=false;
    GLint limit=0;glGetIntegerv(GL_MAX_SAMPLES,&limit);
    int count=economical?0:std::min(samples,int(limit));
    if(r.eco==economical&&count==r.msaa)return;
    // Only recreate targets whose sample count or dimensions change.
    // Keep all scene VBOs, instance caches and the current simulation.
    r.eco=economical;r.msaa=count;r.size=economical?1536:3072;
    r.hdr.release();r.veil.release();r.mirror.release();
    r.lake.build(economical);
    bindMap(4,r.shadow);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,r.size,r.size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot resize shadow map");
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    r.surface.use();r.surface.setFloat("shadowTexel",1.f/r.size);
    bindMap(4,0);glActiveTexture(GL_TEXTURE0);
}
int Renderer::samples()const{return impl->msaa;}
float Renderer::readDepth(int x,int y,bool* water)const{
    if(water)*water=false;
    auto& t=impl->scene;
    if(x<0||x>=t.w||y<0||y>=t.h||!t.fbo)return 1;
    glBindFramebuffer(GL_READ_FRAMEBUFFER,t.fbo);
    if(water){GLubyte v=0;glReadPixels(x,y,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&v);*water=v==1;}
    float d=1;glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);return d;
}
int Renderer::shadowSize()const{return impl->size;}
}
