#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include <vector>
#include <filesystem>

namespace grove {
// Right handed metres, +Y up. All rotations unit quaternions, uniform scale.
// Mesh coordinates are local. sRGB albedos, decoded in fragment shader.
enum Material { Bark, Stem, Petal, Sepal, Pollen, Filament, Leaf, Stone, Soil, Grass, Pebble, Litter, Conifer, Understory, Herb,
    Masonry, Timber, Tile, Gold, Joinery, Slab, SnowCap, OldWood, Crown, Shrub, Frond, Pad, Lotus, Reed,
    Granite, Gravel, Flake, Fallen, Wildflower, Egret };
struct Vertex {
    glm::vec3 p{}, n{0,1,0};
    glm::vec2 uv{}; // petal / leaf: u=base→tip, v=across [0,1]
    glm::vec3 color{1};
    float kind=Bark;
    float part=-1; // Petal 0..4 (unrotated local +X axis); Stone depth in metres
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    // Optional signed normalized XYZW stream. Absent on the original course meshes.
    std::vector<glm::i8vec4> studioTangents{};
    uint64_t studioKey=0;
    std::vector<glm::u8vec4> studioLight{};
    // Optional diffuse return at four reference solar positions.
    std::vector<glm::u8vec4> studioCourt{};
};
struct Site {
    glm::vec3 p{};             // flower centre at receptacle or leaf base
    glm::quat q{1,0,0,0};     // local +Y faces out, +X extends blade/petal zero
    float scale=1, delay=0, duration=1.8f, seed=0; // seconds relative to tree, seed in [0,1)
};
struct TreeModel {
    Mesh wood[3]; // same attachment points. LOD0 close, 1 mid, 2 far
    std::vector<Site> flowers, leaves; // index is permanent local ID
};
TreeModel growTree(std::uint32_t seed);
Mesh makeFlower(int lod); // lod 0/1/2; petals in common +X basis, part selects angle
Mesh makePetal(int lod,int part=0); // identical to flower petal 0..4 in the common +X basis
Mesh makeLeaf(int lod);
Mesh makeStone(const std::filesystem::path& assetDir); // local front +Z, centred footprint
// GPU attributes 0..4 p,n,uv,color,vec2(kind,part); 5..8 Inst
struct Inst {
    glm::vec4 posScale{0,0,0,1};
    glm::vec4 rotation{0,0,0,1}; // xyzw
    glm::vec4 bloom{0,1,0,0}; // absolute delay, duration, seed, integer missing mask
    glm::vec4 misc{0,0,0,0};  // ground Y, tree phase, variation, spare
};
} // namespace grove
