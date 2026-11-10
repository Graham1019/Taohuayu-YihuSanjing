#pragma once
#include "FlowerPlacement.h"
#include "Mesh.h"
#include "Shader.h"
#include <memory>
class FlowerRenderer {
public:
    explicit FlowerRenderer(const std::filesystem::path& shaders);
    void draw(const std::vector<BudAnchor>& anchors,const glm::mat4& treeModel,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light) const;
private:
    Shader shader_;
    std::unique_ptr<Mesh> petal_,support_,filaments_,anthers_,leaf_;
};
