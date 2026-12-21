#include "Model.hpp"
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <cmath>
using glm::vec3;
static void require(bool condition,const char* s){if(!condition)throw std::runtime_error(s);}
static bool hit(const grove::Mesh& m,float x,float y){
    const auto& id=m.indices;
    for(size_t i=0;i<id.size();i+=3){
        vec3 p=m.vertices[id[i]].p,a=m.vertices[id[i+1]].p-p,b=m.vertices[id[i+2]].p-p;
        float z=a.x*b.y-a.y*b.x;
        if(std::abs(z)<1.e-10f)continue;
        float u=((x-p.x)*b.y-(y-p.y)*b.x)/z,v=((y-p.y)*a.x-(x-p.x)*a.y)/z;
        if(u>=0&&v>=0&&u+v<=1)return true;
    }
    return false;
}
int main(int argc,char** argv){
    wl::Model scene;
    scene.studioRoot=std::filesystem::u8path(argc>1?argv[1]:"final/assets")/"studio";
    auto m=wl::loadStudioMesh(scene,"panel/lotus-crest");
    vec3 a(99),b(-99);
    for(auto& v:m.vertices){a=glm::min(a,v.p);b=glm::max(b,v.p);require(v.kind==4,"stone kind");}
    require(glm::length(b-a-vec3(1.32f,.454f,.188f))<2.e-5f,"axis or size");
    require(m.vertices.size()==m.studioTangents.size(),"tangents");
    size_t reversed=0,flat=0;
    for(size_t i=0;i<m.indices.size();i+=3){
        auto& u=m.vertices[m.indices[i]];auto& v=m.vertices[m.indices[i+1]];auto& w=m.vertices[m.indices[i+2]];
        auto n=glm::cross(v.p-u.p,w.p-u.p);
        if(glm::dot(n,u.n+v.n+w.n)<=0)++reversed;
        auto s=v.uv-u.uv,t=w.uv-u.uv;
        if(std::abs(s.x*t.y-t.x*s.y)<1.e-12f)++flat;
    }
    require(!reversed&&!flat,"winding / UV");
    for(int i=-5;i<=5;++i){
        float x=i*.1f;
        require(!hit(m,x,.168f)&&hit(m,x,.31f)&&hit(m,x,.09f),"through aperture");
    }
    require(hit(m,.61f,.168f)&&hit(m,-.61f,.168f),"shoulders");
    auto axis=glm::normalize(glm::vec2(7.1995f,36.5472f));vec3 root(-1652.2728f,1.887f,-871.9913f);
    grove::Mesh assembled;
    wl::appendStudio(scene,assembled,"panel/lotus-crest",root,axis);
    for(size_t i=0;i<m.vertices.size();++i){
        auto q=assembled.vertices[i].p-root;
        vec3 local(q.x*axis.x+q.z*axis.y,q.y,-q.x*axis.y+q.z*axis.x);
        require(glm::length(local-m.vertices[i].p)<.00012f,"earth frame");
    }
    std::cout<<"Lotus crest "<<m.vertices.size()<<" vertices "<<m.indices.size()/3
             <<" triangles. 1.320 x 0.454 x 0.188 m, 11 open rays, solid shoulders, UV, frame and normals OK\n";
}
