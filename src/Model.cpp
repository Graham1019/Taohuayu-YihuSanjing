#include "Model.h"
#include <utility>

Model::Model(const std::filesystem::path& path)
{
    auto geometry = loadModelGeometry(path);
    min_ = geometry.min;
    max_ = geometry.max;
    cpuMeshes_ = std::move(geometry.meshes);
    for (const auto& mesh : cpuMeshes_)
        meshes_.push_back(std::make_unique<Mesh>(mesh.vertices, mesh.indices));
}
void Model::draw() const
{
    for (const auto& mesh : meshes_) mesh->draw();
}
