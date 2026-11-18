#pragma once
#include "BudAnchor.h"
#include "Mesh.h"
#include <memory>
#include "Shader.h"
#include "BudAnimation.h"

class BudRenderer {
public:
    BudRenderer(const std::vector<BudAnchor>& persistentAnchors, const glm::mat4& treeModel,
                const std::filesystem::path& shaderRoot, std::size_t count);
    void draw(const glm::mat4& view,const glm::mat4& projection, const BudAnimation& animation, const std::array<bool,15>* visibility=nullptr,const glm::mat4& relativeModel=glm::mat4(1)) const;
    BudRenderer(const BudRenderer&) = delete;
    BudRenderer& operator=(const BudRenderer&) = delete;
private:
    struct Instance {
        unsigned id;
        glm::vec3 base,axis;
        float length,radius,tone,rollDegrees;
        glm::mat4 model;
        glm::quat initialRotation{1,0,0,0}, finalRotation{1,0,0,0};
    };
    static Instance place(const BudAnchor& anchor,const glm::mat4& treeModel);
    Shader shader_;
    std::unique_ptr<Mesh> mesh_;
    std::vector<Instance> instances_;
};
