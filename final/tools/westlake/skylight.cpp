// Offline hemisphere quadrature in metres, using the same triangle meshes as
// the viewer. Build 'west_skylight' and run: west_skylight final/assets out.bin
#include "SkyVolume.hpp"
#include "geo/Geo.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <thread>
#include <utility>

namespace {
using wl::SkyVolume;
using glm::vec3;
using glm::ivec3;
using Clock=std::chrono::steady_clock;
constexpr int N=SkyVolume::cells;
constexpr int L=SkyVolume::side;
constexpr vec3 origin{SkyVolume::baseX,SkyVolume::baseY,SkyVolume::baseZ};
#include "Occlusion.inl"

struct Brick {
    ivec3 index{};
    std::array<unsigned char,SkyVolume::bytes> values{};
};
std::vector<Ray> hemisphere(int count){
    // Equal-area Fibonacci directions. The decorrelated cutoff implements a
    // soft distance falloff without walking the full ray for the closest hit.
    std::vector<Ray> result;
    for(int i=0;i<count;i++){
        double y=(double(i)+.5)/count;
        double radius=std::sqrt(1.-y*y),phi=(double(i)+.76)*2.39996322972865332;
        vec3 dir(float(radius*std::cos(phi)),float(y),float(radius*std::sin(phi)));
        float reach=6.4f+10.3f*float(std::fmod((i+.178)*.414213562373095,1.));
        result.push_back({dir,1.f/dir,reach});
    }
    return result;
}
#include "ProbeCache.inl"
struct Baker {
    Cache cache;
    Tree tree;
    std::vector<Brick> bricks;
    std::vector<Ray> rays;
    std::vector<unsigned char> used;
    int page(ivec3 i) const{return SkyVolume::page(i.x,i.y,i.z);}
    void read(const std::filesystem::path& base){
        wl::Model scene;
        wl::geography(scene,base);
        size_t first=scene.batches.size();
        wl::architecture(scene);
        wl::villaArchitecture(scene);
        used.assign(SkyVolume::count,0);
        for(size_t j=first;j<scene.batches.size();j++) {
            auto& batch=scene.batches[j];
            if(!batch.casts||batch.near>0)continue;
            const auto& m=batch.mesh;
            for(size_t n=0;n<m.indices.size();n+=3){
                auto& vertex=m.vertices[m.indices[n]];
                if(vertex.kind==wl::Snowdrift)continue;
                if(vertex.part==wl::beamPart||vertex.part==wl::ropePart)continue;
                auto a=vertex.p,b=m.vertices[m.indices[n+1]].p,c=m.vertices[m.indices[n+2]].p;
                float twiceArea=glm::length(glm::cross(b-a,c-a));
                if(twiceArea<.00062f)continue;
                Triangle face{a,b-a,c-a};
                tree.faces.push_back(face);
                // Small joint decoration need not extend the volume. Broader
                // faces get a border for the offset surface lookup.
                Bounds box;box.fit(face);
                auto grid=[](vec3 p){return ivec3(glm::floor((p-origin)/float(SkyVolume::brick)));};
                float skirt=twiceArea>.019f?.96f:.241f;
                ivec3 l=grid(box.lo-skirt),u=grid(box.hi+skirt);
                for(int z=l.z;z<=u.z;++z)for(int y=std::max(l.y,0);y<=u.y;++y)for(int x=l.x;x<=u.x;++x){
                    int k=page({x,y,z});
                    if(k<0)throw std::runtime_error("Architectural bounds exceed probe grid at "+
                        std::to_string(x)+","+std::to_string(y)+","+std::to_string(z));
                    used[k]=1;
                    cache.include(k,face);
                }
            }
        }
        for(int z=0;z<SkyVolume::depth;++z)for(int y=0;y<SkyVolume::height;++y)
        for(int x=0;x<SkyVolume::width;++x){
            ivec3 i(x,y+SkyVolume::startRow(z),z);
            if(used[page(i)]){bricks.emplace_back();bricks.back().index=i;}
        }
        if(bricks.empty()||bricks.size()>size_t(SkyVolume::cap))throw std::runtime_error("Brick capacity");
        std::cout<<"bricks "<<bricks.size()<<" triangles "<<tree.faces.size()
                 <<" samples "<<bricks.size()*L*L*L<<std::endl;
        cache.index(*this);
        tree.nodes.reserve(tree.faces.size());
        tree.nodes.emplace_back();tree.split(0,0,unsigned(tree.faces.size()));
        std::cout<<"BVH nodes "<<tree.nodes.size()<<std::endl;
    }
    float window(ivec3 tile,ivec3 v)const{
        // Adjacent bricks share the exact same endpoint values, even at
        // a reentrant corner where a third neighbour is absent.
        int edge=3;
        ivec3 lo=glm::min(ivec3(0),(v-ivec3(3+N-1))/N);
        ivec3 hi=(v+ivec3(3))/N;
        for(int z=lo.z;z<=hi.z;++z)for(int y=lo.y;y<=hi.y;++y)for(int x=lo.x;x<=hi.x;++x){
            ivec3 d{x,y,z};
            int k=page(tile+d);
            if(k>=0&&used[k])continue;
            ivec3 diff=glm::max(glm::abs(v-d*N-N/2)-N/2,ivec3(0));
            edge=std::min(edge,std::max(std::max(diff.x,diff.z),diff.y));
        }
        return glm::smoothstep(0.f,2.5f,float(edge));
    }
    void bake(Brick& block)const{
        const float scale=1.f/float(rays.size());
        for(int z=0;z<L;++z)for(int y=0;y<L;++y)for(int x=0;x<L;++x){
            ivec3 v{x,y,z};
            vec3 p=origin+vec3(block.index*N+v)*(float(SkyVolume::brick)/N);
            int n=0;vec3 sum(0);
            float t=window(block.index,v);
            if(t>0){
                for(const auto& r:rays)if(tree.anyHit(0,p,r)){++n;sum+=r.dir;}
            }
            // RGBA encode the blocked first moment in X,Z, blocked
            // cosine integral about +Y, and the blocked solid angle.
            // Signed terms use a neutral byte of 128 for perfect outdoor light.
            sum*=t*scale;
            auto store=[](float f){return static_cast<unsigned char>(std::clamp(int(std::round(f)),0,255));};
            auto dest=block.values.data()+4*(x+L*(y+L*z));
            dest[0]=store(128.f+sum.x*476.f);
            dest[1]=store(510.f*sum.y);
            dest[2]=store(128.f+sum.z*476.f);
            dest[3]=store(255.f*n*(t*scale));
        }
    }
    void write(const std::filesystem::path& out)const{
        std::ofstream file(out,std::ios::binary|std::ios::trunc);
        file.exceptions(std::ios::failbit|std::ios::badbit);
        uint32_t header[]={SkyVolume::version,uint32_t(bricks.size()),SkyVolume::brick,
                           SkyVolume::cells,uint32_t(rays.size())};
        file.write(reinterpret_cast<const char*>(header),sizeof header);
        for(const auto& brick:bricks){
            uint32_t key=uint32_t(page(brick.index));
            file.write(reinterpret_cast<const char*>(&key),sizeof key);
            file.write(reinterpret_cast<const char*>(brick.values.data()),SkyVolume::bytes);
        }
        file.close();
    }
};
} // namespace

