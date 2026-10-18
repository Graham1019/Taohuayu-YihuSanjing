#pragma once
#include "ModelGeometry.h"
#include "Picking.h"
#include <optional>
#include <string>

struct BudAnchor {
    unsigned id = 0;
    std::size_t meshIndex = 0, triangleIndex = 0;
    glm::vec3 barycentric{1,0,0};
    glm::vec3 directionHint{0,1,0};
    // 三角形引用、重心坐标和 hint 是权威值；以下字段只由 evaluate 求值。
    glm::vec3 localPosition{0}, surfaceNormal{0}, branchDirection{0};
};
namespace BudAnchors {
BudAnchor evaluate(const std::vector<CpuMesh>& meshes, BudAnchor anchor);
std::optional<BudAnchor> raycast(const std::vector<CpuMesh>& meshes,
                                const Picking::Ray& worldRay, const glm::mat4& treeModel);
void rotateDirection(BudAnchor& anchor, float degrees);
std::string geometrySignature(const std::vector<CpuMesh>& meshes);
std::vector<BudAnchor> load(const std::filesystem::path& path, const std::vector<CpuMesh>& meshes);
void save(const std::filesystem::path& path, const std::vector<CpuMesh>& meshes,
          const std::vector<BudAnchor>& anchors);
void print(const BudAnchor& anchor);
}
