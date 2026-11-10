#pragma once
#include "FlowerPlacement.h"
#include "Mesh.h"
#include "FlowerAnimation.h"
#include "Shader.h"
#include <memory>
class FlowerRenderer {
public:
    explicit FlowerRenderer(const std::filesystem::path& shaders);
    const std::vector<FlowerInstance>& instances() const { return instances_; }
    void updatePlacement(const std::vector<BudAnchor>& anchors,const glm::mat4& treeModel);
    void draw(const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation=nullptr) const;
private:
    std::vector<FlowerInstance> instances_;
    Shader shader_;
    std::unique_ptr<Mesh> petal_,support_,filaments_,anthers_,leaf_;
};
