#include "RenderCounters.h"
#include "SphereMesh.h"
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
struct SphereVertex {
    glm::vec3 position;
    glm::vec2 texCoord;
};
// 限制配置规模，避免计数溢出及意外生成过大的课程演示网格。
constexpr unsigned int MAX_SEGMENTS = 1024;
}

SphereMesh::SphereMesh(float radius, unsigned int longitudeSegments, unsigned int latitudeSegments)
{
    if (!std::isfinite(radius) || radius <= 0 || longitudeSegments < 3 || latitudeSegments < 2
        || longitudeSegments > MAX_SEGMENTS || latitudeSegments > MAX_SEGMENTS)
        throw std::invalid_argument("Invalid SphereMesh radius or segment counts");

    std::vector<SphereVertex> vertices;
    std::vector<GLuint> indices;
    const unsigned int stride = longitudeSegments + 1;
    vertices.reserve(stride * (latitudeSegments + 1));
    indices.reserve(6 * longitudeSegments * latitudeSegments);
    for (unsigned int y = 0; y <= latitudeSegments; ++y) {
        const float v = static_cast<float>(y) / latitudeSegments;
        const float phi = v * glm::pi<float>();
        for (unsigned int x = 0; x <= longitudeSegments; ++x) {
            const float u = static_cast<float>(x) / longitudeSegments;
            // 接缝末列复用 theta=0 的位置，但保留 u=1，避免浮点缝隙。
            const float theta = x == longitudeSegments ? 0.0f : u * glm::two_pi<float>();
            glm::vec3 position(radius * std::sin(phi) * std::cos(theta),
                               radius * std::cos(phi), radius * std::sin(phi) * std::sin(theta));
            // 极点使用精确坐标，避免 sin(pi) 的浮点误差留下小环。
            if (y == 0) position = {0.0f, radius, 0.0f};
            if (y == latitudeSegments) position = {0.0f, -radius, 0.0f};
            vertices.push_back({position, {u, v}});
        }
    }
    for (unsigned int y = 0; y < latitudeSegments; ++y) {
        for (unsigned int x = 0; x < longitudeSegments; ++x) {
            const GLuint a = y * stride + x;
            const GLuint b = a + stride;
            // 此参数化下，该顺序朝向球内；从球心观察是逆时针。
            indices.insert(indices.end(), {a, b, b + 1, a, b + 1, a + 1});
        }
    }
    // 上传前核验真实索引和非退化三角形朝向；极点每格有一个零面积三角形。
    std::size_t degenerateCount = 0;
    for (std::size_t i = 0; i < indices.size(); i += 3) {
        for (std::size_t j = 0; j < 3; ++j)
            if (indices[i + j] >= vertices.size())
                throw std::runtime_error("SphereMesh index out of range");
        const auto& a = vertices[indices[i]].position;
        const auto& b = vertices[indices[i + 1]].position;
        const auto& c = vertices[indices[i + 2]].position;
        // 重合极点先按位置识别，不用浮点叉积是否恰为零来判断退化。
        if (a == b || b == c || a == c) {
            ++degenerateCount;
            continue;
        }
        const auto normal = glm::cross(b - a, c - a);
        if (glm::dot(normal, a + b + c) >= 0.0f)
            throw std::runtime_error("SphereMesh triangle is not inward-facing");
    }
    indexCount_ = static_cast<GLsizei>(indices.size());
    std::cout << "SphereMesh: radius=" << radius << ", longitude=" << longitudeSegments
              << ", latitude=" << latitudeSegments << ", vertices=" << vertices.size()
              << ", indices=" << indexCount_ << ", triangles=" << indices.size() / 3
              << ", pole degenerates=" << degenerateCount << std::endl;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(SphereVertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SphereVertex),
                          reinterpret_cast<void*>(offsetof(SphereVertex, position)));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SphereVertex),
                          reinterpret_cast<void*>(offsetof(SphereVertex, texCoord)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

SphereMesh::~SphereMesh()
{
    glDeleteVertexArrays(1, &vao_);
    glDeleteBuffers(1, &vbo_);
    glDeleteBuffers(1, &ebo_);
}

void SphereMesh::draw() const
{
    glBindVertexArray(vao_);
    RenderCounters::submit(indexCount_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
