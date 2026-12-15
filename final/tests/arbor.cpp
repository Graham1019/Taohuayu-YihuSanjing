#include "Arbor.hpp"
#include <algorithm>
#include <array>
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
void checkFlush() {
    std::array<vec3,3> reference{};
    constexpr std::array<float,3> phases{.12f,.46f,.84f};
    std::size_t faces=1000;
    for(unsigned lod=0;lod<3;lod++){
        auto m=makeFlush(lod);
        expect(m.indices.size()%3==0&&m.indices.size()/3<faces,"invalid flush LOD");
        faces=m.indices.size()/3;
        std::array<int,3> roots{},tips{};
        for(auto& a:m.vertices) {
            auto found=std::find(phases.begin(),phases.end(),a.part);
            expect(found!=phases.end()&&a.kind==Leaf,"missing peach flush phase");
            auto phase=std::size_t(found-phases.begin());
            expect(std::abs(length(a.n)-1)<1e-4f&&length(a.p)<.2f&&
                   all(greaterThanEqual(a.uv,vec2(0)))&&all(lessThanEqual(a.uv,vec2(1))),"invalid flush vertex");
            if(a.uv.x==0) {
                ++roots[phase];
                expect(a.p==vec3(0),"summer leaf detached from pedicel");
            }
            if(a.uv.x==1) {
                ++tips[phase];
                expect(a.p.y>0&&length(a.p)>.11f,"short or inward summer leaf");
                if(!lod)reference[phase]=a.p;
                else expect(distance(reference[phase],a.p)<1e-6f,"flush LOD moved tip");
            }
        }
        for(auto count:roots)expect(count==1,"no unique summer leaf base");
        for(auto count:tips)expect(count==1,"no unique summer leaf tip");
        for(std::size_t i=0;i<m.indices.size();i+=3) {
            auto& a=m.vertices.at(m.indices[i]);
            auto& b=m.vertices.at(m.indices[i+1]);
            auto& c=m.vertices.at(m.indices[i+2]);
            expect(a.part==b.part&&a.part==c.part,"summer leaf crosses phase");
            expect(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)>1.e-10f,"degenerate summer leaf");
        }
        std::cout<<"summer leaf cluster LOD "<<lod<<" triangles "<<faces<<'\n';
    }
    bool rejected=false;
    try{makeFlush(3);}catch(const std::out_of_range&){rejected=true;}
    expect(rejected,"unknown flush LOD accepted");
}
void checkDistant(int type,const Mesh& full,const Mesh& low) {
    expect(low.indices.size()<full.indices.size()&&low.vertices.size()<full.vertices.size(),
           "distant mesh was not simplified");
    // Compare every persistent landmark, including leaf terminals, the
    // entire rim of each pad, flower centres and the winding snow shell.
    auto stable=[](const Vertex& v){
        bool pole=v.uv.x==0||v.uv.x==1;
        if(v.kind==Crown||v.kind==Shrub)return pole;
        if(v.kind==OldWood)return v.part>=.012f;
        if(v.kind==Frond||v.kind==Reed)return pole&&v.uv.y==.5f;
        if(v.kind==Pad)return v.uv.x==1;
        if(v.kind==Lotus)return v.part<.5f||pole;
        if(v.kind==Wildflower)return pole||v.uv.x==.5f;
        return true;
    };
    auto first=full.vertices.begin(),end=full.vertices.end();
    std::unordered_map<float,vec3> pads;
    for(const auto& v:full.vertices)if(v.kind==Pad&&v.uv.x==0)pads[v.part]=v.p;
    // Recover the axes of terminal rings under 2.5 mm radius using the
    // three vertices before each repeated texture seam.
    std::vector<vec3> ends;
    for(std::size_t i=0;i<full.vertices.size();++i){
        auto& v=full.vertices[i];
        if(v.kind!=OldWood||v.part>=.0025f)continue;
        expect(full.vertices.at(i+3).p==v.p,"missing woody seam");
        ends.push_back((v.p+full.vertices[i+1].p+full.vertices[i+2].p)/3.f);
        i+=3;
    }
    std::size_t tips=0,fernBases=0;
    for(auto& v:low.vertices) {
        if(v.kind==Pad&&v.uv.x==0)expect(v.p==pads.at(v.part),"pad centre moved");
        if(v.kind==OldWood&&v.part<.0025f)
            expect(distance(ends.at(tips++),v.p)<2.e-6f,"woody tip moved");
        if(type==5&&v.uv.x==0&&v.uv.y==.5f&&v.p.y>0){
            ++fernBases;
            auto same=[&](const Vertex& u){return u.part==v.part&&u.uv.x>0&&u.p==v.p;};
            expect(std::any_of(low.vertices.begin(),low.vertices.end(),same),"fern leaf detached from midrib");
        }
        if(!stable(v))continue;
        first=std::find_if(first,end,stable);
        expect(first!=end&&v.p==first->p&&v.n==first->n&&v.uv==first->uv&&
               v.color==first->color&&v.kind==first->kind&&v.part==first->part,"LOD changed attachment");
        ++first;
    }
    expect(tips==ends.size()&&(type!=5||fernBases==144),"distant stem incomplete");
    expect(std::find_if(first,end,stable)==end,"distant mesh dropped an attachment");
    auto area=[](const Mesh& m){
        double result=0;
        for(std::size_t i=0;i<m.indices.size();i+=3){
            auto p=m.vertices[m.indices[i]].p;
            auto q=m.vertices[m.indices[i+1]].p;
            auto r=m.vertices[m.indices[i+2]].p;
            result+=length(cross(q-p,r-p))*.5;
        }
        return result;
    };
    expect(std::abs(area(low)/area(full)-1.)<.08,"large change in plant surface area");
}
void check(int type,const Mesh& m,bool distant) {
    expect(m.indices.size()>0&&m.indices.size()%3==0,"missing triangular mesh");
    auto& v=m.vertices;
    auto& t=m.indices;
    vec3 low(1e5f),high(-1e5f);
    std::unordered_multimap<float,vec2> wood;
    std::unordered_map<int,std::vector<unsigned>> shoots;
    constexpr float tolerance=.012f;
    std::size_t snow=0,anchors=0,lotusTips=0,heads=0;
    std::unordered_map<float,vec3> pads;
    std::unordered_map<float,int> stems;
    float thickest=0,largestGap=0;
    for(const auto& a:v) {
        expect(std::isfinite(dot(a.p,a.p))&&std::isfinite(dot(a.uv,a.uv))&&
            std::isfinite(a.part)&&std::abs(length(a.n)-1.f)<1e-4f,"invalid vertex");
        expect(all(greaterThanEqual(a.color,vec3(0)))&&all(lessThanEqual(a.color,vec3(1))),"invalid sRGB");
        low=min(low,a.p);high=max(high,a.p);
        if(a.kind==OldWood)wood.emplace(a.p.x,vec2(a.p.y,a.p.z));
        if(a.kind==Pad && a.uv.x==0){
            expect(a.p.y>.001f&&a.p.y<.004f,"pad centre above waterline");
            auto result=pads.emplace(a.part,a.p);
            expect(result.first->second==a.p,"pad centre discontinuity");
        }
        if(a.kind==Lotus&&a.part>.5f&&a.uv.x==1)++lotusTips;
        if(a.kind==Frond&&a.p.y<0)stems.emplace(a.part,0);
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
        if(a.kind==Wildflower&&a.uv.x==.5f&&a.uv.y==.5f) {
            expect(stems.count(a.part),"flower without corresponding stalk");
            ++stems.at(a.part);++heads;
        }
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
    if(type==6)expect(pads.size()==4&&low.y>=0&&high.y<.055f,"pad is not near water");
    if(type==7)expect(lotusTips==21,"missing lotus petal");
    if(type==7||type==8)expect(low.y<0&&high.y>.20f,"missing stem through waterline");
    if(type==10){
        expect(stems.size()==8&&heads==12&&high.y>.45f&&high.y<.75f,"incomplete flower cluster");
        for(auto& pair:stems)expect(pair.second==1||pair.second==2,"missing flower head");
    }
    std::cout<<(distant?"distant ":"plant ")<<type<<" vertices "<<v.size()<<" triangles "<<t.size()/3
             <<" leaf bases "<<anchors<<" max edge distance "<<largestGap
             <<" snow vertices "<<snow<<" max snow depth "<<thickest<<'\n';
}
}
int main() {
    try {
        for(int i=0;i<=10;i++){
            auto full=makeArbor(i),low=makeArbor(i,true);
            check(i,full,false);
            check(i,low,true);
            checkDistant(i,full,low);
        }
        checkFlush();
        bool rejected=false;
        try{grove::makeArbor(11);}catch(const std::invalid_argument&){rejected=true;}
        expect(rejected,"unknown plant type accepted");
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
