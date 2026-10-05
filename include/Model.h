#pragma once
#include "Mesh.h"
#include <filesystem>
#include <memory>

class Model {
public:
    explicit Model(const std::filesystem::path& path);
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
    void draw() const;
    glm::vec3 boundsMin() const { return min_; }
    glm::vec3 boundsMax() const { return max_; }
    glm::vec3 size() const { return max_ - min_; }
private:
    std::vector<std::unique_ptr<Mesh>> meshes_;
    glm::vec3 min_{0}, max_{0};
};
