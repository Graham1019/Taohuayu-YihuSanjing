#include "Arbor.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

namespace {
using namespace grove;
using namespace glm;
void expect(bool ok,const char* why){ if(!ok)throw std::runtime_error(why); }

// Check attachments against the emitted woody mesh, independently of the
// sampling routines. A shoot's centreline lies inside the tapered wood, so
// the tolerance includes the maximum shoot radius, not just roundoff.
int cell(ivec3 p){return p.x+256*p.y+65536*p.z;}
ivec3 address(vec3 p){return ivec3(floor(p*6.f));}
float distanceToEdge(vec3 p,vec3 a,vec3 b){
    vec3 e=b-a;
    float t=clamp(dot(p-a,e)/std::max(dot(e,e),1e-15f),0.f,1.f);
    return distance(p,a+t*e);
}
void check(int type) {
    Mesh m=makeArbor(type);
    expect(m.indices.size()>0&&m.indices.size()%3==0,"missing triangular mesh");
    auto& v=m.vertices;
    auto& t=m.indices;
    vec3 low(1e5f),high(-1e5f);
    std::unordered_multimap<float,vec2> wood;
    std::unordered_map<int,std::vector<unsigned>> shoots;
    constexpr float tolerance=.012f;
    std::size_t snow=0,anchors=0,pads=0;
    float thickest=0,largestGap=0;
    for(const auto& a:v) {
        expect(std::isfinite(dot(a.p,a.p))&&std::isfinite(dot(a.uv,a.uv))&&
            std::isfinite(a.part)&&std::abs(length(a.n)-1.f)<1e-4f,"invalid vertex");
        expect(all(greaterThanEqual(a.color,vec3(0)))&&all(lessThanEqual(a.color,vec3(1))),"invalid sRGB");
        low=min(low,a.p);high=max(high,a.p);
        if(a.kind==OldWood)wood.emplace(a.p.x,vec2(a.p.y,a.p.z));
        if(a.kind==Pad && a.uv.x==0){
            expect(a.p.y>.001f&&a.p.y<.004f,"pad centre above waterline");
            ++pads;
        }
    }
    for(unsigned i=0;i<t.size();i+=3) {
        expect(std::max({t[i],t[i+1],t[i+2]})<v.size(),"index out of range");
        const auto& a=v[t[i]];const auto& b=v[t[i+1]];const auto& c=v[t[i+2]];
        expect(a.kind==b.kind&&a.kind==c.kind,"material crosses triangle");
        vec3 n=cross(b.p-a.p,c.p-a.p);
        expect(length(n)>1e-9f&&dot(n,a.n+b.n+c.n)>=-1e-12f,"degenerate or inverted face");
        if(a.kind>=Crown){
            expect(a.part==b.part&&a.part==c.part&&a.part>=0&&a.part<=1,"season splits surface");
        }
        if(a.kind!=OldWood || std::max({a.part,b.part,c.part})>.013f)continue;
        auto lo=address(min(a.p,min(b.p,c.p))-vec3(tolerance));
        auto hi=address(max(a.p,max(b.p,c.p))+vec3(tolerance));
        for(int z=lo.z;z<=hi.z;z++)for(int y=lo.y;y<=hi.y;y++)for(int x=lo.x;x<=hi.x;x++)
            shoots[cell({x,y,z})].push_back(i);
    }
    for(const auto& a:v){
        if(a.kind==SnowCap) {
            expect(a.part>=0&&a.part<=.0801f,"snow shell height outside design");
            auto range=wood.equal_range(a.p.x);
            bool found=false;
            for(auto i=range.first;i!=range.second;i++)
                found|=distance(i->second,vec2(a.p.y-a.part,a.p.z))<1e-5f;
            expect(found,"snow cap detached from bark");
            snow++;thickest=std::max(thickest,a.part);
        }
        if((a.kind!=Crown&&a.kind!=Shrub)||a.uv.x!=0)continue;
        auto candidates=shoots.find(cell(address(a.p)));
        expect(candidates!=shoots.end(),"no shoots near leaf");
        float gap=1e6f;
        for(auto i:candidates->second) {
            for(unsigned j=0;j<3;j++)
                gap=std::min(gap,distanceToEdge(a.p,v[t[i+j]].p,v[t[i+(j+1)%3]].p));
        }
        expect(gap<tolerance,"leaf base detached from shoot");
        anchors++;largestGap=std::max(largestGap,gap);
    }
    if(type<3)expect(snow&&thickest>.01f&&low.y<0,"missing exposed wood or roots");
    if(type<=4||type==9)expect(anchors>0,"bare plant");
    if(type==0)expect(low.x<-6.8f&&high.x<3.55f&&high.y>7&&high.y<9,"canopy outside pavilion composition");
    if(type==6)expect(pads==4&&low.y>=0&&high.y<.055f,"pad is not near water");
    if(type==7||type==8)expect(low.y<0&&high.y>.20f,"missing stem through waterline");
    std::cout<<"plant "<<type<<" vertices "<<v.size()<<" triangles "<<t.size()/3
             <<" leaf bases "<<anchors<<" max edge distance "<<largestGap
             <<" snow vertices "<<snow<<" max snow depth "<<thickest<<'\n';
}
}
int main() {
    try {
        for(int i=0;i<10;i++)check(i);
        bool rejected=false;
        try{grove::makeArbor(10);}catch(const std::invalid_argument&){rejected=true;}
        expect(rejected,"unknown plant type accepted");
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
