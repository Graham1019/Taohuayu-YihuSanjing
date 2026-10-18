#pragma once
#include <glm/glm.hpp>
#include <filesystem>
#include <vector>

// CPU 几何不依赖 GL 类型；unsigned int 与现有 GLuint 完全同型（Mesh.cpp 静态断言）。
struct ModelVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};
struct CpuMesh {
    std::vector<ModelVertex> vertices;
    std::vector<unsigned int> indices;
};
struct ModelGeometry {
    std::vector<CpuMesh> meshes;
    glm::vec3 min{0}, max{0};
};
// GUI 与无上下文诊断共用同一导入、顺序、验证及局部坐标。
ModelGeometry loadModelGeometry(const std::filesystem::path& path);
void validateTriangleMesh(const std::vector<ModelVertex>& vertices,
                          const std::vector<unsigned int>& indices);
