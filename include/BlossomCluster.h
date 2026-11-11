#pragma once
#include "FlowerPlacement.h"
#include "FlowerAnimation.h"
#include "ModelGeometry.h"
struct ClusterFlower {
    unsigned treeId=0, parentAnchorId=0, clusterIndex=0;
    FlowerInstance flower;
    glm::vec3 root, bend, tip;
    double delay=0;
};
struct BlossomCluster {
    std::vector<ClusterFlower> flowers;
    CpuMesh branches;
};
BlossomCluster generateBlossomClusters(const std::vector<BudAnchor>& anchors,const glm::mat4& tree,unsigned seed=29);
float clusterProgress(const ClusterFlower& flower,const FlowerAnimation& animation,unsigned petal=5);