int main(int argc,char** argv){
    try{
        if(argc<3||argc>6){
            std::cerr<<"west_skylight <asset dir> <output> [directions 1024] [threads 8] [cache dir]\n";
            return 2;
        }
        auto start=Clock::now();
        auto elapsed=[&](){return std::chrono::duration<double>(Clock::now()-start).count();};
        int count=argc>=4?std::stoi(argv[3]):1024;
        int threads=argc>=5?std::stoi(argv[4]):8;
        if(count<4||count>4096||threads<1||threads>64)throw std::invalid_argument("Out of range");
        Baker maker;
        if(argc==6)maker.cache.folder=argv[5];
        maker.rays=hemisphere(count);
        maker.read(argv[1]);
        std::cout<<"build_s "<<elapsed()<<" directions "<<count<<" threads "<<threads<<std::endl;
        std::atomic<size_t> queue{0},finished{0},cached{0},errors{0};
        std::vector<std::thread> pool;
        for(int i=0;i<threads;i++)pool.emplace_back([&](){
            for(;;){
                size_t j=queue.fetch_add(1);
                if(j>=maker.bricks.size())break;
                if(maker.cache.load(j,maker.bricks[j]))++cached;
                else{
                    maker.bake(maker.bricks[j]);
                    if(!maker.cache.save(j,maker.bricks[j]))++errors;
                }
                auto n=finished.fetch_add(1)+1;
                if(n%128==0)std::cout<<n<<"/"<<maker.bricks.size()<<" elapsed_s "<<elapsed()<<std::endl;
            }
        });
        for(auto& t:pool)t.join();
        std::cout<<"cache_hits "<<cached<<" computed "<<(finished-cached)
                 <<" cache_write_errors "<<errors<<std::endl;
        if(errors)throw std::runtime_error("Cannot store all sky pages");
        maker.write(argv[2]);
        std::cout<<"finished "<<finished<<" total_s "<<elapsed()<<std::endl;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';return 1;
    }
    return 0;
}
