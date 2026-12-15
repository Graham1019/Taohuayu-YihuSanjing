#pragma once
#include "FlowerPlacement.h"
#include "FlowerAnimation.h"
#include "ModelGeometry.h"
struct TwigSection {
    glm::vec3 center,tangent,x,z;
    float radius;
};
constexpr unsigned TWIG_RINGS=8,TWIG_SIDES=8;
glm::vec3 twigPoint(const std::array<glm::vec3,4>& controls,float t);
glm::vec3 twigDerivative(const std::array<glm::vec3,4>& controls,float t);
std::array<TwigSection,TWIG_RINGS> sampleTwig(const std::array<glm::vec3,4>& controls,float endRadius);
struct ClusterFlower {
    unsigned treeId=0, parentAnchorId=0, clusterIndex=0;
    FlowerInstance flower;
    glm::vec3 root, bend, tip;
    std::array<glm::vec3,4> controls;
    std::array<TwigSection,TWIG_RINGS> sections;
    double delay=0;
};
struct BlossomCluster {
    std::vector<ClusterFlower> flowers;
    CpuMesh branches;
};
BlossomCluster generateBlossomClusters(const std::vector<BudAnchor>& anchors,const glm::mat4& tree,unsigned seed=29);
float clusterProgress(const ClusterFlower& flower,const FlowerAnimation& animation,unsigned petal=5);
