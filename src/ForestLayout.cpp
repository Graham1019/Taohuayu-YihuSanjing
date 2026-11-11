#include "ForestLayout.h"
#include "FlowerGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <stdexcept>
std::vector<TreeInstance> generateForest(const HeightField& field,const glm::mat4& mainModel,unsigned seed,unsigned count) {
    if(count<1||count>10) throw std::invalid_argument("Forest count");
    std::vector<TreeInstance> trees(1);trees[0].model=mainModel;
    const float base=field.heightAt(0,0).value();
    for(unsigned attempt=0;attempt<500&&trees.size()<count;++attempt) {
        float x=26*flowerVariation(attempt,seed),z=-8-25*(.5f+.5f*flowerVariation(attempt,seed+1));
        auto h=field.heightAt(x,z),xp=field.heightAt(x+.5f,z),xm=field.heightAt(x-.5f,z),zp=field.heightAt(x,z+.5f),zm=field.heightAt(x,z-.5f);
        if(!h||!xp||!xm||!zp||!zm) continue;
        float slope=std::atan(std::hypot(*xp-*xm,*zp-*zm));
        if(slope>glm::radians(25.f)) continue;
        bool valid=true;for(const auto& t:trees) if(glm::length(glm::vec2(x-t.position.x,z-t.position.z))<9)valid=false;
        if(!valid)continue;
        TreeInstance t;t.id=static_cast<unsigned>(trees.size());t.position={x,*h,z};t.slope=slope;
        t.scale=.9f+.15f*flowerVariation(attempt,seed+2);t.yaw=3.14f*flowerVariation(attempt,seed+3);t.tone=1+.06f*flowerVariation(attempt,seed+4);
        t.relative=glm::translate(glm::mat4(1),t.position)*glm::rotate(glm::mat4(1),t.yaw,{0,1,0})*glm::scale(glm::mat4(1),glm::vec3(t.scale))*glm::translate(glm::mat4(1),{0,-base,0});
        t.model=t.relative*mainModel;trees.push_back(t);
    }
    if(trees.size()!=count)throw std::runtime_error("Insufficient valid forest sites");
    return trees;
}
FlowerAnimation forestBloom(const FlowerAnimation& main,unsigned treeId) {
    if(treeId>9)throw std::invalid_argument("Forest tree ID");
    if(treeId==0)return main;
    FlowerAnimation result;
    if(main.state()==FlowerAnimation::State::Idle)return result;
    double delay=.18*treeId;
    double time=std::max(0.0,(main.time()-delay)*main.duration()/(main.duration()-delay));
    if(main.time()<delay)return result;
    result.start();
    // Pure bounded sampling; no new timeline or global IDs in FlowerAnimation.
    while(time>0){double step=std::min(.1,time);result.advance(step);time-=step;}
    if(main.state()==FlowerAnimation::State::Finished)result.advance(.1);
    return result;
}
