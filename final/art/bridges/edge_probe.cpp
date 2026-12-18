// Continuous endpoint-to-endpoint tracks, including outer paving and
// near-kerb lanes. Link with the same liborchard as the shipping binary.
#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
namespace {
using glm::vec2;
const char* ids[]={"yingbo","suolan","wangshan","yadi","dongpu","kuahong","jindai","duan"};
const float heights[]={3.42,3.48,3.85,3.54,3.87,3.97,3.43,3.50};
struct Station {
    wl::World& w;
    int i;
    const wl::Span& s;
    vec2 u,v;
    float half,hw,crown;
    Station(wl::World& w,int i):w(w),i(i),s(wl::spans[i]),u(glm::normalize(s.axis)),v(-u.y,u.x),
         half(.5f*s.length+(i<6?8.55f:0.f)),hw(.5f*s.width),crown(heights[i]+.815f){}
    vec2 pos(float x,float z){return s.center+u*x+v*z;}
    float deck(float x){
        x=std::abs(x);
        if(x<=.97f)return crown;
        int n=std::max(7,int(std::ceil(half/2.3f)));
        float t=std::min(1.f,(x-.97f)/(half-.97f));
        float a=std::floor(t*n)/n,b=std::ceil(t*n)/n;
        auto h=[&](float t){return crown-(crown-s.y)*t*(1.21f-.21f*t);};
        return glm::mix(h(a),h(b),t*n-std::floor(t*n));
    }
    bool lamps(){
        int tests=0,pass=0;
        for(float k:{-1.f,1.f})for(float side:{-1.f,1.f}){
            auto clear=[&](float d){
                auto p=pos(11.5f*k,side*(hw-.365f-d));
                return w.clear(p,w.surface(p));
            };
            ++tests;
            if(!clear(.315f)&&clear(.424f))++pass;
        }
        std::printf("lamp base, blocked at 315 mm and open at 424 mm inward %d/%d\n",pass,tests);
        return tests==pass;
    }
    bool edges(){
        int samples=0,hits=0,blocked=0;
        float err=0.f,ex=0.f,ez=0.f,jump=0.f,jx=0.f,jz=0.f;
        float highest=0.f,lowest=0.f;
        int outside=0,trips=0,complete=0,ticks=0;
        auto scan=[&](float z,float sign){
            ++trips;
            float extent=half+2.6f;
            int count=int(std::ceil(extent*2/.041f));
            vec2 current=pos(-sign*extent,z);float h=w.surface(current);
            if(!w.clear(current,h))return;
            for(int j=1;j<=count;++j){
                float x=sign*extent*(2.f*j/count-1);
                // Walk slightly inboard at each standing lamp. The full lane
                // width is retained at both transitions onto the embankment.
                float lateral=z;
                if(i==7&&std::abs(z)>3.41f)
                    lateral=glm::mix(std::copysign(3.41f,z),z,
                        glm::smoothstep(.60f,2.11f,std::abs(std::abs(x)-11.5f)));
                vec2 p=pos(x,lateral);float y=w.surface(p);
                float diff=y-h;
                if(std::abs(diff)>std::abs(jump)){jump=diff;jx=x;jz=z;}
                if(std::abs(x)<half){
                    float delta=y-deck(x);
                    if(std::abs(delta)>std::abs(err)){err=delta;ex=x;ez=z;}
                    highest=std::max(highest,delta);lowest=std::min(lowest,delta);
                    ++samples;
                    if(!w.clear(p,y))++blocked;
                    if(std::abs(delta)>.02f)++hits;
                }else if(!w.clear(p,y))++outside;
                float step=h;
                vec2 q=w.walk(current,p-current,step);
                ++ticks;
                if(!std::isfinite(q.x+q.y+step)||glm::distance(q,p)>.005f||
                   !w.clear(q,step)||std::abs(step-y)>.02f)return;
                current=q;h=step;
            }
            ++complete;
        };
        for(int a=-20;a<=20;++a)
          for(float k:{-1.f,1.f})scan(a/20.f*(hw-.444f),k);
        std::printf("edge %s %d/%d ticks %d blocked_on %d blocked_off %d max_jump=%.4f (%.3f,%.3f) "
                    "max_error=%.4f (%.3f,%.3f) min/max %.4f/%.4f off_surface %d/%d\n",
                    ids[i],complete,trips,ticks,blocked,outside,jump,jx,jz,err,ex,ez,lowest,highest,hits,samples);
        return complete==82&&blocked+outside+hits==0&&std::abs(jump)<.08f;
    }
};

bool landingMesh(const wl::World& world){
    int count=0,bad=0;
    for(const auto& batch:world.model.batches){
        if(!batch.label||std::strcmp(batch.label,"bank.duan"))continue;
        const auto& m=batch.mesh;
        for(size_t i=0;i+2<m.indices.size();i+=3){
            const auto &a=m.vertices.at(m.indices[i]),&b=m.vertices.at(m.indices[i+1]),
                       &c=m.vertices.at(m.indices[i+2]);
            auto n=glm::cross(b.p-a.p,c.p-a.p);
            auto s=b.uv-a.uv,t=c.uv-a.uv;
            float det=std::abs(s.x*t.y-s.y*t.x);
            ++count;
            if(!(det>1.e-9f&&glm::length(n)>1.e-9f&&glm::dot(glm::normalize(n),a.n)>.96f&&
                 a.part==b.part&&a.part==c.part))++bad;
        }
    }
    std::printf("bank.duan nondegenerate triangles with valid UV, normal and part %d/%d\n",count-bad,count);
    return count>0&&bad==0;
}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    auto w=wl::create(std::filesystem::path(argv[1]));
    w->visitors=false;
    bool ok=landingMesh(*w);
    ok=Station{*w,7}.lamps()&&ok;
    for(int i:{0,1,2,3,4,5,7})ok=Station{*w,i}.edges()&&ok;
    return ok?0:1;
}
