#include "FlowerGeometry.h"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <stdexcept>
namespace {
constexpr float pi=glm::pi<float>();
void tri(CpuMesh& m,unsigned a,unsigned b,unsigned c) { m.indices.insert(m.indices.end(),{a,b,c}); }
// Rings without duplicated seam vertices; caps are single poles.
void tube(CpuMesh& m,glm::vec3 a,glm::vec3 b,float radius,float bend=0) {
    unsigned start=m.vertices.size();
    auto axis=glm::normalize(b-a);
    auto x=glm::normalize(glm::cross(axis,std::abs(axis.y)<.9f?glm::vec3(0,1,0):glm::vec3(1,0,0)));
    auto z=glm::cross(x,axis);
    for(unsigned j=0;j<=4;++j) for(unsigned k=0;k<8;++k) {
        float t=j/4.f,q=2*pi*k/8;
        auto p=glm::mix(a,b,t)+x*(bend*std::sin(pi*t))+radius*(x*std::cos(q)+z*std::sin(q));
        m.vertices.push_back({p,{0,0,0},{k/8.f,t}});
    }
    for(unsigned j=0;j<4;++j) for(unsigned k=0;k<8;++k) {
        unsigned a0=start+j*8+k,d=start+j*8+(k+1)%8;
        tri(m,a0,a0+8,d+8);tri(m,a0,d+8,d);
    }
    unsigned cap=m.vertices.size();m.vertices.push_back({a,{0,0,0},{.5,0}});m.vertices.push_back({b,{0,0,0},{.5,1}});
    for(unsigned k=0;k<8;++k) {tri(m,cap,start+k,start+(k+1)%8);tri(m,cap+1,start+32+(k+1)%8,start+32+k);}
}
void ellipsoid(CpuMesh& m,glm::vec3 center,glm::vec3 scale) {
    unsigned base=m.vertices.size();
    m.vertices.push_back({center+glm::vec3(0,-scale.y,0),{0,0,0},{.5,0}});
    for(unsigned j=1;j<8;++j) for(unsigned k=0;k<12;++k) {
        float a=pi*j/8,q=2*pi*k/12;
        m.vertices.push_back({center+scale*glm::vec3(std::sin(a)*std::cos(q),-std::cos(a),std::sin(a)*std::sin(q)),{0,0,0},{k/12.f,j/8.f}});
    }
    unsigned top=m.vertices.size();m.vertices.push_back({center+glm::vec3(0,scale.y,0),{0,0,0},{.5,1}});
    for(unsigned k=0;k<12;++k) {
        tri(m,base,base+1+k,base+1+(k+1)%12);
        for(unsigned j=0;j<6;++j) {
            unsigned a=base+1+j*12+k,b=base+1+j*12+(k+1)%12;
            tri(m,a,a+12,b+12);tri(m,a,b+12,b);
        }
        tri(m,base+73+k,top,base+73+(k+1)%12);
    }
}
}
float flowerVariation(unsigned id,unsigned salt) {
    std::uint32_t x=id^salt;x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
    return 2.f*(x&65535u)/65535.f-1.f;
}
void finishFlowerMesh(CpuMesh& m) {
    for(auto& v:m.vertices) v.normal=glm::vec3(0);
    for(size_t i=0;i<m.indices.size();i+=3) {
        auto& a=m.vertices.at(m.indices[i]);auto& b=m.vertices.at(m.indices[i+1]);auto& c=m.vertices.at(m.indices[i+2]);
        auto n=glm::cross(b.position-a.position,c.position-a.position);
        if(!std::isfinite(glm::length(n))||glm::length(n)<1e-12f) throw std::runtime_error("Degenerate flower triangle");
        a.normal+=n;b.normal+=n;c.normal+=n;
    }
    for(auto& v:m.vertices) {
        if(glm::length(v.normal)<1e-12f) throw std::runtime_error("Invalid flower normal");
        v.normal=glm::normalize(v.normal);
    }
    validateTriangleMesh(m.vertices,m.indices);
}
FlowerGeometry generateFlowerGeometry(unsigned seed,unsigned stamens,unsigned resolution) {
    if(stamens<15||stamens>30||resolution<16||resolution>128||resolution%2) throw std::invalid_argument("Invalid flower parameters");
    FlowerGeometry g;
    // A disk mapped into a rounded, notched petal. The base pole is exactly the origin.
    auto point=[](float x,float z) {return glm::vec3(x,.16f*x*x+.12f*z*z-.025f*std::sin(pi*z),z);};
    g.petal.vertices.push_back({point(0,.48),{0,0,0},{.5,.48}});
    for(unsigned j=1;j<=8;++j) for(unsigned k=0;k<resolution;++k) {
        float a=2*pi*k/resolution,s=j/8.f;
        float z=.5f+.5f*std::cos(a)-.075f*std::exp(-std::pow(std::sin(a)/.20f,2.f))*std::max(0.f,std::cos(a));
        float x=.50f*std::sin(a)*(1+.20f*std::cos(a))*(1+.025f*std::sin(3*a));
        x*=s;z=.48f+s*(z-.48f);
        g.petal.vertices.push_back({point(x,z),{0,0,0},{x/1.1f+.5f,z}});
    }
    for(unsigned k=0;k<resolution;++k) {
        unsigned next=(k+1)%resolution;tri(g.petal,0,1+k,1+next);
        for(unsigned j=0;j<7;++j) {
            unsigned a=1+j*resolution+k,b=1+j*resolution+next;
            tri(g.petal,a,a+resolution,b+resolution);tri(g.petal,a,b+resolution,b);
        }
    }
    tube(g.support,{0,-.08f,0},{0,0,0},.006f,.002f);
    ellipsoid(g.support,{0,.004f,0},{.023f,.013f,.023f});
    for(unsigned k=0;k<5;++k) {
        float q=2*pi*(k+.5f)/5;glm::vec3 d(std::sin(q),0,std::cos(q)),x(std::cos(q),0,-std::sin(q));
        unsigned b=g.support.vertices.size();
        for(auto p:{d*.008f,d*.033f+x*.011f+glm::vec3(0,-.005,0),d*.062f+glm::vec3(0,-.01,0),d*.033f-x*.011f+glm::vec3(0,-.005,0)}) g.support.vertices.push_back({p,{0,0,0},{0,0}});
        tri(g.support,b,b+1,b+2);tri(g.support,b,b+2,b+3);
    }
    for(unsigned k=0;k<stamens;++k) {
        float q=2*pi*k/stamens,r=.011f+.007f*(k%3)/2;
        glm::vec3 a(r*std::sin(q),.012f,r*std::cos(q));
        glm::vec3 b(1.8f*a.x,.046f+.009f*flowerVariation(k,seed),1.8f*a.z);
        tube(g.filaments,a,b,.00085f,.0015f);g.filamentTips.push_back(b);
        ellipsoid(g.anthers,b,{.0028f,.0018f,.0022f});
    }
    for(auto m:{&g.petal,&g.support,&g.filaments,&g.anthers}) finishFlowerMesh(*m);
    return g;
}
