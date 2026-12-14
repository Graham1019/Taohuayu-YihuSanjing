#include "Renderer.hpp"
#include "Shader.h"
#include <stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <cstddef>

namespace grove {
namespace {
using namespace glm;
using Path=std::filesystem::path;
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

struct Batch {
    GLuint vao=0,vertices=0,indices=0,stream=0;
    GLsizei indexCount=0;
    Batch()=default;
    Batch(const Batch&)=delete;
    ~Batch(){
        glDeleteVertexArrays(1,&vao);
        GLuint names[]{vertices,indices,stream};
        glDeleteBuffers(3,names);
    }
    void load(const Mesh& m) {
        if(m.indices.empty()||m.indices.size()%3)throw std::runtime_error("Invalid mesh");
        if(!vao) {
            glGenVertexArrays(1,&vao);
            glGenBuffers(1,&vertices);glGenBuffers(1,&indices);glGenBuffers(1,&stream);
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vertices);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(m.vertices.size()*sizeof(Vertex)),m.vertices.data(),GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(m.indices.size()*sizeof(std::uint32_t)),m.indices.data(),GL_STATIC_DRAW);
        indexCount=GLsizei(m.indices.size());
        auto attrib=[](unsigned i,int n,std::size_t offset,int stride) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,stride,reinterpret_cast<const void*>(offset));
        };
        attrib(0,3,offsetof(Vertex,p),sizeof(Vertex));attrib(1,3,offsetof(Vertex,n),sizeof(Vertex));
        attrib(2,2,offsetof(Vertex,uv),sizeof(Vertex));attrib(3,3,offsetof(Vertex,color),sizeof(Vertex));
        attrib(4,2,offsetof(Vertex,kind),sizeof(Vertex));
        static_assert(sizeof(Inst)==4*sizeof(vec4));
        glBindBuffer(GL_ARRAY_BUFFER,stream);
        for(unsigned i=0;i<4;++i){
            attrib(5+i,4,i*sizeof(vec4),sizeof(Inst));glVertexAttribDivisor(5+i,1);
        }
        glBindVertexArray(0);
    }
    void draw(Work& w,const Inst* items,std::size_t count)const{
        if(!count)return;
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,stream);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(count*sizeof(Inst)),items,GL_STREAM_DRAW);
        glDrawElementsInstanced(GL_TRIANGLES,indexCount,GL_UNSIGNED_INT,nullptr,GLsizei(count));
        w.draws++; w.triangles+=std::uint64_t(indexCount/3)*count;w.uploaded+=count*sizeof(Inst);
    }
    void draw(Work& w,const std::vector<Inst>& data)const{draw(w,data.data(),data.size());}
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
float dist2(vec3 a,vec3 b){auto d=a-b;return dot(d,d);}
}
struct Renderer::Impl {
    Shader surface,depth,sky;
    Batch wood[prototypes][3],blossom[3],blade[3],grass[2],rocks,litter,soil,stone,petal;
    std::vector<Inst> trees[prototypes][3],flowers[3],leaves[3],tufts[2],stones,petals;
    GLuint maps[4]{},shadow=0,fbo=0,empty=0;
    int size;
    bool eco;
    Impl(const Path& folder,const Garden& g,bool economical):
        surface(folder/"shaders/garden.vert",folder/"shaders/garden.frag"),
        depth(folder/"shaders/garden.vert",folder/"shaders/depth.frag"),
        sky(folder/"shaders/sky.vert",folder/"shaders/sky.frag"),
        size(economical?1536:3072),eco(economical) {
        for(int i=0;i<3;++i){
            for(unsigned j=0;j<prototypes;++j)wood[j][i].load(g.shapes[j].wood[i]);
            blossom[i].load(makeFlower(i));blade[i].load(makeLeaf(i));
        }
        for(int i=0;i<2;++i)grass[i].load(makeTuft(i));
        rocks.load(makeRock());litter.load(makePetal(2));petal.load(makePetal(1));
        soil.load(g.soil);stone.load(makeStone(folder));
        glGenVertexArrays(1,&empty);
        glActiveTexture(GL_TEXTURE0);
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
        surface.use();surface.setInt("shadowMap",4);
        surface.setInt("meadow",1);surface.setInt("moss",2);surface.setInt("dust",3);
        surface.setFloat("shadowTexel",1.f/size);
        sky.use();sky.setInt("panorama",0);
        glDisable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
        glEnable(GL_MULTISAMPLE);
    }
    ~Impl(){
        glDeleteVertexArrays(1,&empty);glDeleteTextures(4,maps);glDeleteTextures(1,&shadow);
        glDeleteFramebuffers(1,&fbo);
    }
    void pass(const Frame& f,const Garden& g,const Wind& wind,const mat4& vp,Work& w,bool casting) {
        auto& s=casting?depth:surface;
        auto& layout=g.layout;
        s.use();s.setMat4("vp",vp);s.setFloat("seconds",f.seconds);s.setFloat("bloomClock",f.bloom);s.setVec3("hand",f.hand);
        Frustum frustum(vp);
        for(auto& group:trees)for(auto& set:group)set.clear();
        for(auto& set:flowers)set.clear();
        for(auto& set:leaves)set.clear();
        // Cull crowns once. When a tree overlaps a threshold, each attachment
        // picks its own detail level so the whole crown cannot pop at once.
        const float closeCut=eco?1.16f:1.92f, mid=eco?8.5f:14.f;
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
        for(auto& tree:layout.trees) {
            if(!frustum.intersects(tree.center,tree.radius))continue;
            float d=length(tree.center-f.camera.eye);
            int lod=d<6.f&&!casting?0:(d<(eco?12.f:20.f)?1:2);
            if(!casting){w.visible++;w.wood[lod]++;}
            trees[tree.model][lod].push_back(tree.pose);
            addRange(layout.flowers,tree.first,tree.count,flowers,d,tree.radius);
            addRange(layout.leaves,tree.leafFirst,tree.leafCount,leaves,d,tree.radius);
        }
        s.setInt("mode",0);
        const Inst identity=instance();
        if(!casting)soil.draw(w,&identity,1);
        if(frustum.intersects(vec3(layout.stone.posScale)+vec3(0,1.5f,0),2.f))stone.draw(w,&layout.stone,1);
        s.setInt("mode",1);
        for(unsigned i=0;i<prototypes;++i)for(int j=0;j<3;++j)wood[i][j].draw(w,trees[i][j]);
        s.setInt("mode",2);
        for(int i=0;i<3;++i){
            blossom[i].draw(w,flowers[i]);
            if(!casting)w.flowers[i]=unsigned(flowers[i].size());
        }
        s.setInt("mode",3);
        for(int i=0;i<3;++i){
            blade[i].draw(w,leaves[i]);
            if(!casting)w.leaves[i]=unsigned(leaves[i].size());
        }
        s.setInt("mode",4);
        petal.draw(w,wind.particles());
        if(!casting) {
            for(auto& x:tufts)x.clear();
            stones.clear();petals.clear();
            for(auto& a:g.grass){
                vec3 p(a.posScale);float d=dist2(p,f.camera.eye);
                if(d>(eco?100.f:289.f)||!frustum.intersects(p,.38f))continue;
                tufts[d<(eco?14.f:48.f)?0:1].push_back(a);
            }
            for(auto& a:g.rocks)if(frustum.intersects(vec3(a.posScale),a.posScale.w))stones.push_back(a);
            for(auto& a:g.litter)if(frustum.intersects(vec3(a.posScale),.08f))petals.push_back(a);
            s.setInt("mode",0);
            rocks.draw(w,stones);
            s.setInt("mode",5);
            for(int i=0;i<2;++i)grass[i].draw(w,tufts[i]);
            s.setInt("mode",6);
            litter.draw(w,petals);
        }else{
            s.setInt("mode",0);rocks.draw(w,g.rocks);
        }
    }
    Work render(const Frame& f,const Garden& g,const Wind& wind) {
        Work w;
        auto view=f.camera.matrix(float(f.width)/f.height);
        float extent=f.camera.fov<40?5.5f:13.f;
        vec3 focus=f.camera.eye+f.camera.forward()*(extent*.56f);
        focus.y=clamp(focus.y,1.f,5.f);
        vec3 up=std::abs(f.sun.y)>.96f?vec3(0,0,1):vec3(0,1,0);
        mat4 light=ortho(-extent,extent,-extent,extent,1.f,55.f)*lookAt(focus+f.sun*26.f,focus,up);
        // Snap the projection to one shadow texel to reduce shimmer during a walk.
        vec4 anchor=light*vec4(0,0,0,1);
        light[3].x+=(std::round(anchor.x*size*.5f)*2.f/size-anchor.x);
        light[3].y+=(std::round(anchor.y*size*.5f)*2.f/size-anchor.y);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,0);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glViewport(0,0,size,size);
        glClear(GL_DEPTH_BUFFER_BIT);
        pass(f,g,wind,light,w,true);
        w.shadows=w.draws;w.shadowTriangles=w.triangles;
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glBindTexture(GL_TEXTURE_2D,shadow);
        for(int i=0;i<4;++i){
            glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,maps[i]);
        }
        glActiveTexture(GL_TEXTURE0);
        glViewport(0,0,f.width,f.height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        surface.use();surface.setVec3("eye",f.camera.eye);surface.setVec3("sun",f.sun);
        surface.setMat4("sunlight",light);surface.setBool("pigment",f.pigment);
        surface.setBool("transmission",f.transmission);
        pass(f,g,wind,view,w,false);
        sky.use();sky.setMat4("inverseVP",inverse(view));sky.setVec3("eye",f.camera.eye);sky.setVec3("sun",f.sun);
        glBindVertexArray(empty);glDrawArrays(GL_TRIANGLES,0,3);w.draws++;w.triangles++;
        glBindVertexArray(0);
        return w;
    }
};
Renderer::Renderer(const Path& p,const Garden& g,bool economical):impl(std::make_unique<Impl>(p,g,economical)){}
Renderer::~Renderer()=default;
Work Renderer::draw(const Frame& f,const Garden& g,const Wind& w){return impl->render(f,g,w);}
void Renderer::reloadTerrain(const Garden& g){impl->soil.load(g.soil);}
int Renderer::shadowSize()const{return impl->size;}
}
