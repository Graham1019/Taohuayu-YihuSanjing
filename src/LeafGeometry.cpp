#include "LeafGeometry.h"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <stdexcept>
CpuMesh generateLeafGeometry(unsigned n) {
    if(n<32||n>256||n%4) throw std::invalid_argument("Invalid leaf resolution");
    CpuMesh m;m.vertices.push_back({{0,0,0},{0,0,0},{.5,0}});
    for(unsigned j=1;j<n;++j) {
        float t=float(j)/n;
        float w=.145f*std::pow(std::sin(glm::pi<float>()*t),.85f)*(1-.35f*t)*(j%2?.94f:1.06f);
        for(unsigned k=0;k<5;++k) {
            float u=(float(k)-2)/2;
            m.vertices.push_back({{u*w,.045f*std::sin(glm::pi<float>()*t)*(1-u*u)+.12f*t*t,t},{0,0,0},{(u+1)/2,t}});
        }
    }
    unsigned tip=m.vertices.size();m.vertices.push_back({{0,.12,1},{0,0,0},{.5,1}});
    auto tri=[&](unsigned a,unsigned b,unsigned c){m.indices.insert(m.indices.end(),{a,b,c});};
    for(unsigned k=0;k<4;++k) {
        tri(0,1+k+1,1+k);
        for(unsigned j=0;j<n-2;++j) {unsigned a=1+j*5+k;tri(a,a+1,a+6);tri(a,a+6,a+5);}
        tri(1+(n-2)*5+k,1+(n-2)*5+k+1,tip);
    }
    finishFlowerMesh(m);return m;
}
