// Geometry transfer on placed architecture. WLB1 stores local visibility,
// WLR1 stores a diffuse first bounce at four sun directions. Both keep
// weather, lamp state, intensity and sky colour under runtime control.
#include "geo/Geo.hpp"
#include "West.hpp"
#include <string_view>
#include <algorithm>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
#include <unordered_map>
#include <sstream>

namespace {
using glm::vec3;
using glm::vec4;
using glm::u8vec4;
using Clock=std::chrono::steady_clock;
#define WL_LOCAL_LIGHT
#include "Occlusion.inl"
#undef WL_LOCAL_LIGHT

uint32_t digest(const std::vector<u8vec4>& v){
    uint32_t h=~0u;
    for(auto p:v)for(int j=0;j<4;j++){
        h^=p[j];
        for(int b=0;b<8;++b)h=(h&1)?(h>>1)^0xedb88320u:h>>1;
    }
    return ~h;
}
struct Work {
    wl::Batch* batch;
    std::vector<vec4> bulbs;
    unsigned offset,count;
};
void prepare(wl::Model& model,size_t first,Tree& tree,std::vector<Work>& work,bool court){
    if(!court)wl::lamplight(model);
    std::unordered_map<uint64_t,bool> done;
    for(size_t j=first;j<model.batches.size();++j){
        auto& b=model.batches[j];auto& m=b.mesh;
        // Fine decorative splines also cast short-range contact shade even
        // when disabled for the large solar map.
        if(b.near>0)continue;
        Bounds box;
        for(size_t i=0;i<m.indices.size();i+=3){
            auto& a=m.vertices[m.indices[i]];
            if(a.kind==wl::Snowdrift||a.kind==wl::Lantern||a.kind==wl::Window||
               a.part==wl::beamPart||a.part==wl::ropePart||a.kind>=32)continue;
            auto& q=m.vertices[m.indices[i+1]];
            auto& r=m.vertices[m.indices[i+2]];
            auto e=q.p-a.p,f=r.p-a.p;
            if(glm::length(glm::cross(e,f))<.00000085f)continue;
            if(court){
                // A local occluder tree for both legs of the court rays.
                constexpr vec3 focus(-1694.f,3.f,-893.f);
                auto lo=glm::min(glm::min(a.p,q.p),r.p);
                auto hi=glm::max(glm::max(a.p,q.p),r.p);
                const vec3 dist=glm::max(glm::max(lo-focus,focus-hi),vec3(0));
                if(glm::dot(dist,dist)>38.f*38.f)continue;
            }
            float luma=glm::dot(a.color+q.color+r.color,vec3(.2126,.7152,.0722))/3;
            tree.faces.push_back({a.p,e,f,std::pow(std::max(.01f,luma),2.18f)});
            box.fit(tree.faces.back());
        }
        if(court&&!b.courtReceiver)continue;
        if(!m.studioKey||m.studioTangents.empty())continue;
        if(done[m.studioKey])throw std::runtime_error("Ambiguous lighting group");
        done[m.studioKey]=true;
        std::vector<vec4> bulbs;
        if(!court)for(auto p:model.lampCentres){
            if(glm::length(glm::max(glm::max(box.lo-vec3(p),vec3(p)-box.hi),vec3(0)))<8)
                bulbs.push_back(p);
        }
        auto size=unsigned(m.vertices.size());
        m.studioLight.resize(size,u8vec4(0,0,0,255));
        for(unsigned k=0;k<size;k+=512)work.push_back({&b,bulbs,k,std::min(512u,size-k)});
    }
    tree.nodes.reserve(tree.faces.size());
    tree.nodes.emplace_back();tree.split(0,0,unsigned(tree.faces.size()));
}
vec3 reciprocal(vec3 v){
    for(int j=0;j<3;++j)if(std::abs(v[j])<1.e-11f)v[j]=1.e-11f;
    return 1.f/v;
}
u8vec4 shade(const Tree& tree,const std::vector<vec3>& disk,const Work& w,const wl::Vertex& v){
    constexpr float reach=5.65f;
    vec3 p=v.p+v.n*.0027f;
    vec3 u=glm::normalize(glm::cross(std::abs(v.n.x)>.921f?vec3(0,0,1):vec3(1,0,0),v.n));
    vec3 t=glm::cross(v.n,u);
    float local=0,sky=0,reflection=0;
    for(auto sample:disk){
        vec3 r=u*sample.x+t*sample.y+v.n*sample.z;
        Ray ray{r,reciprocal(r),reach,.00175f};
        unsigned face=~0u;
        tree.closest(0,p,ray,face);
        local+=glm::smoothstep(.006f,.298f,ray.reach);
        if(face==~0u){
            sky+=glm::smoothstep(-.036f,.15f,r.y);
            // A ray travelling out under a canopy can see land or water.
            // Limit its contribution near the horizontal.
            reflection+=.19f*glm::smoothstep(-.05f,.77f,-r.y);
        }else{
            auto& hit=tree.faces[face];
            auto n=glm::normalize(glm::cross(hit.ab,hit.ac));
            if(glm::dot(n,r)>0)n=-n;
            float diffuse=.19f+.81f*glm::smoothstep(-.68f,.96f,n.y);
            reflection+=hit.albedo*diffuse*glm::smoothstep(.014f,.51f,ray.reach);
        }
    }
    // Occlusion of the clustered real lanterns. Use a small offset at
    // the source so an opaque frame still shields its far side.
    float sum=0,clear=0;
    for(auto bulb:w.bulbs){
        auto d=vec3(bulb)-p;float len=glm::length(d);
        if(len<.012f||len>=8.f)continue;
        vec3 r=d/len;float roll=1.f-len*len/64;
        float weight=bulb.w*roll*roll*(.15f+.85f*std::max(.0f,glm::dot(r,v.n)))/(1.35f+len*len);
        sum+=weight;
        if(len<.12f||!tree.anyHit(0,p,{r,reciprocal(r),len-.08f,.002f}))clear+=weight;
    }
    auto byte=[](float x){return uint8_t(glm::clamp(int(std::round(x*255)),0,255));};
    float inv=1.f/float(disk.size());
    // Reserve x=0 for a vertex without a valid stream.
    return {uint8_t(std::max(1,int(byte(local*inv)))),byte(sky*inv),byte(2.2f*reflection*inv),
            sum<=.0001f?uint8_t(255):byte(clear/sum)};
}
std::array<vec3,4> courtyardKeys(){
    wl::Weather w;
    const vec4 summer(0,1,0,0),lateAutumn(0,0,1,0);
    std::array<vec3,4> dir;
    dir[0]=w.sun(summer);
    dir[1]=w.sun(lateAutumn);
    w.light={0,0,0,1};dir[2]=w.sun(summer);
    w.light={0,1,0,0};dir[3]=w.sun(summer);
    return dir;
}
const auto keys=courtyardKeys();
u8vec4 sunReturn(const Tree& tree,const std::vector<vec3>& disk,const Work&,const wl::Vertex& v){
    // Energy arriving from a diffuse first hit. Cosine-weighted emission
    // from the receiver, shadowed at the *source*, in the assembled world.
    vec3 p=v.p+v.n*.00187f;
    vec3 u=glm::normalize(glm::cross(std::abs(v.n.x)>.921f?vec3(0,0,1):vec3(1,0,0),v.n));
    vec3 t=glm::cross(v.n,u);
    vec4 sunlit(0);
    for(auto sample:disk){
        vec3 r=u*sample.x+t*sample.y+v.n*sample.z;
        Ray ray{r,reciprocal(r),16.f,.00104f};
        unsigned face=~0u;
        tree.closest(0,p,ray,face);
        if(face==~0u)continue;
        auto& hit=tree.faces[face];
        vec3 n=glm::normalize(glm::cross(hit.ab,hit.ac));
        if(glm::dot(n,r)>0)n=-n;
        float weight=hit.albedo*glm::smoothstep(.0038f,.028f,ray.reach);
        if(weight<=.012f)continue;
        vec3 q=p+r*ray.reach+n*.00231f;
        if(q.y<0.f)continue;
        for(unsigned j=0;j<4;++j){
            auto d=keys[j];
            float incidence=glm::dot(n,d);
            if(incidence<=.001f)continue;
            Ray test{d,reciprocal(d),23.f,.0011f};
            if(!tree.anyHit(0,q,test))sunlit[j]+=weight*incidence;
        }
    }
    auto y=glm::sqrt(glm::clamp(sunlit/float(disk.size()),vec4(0),vec4(1)));
    return u8vec4(glm::round(y*255.f));
}
void write(const std::filesystem::path& path,wl::Model& model,unsigned samples,bool court){
    std::ofstream out(path,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    uint32_t count=0;
    for(auto& b:model.batches)if(!b.mesh.studioLight.empty())++count;
    if(!count)throw std::runtime_error("No static studio batches");
    uint32_t header[]={court?0x31524c57u:0x31424c57u,count,samples,4};
    out.write(reinterpret_cast<const char*>(header),sizeof header);
    for(auto& b:model.batches){
        auto& m=b.mesh;if(m.studioLight.empty())continue;
        uint32_t n=uint32_t(m.studioLight.size()),crc=digest(m.studioLight);
        out.write(reinterpret_cast<const char*>(&m.studioKey),8);
        out.write(reinterpret_cast<const char*>(&n),4);
        out.write(reinterpret_cast<const char*>(&crc),4);
        out.write(reinterpret_cast<const char*>(m.studioLight.data()),n*4);
        if(court){
            std::cout<<"court key "<<m.studioKey<<" vertices "<<n<<" crc "<<crc<<'\n';
            continue;
        }
        double r=0,g=0,y=0,a=0;unsigned used=0;
        for(auto v:m.studioLight)if(v.x){++used;r+=v.x;g+=v.y;y+=v.z;a+=v.w;}
        double k=1./(255.*std::max(1u,used));
        std::cout<<"stream "<<(b.label?b.label:"-")<<" key "<<m.studioKey<<" vertices "<<used<<"/"<<n
                 <<" local "<<r*k<<" outside "<<g*k<<" reflected "<<y*k/2.2
                 <<" lamp "<<a*k<<" crc "<<crc<<'\n';
    }
    out.close();
}
}
int main(int argc,char** argv){
    try{
        bool court=argc>1&&std::string_view(argv[1])=="--court";
        if(court){--argc;++argv;}
        if(argc<3||argc>5)throw std::invalid_argument("west_daylight [--court] <assets> <output> [rays 64] [threads 8]");
        int n=argc>3?std::stoi(argv[3]):64;
        int threads=argc>4?std::stoi(argv[4]):8;
        if(n<4||n>2048||threads<1||threads>64)throw std::invalid_argument("Sample range");
        auto start=Clock::now();
        auto elapsed=[&](){return std::chrono::duration<double>(Clock::now()-start).count();};
        wl::Model scene;wl::geography(scene,argv[1]);
        auto first=scene.batches.size();
        wl::architecture(scene);wl::villaArchitecture(scene);
        Tree tree;
        std::vector<Work> work;
        prepare(scene,first,tree,work,court);
        auto integrate=court?sunReturn:shade;
        std::vector<vec3> disk;
        for(int i=0;i<n;++i){
            float a=(i+.439f)*2.39996323f,r=std::sqrt((i+.5f)/n);
            disk.emplace_back(r*std::cos(a),r*std::sin(a),std::sqrt(1-r*r));
        }
        std::cout<<"BVH "<<tree.faces.size()<<" triangles, "<<work.size()<<" spans, "
                 <<n<<" rays, "<<threads<<" threads, build_s "<<elapsed()<<std::endl;
        std::atomic<size_t> current{0};
        std::vector<std::thread> pool;
        for(int i=0;i<threads;i++)pool.emplace_back([&](){
            for(;;){
                auto j=current.fetch_add(1);
                if(j>=work.size())break;
                auto& w=work[j];
                auto& m=w.batch->mesh;
                for(size_t k=w.offset;k<w.offset+w.count;++k){
                    if(k>=m.studioTangents.size()||!m.studioTangents[k].w)continue;
                    m.studioLight[k]=integrate(tree,disk,w,m.vertices[k]);
                }
            }
        });
        for(auto& thread:pool)thread.join();
        write(argv[2],scene,unsigned(n),court);
        std::cout<<"total_s "<<elapsed()<<std::endl;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
