#include "ModelGeometry.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/material.h>
#include <cmath>
#include <limits>
#include <cstddef>
#include <utility>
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
ModelGeometry loadModelGeometry(const std::filesystem::path& path)
{
    ModelGeometry result;
    const auto pathText = path.u8string();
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
    result.min = glm::vec3(std::numeric_limits<float>::max());
    result.max = glm::vec3(std::numeric_limits<float>::lowest());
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
            result.min = glm::min(result.min, vertex.position);
            result.max = glm::max(result.max, vertex.position);
            vertices.push_back(vertex);
        }
        std::vector<unsigned int> indices;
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
        validateTriangleMesh(vertices, indices);
        // 移交唯一 CPU 副本；GUI 随后上传，诊断程序直接使用，不从 GPU 读回。
        result.meshes.push_back({std::move(vertices), std::move(indices)});
    }
    const auto dimensions = result.max - result.min;
    if (result.meshes.empty() || !finite(dimensions) || dimensions.x <= 1e-6f ||
        dimensions.y <= 1e-6f || dimensions.z <= 1e-6f) fail("Empty or degenerate model bounds");
    std::cout << "Tree model loaded: path=" << pathText << ", Assimp meshes=" << scene->mNumMeshes
              << ", rendered meshes=" << result.meshes.size() << ", materials=" << scene->mNumMaterials
              << ", vertices=" << vertexCount << ", indices=" << indexCount
              << ", triangles=" << indexCount/3 << std::endl;
    std::cout << "Bounds min="; printVector(result.min); std::cout << ", max="; printVector(result.max);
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
    return result;
}

void validateTriangleMesh(const std::vector<ModelVertex>& vertices, const std::vector<unsigned int>& indices)
{
    if (vertices.empty() || indices.empty() || indices.size() % 3 != 0 ||
        indices.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        vertices.size() > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(ModelVertex) ||
        indices.size() > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(unsigned int))
        throw std::runtime_error("Invalid or oversized triangle mesh");
    for (auto index : indices)
        if (index >= vertices.size()) throw std::runtime_error("Mesh index out of bounds");
}
