#pragma once
#include "ForestLayout.h"
#include "FlowerRenderer.h"
#include "Model.h"
#include "BudRenderer.h"
class ForestRenderer {
public:
    explicit ForestRenderer(std::vector<TreeInstance> trees):trees_(std::move(trees)){}
    void draw(const Model& tree,const Shader& shader,const FlowerRenderer& flowers,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation,bool dense,const BudRenderer& buds,const BudAnimation& budAnimation,bool showBuds) const;
    const std::vector<TreeInstance>& trees()const{return trees_;}
private:
    std::vector<TreeInstance> trees_;
};
