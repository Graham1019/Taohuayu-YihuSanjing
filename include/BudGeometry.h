#pragma once
#include "Mesh.h"

struct BudGeometry {
    std::vector<ModelVertex> vertices;
    std::vector<GLuint> indices;
};
// 基部 (0,0,0)，纵轴 +Y，顶端 y=1；无 GPU 调用。
BudGeometry generateBudGeometry(unsigned radialSegments=16, unsigned longitudinalSegments=20,
                                float curvature=0.18f);
