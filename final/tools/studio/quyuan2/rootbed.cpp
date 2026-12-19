// Optional survey of the actual root, stone bank, parapet and paths.
// The editable master uses a frozen 1 cm survey in its own local coordinates.
// Run against a complete staged grove using the chosen tree, with or without
// the bed installed. Cameras, paths and collision volumes are never changed.
#include "West.hpp"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <string>
using glm::vec2;
using glm::vec3;
using glm::length;
using glm::distance;
using namespace wl;
namespace {
constexpr int radius=180,side=2*radius+1;
vec2 origin(-1655.48f,-892.718f);
bool pathSide=false;
constexpr float pitch=.01f;
struct Sample {
    float soil=-10,root=-10,stone=-10;
};
Sample grid[side][side];
float area(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}
// A steep root face can disappear entirely between two vertical rays.
// Trace the contour 1 cm above the soil and also mark its nearest cells.
// This additional contour is used on the constrained path side only.
void traceCollar(vec3 a,vec3 b,vec3 c){
    if(std::min({a.y,b.y,c.y})>1.16f)return;
    vec3 p[]{a,b,c};
    float d[3];
    for(int k=0;k<3;k++)d[k]=p[k].y-ground(origin+xz(p[k]))-.01f;
    vec3 ends[2];
    int count=0;
    for(int k=0;k<3;k++){
        int l=(k+1)%3;
        if((d[k]>=0)==(d[l]>=0))continue;
        ends[count++]=glm::mix(p[k],p[l],d[k]/(d[k]-d[l]));
    }
    if(count!=2)return;
    int n=1+int(distance(ends[0],ends[1])/.002f);
    for(int k=0;k<=n;k++){
        vec3 at=glm::mix(ends[0],ends[1],float(k)/n);
        int i=int(std::lround(at.x/pitch)),j=int(std::lround(at.z/pitch));
        if(std::max(std::abs(i),std::abs(j))<=radius){
            auto& s=grid[j+radius][i+radius];
            s.root=std::max(s.root,at.y);
        }
    }
}
void writeFace(vec3 a,vec3 b,vec3 c,float Sample::*field){
    vec2 p=xz(a),u=xz(b)-p,v=xz(c)-p;
    auto lo=glm::min(xz(c),glm::min(p,xz(b)))/pitch;
    auto hi=glm::max(xz(c),glm::max(p,xz(b)))/pitch;
    if(lo.x>radius||lo.y>radius||hi.x< -radius||hi.y< -radius)return;
    float d=area(u,v);
    if(std::abs(d)<1.e-10f)return;
    for(int j=std::max(-radius,int(std::ceil(lo.y)));j<=std::min(radius,int(std::floor(hi.y)));j++)
        for(int i=std::max(-radius,int(std::ceil(lo.x)));i<=std::min(radius,int(std::floor(hi.x)));i++){
            vec2 at=vec2(i,j)*pitch-p;
            float x=area(at,v)/d,z=area(u,at)/d;
            if(x<0||z<0||x+z>1)continue;
            float h=a.y+x*(b.y-a.y)+z*(c.y-a.y);
            // On the narrow path the leaning bole overhangs the paving at
            // knee height. Survey just the soil contact, not its top projection.
            if(pathSide&&field==&Sample::root){
                float groundY=grid[j+radius][i+radius].soil;
                if(groundY< -5)groundY=ground(origin+vec2(i,j)*pitch);
                if(h>groundY+.083f)continue;
            }
            auto& value=grid[j+radius][i+radius].*field;
            if(h<1.93f)value=std::max(value,h);
        }
}
void survey(const Mesh& m,const Instance* instance=nullptr){
    if(m.indices.empty())return;
    glm::quat rot(1,0,0,0);
    glm::vec4 transform(0,0,0,1);
    vec3 shift(-origin.x,0,-origin.y);
    if(instance){
        transform=instance->posScale;
        auto q=instance->rotation;rot={q.w,q.x,q.y,q.z};
        shift+=vec3(transform);
        if(length(xz(shift))>12)return;
    }
    bool tree=instance&&instance->info.w==38.f&&length(xz(shift))<.02f;
    auto local=[&](const Vertex& k){
        if(!instance)return k.p+shift;
        auto t=rot*k.p;
        vec3 p=shift+transform.w*t;
        // Match the tree-planting pass's nonlinear compression on a bank.
        if(tree&&t.y<.241f){
            float toe=length(xz(t));
            float ridge=.616f+.633f*glm::smoothstep(.48f,1.71f,transform.y);
            float edge=std::max(0.f,toe-ridge);
            float rest=ridge+edge/(1.f+edge*2.84f);
            float fall=(1.f-glm::smoothstep(-.019f,.241f,t.y))*(1.f-glm::smoothstep(1.03f,1.71f,transform.y));
            p-=vec3(t.x,0,t.z)*(std::max(0.f,toe-rest)*transform.w*fall/std::max(.001f,toe));
            p.y-=edge*fall*.356f*transform.w;
        }
        return p;
    };
    for(size_t i=0;i<m.indices.size();i+=3){
        auto& v=m.vertices[m.indices[i]];
        if(tree?v.kind!=32.f:v.kind>=32.f)continue;
        auto a=local(v);
        if(a.y>5||std::abs(a.x)>21||std::abs(a.z)>21)continue;
        auto b=local(m.vertices[m.indices[i+1]]),c=local(m.vertices[m.indices[i+2]]);
        if(pathSide&&tree)traceCollar(a,b,c);
        writeFace(a,b,c,tree?&Sample::root:v.kind==1.f?&Sample::soil:&Sample::stone);
    }
}
}
int main(int argc,char** argv){
    if(argc==4){
        std::string name=argv[3];
        if(name=="--lee")origin={-1661.23f,-911.77f};
        else if(name=="--reed")origin={-1657.32f,-898.72f};
        else if(name=="--flare")origin={-1657.643f,-907.021f};
        else return 2;
        pathSide=true;
    }
    else if(argc!=3)return 2;
    auto w=wl::create(argv[1]);
    for(auto& b:w->model.batches)if(!b.near)survey(b.mesh);
    for(auto& g:w->model.groups)if(!g.levels.empty())
        for(auto& i:g.instances)survey(g.levels.front().mesh,&i);
    std::ofstream out(argv[2]);
    out<<"east_cm,south_cm,soil_mm,buttress_mm,stone_mm,bank_mm,path_mm,walk_mm\n";
    auto mm=[](float x){return int(std::lround(x*1000));};
    int fallback=0,roots=0;
    float error=0;
    for(int j=-radius;j<=radius;j++)for(int i=-radius;i<=radius;i++){
        auto& s=grid[j+radius][i+radius];
        auto p=origin+vec2(i,j)*pitch;
        if(s.soil< -5){s.soil=ground(p);++fallback;}
        if(s.root>s.soil)++roots;
        error=std::max(error,std::abs(ground(p)-s.soil));
        out<<i<<','<<j<<','<<mm(s.soil)<<','<<mm(s.root)<<','<<mm(s.stone)
           <<','<<mm(bankDistance(p))<<','<<mm(pathDistance(p))<<','<<mm(w->surface(p))<<'\n';
    }
    std::cout<<"Survey "<<side*side<<" sites, "<<roots<<" roots, "<<fallback
             <<" outside of loam, maximum soil difference "<<error<<" m\n";
    return out&&roots>100?0:1;
}
