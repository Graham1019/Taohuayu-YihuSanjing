#include "Ground.h"
#include <cstddef>

namespace {
constexpr float HALF_SIZE = 10.0f;
constexpr float UV_REPEAT = 10.0f;
struct Vertex {
    float position[3];
    float normal[3];
    float texCoord[2];
};
constexpr GLuint INDICES[] = {0, 1, 2, 0, 2, 3};
constexpr GLsizei INDEX_COUNT = sizeof(INDICES) / sizeof(INDICES[0]);
}

Ground::Ground()
{
    // 从 +Y 方向观察为逆时针；法线朝上，UV 为未来重复纹理预留。
    const Vertex vertices[] = {
        {{-HALF_SIZE, 0, -HALF_SIZE}, {0, 1, 0}, {0, 0}},
        {{-HALF_SIZE, 0,  HALF_SIZE}, {0, 1, 0}, {0, UV_REPEAT}},
        {{ HALF_SIZE, 0,  HALF_SIZE}, {0, 1, 0}, {UV_REPEAT, UV_REPEAT}},
        {{ HALF_SIZE, 0, -HALF_SIZE}, {0, 1, 0}, {UV_REPEAT, 0}}
    };
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(INDICES), INDICES, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, texCoord)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Ground::~Ground()
{
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &ebo_);
}

void Ground::draw() const
{
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, INDEX_COUNT, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
