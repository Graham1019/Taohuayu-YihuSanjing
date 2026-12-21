// Directional diffuse return for the porch, tile courses and tea room.
// Carries only the registered static geometry, its reflectance and its
// hemispherical visibility. No photograph, sky colour or time of day.
#include "geo/Geo.hpp"
#include <algorithm>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
using glm::vec3;
using glm::vec4;
using glm::u8vec4;
#define WL_PORCH
#include "Occlusion.inl"
#undef WL_PORCH

constexpr int n=wl::swatchSide;
constexpr float tau=6.28318530718f;
// Just outside the two sets of pulls, shaft, steps and raised east plaque.
constexpr vec3 pins[]={{-1695.116f,3.22f,-890.665f},{-1694.433f,3.22f,-895.237f},
                       {-1694.746f,3.261f,-891.603f},{-1693.314f,1.937f,-892.714f},
                       {-1694.405f,5.029f,-892.896f},
                       // East lower slope beneath the second roof, east
                       // tile ends, tea-room south slope and tile ends.
                       {-1694.0413f,6.2200f,-892.8416f},{-1692.8790f,5.5350f,-892.6689f},
                       {-1685.5837f,5.2700f,-894.0323f},{-1685.6920f,4.2850f,-892.1705f},
                       // Turning the hip picks up the nearer flank of the upper roof.
                       {-1697.1791f,6.1700f,-897.5791f},{-1696.9756f,5.5970f,-898.9491f},
                       // Tea-house gable ends. Offset 20 cm from the middle
                       // of each course to clear the overhanging clay.
                       {-1690.5417f,4.2700f,-896.1595f},{-1680.4128f,4.2700f,-895.5709f}};
static_assert(sizeof(pins)/sizeof(*pins)==wl::porchCount);
constexpr int taps=12;

