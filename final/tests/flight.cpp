#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace wl;
using namespace glm;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void verify(World& world){
    float closest=1000,freeboard=1000,water=1000,nearestBoat=1000;
    unsigned pairs=0,flight=0,lenses=0;
    const auto& birds=world.model.groups.at(world.heronGroup).instances;
    const auto& boats=world.model.groups.at(world.scullGroup).instances;
    int leader[]={0,3,5};
    // Exercise every flock over multiple circuits, including the near pass
    // over the water. Measure centre envelopes separately from wing anatomy.
    for(int frame=0;frame<=9000;++frame){
        float t=frame/30.f;
        world.animate(t);
        for(size_t i=0;i<birds.size();++i){
            vec3 p(birds[i].posScale);
            require(std::isfinite(p.x+p.y+p.z)&&ground(xz(p))<0,"incorrect flight corridor");
            for(unsigned j=0;j<i;++j){
                closest=std::min(closest,distance(p,vec3(birds[j].posScale)));
                ++pairs;
            }
            freeboard=std::min(freeboard,p.y);
            require(world.clear(xz(p),p.y-.83f),"flight entered obstruction");
            ++flight;
            for(const auto& b:boats){
                vec2 q=xz(vec3(b.posScale));
                if(distance(xz(p),q)<4.5f)require(p.y>2.73f,"egret too close to boat");
            }
        }
        for(int j=0;j<3;j++){
            world.wing=j;
            auto c=world.followBird(t,t*.83f+2.f*j);
            auto p=vec3(birds.at(leader[j]).posScale);
            require(!world.shelter(c.eye)&&ground(xz(c.eye))<0&&world.clear(xz(c.eye),c.eye.y-.86f),"view obstructed");
            require(distance(p,c.eye)>3&&dot(normalize(p-c.eye),c.forward())>.982f,"lost bird");
            for(const auto& b:birds)require(distance(c.eye,vec3(b.posScale))>1.45f,"camera clips wing");
            ++lenses;
        }
        for(unsigned i=1;i<boats.size();++i){
            const auto& b=boats[i];
            vec2 p=xz(vec3(b.posScale));
            require(b.info.x>1.2f&&b.info.x<2,"skiff pace");
            water=std::min(water,-ground(p));
            for(unsigned j=0;j<i;++j)
                nearestBoat=std::min(nearestBoat,distance(p,xz(vec3(boats[j].posScale))));
        }
    }
    std::cout<<"poses="<<flight<<" pairs="<<pairs<<" cameras="<<lenses<<" closest_m="<<closest
             <<" clearance_m="<<freeboard<<" min_boat_centre_depth="<<water<<" separation_m="<<nearestBoat<<'\n';
    require(closest>2.05f&&freeboard>2.89f&&water>.6f&&nearestBoat>10,"flight or skiff separation");
    world.wing=-1;
    for(auto& [name,v]:world.views){
        for(int i=0;i<=96;i++){
            auto a=glide(v,i/96.f);
            require(std::isfinite(a.pitch+a.yaw+a.fov)&&a.fov>1&&a.fov<130,"invalid lens");
            if(a.eye.y<ground(xz(a.eye))+.095f)
                throw std::runtime_error("track crossed ground: "+name+" at "+std::to_string(i));
        }
    }
    std::cout<<"rail_samples="<<world.views.size()*97<<'\n';
}
}
int main(int argc,char** argv)try {
    auto world=wl::create(argc>1?std::filesystem::u8path(argv[1]):"final/assets");
    verify(*world);return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
