#include "Model.hpp"
#include <algorithm>
#include <map>
#include <array>
#include <unordered_map>
#include <vector>

namespace wl {
namespace {
struct Light {
    vec3 sum{};
    float power=0;
    void add(vec3 p,float watts){sum+=p*watts;power+=watts;}
};
int block(float coordinate){return int(std::floor(coordinate/8.f));}
int bucket(int x,int z){return z*4096+x;}
}
// Vertex irradiance for distant lamps. Capture emitters from their actual
// geometry, rather than a parallel hand-authored set of site positions.
// One byte of bounced energy travels with the scenery; all of it is scaled
// continuously by the same daylight weights used for windows and reflection.
void lamplight(Model& model){
    using namespace glm;
    std::map<std::array<int,3>,Light> cells,lanterns;
    model.lampCentres.clear();
    for(auto& b:model.batches){
        auto& m=b.mesh;
        for(size_t j=0;j+2<m.indices.size();j+=3){
            auto& a=m.vertices[m.indices[j]];
            if(a.kind!=Lantern&&a.kind!=Window)continue;
            if(a.part< -1.5f)continue;
            auto p=m.vertices[m.indices[j+1]].p,q=m.vertices[m.indices[j+2]].p;
            float area=.5f*length(cross(p-a.p,q-a.p));
            auto c=(a.p+p+q)/3.f;
            std::array<int,3> cell{{int(floor(c.x*.37f)),int(floor(c.y*.47f)),int(floor(c.z*.37f))}};
            if(a.kind==Lantern&&c.y>.17f){
                // Cluster separately from windows. A lantern still shines
                // if its actual projected area is less than one pixel.
                std::array<int,3> block{{int(floor(c.x*.81f)),int(floor(c.y*.83f)),int(floor(c.z*.81f))}};
                lanterns[block].add(c,area*a.color.r);
            }
            // A recessed luminaire has a small emitting aperture. Its exitance
            // differs from a paper lantern. Subpixel area above stays geometric.
            float exitance=(m.studioKey&&a.part==-1.f)?22.4f:5.6f;
            cells[cell].add(c,area*a.color.r*(a.kind==Lantern?exitance:.491f*(a.part>0&&a.part<100?a.part:1.f)));
        }
    }
    for(auto& [cell,l]:lanterns)if(l.power>.003f)
        model.lampCentres.emplace_back(l.sum/l.power,std::min(1.8f,l.power));
    std::unordered_map<int,std::vector<vec4>> sources;
    for(auto& [key,l]:cells){
        if(l.power<.013f)continue;
        vec3 p=l.sum/l.power;
        float power=std::min(2.15f,l.power);
        for(int k=block(p.z)-1;k<=block(p.z)+1;++k)
            for(int j=block(p.x)-1;j<=block(p.x)+1;++j)
                sources[bucket(j,k)].emplace_back(p,power);
    }
    // Limit emitter count inside dense buildings but retain the strongest.
    for(auto& [key,cluster]:sources)if(cluster.size()>56){
        std::sort(cluster.begin(),cluster.end(),[](const vec4& a,const vec4& b){return a.w>b.w;});
        cluster.resize(56);
    }
    for(auto& b:model.batches){
        auto& field=b.lamplight;
        auto& vertices=b.mesh.vertices;
        int index=-100000000;
        const std::vector<vec4>* group=nullptr;
        for(size_t j=0;j<vertices.size();++j){
            auto& v=vertices[j];
            if(v.kind>=32||v.kind==Window||v.kind==Lantern||v.p.y<-.17f)continue;
            int key=bucket(block(v.p.x),block(v.p.z));
            if(index!=key){
                index=key;
                auto at=sources.find(index);
                group=at==sources.end()?nullptr:&at->second;
            }
            if(!group)continue;
            float sum=0;
            for(auto& s:*group){
                auto d=vec3(s)-v.p;
                float r2=dot(d,d);
                if(r2>=64)continue;
                float roll=1-r2/64;
                float lambert=dot(v.n,d)*inversesqrt(.044f+r2);
                sum+=s.w*roll*roll*(.149f+.851f*max(lambert,0.f))/(1.35f+r2);
            }
            if(sum<.004f)continue;
            if(field.empty())field.resize(vertices.size());
            field[j]=static_cast<unsigned char>(255.f*sum/(1.f+sum));
        }
    }
}
}
