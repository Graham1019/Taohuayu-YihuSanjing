#include "FlowerPlacement.h"
#include "FlowerGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <stdexcept>
namespace {
glm::vec3 unit(glm::vec3 v) {
    float l=glm::length(v);if(!std::isfinite(l)||l<1e-7f) throw std::invalid_argument("Invalid attachment vector");return v/l;
}
}
glm::mat4 petalTransform(const PetalPose& p,float angle) {
    if(!std::isfinite(angle)||!std::isfinite(p.azimuth)||!std::isfinite(p.length)||!std::isfinite(p.width)||p.length<=0||p.width<=0) throw std::invalid_argument("Invalid petal pose");
    for(int i=0;i<3;++i) if(!std::isfinite(p.pivot[i])) throw std::invalid_argument("Invalid pivot");
    return glm::translate(glm::mat4(1),p.pivot)*glm::rotate(glm::mat4(1),p.azimuth,{0,1,0})*glm::rotate(glm::mat4(1),angle,{-1,0,0})*glm::scale(glm::mat4(1),{p.width,p.length,p.length});
}
FlowerInstance placeFlower(const BudAnchor& a,const glm::mat4& tree,unsigned seed) {
    for(int c=0;c<4;++c) for(int r=0;r<4;++r) if(!std::isfinite(tree[c][r])) throw std::invalid_argument("Invalid tree matrix");
    if(std::abs(glm::determinant(tree))<1e-10f||a.id<1||a.id>15) throw std::invalid_argument("Invalid attachment");
    auto n=unit(glm::transpose(glm::inverse(glm::mat3(tree)))*a.surfaceNormal);
    auto d=unit(glm::mat3(tree)*a.branchDirection);auto tangent=unit(d-glm::dot(d,n)*n);
    auto y=unit(.85f*n+.40f*tangent);auto x=unit(glm::cross(y,tangent));auto z=unit(glm::cross(x,y));
    FlowerInstance f;f.id=a.id;f.anchorId=a.id;f.scale=1+.08f*flowerVariation(a.id,seed);f.tone=1+.05f*flowerVariation(a.id,seed+1);
    auto pos=glm::vec3(tree*glm::vec4(a.localPosition,1));
    for(int i=0;i<3;++i) if(!std::isfinite(pos[i])) throw std::invalid_argument("Invalid anchor position");
    // Stem starts at the actual surface; flower origin lies at its upper end.
    f.root=glm::translate(glm::mat4(1),pos+y*(.08f*f.scale))*glm::mat4(glm::mat3(x,y,z))*glm::rotate(glm::mat4(1),.3f*flowerVariation(a.id,seed+2),{0,1,0})*glm::scale(glm::mat4(1),glm::vec3(f.scale));
    for(unsigned i=0;i<5;++i) {
        auto& p=f.petals[i];p.azimuth=glm::two_pi<float>()*i/5;
        p.pivot={.013f*std::sin(p.azimuth),.008f,.013f*std::cos(p.azimuth)};
        p.length=.13f*(1+.07f*flowerVariation(a.id*5+i,seed+3));p.width=.13f*(1+.07f*flowerVariation(a.id*5+i,seed+4));
        p.openAngle=.08f+.04f*flowerVariation(a.id*5+i,seed+5);
    }
    f.leaf=glm::translate(glm::mat4(1),{0,-.040f,0})*glm::rotate(glm::mat4(1),2.2f+.4f*flowerVariation(a.id,seed+6),{0,1,0})*glm::rotate(glm::mat4(1),-.25f,{1,0,0})*glm::scale(glm::mat4(1),glm::vec3(.23f));
    return f;
}
