#include "Controls.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace grove;
namespace {
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void checkLayout(const Garden& garden,unsigned count){
    const auto& l=garden.layout;
    require(l.trees.size()==count,"tree count");
    for(auto& v:garden.soil.vertices)require(v.n.y>0&&std::isfinite(v.n.y),"inverted terrain extension");
    float low=100,high=-100,slope=0,nearest=1000,minDist=100;
    unsigned total=0;
    for(const auto& tree:l.trees){
        auto p=tree.pose.posScale;
        require(std::abs(garden.field.heightAt(p.x,p.z).value()-p.y)<1e-6f,"root elevation");
        require(p.z<gate.y-3.5f,"a tree lies outside the entry stone");
        require(tree.first==total&&tree.count>0,"unstable flower index");
        total+=tree.count;
        auto xz=glm::vec2(p.x,p.z);
        low=std::min(low,p.y);high=std::max(high,p.y);
        nearest=std::min(nearest,glm::distance(xz,gate));
        slope=std::max(slope,std::acos(glm::clamp(normalAt(garden.field,xz).y,-1.f,1.f)));
        for(auto& t:l.trees)if(&t!=&tree){
            auto v=t.pose.posScale;minDist=std::min(minDist,glm::distance(xz,{v.x,v.z}));
        }
        for(auto i=tree.first;i<tree.first+tree.count;++i){
            auto& a=l.flowers[i];
            require(a.bloom.y>0&&a.bloom.w==0&&glm::distance(tree.center,glm::vec3(a.posScale))<tree.radius,"bad site");
        }
    }
    require(minDist>3.579f&&nearest>=4.239f&&total==l.flowers.size(),"planting collision");
    std::cout<<"trees="<<count<<" flowers="<<total<<" leaves="<<l.leaves.size()<<" last="<<l.lastBloom
             <<" heightSpan="<<high-low<<" slopeDeg="<<glm::degrees(slope)<<" gateMin="<<nearest<<" separation="<<minDist<<'\n';
}
}
int main()try{
    Garden g;checkLayout(g,defaultCount);
    Controls c;Clock clock;
    c.width=960;c.height=540;c.camera=viewFor(1,g,0,{});
    c.button(true,true,819,438);auto a=c.step(.016,g.field);
    require(a.active&&a.dx==0&&a.dy==0,"first pointer jump");
    auto original=c.camera;
    c.button(false,true,820,480);c.motion(830,440);
    auto b=c.step(.016,g.field);
    require(b.active&&b.dx==11&&b.dy==2&&c.camera.yaw==original.yaw,"button arbitration");
    c.motion(839,443);c.button(true,false,839,443);c.motion(500,500);
    auto tail=c.step(.016,g.field);
    require(tail.active&&tail.dx==9&&tail.dy==3&&!c.step(.016,g.field).active,"lost or duplicated right release");
    c.button(false,true,40,40);c.motion(72,50);c.button(false,false,72,50);
    auto released=c.step(.016,g.field);
    require(!released.active&&c.camera.yaw!=original.yaw,"lost left release");
    c.camera=original;
    c.cancelAll();c.motion(400,200);c.focused=false;
    require(!c.step(.02,g.field).active,"focus stale drag");
    c.focused=true;
    c.button(false,true,400,200);c.motion(416,214);c.step(.016,g.field);
    require(c.camera.yaw!=original.yaw&&c.camera.pitch!=original.pitch,"left drag");
    c.shift=true;c.motion(420,212);c.step(.016,g.field);
    require(glm::distance(c.camera.eye,original.eye)>.01f,"pan");
    c.cancelAll();c.camera=original;c.scroll=1;c.step(.016,g.field);
    require(glm::dot(c.camera.eye-original.eye,original.forward())>.4f&&c.camera.fov==original.fov,"wheel must dolly");
    require(Clock::timestep(3.6,true)==0&&Clock::timestep(.54,false)==.1,"slow render or resume timebase");
    c.button(true,true,20,20);c.motion(116,20);
    auto bounded=c.step(Clock::timestep(.5,false),g.field,.5);
    require(std::abs(bounded.dx/960/.1-.2)<1.e-6,"slow frame must use actual gesture interval");
    c.cancelAll();
    c.lower=true;c.step(4,g.field);
    require(c.camera.eye.y>g.field.heightAt(c.camera.eye.x,c.camera.eye.z).value(),"camera underground");
    clock.start();clock.advance(3.2);clock.start();require(clock.bloom==3.2,"restart");
    clock.replay();require(clock.bloom==0&&clock.time==0,"reset");
    std::size_t closed=0,opened=0,opening=0;
    for(auto& f:g.layout.flowers){
        float progress=bloomProgress(4.6f,f.bloom);
        if(progress<=0)++closed;else if(progress>=1)++opened;else ++opening;
        require(bloomProgress(1.e7f,f.bloom)==1,"history replay");
    }
    require(closed&&opened&&opening,"no staggering");
    std::cout<<"t=4.6 closed="<<closed<<" opening="<<opening<<" open="<<opened<<'\n';
    auto a0=g.layout.flowers[g.macro].posScale;
    for(unsigned n:{1u,16u,32u,64u,128u,256u,512u,1024u,2048u,maxCount,24u}){
        g.plant(n);checkLayout(g,n);
        require(glm::distance(a0,g.layout.flowers[g.macro].posScale)<.02f,"hero identity");
        auto vp=viewFor(7,g,0,{}).matrix(16.f/9);
        for(const auto& tree:g.layout.trees) {
            auto clip=vp*glm::vec4(tree.center,1);
            require(clip.w>0&&glm::all(glm::lessThanEqual(glm::abs(glm::vec3(clip)),glm::vec3(clip.w))),
                    "aerial view clipped a tree centre");
        }
    }
    std::cout<<"Layout, bloom and controls passed\n";
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
