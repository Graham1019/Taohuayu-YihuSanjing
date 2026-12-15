#include "TerrainMesh.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
void require(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
int main() try {
    const auto start=std::chrono::steady_clock::now();
    HeightField field,repeat; TerrainConfig otherConfig; ++otherConfig.seed; HeightField other(otherConfig);
    float low=1000,high=-1000,flatLow=1000,flatHigh=-1000,maxStep=0; bool different=false;
    for(unsigned z=0;z<=256;++z) for(unsigned x=0;x<=256;++x) {
        const float h=field.sample(x,z); require(h==repeat.sample(x,z),"Determinism");
        different|=h!=other.sample(x,z); low=std::min(low,h); high=std::max(high,h);
        if(std::hypot(float(x)-128,float(z)-128)<=16) {flatLow=std::min(flatLow,h);flatHigh=std::max(flatHigh,h);}
        if(x<256) maxStep=std::max(maxStep,std::abs(h-field.sample(x+1,z)));
        if(z<256) maxStep=std::max(maxStep,std::abs(h-field.sample(x,z+1)));
    }
    require(different,"Seed variation"); require(low>-25&&high<45&&high-low>10,"Height range");
    require(flatHigh-flatLow<0.5f,"Planting area relief"); require(maxStep<2,"Transition slope continuity");
    require(!field.heightAt(129,0)&&!field.heightAt(0,-129)&&!field.heightAt(std::numeric_limits<float>::quiet_NaN(),0),"Query bounds");
    require(field.heightAt(128,128).value()==field.sample(256,256),"Closed boundary");
    for(int test=0;test<12;++test) {
        TerrainConfig c;
        switch(test) {
        case 0:c.size=0;break; case 1:c.subdivisions=0;break;case 2:c.subdivisions=1025;break;
        case 3:c.octaves=0;break;case 4:c.octaves=9;break;case 5:c.frequency=-1;break;
        case 6:c.amplitude=std::numeric_limits<float>::infinity();break;case 7:c.persistence=1;break;
        case 8:c.innerRadius=0;break;case 9:c.outerRadius=18;break;case 10:c.outerRadius=200;break;case 11:c.uvWorldSize=0;break;
        }
        bool rejected=false;try {HeightField invalid(c);}catch(const std::invalid_argument&){rejected=true;}
        require(rejected,"Invalid parameters accepted");
    }
    bool rejected=false;try {field.sample(257,0);}catch(const std::out_of_range&){rejected=true;}require(rejected,"Sample bounds");
    std::cout<<"M1-A PASS: deterministic heightfield, seeds, parameters, planting relief="<<flatHigh-flatLow<<", max neighbor rise="<<maxStep<<'\n';
    TerrainMesh mesh(field); mesh.validate();
    require(mesh.vertices.size()==66049&&mesh.indices.size()==393216,"Mesh counts");
    for(std::size_t i=0;i<mesh.indices.size();i+=3) {
        const auto a=mesh.vertices[mesh.indices[i]].position,b=mesh.vertices[mesh.indices[i+1]].position,c=mesh.vertices[mesh.indices[i+2]].position;
        // Independent triangle interpolation at noncentral barycentric point.
        const auto p=0.2f*a+0.3f*b+0.5f*c;
        require(std::abs(field.heightAt(p.x,p.z).value()-p.y)<5e-5f,"Triangle height query mismatch");
    }
    for(const auto& v:mesh.vertices) require(std::abs(field.heightAt(v.position.x,v.position.z).value()-v.position.y)<1e-5f,"Vertex query");
    require(mesh.vertices.back().texCoord.x==128&&mesh.vertices.back().texCoord.y==128,"UV scale");
    auto corrupt=mesh;corrupt.indices[0]=66049; rejected=false;try {corrupt.validate();}catch(const std::runtime_error&){rejected=true;}require(rejected,"Validator index rejection");
    corrupt=mesh;corrupt.indices[1]=corrupt.indices[0];rejected=false;try {corrupt.validate();}catch(const std::runtime_error&){rejected=true;}require(rejected,"Validator degenerate rejection");
    for(const glm::vec2 p: {glm::vec2(0,0),glm::vec2(12.3f,-23.7f),glm::vec2(128,128),glm::vec2(-128,0),glm::vec2(50,50)}) {
        for(float sign:{-1.0f,1.0f}) {
            const auto hit=mesh.rayHit({p.x,sign*100,p.y},{0,-sign,0});
            require(hit&&std::abs(hit->y-field.heightAt(p.x,p.y).value())<1e-4f,"Vertical ray above/below/boundary");
        }
    }
    require(!mesh.rayHit({0,100,0},{1,0,0}),"Parallel miss");
    require(!mesh.rayHit({0,100,0},{1,-1e-7f,0}),"Near parallel miss");
    require(!mesh.rayHit({129,100,0},{0,-1,0}),"Outside ray miss");
    require(!mesh.rayHit({0,100,0},{0,1,0}),"Away ray miss");
    require(!mesh.rayHit({0,100,0},{0,0,0}),"Zero direction");
    auto oblique=mesh.rayHit({0,50,0},{0.4f,-1,-0.7f});require(oblique&&std::abs(oblique->y-field.heightAt(oblique->x,oblique->z).value())<1e-4f,"Oblique ray");
    auto horizontal=mesh.rayHit({0,5,0},{0,0,-1});require(horizontal&&std::abs(horizontal->y-field.heightAt(horizontal->x,horizontal->z).value())<1e-4f,"Horizontal ridge hit");
    TerrainConfig small;small.subdivisions=7;TerrainMesh smallMesh{HeightField(small)};smallMesh.validate();
    std::cout<<"M1-B / picking PASS: 66049 vertices, 131072 triangles; height range ["<<low<<", "<<high<<"]; elapsed "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s\n";
    return 0;
} catch(const std::exception& e) {std::cerr<<"Terrain check FAILED: "<<e.what()<<'\n';return 1;}
