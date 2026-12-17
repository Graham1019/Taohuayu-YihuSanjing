// Offline numerical review. Link to the same orchard library as the application.
// Only the geometry query pass is used for rasterisation. No OpenGL is required.
#include "West.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace wl;
namespace fs = std::filesystem;
std::ofstream output(const fs::path& file,bool binary=false){
    std::ofstream s(file,binary?std::ios::binary:std::ios::out);
    s.exceptions(std::ios::badbit|std::ios::failbit);
    s<<std::setprecision(9);
    return s;
}
void raster(std::istream& in,const fs::path& target){
    std::string id;
    double x,z,step;
    int width,height;
    while(in>>id>>x>>z>>step>>width>>height){
        if(!(width>0 && width<=6000 && height>0 && height<=6000 && step>0))
            throw std::runtime_error("Invalid sample lattice");
        auto file=output(target/(id+".f32"),true);
        std::vector<float> row(width);
        for(int j=0;j<height;j++){
            for(int i=0;i<width;i++){
                row[i]=ground({float(x+(i+.5)*step),float(z+(j+.5)*step)});
                if(!(row[i]>-2.9f && row[i]<600))throw std::runtime_error("Uncovered terrain");
            }
            file.write(reinterpret_cast<const char*>(row.data()),std::streamsize(row.size()*sizeof(float)));
        }
    }
}
void sample(std::istream& in,const fs::path& target){
    std::array<float,2> p{};
    auto file=output(target/"samples.f32",true);
    while(in.read(reinterpret_cast<char*>(p.data()),sizeof p)){
        vec2 x{p[0],p[1]};
        const float a[]={ground(x),bankDistance(x),pathDistance(x)};
        file.write(reinterpret_cast<const char*>(a),sizeof a);
    }
}
void inspect(const World& w,const fs::path& target){
    auto views=output(target/"views.tsv");
    for(const auto& v:w.model.views){
        auto e=v.eye,t=v.target;
        views<<v.id<<' '<<e.x<<' '<<e.y<<' '<<e.z<<' '<<t.x<<' '<<t.y<<' '<<t.z<<' '<<v.fov<<' '
             <<ground(xz(e))<<' '<<w.surface(xz(e),e.y+.05f)<<'\n';
    }
    auto file=output(target/"cruise.tsv");
    auto cr=w.cruise;
    // 5 cm longitudinal sampling, four corners, four edge midpoints and centre.
    // Each tower has a separate distance column. 'south' names the mountain.
    vec2 towers[]={anchor("west"),anchor("east"),anchor("third")};
    for(int i=0;i<=int(std::ceil(20.f*cr.metres.back()));i++){
        cr.distance=std::min(float(i)*.05f,cr.metres.back());
        cr.sample();
        float bottom=-10000.f;
        float r[]={10000,10000,10000};
        for(float x:{-3.f,0.f,3.f}) for(float z:{-1.f,0.f,1.f}){
            vec2 point=cr.position+x*cr.heading+z*vec2(-cr.heading.y,cr.heading.x);
            bottom=std::max(bottom,ground(point));
            for(int j=0;j<3;j++)r[j]=std::min(r[j],glm::distance(point,towers[j]));
        }
        file<<cr.distance<<' '<<cr.position.x<<' '<<cr.position.y<<' '<<ground(cr.position)<<' '
            <<bottom<<' '<<r[0]<<' '<<r[1]<<' '<<r[2]<<'\n';
    }
    auto dock=output(target/"docks.tsv");
    // Locate each pier by its actual deck at the landing, independently of
    // ground and without re-implementing the construction slope in Python.
    auto piers=output(target/"piers.tsv");
    for(int i=0;i<2;i++){
        auto p=xz(cr.dock[i]),d=i?vec2(-1,0):vec2(0,-1);
        float y=w.surface(p);
        int found=0;
        for(const auto& deck:w.model.decks){
            if(glm::dot(d,deck.u)<.9999f)continue;
            vec2 v(-deck.u.y,deck.u.x),delta=p-deck.center;
            float station=glm::dot(delta,deck.u);
            if(std::abs(station)>deck.halfSize.x||std::abs(glm::dot(delta,v))>deck.halfSize.y||
               std::abs(y-deck.y-station*deck.slope)>.01f)continue;
            ++found;
            for(int a=0;a<=160;a++)for(int b=-8;b<=8;b++){
                float u=deck.halfSize.x*(a/80.f-1.f), z=deck.halfSize.y*(b/8.f);
                vec2 q=deck.center+u*deck.u+z*v;
                piers<<i<<' '<<a<<' '<<b<<' '<<q.x<<' '<<q.y<<' '<<ground(q)<<' '
                     <<deck.y+deck.slope*u<<'\n';
            }
        }
        if(found!=1)throw std::runtime_error("Missing or ambiguous landing deck");
        for(int j=0;j<=40;j++){
            dock<<i<<' '<<j<<' '<<p.x<<' '<<p.y<<' '<<ground(p)<<' '<<y<<' '<<w.clear(p,y)<<'\n';
            p=w.walk(p,d*.2f,y);
        }
    }
}
void walk(const World& w,std::istream& in,const fs::path& target){
    auto file=output(target/"walk.tsv");
    std::string id,prev;
    vec2 p{},dest{};
    float feet=0,distance=0;
    bool frozen=false;
    while(in>>id>>distance>>dest.x>>dest.y){
        if(id!=prev){
            p=dest;feet=w.surface(p);
            prev=id;
            frozen=false;
        }else if(!frozen){
            p=w.walk(p,dest-p,feet);
        }
        float error=glm::distance(p,dest);
        file<<id<<' '<<distance<<' '<<p.x<<' '<<p.y<<' '<<feet<<' '<<ground(p)
            <<' '<<error<<' '<<w.clear(p,feet)<<'\n';
        // Do not jump to the other side of a wall after a failed traversal.
        frozen|=error>.35f;
    }
}
void meshCounts(const Model& m,const fs::path& target){
    std::uint64_t n=0,faces=0;
    for(const auto& b:m.batches){
        const auto& part=b.mesh;
        n+=part.vertices.size();faces+=part.indices.size()/3;
        if(part.indices.size()%3)throw std::runtime_error("Partial triangle");
        for(auto index:part.indices)if(index>=part.vertices.size())
            throw std::runtime_error("Index outside mesh");
        for(const auto& v:part.vertices){
            auto normal=glm::length(v.n);
            if(!(std::isfinite(glm::length(v.p)) && std::abs(normal-1.f)<.00001f))
                throw std::runtime_error("Invalid geometry");
        }
    }
    auto file=output(target/"mesh.tsv");
    file<<m.batches.size()<<' '<<n<<' '<<faces<<' '<<m.decks.size()<<' '<<m.walls.size()<<'\n';
}
} // namespace
int main(int argc,char** argv)try{
    if(argc!=4){
        std::cerr<<"Usage: Probe assets_dir output_dir terrain|world|sample|raster\n";
        return 2;
    }
    fs::path dir(argv[2]);
    fs::create_directories(dir);
    const std::string mode(argv[3]);
    if(mode=="world"){
        wl::World w;
        w.build(argv[1]);
        inspect(w,dir);
        std::ifstream lines(dir/"axis.tsv");
        if(!lines)throw std::runtime_error("Missing route input");
        walk(w,lines,dir);
    }else{
        wl::Model m;
        wl::geography(m,argv[1]);
        if(mode=="terrain")meshCounts(m,dir);
        else if(mode=="raster")raster(std::cin,dir);
        else if(mode=="sample"){
            std::ifstream input(dir/"points.f32",std::ios::binary);
            if(!input)throw std::runtime_error("Missing sample input");
            sample(input,dir);
        }else throw std::runtime_error("Unknown operation");
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
