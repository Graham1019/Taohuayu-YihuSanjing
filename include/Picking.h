#pragma once
#include <glm/glm.hpp>
#include <optional>

namespace Picking {
struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};
std::optional<Ray> worldRay(glm::dvec2 cursor, glm::ivec2 windowSize,
                            const glm::mat4& projection, const glm::mat4& view,
                            glm::vec3 cameraPosition);
std::optional<glm::vec3> groundHit(const Ray& ray, float halfSize);
}
