// Exercise the free camera over steep slopes, using the runtime's current
// shadows and water surface. The build extracts focus.inl and centres.inl
// directly from WestGPU.inl. Centres are measured before texel snapping.
#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <set>
using namespace glm;


#include "focus.inl"
struct Shot {
    std::string name;
    vec3 p{},v{};
    float fov=45;
};
struct Result { vec3 point,local,outer; float weight=0; };
Result trace(const wl::World& w,const Shot& s) {
    vec3 eye=s.p,direction=s.v;
    float tangent=tan(radians(s.fov)*.5f);
    vec3 sunOrigin{},distantOrigin{};
    // The pre-snap origins below use exactly the production expressions.
    #include "centres.inl"
    return {focus.point,sunOrigin,distantOrigin,focus.weight};
}
int main(int argc,char** argv){
    if(argc!=5)return 2;
    auto world=wl::create(std::filesystem::path(argv[1]));
    wl::World& w=*world;
    std::ifstream input(argv[2]);
    std::ofstream output(argv[3]);
    std::ofstream sweep(argv[4]);
    std::vector<Shot> shots;
    Shot s;
    while(input>>s.name>>s.p.x>>s.p.y>>s.p.z>>s.v.x>>s.v.y>>s.v.z>>s.fov)shots.push_back(s);
    if (!input.eof() || shots.empty() || !output || !sweep) return 5;
    output<<"name,eye_height,down,hit_e,hit_h,hit_s,terrain,deck,weight,near_h,far_h\n";
    sweep<<"shot,variant,steps,largest_near_shift,largest_far_shift,max_weight_change\n";
    float checksum=0.f;
    unsigned high=0,active=0;
    const vec3 sun=normalize(vec3(.703f,.241f,.55f));
    wl::RidgeShadow ridge;ridge.advance(w.relief,sun);
    auto original=ridge.field;
    int count=0;
    std::set<std::string> tested;
    for(auto& x:shots){
        auto a=trace(w,x);
        auto p=wl::xz(a.point);
        if(x.p.y<=48.f&&a.weight!=0.f)return 6;
        if(x.name=="hip-over"||x.name=="hip-front"||x.name=="hip-back"){
            if(a.weight<.999f||abs(a.point.y-185.922f)>.05f)return 7;
        }
        output<<x.name<<','<<x.p.y<<','<<-x.v.y<<','<<p.x<<','<<a.point.y<<','<<p.y<<','<<wl::ground(p)<<','
              <<w.surface(p,x.p.y-.04f)<<','<<a.weight<<','<<a.local.y<<','<<a.outer.y<<'\n';
        if(x.p.y>48.f&&x.v.y<-.15f)++high;
        if(a.weight>0.)++active;
        if(x.name!="hip-over"&&x.name!="hip-front"&&x.name!="hip-back"&&x.name!="peak-front"&&x.name!="leifeng-roof")continue;
        if (!tested.insert(x.name).second) continue;
        for(int mode=0;mode<3;++mode){
            const int steps=400;
            float largest=0,far=0,wg=0;
            Result last;
            const vec2 dir=normalize(vec2(x.v.x,x.v.z));
            for(int i=0;i<=steps;++i){
                Shot k=x;
                if(mode==0){
                    float down=.142f+.222f*i/steps;
                    float radius=sqrt(1.f-down*down);
                    k.v={dir.x*radius,-down,dir.y*radius};
                }
                if(mode==1){k.p.x+=.08f*(i-steps/2);}
                if(mode==2){k.p.z+=.08f*(i-steps/2);}
                auto q=trace(w,k);
                if(i){
                    largest=max(largest,distance(last.local,q.local));
                    far=max(far,distance(last.outer,q.outer));
                    wg=max(wg,abs(last.weight-q.weight));
                }
                if(ridge.advance(w.relief,sun)||q.weight<0||q.weight>1||!std::isfinite(q.local.y+q.outer.y))return 3;
                last=q;
            }
            if(largest>3.f||far>3.f||wg>.02f)return 8;
            ++count;
            sweep<<x.name<<','<<mode<<','<<steps<<','<<largest<<','<<far<<','<<wg<<'\n';
        }
    }
    if(original!=ridge.field||original.empty()||count!=15||high==0)return 4;
    auto start=std::chrono::steady_clock::now();
    unsigned trials=0;
    for(int i=0;i<100;++i)for(auto& x:shots)if(x.p.y>48.f&&x.v.y<-.15f){
        auto q=shadowFocus(w,x.p,x.v);
        checksum+=q.weight+q.point.y; ++trials;
    }
    float ms=std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"stations "<<shots.size()<<" high "<<high<<" corrected "<<active<<" axial_evaluations "<<trials<<" avg_us "<<ms*1e3/trials<<" witness "<<checksum<<" summit_map_unchanged "<<original.size()<<" texels\n";
}
