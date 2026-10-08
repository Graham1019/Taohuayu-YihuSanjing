#include "Model.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>
#include <cmath>
#include <limits>
#include <iostream>
#include <stdexcept>

namespace {
bool finite(glm::vec3 v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
void printVector(glm::vec3 v)
{
    std::cout << '(' << v.x << ", " << v.y << ", " << v.z << ')';
}
}
Model::Model(const std::filesystem::path& path)
{
    const auto pathText = path.string();
    auto fail = [&](const std::string& reason) {
        throw std::runtime_error("Tree model loading failed: " + pathText + ": " + reason);
    };
    if (!std::filesystem::exists(path)) fail("Tree model not found");
    Assimp::Importer importer;
    // 静态树：烘焙节点变换，所有网格和以后手工 anchors 共享同一局部空间。
    constexpr unsigned flags = aiProcess_Triangulate | aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices | aiProcess_ImproveCacheLocality |
        aiProcess_SortByPType | aiProcess_PreTransformVertices;
    const aiScene* scene = importer.ReadFile(pathText, flags);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode || !scene->HasMeshes())
        fail(importer.GetErrorString());
    min_ = glm::vec3(std::numeric_limits<float>::max());
    max_ = glm::vec3(std::numeric_limits<float>::lowest());
    std::size_t vertexCount = 0, indexCount = 0;
    for (unsigned m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh& mesh = *scene->mMeshes[m];
        if (mesh.mPrimitiveTypes != aiPrimitiveType_TRIANGLE) {
            std::cout << "Skipping unsupported primitive mesh: " << m << std::endl;
            continue;
        }
        if (!mesh.HasPositions() || !mesh.HasNormals() || !mesh.HasFaces()) fail("Empty mesh or missing normals");
        std::vector<ModelVertex> vertices;
        vertices.reserve(mesh.mNumVertices);
        for (unsigned i = 0; i < mesh.mNumVertices; ++i) {
            const auto& p = mesh.mVertices[i];
            const auto& n = mesh.mNormals[i];
            ModelVertex vertex{{p.x,p.y,p.z}, {n.x,n.y,n.z}, {0,0}};
            if (!finite(vertex.position) || !finite(vertex.normal) || glm::length(vertex.normal) < 1e-6f)
                fail("Non-finite vertex or invalid normal");
            if (mesh.HasTextureCoords(0)) {
                const auto& uv = mesh.mTextureCoords[0][i];
                if (!std::isfinite(uv.x) || !std::isfinite(uv.y)) fail("Invalid UV");
                vertex.texCoord = {uv.x, uv.y};
            }
            // 分量最小/最大构成包含全部导入顶点的 AABB。
            min_ = glm::min(min_, vertex.position);
            max_ = glm::max(max_, vertex.position);
            vertices.push_back(vertex);
        }
        std::vector<GLuint> indices;
        for (unsigned f = 0; f < mesh.mNumFaces; ++f) {
            const auto& face = mesh.mFaces[f];
            if (face.mNumIndices != 3) fail("Non-triangle face after triangulation");
            for (unsigned i = 0; i < 3; ++i) {
                if (face.mIndices[i] >= mesh.mNumVertices) fail("Index out of bounds");
                indices.push_back(face.mIndices[i]);
            }
        }
        vertexCount += vertices.size();
        indexCount += indices.size();
        meshes_.push_back(std::make_unique<Mesh>(vertices, indices));
        // 唯一保留的 CPU 副本；上传后移动所有权，不再复制或从 GPU 读回。
        cpuMeshes_.push_back({std::move(vertices), std::move(indices)});
    }
    const auto dimensions = size();
    if (meshes_.empty() || !finite(dimensions) || dimensions.x <= 1e-6f ||
        dimensions.y <= 1e-6f || dimensions.z <= 1e-6f) fail("Empty or degenerate model bounds");
    std::cout << "Tree model loaded: path=" << pathText << ", Assimp meshes=" << scene->mNumMeshes
              << ", rendered meshes=" << meshes_.size() << ", materials=" << scene->mNumMaterials
              << ", vertices=" << vertexCount << ", indices=" << indexCount
              << ", triangles=" << indexCount/3 << std::endl;
    std::cout << "Bounds min="; printVector(min_); std::cout << ", max="; printVector(max_);
    std::cout << ", size="; printVector(dimensions); std::cout << std::endl;
    for (unsigned i = 0; i < scene->mNumMaterials; ++i) {
        const auto& material = *scene->mMaterials[i];
        aiColor4D color;
        std::cout << "Material " << i << ": diffuse=" << (material.Get(AI_MATKEY_COLOR_DIFFUSE,color)==AI_SUCCESS)
                  << ", baseColor=" << (material.Get(AI_MATKEY_BASE_COLOR,color)==AI_SUCCESS) << std::endl;
        for (int type = aiTextureType_DIFFUSE; type <= AI_TEXTURE_TYPE_MAX; ++type) {
            const auto textureType = static_cast<aiTextureType>(type);
            for (unsigned t = 0; t < material.GetTextureCount(textureType); ++t) {
                aiString reference;
                if (material.GetTexture(textureType,t,&reference)==AI_SUCCESS)
                    std::cout << "Material texture: type=" << type << ", reference=" << reference.C_Str()
                              << ", embedded=" << (scene->GetEmbeddedTexture(reference.C_Str())!=nullptr) << std::endl;
            }
        }
    }
}
void Model::draw() const
{
    for (const auto& mesh : meshes_) mesh->draw();
}