void gather(const wl::Model& model,Tree& tree){
    for(auto& b:model.batches){
        if(b.near>0)continue;
        auto& m=b.mesh;
        for(size_t i=0;i<m.indices.size();i+=3){
            auto& a=m.vertices[m.indices[i]];
            if(a.kind>=32||a.kind==wl::Snowdrift||a.kind==wl::Glazing||a.kind==wl::Window||
               a.kind==wl::Glass||a.kind==wl::Lantern||a.kind==wl::Inscription||
               a.kind==wl::Fish||a.kind==wl::Drifter||a.kind==wl::Observer)continue;
            auto& b1=m.vertices[m.indices[i+1]];
            auto& c=m.vertices[m.indices[i+2]];
            auto lo=glm::min(glm::min(a.p,c.p),b1.p);
            auto hi=glm::max(glm::max(a.p,c.p),b1.p);
            auto out=glm::max(glm::max(lo-pins[2],pins[2]-hi),vec3(0));
            if(glm::dot(out,out)>84*84)continue;
            vec3 e=b1.p-a.p,f=c.p-a.p;
            if(glm::length(glm::cross(e,f))<.00000001f)continue;
            auto colour=glm::pow(glm::max(vec3(.001f),(a.color+b1.color+c.color)/3.f),vec3(2.18f));
            tree.faces.push_back({a.p,e,f,colour});
        }
    }
    if(tree.faces.empty())throw std::runtime_error("No geometry around porch");
    tree.nodes.reserve(tree.faces.size());tree.nodes.emplace_back();
    tree.split(0,0,unsigned(tree.faces.size()));
}
Ray cast(vec3 dir,float distance){
    vec3 safe=dir;
    for(int j=0;j<3;++j)if(std::abs(safe[j])<1.e-9f)safe[j]=1.e-9f;
    return {dir,1.f/safe,distance,.0013f};
}
vec4 sample(const Tree& tree,vec3 origin,vec3 dir,const std::array<vec3,taps>& disk){
    unsigned index=~0u;
    Ray primary=cast(dir,80);
    tree.closest(0,origin,primary,index);
    if(dir.y<0.f&&origin.y<-dir.y*primary.reach){
        // A view of the water carries some environment, never a fixed
        // snapshot of ripples or time-varying reflections.
        return vec4(.019f,.054f,.042f,.15f);
    }
    if(index==~0u)return vec4(0.f,0.f,0.f,glm::smoothstep(-.05f,.098f,dir.y));
    auto& hit=tree.faces[index];
    vec3 normal=glm::normalize(glm::cross(hit.ab,hit.ac));
    if(glm::dot(dir,normal)>0)normal=-normal;
    vec3 p=origin+dir*primary.reach+normal*.0019f;
    vec3 t=glm::normalize(glm::cross(normal,std::abs(normal.x)>.92f?vec3(0,1,0):vec3(1,0,0)));
    vec3 b=glm::cross(normal,t);
    float light=.0f;
    for(auto a:disk){
        vec3 ray=a.x*t+a.y*b+a.z*normal;
        if(!tree.anyHit(0,p,cast(ray,9.5f)))
            light+=.173f+.827f*glm::smoothstep(-.08f,.16f,ray.y);
    }
    return vec4(hit.pigment*(.065f+.935f*light/float(taps)),0);
}
uint32_t crc(const std::vector<u8vec4>& fields){
    uint32_t c=~0u;
    for(auto pixel:fields)for(int j=0;j<4;j++){
        c^=pixel[j];
        for(int bit=0;bit<8;++bit)c=(c>>1)^((c&1)?0xedb88320u:0u);
    }
    return ~c;
}
}
int main(int argc,char** argv){
    try{
        if(argc<3||argc>4)throw std::invalid_argument("west_porch <assets> <output> [threads]");
        int threads=argc>3?std::stoi(argv[3]):8;
        if(threads<1||threads>64)throw std::invalid_argument("Use 1-64 threads");
        Tree tree;
        {
            wl::Model model;
            wl::geography(model,argv[1]);wl::architecture(model);wl::villaArchitecture(model);
            gather(model,tree);
        }
        std::array<vec3,taps> disk;
        for(int i=0;i<taps;++i){
            float r=std::sqrt((i+.5f)/taps),a=2.39996323f*(i+.37f);
            disk[i]={r*std::cos(a),r*std::sin(a),std::sqrt(1-r*r)};
        }
        std::vector<u8vec4> result(n*n*wl::porchCount);
        std::atomic<unsigned> next{0};
        auto row=[&]{
            for(;;){
                unsigned k=next++;
                if(k>=n*wl::porchCount)return;
                vec3 origin=pins[k/n];
                float angle=((k%n+.5f)/n-.5f)*tau*.5f;
                float c=std::cos(angle);
                for(int i=0;i<n;i++){
                    float azimuth=((i+.5f)/n-.5f)*tau;
                    vec3 ray(c*std::cos(azimuth),std::sin(angle),c*std::sin(azimuth));
                    auto value=sample(tree,origin,ray,disk);
                    result[k*n+i]=u8vec4(glm::clamp(value,vec4(0),vec4(1))*255.f+.5f);
                }
            }
        };
        std::vector<std::thread> pool;
        for(int j=1;j<threads;j++)pool.emplace_back(row);
        row();for(auto& t:pool)t.join();
        uint32_t header[]={0x31544c57,n,wl::porchCount,crc(result)};
        static_assert(sizeof(u8vec4)==4);
        std::ofstream file(argv[2],std::ios::binary);
        file.exceptions(std::ios::badbit|std::ios::failbit);
        file.write(reinterpret_cast<char*>(header),sizeof header);
        file.write(reinterpret_cast<char*>(result.data()),std::streamsize(result.size()*4));
        file.close();
        std::cout<<"Porch transfer "<<tree.faces.size()<<" faces, "<<result.size()
                 <<" directions, "<<taps<<" visibility rays, crc "<<header[3]<<std::endl;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;return 1;
    }
}
