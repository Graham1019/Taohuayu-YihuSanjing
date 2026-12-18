// Compare the actual foot solver with the visible stone under a 64-mm boot pad.
// Top samples include the grout. Paths stop at the head of the four steps.
#include "West.hpp"
#include "architecture/JuniperTrail.hpp"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
namespace {
using namespace wl;
using namespace glm;
struct Tri {
    dvec2 p,u,v,lo,hi;
    double y,dy,dz,det;
    int layer;
    bool hittable() const{return std::abs(det)>1.e-9;}
    static double area(dvec2 a,dvec2 b){return a.x*b.y-a.y*b.x;}
    Tri(vec3 a,vec3 b,vec3 c,int tag):p(xz(a)),u(dvec2(xz(b))-p),v(dvec2(xz(c))-p),
      lo(p+min(min(u,v),dvec2(0.))),hi(p+max(max(u,v),dvec2(0.))),y(a.y),dy(b.y-y),dz(c.y-y),det(area(u,v)),layer(tag){}
    double test(vec2 pt) const{
        if(pt.x<lo.x||pt.x>hi.x||pt.y<lo.y||pt.y>hi.y)return -10000;
        auto q=dvec2(pt)-p;
        double a=area(q,v)/det,b=area(u,q)/det;
        return a>=0&&b>=0&&a+b<=1?y+a*dy+b*dz:-10000;
    }
};
void audit(World& w,std::ostream& out){
    out<<"side,forward,step,x,z,feet,top,tag,gradeDelta,footDelta,advance\n"<<std::setprecision(10);
    std::vector<Tri> facets;
    for(auto& batch:w.model.batches){
        std::string n=batch.label?batch.label:"";
        if(n!="summit-path"&&n!="summit-pavilion")continue;
        auto& m=batch.mesh;
        for(size_t j=0;j<m.indices.size();j+=3){
            auto& a=m.vertices[m.indices[j]];
            auto& b=m.vertices[m.indices[j+1]];
            auto& c=m.vertices[m.indices[j+2]];
            Tri tri(a.p,b.p,c.p,int(a.part));
            if(tri.hittable())facets.push_back(tri);
        }
    }
    if(facets.empty())throw std::runtime_error("trail geometry missing");
    auto nodes=trail::points();
    std::vector<vec2> c(nodes.begin(),nodes.end()-1);
    c.push_back(mix(nodes[5],nodes[6],.736f));
    c.push_back(trail::site(-3.906f,-.29f));
    c.push_back(trail::site(-2.712f,-.29f));
    int errors=0;
    for(float side:{0.f,-.48f,.48f}){
        std::vector<vec2> way;
        for(size_t i=0;i<c.size();++i){
            auto a=normalize(c[i?i:1]-c[i?i-1:0]);
            auto b=i+1==c.size()?a:normalize(c[i+1]-c[i]);
            vec2 cross=normalize(a+b);
            vec2 point=c[i]+side*vec2(-cross.y,cross.x);
            way.push_back(point);
        }
        for(int dir:{1,-1}){
            int steps=0,miss=0,pierce=0,stop=0;
            float jump=0.f;double worst=0.;
            std::vector<double> err;
            auto p=way[0];auto h=w.surface(p);
            for(size_t i=1;i<way.size();i++){
                int count=int(std::ceil(distance(way[i-1],way[i])/.032f));
                auto u=normalize(way[i]-way[i-1]);
                for(int j=1;j<=count;j++){
                    auto q=mix(way[i-1],way[i],float(j)/count);
                    float last=h;
                    p=w.walk(p,q-p,h);
                    double y=-10000;int layer=0;
                    for(auto& f:facets){
                        double a=f.test(q);
                        if(a>y)y=a,layer=f.layer;
                    }
                    // A strike exactly in a 5 mm joint bears on a neighbour.
                    if(layer!=442)for(float r:{-.032f,.032f}){
                        for(auto& f:facets)if(f.layer==442){
                            for(auto t:{u,vec2(-u.y,u.x)}){
                                double a=f.test(q+r*t);
                                if(a>y)y=a,layer=f.layer;
                            }
                        }
                    }
                    ++steps;
                    float advance=distance(p,q);
                    if(!w.clear(p,h)||advance>.007)++stop;
                    if(layer!=442)++miss;
                    double grade=y-ground(q);
                    if(grade<-.003)++pierce;
                    worst=std::max(worst,std::abs(h-y));
                    err.push_back(std::abs(h-y));
                    jump=std::max(jump,std::abs(h-last));
                    out<<side<<','<<dir<<','<<steps<<','<<q.x<<','<<q.y<<','<<h<<','<<y<<','<<layer<<','<<grade<<','<<h-y<<','<<advance<<'\n';
                }
            }
            std::sort(err.begin(),err.end());
            std::cout<<"lane "<<side<<" direction "<<dir<<" n "<<steps<<" blocked "<<stop<<" missing "<<miss
                <<" terrain "<<pierce<<" max_jump "<<jump<<" mismatch95 "<<err[steps*95/100]<<" max "<<worst<<'\n';
            if(stop||pierce||miss||worst>.10||jump>.115f)++errors;
            std::reverse(way.begin(),way.end());
        }
    }
    if(errors)throw std::runtime_error("Review gaps and jumps");
}
}
int main(int argc,char** argv)try{
    if(argc!=3)return 2;
    auto scene=wl::create(argv[1]);
    std::ofstream out(argv[2]);
    audit(*scene,out);
    return out?0:3;
}catch(std::exception const& err){
    std::cerr<<err.what()<<'\n';return 1;
}
