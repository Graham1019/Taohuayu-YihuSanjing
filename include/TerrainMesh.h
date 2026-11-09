#pragma once
#include "HeightField.h"
#include <glm/glm.hpp>
struct TerrainVertex { glm::vec3 position, normal; glm::vec2 texCoord; };
struct TerrainMesh {
    std::vector<TerrainVertex> vertices;
    std::vector<std::uint32_t> indices;
    explicit TerrainMesh(const HeightField& field);
    void validate() const;
    // Double-sided closest forward intersection; direction need not be normalized.
    std::optional<glm::vec3> rayHit(glm::vec3 origin, glm::vec3 direction) const;
};
