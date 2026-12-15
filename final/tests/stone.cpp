#include "Grove.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

namespace {
using namespace grove;
void require(bool valid,const char* message) {
    if (!valid) throw std::runtime_error(message);
}
struct Edge { unsigned count=0; int winding=0; };

// A vertical sweep limits triangle tests to overlapping boxes. On this
// shell the bevel and the sharp incision are the likely places for a fold.
struct Facet {
    using V=glm::dvec3;
    V a,b,c,low,high;
    unsigned i,j,k;
    bool adjacent(const Facet& r) const {
        return i==r.i || i==r.j || i==r.k || j==r.i || j==r.j || j==r.k
            || k==r.i || k==r.j || k==r.k;
    }
    bool separated(V axis,const Facet& other) const {
        auto lo=glm::dot(axis,a), mid=glm::dot(axis,b), hi=glm::dot(axis,c);
        auto x=glm::dot(axis,other.a), y=glm::dot(axis,other.b), z=glm::dot(axis,other.c);
        double eps=1e-10*glm::length(axis);
        return std::max({lo,mid,hi})+eps<std::min({x,y,z})
            || std::max({x,y,z})+eps<std::min({lo,mid,hi});
    }
    bool intersects(const Facet& other) const {
        auto n=glm::cross(b-a,c-a), m=glm::cross(other.b-other.a,other.c-other.a);
        if (separated(n,other) || separated(m,other)) return false;
        // Face normals, in-plane axes for coplanar faces, and edge pairs.
        for(auto u : {b-a,c-b,a-c}) {
            if (separated(glm::cross(n,u),other)) return false;
            for(auto v : {other.b-other.a,other.c-other.b,other.a-other.c}) {
                if (separated(glm::cross(u,v),other) || separated(glm::cross(m,v),other))
                    return false;
            }
        }
        return true;
    }
};
void checkDisjointFaces(const Mesh& mesh) {
    std::vector<Facet> faces;
    faces.reserve(mesh.indices.size()/3);
    for (std::size_t t=0;t<mesh.indices.size();t+=3) {
        auto i=mesh.indices[t],j=mesh.indices[t+1],k=mesh.indices[t+2];
        Facet::V a=mesh.vertices[i].p,b=mesh.vertices[j].p,c=mesh.vertices[k].p;
        faces.push_back({a,b,c,glm::min(glm::min(a,b),c),glm::max(glm::max(a,b),c),i,j,k});
    }
    std::sort(faces.begin(),faces.end(),[](const Facet& a,const Facet& b){return a.low.y<b.low.y;});
    for(std::size_t i=0;i<faces.size();++i) {
        const auto& a=faces[i];
        for(std::size_t j=i+1;j<faces.size() && faces[j].low.y<=a.high.y;++j) {
            const auto& b=faces[j];
            if (a.high.x<b.low.x || a.low.x>b.high.x || a.high.z<b.low.z || a.low.z>b.high.z
                || a.adjacent(b)) continue;
            require(!a.intersects(b),"Non-adjacent stone triangles intersect");
        }
    }
}

// Piercing the shell at an interior sample must hit one cut surface and one
// back surface. A text overlay or an original face left in place fails here.
void probe(const Mesh& mesh, glm::dvec2 xy, double low, double high) {
    auto cross=[](glm::dvec2 a, glm::dvec2 b){ return a.x*b.y-a.y*b.x; };
    int front=0,back=0;
    for (std::size_t i=0;i<mesh.indices.size();i+=3) {
        const auto& a=mesh.vertices[mesh.indices[i]];
        const auto& b=mesh.vertices[mesh.indices[i+1]];
        const auto& c=mesh.vertices[mesh.indices[i+2]];
        glm::dvec2 origin(a.p);
        glm::dvec2 u=glm::dvec2(b.p)-origin, v=glm::dvec2(c.p)-origin;
        auto area=cross(u,v);
        if (std::abs(area)<1e-14) continue;
        double w1=cross(xy-origin,v)/area,w2=cross(u,xy-origin)/area,w0=1-w1-w2;
        if (std::min({w0,w1,w2})<0.) continue;
        auto z=w0*a.p.z+w1*b.p.z+w2*c.p.z;
        auto d=w0*a.part+w1*b.part+w2*c.part;
        if (area<0.) {
            ++back;
            require(z<-.34 && d==0., "Unexpected back face");
        } else {
            ++front;
            require(d>=low && d<=high,"Character cut or counter does not match");
            require(std::abs(z+d-.398)<.004,"Depth is not present in geometry");
        }
    }
    require(front==1 && back==1,"Missing surface, overlaid face or duplicate cut");
}

void verify(const Mesh& mesh) {
    std::unordered_map<std::uint64_t,Edge> edges;
    std::vector<std::vector<unsigned>> links(mesh.vertices.size());
    glm::vec3 lo(10.f),hi(-10.f);
    float maxDepth=0;
    unsigned cut=0;
    double volume=0;
    for (auto& a : mesh.vertices) {
        require(a.kind==Stone && std::abs(glm::length(a.n)-1)<1e-4f,"Invalid material or normal");
        require(a.part>=0.f && a.part<=.028001f,"Depth outside range");
        lo=glm::min(lo,a.p);
        hi=glm::max(hi,a.p);
        if (a.part>0.f) {
            ++cut;
            maxDepth=std::max(maxDepth,a.part);
            auto x=a.p.x,y=a.p.y;
            float surface=.398f+.0017f*std::sin(8*y+5*x)+.0012f*std::sin(14*x-6*y)
                              +.0005f*std::sin(39*x+18*y);
            require(std::abs(a.p.z+a.part-surface)<1e-6f,"Cut vertex off its carving profile");
            require(a.n.z>0.f,"Cut normal points into stone");
        }
    }
    require(hi.y>2.9f && lo.y<-.08f && hi.x-lo.x>1.3f && hi.z-lo.z>.7f,"Stone size or footing");
    require(cut>8000 && maxDepth>.027f,"Insufficient engraving resolution");
    for (std::size_t i=0;i<mesh.indices.size();i+=3) {
        auto a=mesh.vertices.at(mesh.indices[i]).p;
        auto b=mesh.vertices.at(mesh.indices[i+1]).p;
        auto c=mesh.vertices.at(mesh.indices[i+2]).p;
        auto n=glm::cross(b-a,c-a);
        require(glm::length(n)>1e-9f,"Collapsed face");
        volume+=glm::dot(glm::dvec3(a),glm::dvec3(n))/6.;
        for (unsigned j=0;j<3;++j) {
            auto p=mesh.indices[i+j],q=mesh.indices[i+(j+1)%3];
            auto& edge=edges[(std::uint64_t(std::min(p,q))<<32)|std::max(p,q)];
            ++edge.count; edge.winding+=p<q?1:-1;
            links[p].push_back(q);
        }
    }
    for (auto& e : edges)
        require(e.second.count==2 && e.second.winding==0,"Open edge or inconsistent winding");
    require(mesh.vertices.size()+mesh.indices.size()/3==edges.size()+2,"Euler characteristic");
    require(volume>2 && volume<5,"Enclosed volume or shell orientation");
    std::vector<unsigned> work{0};
    std::vector<bool> seen(links.size());
    seen[0]=true;
    for (std::size_t i=0;i<work.size();++i)
        for (unsigned j:links[work[i]]) if (!seen[j]) { seen[j]=true; work.push_back(j); }
    require(work.size()==mesh.vertices.size(), "Disconnected shell");
    checkDisjointFaces(mesh);
    // Top, middle and bottom glyph ink; blank space and both counters of 白.
    probe(mesh,{-.18914,2.18220},.013,.018);
    probe(mesh,{-.11891,1.61937},.019,.026);
    probe(mesh,{ .05777,.69246},.016,.022);
    probe(mesh,{-.04700,2.32000},0.,1e-9);
    probe(mesh,{-.04000,1.60000},0.,1e-9);
    probe(mesh,{ .05306,.94169},0.,1e-9);
    probe(mesh,{ .04018,.87324},0.,1e-9);
    std::cout<<"Closed stone V="<<mesh.vertices.size()<<" E="<<edges.size()
             <<" F="<<mesh.indices.size()/3<<" volume_m3="<<volume
             <<" carved_vertices="<<cut<<" max_depth_mm="<<maxDepth*1000<<'\n';
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("Usage: StoneCheck <asset directory>");
        verify(grove::makeStone(std::filesystem::u8path(argv[1])));
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
