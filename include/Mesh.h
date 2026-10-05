#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

struct ModelVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};
class Mesh {
public:
    Mesh(const std::vector<ModelVertex>& vertices, const std::vector<GLuint>& indices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    void draw() const;
private:
    GLuint vao_ = 0, vbo_ = 0, ebo_ = 0;
    GLsizei indexCount_ = 0;
};
