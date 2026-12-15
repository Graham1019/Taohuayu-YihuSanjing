#include "TerrainMesh.h"
#include <cmath>
#include <limits>
#include <stdexcept>
namespace {
bool finite(glm::vec3 v) { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z); }
}
TerrainMesh::TerrainMesh(const HeightField& field) {
    const auto& c=field.config(); const unsigned n=c.subdivisions, stride=n+1;
    vertices.reserve(std::size_t(stride)*stride); indices.reserve(std::size_t(n)*n*6);
    for(unsigned z=0;z<=n;++z) for(unsigned x=0;x<=n;++x) {
        const float px=c.size*(float(x)/n-0.5f),pz=c.size*(float(z)/n-0.5f);
        vertices.push_back({{px,field.sample(x,z),pz},{0,0,0},{(px+c.size/2)/c.uvWorldSize,(pz+c.size/2)/c.uvWorldSize}});
    }
    for(unsigned z=0;z<n;++z) for(unsigned x=0;x<n;++x) {
        const auto a=z*stride+x,b=a+stride,d=a+1,e=b+1;
        indices.insert(indices.end(),{a,b,e,a,e,d});
    }
    for(std::size_t i=0;i<indices.size();i+=3) {
        auto& a=vertices[indices[i]]; auto& b=vertices[indices[i+1]]; auto& c1=vertices[indices[i+2]];
        const auto normal=glm::cross(b.position-a.position,c1.position-a.position);
        a.normal+=normal; b.normal+=normal; c1.normal+=normal;
    }
    for(auto& v:vertices) v.normal=glm::normalize(v.normal);
    validate();
}
void TerrainMesh::validate() const {
    if(vertices.empty()||indices.empty()||indices.size()%3) throw std::runtime_error("Invalid terrain topology");
    for(const auto& v:vertices) if(!finite(v.position)||!finite(v.normal)||
        !std::isfinite(v.texCoord.x)||!std::isfinite(v.texCoord.y)||v.normal.y<=0||std::abs(glm::length(v.normal)-1)>1e-4f)
        throw std::runtime_error("Invalid terrain vertex");
    for(auto i:indices) if(i>=vertices.size()) throw std::runtime_error("Terrain index out of range");
    for(std::size_t i=0;i<indices.size();i+=3) {
        const auto n=glm::cross(vertices[indices[i+1]].position-vertices[indices[i]].position,
                                vertices[indices[i+2]].position-vertices[indices[i]].position);
        if(!finite(n)||n.y<=0||glm::length(n)<1e-8f) throw std::runtime_error("Degenerate/inverted terrain triangle");
    }
}
std::optional<glm::vec3> TerrainMesh::rayHit(glm::vec3 origin,glm::vec3 direction) const {
    if(!finite(origin)||!finite(direction)) return std::nullopt;
    const glm::dvec3 o(origin),raw(direction);
    const double length=glm::length(raw);
    if(length<1e-12) return std::nullopt;
    const auto d=raw/length;
    double closest=std::numeric_limits<double>::infinity();
    for(std::size_t i=0;i<indices.size();i+=3) {
        const glm::dvec3 a(vertices[indices[i]].position),b(vertices[indices[i+1]].position),c(vertices[indices[i+2]].position);
        const auto e1=b-a,e2=c-a,p=glm::cross(d,e2); const double det=glm::dot(e1,p);
        if(std::abs(det)<1e-12) continue;
        const auto t=o-a; const double u=glm::dot(t,p)/det;
        if(u < -1e-10||u > 1+1e-10) continue;
        const auto q=glm::cross(t,e1); const double v=glm::dot(d,q)/det;
        if(v < -1e-10||u+v > 1+1e-10) continue;
        const double distance=glm::dot(e2,q)/det;
        if(distance>=0 && distance<closest) closest=distance;
    }
    if(!std::isfinite(closest)) return std::nullopt;
    return glm::vec3(o+closest*d);
}
