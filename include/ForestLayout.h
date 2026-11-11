#pragma once
#include "HeightField.h"
#include "FlowerAnimation.h"
#include <glm/glm.hpp>
#include <vector>
struct TreeInstance {
    unsigned id=0;
    glm::vec3 position{0};
    float scale=1,yaw=0,tone=1,slope=0;
    glm::mat4 relative{1},model{1};
};
std::vector<TreeInstance> generateForest(const HeightField& field,const glm::mat4& mainModel,unsigned seed=43,unsigned count=6);
FlowerAnimation forestBloom(const FlowerAnimation& main,unsigned treeId);
