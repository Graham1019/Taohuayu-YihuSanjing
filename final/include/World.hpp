#pragma once
#include "Grove.hpp"
#include "HeightField.h"
#include <array>
#include "Scene.hpp"

namespace grove {
constexpr unsigned forestSeed = 20261214;
constexpr unsigned prototypes = 6;
constexpr unsigned defaultCount = 24;
constexpr unsigned maxCount = 2560;
constexpr glm::vec2 gate{-2.05f, 4.15f};
float pathX(float z);
float trail(glm::vec2 xz);
glm::vec3 normalAt(const HeightField&, glm::vec2 xz);
glm::quat rotationOf(const Inst&);
glm::vec4 packed(glm::quat q);
Inst instance(glm::vec3 at={}, float size=1, glm::quat q={1,0,0,0});

struct Tree {
    Inst pose;
    glm::vec3 center{};
    float radius = 0;
    unsigned model=0, first=0, count=0, leafFirst=0, leafCount=0;
};
struct Layout {
    std::vector<Tree> trees;
    std::vector<Inst> flowers, leaves;
    Inst stone;
    glm::vec3 low{1e6f}, high{-1e6f};
    float lastBloom=0;
};
struct Garden {
    std::array<TreeModel,prototypes> shapes;
    HeightField field;
    std::unique_ptr<Scene> island;
    Layout layout;
    Mesh soil;
    std::vector<Inst> grass, rocks, litter, pines, hedges, herbs;
    std::size_t macro=0, leaf=0;
    struct NoGrove {};
    explicit Garden(NoGrove):field([]{ TerrainConfig config;config.subdivisions=8;return config; }()){}
    explicit Garden(unsigned count=defaultCount,const Mesh* stele=nullptr);
    void plant(unsigned count,const Mesh* stele=nullptr);
    Garden(Garden&&)=delete; // Scene holds a reference to this field.
};
Mesh makeTuft(int lod);
Mesh makeRock();
Mesh makePine();
Mesh makeHedge();
Mesh makeHerbs();
}
