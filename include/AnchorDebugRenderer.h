#pragma once
#include "BudAnchor.h"
#include "Shader.h"

class AnchorDebugRenderer {
public:
    explicit AnchorDebugRenderer(const std::filesystem::path& shaderRoot);
    ~AnchorDebugRenderer();
    AnchorDebugRenderer(const AnchorDebugRenderer&) = delete;
    AnchorDebugRenderer& operator=(const AnchorDebugRenderer&) = delete;
    void update(const std::vector<BudAnchor>& anchors, std::size_t selected,
                const glm::mat4& treeModel, float treeHeight);
    void draw(const glm::mat4& view, const glm::mat4& projection) const;
    static constexpr std::size_t MAX_ANCHORS = 64;
private:
    Shader shader_;
    GLuint vao_=0, vbo_=0;
    GLsizei count_=0;
};
