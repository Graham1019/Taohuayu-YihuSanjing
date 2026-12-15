#pragma once
#include "ModelGeometry.h"
#include <array>
#include <cstdint>
struct FlowerGeometry {
    CpuMesh petal, support, filaments, anthers;
    std::vector<glm::vec3> filamentTips;
};
float flowerVariation(unsigned id, unsigned salt);
void finishFlowerMesh(CpuMesh& mesh);
FlowerGeometry generateFlowerGeometry(unsigned seed=17, unsigned stamens=24, unsigned resolution=32);
