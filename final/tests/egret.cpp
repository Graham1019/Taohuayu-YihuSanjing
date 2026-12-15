#include "Egret.hpp"
#include "Controls.hpp"
#include "Environment.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace grove;
using V=glm::vec3;
void check(bool good,const char* why){if(!good)throw std::runtime_error(why);}
void geometry(){
    const auto mesh=makeEgret(0,1);
    float spread=0,folded=0;
    for(int b=-5;b<=5;++b)for(int s=0;s<=5;++s){
        const auto bird=makeEgret(b*.2f,s*.2f);
        check(bird.vertices.size()==mesh.vertices.size()&&bird.indices==mesh.indices,"changing wing topology");
        check(!bird.indices.empty()&&bird.indices.size()%3==0,"invalid triangle count");
        V lo(2),hi(-2);
        unsigned feathers=0;
        for(auto& v:bird.vertices){
            check(v.kind==Egret&&std::isfinite(glm::length(v.p)+glm::length(v.color)+glm::length(v.uv)),
                  "invalid egret vertex");
            check(std::abs(glm::length(v.n)-1)<.0001f,"invalid egret normal");
            check(glm::length(v.p)<1.f,"egret exceeds the rendering bound");
            if(v.part==1){
                ++feathers;
                check(v.uv.x>=0&&v.uv.x<=1&&v.uv.y>=0&&v.uv.y<=1,"invalid feather coordinates");
            }
            lo=glm::min(lo,v.p);hi=glm::max(hi,v.p);
        }
        check(feathers>0&&hi.x>.48f&&lo.x<-.68f,"missing feathers, bill or toes");
        check(std::abs(lo.z+hi.z)<.001f,"asymmetric wings");
        if(!b&&!s)folded=hi.z-lo.z;
        if(!b&&s==5)spread=hi.z-lo.z;
        if(b==5&&s==5)check(hi.y>.58f,"short upstroke");
        if(b==-5&&s==5)check(lo.y<-.47f,"short downstroke");
        for(std::size_t k=0;k<bird.indices.size();k+=3){
            auto& a=bird.vertices.at(bird.indices[k]);
            auto& c=bird.vertices.at(bird.indices[k+1]);
            auto& d=bird.vertices.at(bird.indices[k+2]);
            check(a.part==c.part&&a.part==d.part,"mixed feather shading");
            V n=glm::cross(c.p-a.p,d.p-a.p);
            check(glm::length(n)>1.e-9f&&glm::dot(n,a.n+c.n+d.n)>0,"collapsed or inverted wing");
        }
    }
    check(spread>1.6f&&spread<1.9f&&spread-folded>.31f,"wing extension missing");
    std::cout<<"one_egret_vertices="<<mesh.vertices.size()<<" triangles="<<mesh.indices.size()/3
             <<" spread_m="<<spread<<" folded_m="<<folded<<" poses=66\n";
}

void flight(){
    // Compare against the real default view. Visibility here measures projected
    // bird centres, independently of clipping, fog and subpixel shading.
    Garden scene(0);
    auto vp=viewFor(1,scene,0,V(0)).matrix(16.f/9.f);
    constexpr int fps=60;
    for(int i=0;i<4;++i){
        auto season=Seasons::one(i);
        V hand=i==0?V(0):V(2,0,-1);
        int visible=0,glides=0;
        float minRadius=100,peak=0;
        auto last=egrets(-1.f/fps,hand,season);
        for(int frame=0;frame<fps*60;++frame){
            auto pair=egrets(float(frame)/fps,hand,season);
            bool shown=false;
            for(int j=0;j<2;++j){
                auto& a=pair[j];
                V p(a.posScale),delta=p-V(last[j].posScale);
                float radius=glm::length(glm::vec2(p.x,p.z));
                minRadius=std::min(minRadius,radius);
                check(radius>26.f&&p.y>2.4f,"bird over land or touching water");
                check(std::abs(p.x)>21.f||p.z<-20.f||p.z>36.f,"near foreground trees");
                check(a.posScale.w>.8f&&a.posScale.w<1.3f,"invalid bird scale");
                check(std::abs(glm::length(a.rotation)-1)<.0001f,"invalid orientation");
                check(glm::length(delta)*fps<9.f&&glm::dot(glm::normalize(delta),rotationOf(a)*V(1,0,0))>.93f,
                      "flight discontinuity or facing against trajectory");
                check(std::abs(a.misc.x)<=1.f&&a.misc.y>=0.f&&a.misc.y<=1.f,"invalid flap or extension");
                glides+=a.misc.y>.9999f;
                peak=std::max(peak,std::abs(a.misc.x));
                auto clip=vp*glm::vec4(p,1);
                if(clip.w>0&&std::abs(clip.x)<clip.w&&std::abs(clip.y)<clip.w){
                    check(clip.y>.33f*clip.w,"crossing the centre of the reference frame");
                    shown=true;
                }
            }
            check(glm::distance(V(pair[0].posScale),V(pair[1].posScale))>
                  pair[0].posScale.w+pair[1].posScale.w,"egrets overlap");
            visible+=shown;
            last=pair;
        }
        check(peak>.95f&&glides>fps*3,"missing glide or full stroke");
        check(visible>=10*fps&&visible<=15*fps,"wrong time in the reference view");
        std::cout<<"season="<<i<<" visible_s_per_min="<<visible/float(fps)<<" min_radius_m="<<minRadius<<"\n";
    }
    auto calm=egrets(4,V(0),Seasons::one(0));
    auto crosswind=egrets(4,{0,0,3},Seasons::one(0));
    check(glm::distance(calm[0].posScale,crosswind[0].posScale)>.08f,"not responding to wind");
}
}
int main()try{
    geometry();flight();return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';return 1;
}
