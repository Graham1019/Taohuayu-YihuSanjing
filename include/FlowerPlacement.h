#pragma once
#include "BudAnchor.h"
#include <array>
struct PetalPose {
    glm::vec3 pivot{0};
    float azimuth=0, openAngle=0, length=.13f, width=.13f;
};
struct FlowerInstance {
    unsigned id=0, anchorId=0;
    glm::mat4 root{1};
    float tone=1,scale=1;
    std::array<PetalPose,5> petals;
    glm::mat4 leaf{1};
};
glm::mat4 petalTransform(const PetalPose& pose,float openingAngle);
FlowerInstance placeFlower(const BudAnchor& anchor,const glm::mat4& treeModel,unsigned seed=17);
