#pragma once
#include "AnchorDebugRenderer.h"
#include "Model.h"

class AnchorAuthoring {
public:
    AnchorAuthoring(const Model& tree, const glm::mat4& treeModel, float height,
                    const std::filesystem::path& assetRoot, const std::vector<BudAnchor>& initialAnchors);
    void pick(const Picking::Ray& ray);
    void key(int key);
    void draw(const glm::mat4& view,const glm::mat4& projection) const;
private:
    void refresh();
    const Model& tree_;
    const glm::mat4& treeModel_;
    float height_;
    std::filesystem::path exportPath_;
    std::vector<BudAnchor> anchors_;
    std::size_t selected_=0;
    unsigned nextId_=1;
    AnchorDebugRenderer renderer_;
};
