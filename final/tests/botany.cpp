#include "World.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numeric>
#include <map>
#include <stdexcept>

namespace {
using namespace grove;
using V = glm::vec3;
void check(bool condition,const char* name) {
    if(!condition) throw std::runtime_error(name);
}
bool finite(V v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
void checkMesh(const Mesh& m) {
    check(!m.indices.empty() && m.indices.size()%3==0,"empty or broken triangle list");
    for(const auto& v:m.vertices) {
        check(finite(v.p) && finite(v.n) && finite(v.color) && finite({v.uv,v.part}),"nonfinite vertex");
        check(v.kind>=Bark && v.kind<=Leaf,"unknown botanical material");
        check(std::abs(glm::length(v.n)-1.f)<.0002f,"non-unit normal");
    }
    for(std::size_t i=0;i<m.indices.size();i+=3) {
        const auto& a=m.vertices.at(m.indices[i]);
        const auto& b=m.vertices.at(m.indices[i+1]);
        const auto& c=m.vertices.at(m.indices[i+2]);
        check(a.kind==b.kind && a.kind==c.kind && a.part==b.part && a.part==c.part,
              "triangle crosses material or detachment boundary");
        V n=glm::cross(b.p-a.p,c.p-a.p);
        check(glm::length(n)>1.e-11f,"degenerate triangle");
        check(glm::dot(n,a.n+b.n+c.n)>0.f,"winding opposes vertex normals");
    }
}
void checkOrgans(int lod) {
    auto blossom=makeFlower(lod),blade=makeLeaf(lod),single=makePetal(lod);
    checkMesh(blossom); checkMesh(blade); checkMesh(single);
    std::array<std::size_t,5> parts{};
    bool calyx=false,filament=false,pollen=false;
    for(const auto& v:blossom.vertices) {
        calyx |= v.kind==Sepal;
        filament |= v.kind==Filament;
        pollen |= v.kind==Pollen;
        if(v.kind!=Petal) continue;
        check(v.part>=0 && v.part<5 && std::floor(v.part)==v.part,"invalid detachment bit");
        check(v.uv.x>=0 && v.uv.x<=1 && v.uv.y>=0 && v.uv.y<=1,"invalid petal UV");
        ++parts.at(std::size_t(v.part));
    }
    std::size_t base=0;
    for(int part=0;part<5;++part) {
        Mesh particle=makePetal(lod,part);
        checkMesh(particle);
        check(parts[part]==particle.vertices.size(),"missing petal or particle geometry");
        check(particle.indices.size()/3==std::array<std::size_t,3>{192,12,2}[lod],"unexpected petal tessellation");
        for(std::size_t i=0;i<particle.vertices.size();++i) {
            const auto& a=blossom.vertices.at(base+i);
            const auto& b=particle.vertices[i];
            check(a.kind==Petal && a.kind==b.kind && a.part==part && b.part==part &&
                  a.p==b.p && a.n==b.n && a.uv==b.uv && a.color==b.color,
                  "particle geometry differs from source petal");
        }
        for(std::size_t i=0;i<particle.indices.size();++i)
            check(blossom.indices.at(part*particle.indices.size()+i)==base+particle.indices[i],
                  "particle triangle differs from source petal");
        base+=particle.vertices.size();
    }
    for(int invalid:{-1,5}) {
        bool rejected=false;
        try { makePetal(lod,invalid); } catch(const std::out_of_range&) {rejected=true;}
        check(rejected,"invalid petal part accepted");
    }
    check(lod!=0 || (calyx && filament && pollen),"missing close-up flower structures");
    for(const Mesh* organ:{&blade,&single}) {
        V lo(1.f),hi(-1.f);
        for(const auto& v:organ->vertices) {
            lo=glm::min(lo,v.p); hi=glm::max(hi,v.p);
            check(v.n.y>0.f,"sheet front must face local +Y");
        }
        check(hi.x>.045f && lo.x<.004f && hi.z-lo.z>.027f && hi.y-lo.y>.004f,
              "invalid sheet size, axis or curvature");
    }
}
// Recover stem components from the submitted triangle indices, independently
// of the spline generator. Check both ends of a stalk, including the low-LOD
// vane. The mean of each slightly fluted ring estimates its centreline.
struct Supports {
    std::vector<V> roots,tips;
    struct Chord { V a,b; };
    std::vector<Chord> twigs;
    explicit Supports(const Mesh& wood) {
        using Id=std::uint32_t;
        std::vector<Id> parent(wood.vertices.size());
        std::iota(parent.begin(),parent.end(),Id(0));
        auto find=[&](Id i) {
            while(i!=parent[i]) {parent[i]=parent[parent[i]];i=parent[i];}
            return i;
        };
        for(std::size_t i=0;i<wood.indices.size();i+=3) {
            auto a=wood.indices[i];
            if(wood.vertices[a].kind!=Stem) continue;
            parent[find(wood.indices[i+1])]=find(a);
            parent[find(wood.indices[i+2])]=find(a);
        }
        std::map<Id,std::vector<const Vertex*>> components;
        for(Id i=0;i<wood.vertices.size();++i)
            if(wood.vertices[i].kind==Stem) components[find(i)].push_back(&wood.vertices[i]);
        for(const auto& entry:components) {
            bool stalk=false;
            std::map<float,std::vector<V>> rings;
            for(const auto* v:entry.second) {
                rings[v->uv.x].push_back(v->p);
                stalk |= v->uv==glm::vec2(1.f);
            }
            std::vector<V> centers;
            for(const auto& ring:rings) {
                const auto& pts=ring.second;
                centers.push_back(std::accumulate(pts.begin(),pts.end(),V(0))/float(pts.size()));
            }
            check(centers.size()>=2,"stem with missing rings");
            if(stalk) {
                roots.push_back(centers.front());
                tips.push_back(centers.back());
            } else {
                for(std::size_t i=1;i<centers.size();++i) twigs.push_back({centers[i-1],centers[i]});
            }
        }
    }
    float rootError() const {
        float largest=0.f;
        for(V root:roots) {
            float best=1.e6f;
            for(const auto& segment:twigs) {
                V d=segment.b-segment.a;
                float t=glm::clamp(glm::dot(root-segment.a,d)/glm::dot(d,d),0.f,1.f);
                V gap=root-(segment.a+t*d);
                best=std::min(best,glm::dot(gap,gap));
            }
            largest=std::max(largest,best);
        }
        return std::sqrt(largest);
    }
};
float checkSites(const TreeModel& tree,const Mesh& wood) {
    Supports supports(wood);
    auto& endpoints=supports.tips;
    check(endpoints.size()==tree.flowers.size()+tree.leaves.size(),"stalk count differs from organ count");
    auto error=supports.rootError();
    check(error<.0003f,"stalk root off rendered twig axis");
    std::sort(endpoints.begin(),endpoints.end(),[](V a,V b){return a.x<b.x;});
    for(const auto* sites:{&tree.flowers,&tree.leaves}) {
        for(const Site& s:*sites) {
            check(finite(s.p) && std::abs(glm::length(s.q)-1.f)<.0002f,"bad attachment pose");
            check(s.scale>0 && s.duration>0 && s.delay>=0 && s.seed>=0 && s.seed<1,"bad site parameters");
            constexpr float tolerance=.0012f;
            auto it=std::lower_bound(endpoints.begin(),endpoints.end(),s.p.x-tolerance,
                                     [](V p,float x){return p.x<x;});
            bool found=false;
            for(;it!=endpoints.end() && it->x<s.p.x+tolerance;++it)
                if(glm::distance(*it,s.p)<tolerance){found=true;break;}
            check(found,"unsupported flower or leaf");
        }
    }
    return error;
}
void checkTree(unsigned seed) {
    auto tree=growTree(seed);
    auto repeat=growTree(seed);
    check(!tree.flowers.empty() && !tree.leaves.empty(),"empty tree");
    check(tree.flowers.size()==repeat.flowers.size() && tree.leaves.size()==repeat.leaves.size(),
          "unstable site count");
    float first=1.e6f,last=0.f;
    for(std::size_t j=0;j<tree.flowers.size();++j) {
        const auto& a=tree.flowers[j];
        const auto& b=repeat.flowers[j];
        check(a.p==b.p && a.q==b.q && a.scale==b.scale && a.seed==b.seed &&
              a.delay==b.delay && a.duration==b.duration,"unstable flower ID or timing");
        first=std::min(first,a.delay);
        last=std::max(last,a.delay);
    }
    check(last-first>.9f,"no intra-tree bloom delay");
    float low=1.e6f,high=-1.e6f;
    for(const auto& v:tree.wood[0].vertices) {
        low=std::min(low,v.p.y);
        high=std::max(high,v.p.y);
    }
    check(low<-.05f && high>2.5f,"tree does not reach into soil or has no crown");
    std::cout<<"seed="<<seed<<" flowers="<<tree.flowers.size()<<" leaves="<<tree.leaves.size()
             <<" height="<<high<<" delays=["<<first<<","<<last<<"] triangles";
    float maxError=0.f;
    for(const Mesh& m:tree.wood) {
        checkMesh(m);
        maxError=std::max(maxError,checkSites(tree,m));
        std::cout<<" "<<m.indices.size()/3;
    }
    std::cout<<" max_stalk_axis_gap_mm="<<maxError*1000.f<<"\n";
    check(tree.wood[0].indices.size()>tree.wood[1].indices.size() &&
          tree.wood[1].indices.size()>tree.wood[2].indices.size(),"wood LOD budget does not decrease");
}
}
int main() {
    try {
        for(int i=0;i<3;++i) checkOrgans(i);
        for(unsigned i=0;i<grove::prototypes;++i) checkTree(grove::forestSeed+1009*i);
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Botany: "<<e.what()<<"\n";
        return 1;
    }
}
