#include "BudGeometry.h"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
bool finite(glm::vec3 v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
float profile(float t) { return std::sin(glm::pi<float>()*t)*(1.0f-0.45f*t); }
}
BudGeometry generateBudGeometry(unsigned radial, unsigned longitudinal, float curvature)
{
    constexpr unsigned MAX_SEGMENTS=256;
    if (radial<3 || longitudinal<2 || radial>MAX_SEGMENTS || longitudinal>MAX_SEGMENTS ||
        !std::isfinite(curvature) || std::abs(curvature)>0.3f)
        throw std::runtime_error("Invalid bud segmentation or curvature");
    BudGeometry geometry;
    const unsigned ringCount=longitudinal-1;
    // 限定分段数后，顶点/索引计数均在 GLuint 和 GLsizei 范围内。
    geometry.vertices.reserve(ringCount*radial+2);
    geometry.indices.reserve(6*radial*ringCount);
    float peak=0;
    for (unsigned j=1;j<longitudinal;++j)
        peak=std::max(peak,profile(static_cast<float>(j)/longitudinal));
    geometry.vertices.push_back({{0,0,0},{0,0,0},{0,0}});
    for (unsigned j=1;j<longitudinal;++j) {
        const float t=static_cast<float>(j)/longitudinal;
        const float radius=profile(t)/peak;
        for (unsigned k=0;k<radial;++k) {
            const float theta=glm::two_pi<float>()*k/radial;
            geometry.vertices.push_back({{curvature*t*t+radius*std::cos(theta),t,radius*std::sin(theta)},
                                         {0,0,0},{static_cast<float>(k)/radial,t}});
        }
    }
    const GLuint tip=static_cast<GLuint>(geometry.vertices.size());
    geometry.vertices.push_back({{curvature,1,0},{0,0,0},{0,1}});
    auto triangle=[&](GLuint a,GLuint b,GLuint c) {
        geometry.indices.insert(geometry.indices.end(),{a,b,c});
    };
    // 极点只用单个顶点和三角扇，没有重复极点导致的零面积面。
    for (unsigned k=0;k<radial;++k) triangle(0,1+k,1+(k+1)%radial);
    for (unsigned j=0;j+1<ringCount;++j) {
        for (unsigned k=0;k<radial;++k) {
            const GLuint a=1+j*radial+k, b=a+radial;
            const GLuint d=1+j*radial+(k+1)%radial, c=d+radial;
            triangle(a,b,c);triangle(a,c,d);
        }
    }
    const GLuint lastRing=1+(ringCount-1)*radial;
    for (unsigned k=0;k<radial;++k) triangle(lastRing+k,tip,lastRing+(k+1)%radial);
    for (std::size_t i=0;i<geometry.indices.size();i+=3) {
        const auto a=geometry.indices[i], b=geometry.indices[i+1], c=geometry.indices[i+2];
        if (a>=geometry.vertices.size() || b>=geometry.vertices.size() || c>=geometry.vertices.size())
            throw std::runtime_error("Bud index out of range");
        auto& va=geometry.vertices[a];auto& vb=geometry.vertices[b];auto& vc=geometry.vertices[c];
        const auto face=glm::cross(vb.position-va.position,vc.position-va.position);
        const auto center=(va.position+vb.position+vc.position)/3.f;
        const glm::vec3 outward(center.x-curvature*center.y*center.y,0,center.z);
        if (!finite(face) || glm::length(face)<1e-8f || glm::dot(face,outward)<=0)
            throw std::runtime_error("Degenerate or inward bud face");
        // 面积加权：用实际弯曲三角形求法线，不套用直圆柱的径向法线。
        va.normal+=face;vb.normal+=face;vc.normal+=face;
    }
    for (auto& v:geometry.vertices) {
        if (!finite(v.position) || !finite(v.normal) || glm::length(v.normal)<1e-8f)
            throw std::runtime_error("Invalid bud vertex or normal");
        v.normal=glm::normalize(v.normal);
    }
    return geometry;
}
