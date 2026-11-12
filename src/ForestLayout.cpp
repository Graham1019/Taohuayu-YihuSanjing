#include "ForestLayout.h"
#include "FlowerGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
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

void orientForest(std::vector<TreeInstance>& trees,const glm::mat4& mainModel,const std::vector<glm::vec3>& crown) {
    if(crown.empty())throw std::invalid_argument("Empty crown");
    const auto right=glm::normalize(glm::vec3(1,0,-.38f));
    for(auto& t:trees)if(t.id){
        float best=-1,chosen=t.yaw;
        for(unsigned i=0;i<24;++i){
            float yaw=glm::radians(15.f*i)+.10f*flowerVariation(t.id,91);
            auto r=glm::rotate(glm::mat4(1),yaw,{0,1,0});float lo=1e9f,hi=-1e9f;
            for(auto p:crown){float x=glm::dot(right,glm::vec3(r*mainModel*glm::vec4(p,1)));lo=std::min(lo,x);hi=std::max(hi,x);}
            float score=(hi-lo)*(1+.035f*flowerVariation(t.id*24+i,93));
            if(score>best){best=score;chosen=yaw;}
        }
        // Replace only yaw, preserving position, scale and ground offset.
        t.relative=glm::translate(glm::mat4(1),t.position)*glm::rotate(glm::mat4(1),chosen-t.yaw,{0,1,0})*glm::translate(glm::mat4(1),-t.position)*t.relative;
        t.yaw=chosen;t.model=t.relative*mainModel;
    }
}
ForestView frameForest(const std::vector<TreeInstance>& trees,const glm::vec3& low,const glm::vec3& high,float aspect,bool hero){
    if(trees.empty()||!std::isfinite(aspect)||aspect<=0)throw std::invalid_argument("Forest framing");
    auto selected=trees;
    if(hero){std::stable_sort(selected.begin(),selected.end(),[](const auto& a,const auto& b){return glm::length(a.position)<glm::length(b.position);});if(selected.size()>3)selected.resize(3);}
    std::vector<glm::vec3> corners;glm::vec3 minimum(1e9f),maximum(-1e9f);
    for(const auto& t:selected)for(unsigned k=0;k<8;++k){
        auto p=glm::vec3(t.model*glm::vec4(k&1?high.x:low.x,k&2?high.y:low.y,k&4?high.z:low.z,1));
        // Include auxiliary twigs extending beyond original model bounds.
        minimum=glm::min(minimum,p-glm::vec3(1));maximum=glm::max(maximum,p+glm::vec3(1));corners.push_back(p);
    }
    auto target=(minimum+maximum)*.5f;
    auto backward=glm::normalize(glm::vec3(.38f,.16f,1));auto right=glm::normalize(glm::cross(glm::vec3(0,1,0),backward));auto up=glm::cross(backward,right);
    float distance=0,tanY=std::tan(glm::radians(22.5f));
    for(auto p:corners){auto q=p-target;float depth=glm::dot(q,backward);distance=std::max(distance,depth+std::max((std::abs(glm::dot(q,right))+1.2f)/(tanY*aspect),(std::abs(glm::dot(q,up))+1.2f)/tanY));}
    return {target+backward*(distance*1.04f),target};
}
