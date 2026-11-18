#include "AmbientEffects.h"
#include "FlowerGeometry.h"
#include <algorithm>
#include <cmath>
float windAngle(double time,glm::vec3 p,unsigned seed) {
    if(!std::isfinite(time)||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return 0;
    double phase=.31*p.x+.17*p.z+.1*flowerVariation(seed,7);
    return static_cast<float>(.018*std::sin(1.3*time+phase)+.006*std::sin(.47*time+phase));
}
void FallingPetalSystem::advance(double dt,double time,const HeightField& field,const std::vector<PetalSource>& sources) {
    if(!std::isfinite(dt)||dt<=0||!std::isfinite(time))return;
    dt=std::min(dt,.1);
    emission_+=dt*3;
    if(emission_>=1&&!sources.empty()) {
        emission_-=1;
        const auto& source=sources[serial_%sources.size()];
        if(source.progress>.95f)for(auto& p:particles_)if(!p.alive){
            p={};p.alive=true;p.treeId=source.treeId;p.flowerId=source.flowerId;p.position=source.position;
            p.velocity={.10f*flowerVariation(serial_,3),-.1f,.08f*flowerVariation(serial_,4)};
            p.spin=1.2f*flowerVariation(serial_,5);p.size=.06f+.015f*flowerVariation(serial_,6);p.tone=1+.05f*flowerVariation(serial_,7);break;
        }
        ++serial_;
    }
    emission_=std::min(emission_,1.0);
    unsigned steps=static_cast<unsigned>(std::ceil(dt*120));float h=static_cast<float>(dt/steps);
    for(unsigned step=0;step<steps;++step)for(auto& p:particles_)if(p.alive){
        auto acceleration=glm::vec3(.15f+4*windAngle(time,p.position),-.4f,.04f)-.5f*p.velocity;
        p.velocity+=h*acceleration;p.position+=h*p.velocity;p.angle+=h*p.spin;p.age+=h;
        auto ground=field.heightAt(p.position.x,p.position.z);
        if(p.age>10||!ground||p.position.y<=*ground+.025f)p.alive=false;
    }
}
