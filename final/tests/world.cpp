#include "Controls.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace grove;
namespace {
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void checkGroveWalk(const Garden& g,const char* assets){
    using namespace glm;
    const auto& stone=g.layout.stone;
    const vec3 base(stone.posScale);
    const quat rot=rotationOf(stone);
    if(assets){
        auto mesh=makeStone(assets);
        for(const auto& v:mesh.vertices)
            require(v.p.x>=-.82f&&v.p.x<=.83f&&v.p.z>=-.49f&&v.p.z<=.41f,"stone exits walking bounds");
        for(float aspect:{16.f/9,4.f/3,1.f,9.f/16,.4f,.24f}){
            auto vp=groveEntrance(g,aspect).matrix(aspect);
            for(auto& v:mesh.vertices){
                vec4 clip=vp*vec4(base+rot*(v.p*stone.posScale.w),1);
                require(clip.w>0&&std::abs(clip.x)<clip.w&&std::abs(clip.y)<clip.w,"entrance crops stone");
            }
        }
    }
    Controls c;
    c.width=960;c.height=540;
    auto tick=[&](){c.step(1./60.,g.field,0,nullptr,&g);};
    c.camera=viewFor(7,g,0,{});c.arriveGrove(g);
    auto origin=groveEntrance(g);
    require(c.mode==Controls::Mode::Walk&&c.camera.eye==origin.eye,"aerial landing");
    c.forward=true;
    for(int i=0;i<540;++i){
        tick();
        auto p=c.camera.eye;
        float clearance=p.y-g.field.heightAt(p.x,p.z).value();
        require(std::abs(clearance-1.57f)<.01f,"lost trail footing");
    }
    require(c.camera.eye.z< -5.f,"entrance route blocked");
    // Approach both sides with saturated wheel input. Keep the camera
    // in front of the actual visible face, then slide sideways along it.
    auto local=[&]{return conjugate(rot)*(c.camera.eye-base);};
    for(float sign:{1.f,-1.f}){
        c.camera.look(base+rot*vec3(0,1.57f,sign*1.56f),base+vec3(0,1.57f,0));
        c.arriveGrove(g);
        c.scroll=10;tick();
        require(sign*local().z>.60f&&sign*local().z<.71f,"wheel tunneled through stone");
        c.forward=c.east=true;
        for(int i=0;i<22;++i)tick();
        require(sign*local().z>.60f&&std::abs(local().x)>.38f,"stone slide");
    }
    c.camera.eye=base;c.arriveGrove(g);
    require(std::abs(local().z)>.60f&&!c.forward&&!c.east,"landing inside stone");
    c.camera=origin;c.forward=true;c.shift=true;
    for(int i=0;i<140;++i)c.step(.1,g.field,0,nullptr,&g);
    auto pos=[&](){return vec2(c.camera.eye.x,c.camera.eye.z);};
    const auto edge=pos();
    require(std::abs(length(edge)-(g.field.config().innerRadius-1.6f))<.01f,"walk outside meadow");
    c.forward=false;c.back=true;
    for(int i=0;i<30;++i)tick();
    require(length(pos())<length(edge)-1.6f,"stuck on meadow edge");
    for(auto& tr:g.layout.trees){
        const vec3 root(tr.pose.posScale);
        // Include the leaning ends of the trunks. Sample the alternate
        // near mesh, independently of the walker's coarse proxy.
        auto& v=g.shapes[tr.model].wood[0].vertices;
        vec3 p{};
        std::size_t j=0;
        for(;j<v.size()&&(!j||v[j].uv.x>=v[j-1].uv.x);++j)
            p=v[j].p;
        require(j>1&&j<v.size()&&p.y>.5f,"tree trunk missing from first sweep");
        const vec2 axis{p.x,p.z};
        for(std::size_t k=0;k<j;++k){
            const vec2 q{v[k].p.x,v[k].p.z};
            const vec2 foot=axis*clamp(dot(q,axis)/std::max(dot(axis,axis),1.e-8f),0.f,1.f);
            require(distance(q,foot)<=.5f,"trunk exits walking capsule");
        }
        vec3 tip=root+rotationOf(tr.pose)*(p*tr.pose.posScale.w);
        for(auto point:{root,tip}){
            c.camera.eye=point;c.arriveGrove(g);
            vec3 delta=c.camera.eye-point;
            require(length(vec2(delta.x,delta.z))>.58f,"walk inside leaning trunk");
        }
        c.camera.look(root+vec3(0,1.57f,1.68f),root+vec3(0,1.57f,0));
        c.arriveGrove(g);
        c.scroll=5;tick();
        vec3 delta=c.camera.eye-root;
        require(length(vec2(delta.x,delta.z))>.58f,"wheel crossed a trunk");
    }
    c.step(.01,g.field);
    require(c.mode==Controls::Mode::Flight,"stress mode inherited artistic walk");
    std::cout<<"valley walk: both stone faces, 24 leaning trunks and 9 s through the grove passed\n";
}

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
int main(int argc,char** argv)try{
    Garden g;checkLayout(g,defaultCount);
    checkGroveWalk(g,argc>1?argv[1]:nullptr);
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
