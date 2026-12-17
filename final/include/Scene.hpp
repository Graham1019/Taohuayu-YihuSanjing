#pragma once
#include "Grove.hpp"
#include "HeightField.h"
#include <array>
#include <memory>

namespace grove {
struct Garden;
inline constexpr glm::vec2 hall{0,-4.3f}, outward{.6f,.8f}, across{.8f,-.6f};
inline constexpr glm::vec2 elder{-3.28f,-4.56f};
inline constexpr glm::vec2 marker{-6.64f,1.14f};
inline constexpr glm::vec2 landing{-.45f,7.4f};
inline constexpr float deck=4.65f;
constexpr int plantKinds=11;
float islandHeight(float x, float z);
float pathWeight(glm::vec2 p);
struct Scene {
    // Immutable height field plus the actual triangle surfaces in a sparse horizontal grid.
    explicit Scene(const HeightField& terrain);
    ~Scene();
    Scene(const Scene&)=delete;
    Scene& operator=(const Scene&)=delete;
    void build(Garden&,const Mesh* stele);
    float surface(float x,float z,float belowY=1.e5f) const;
    float orbitFloor(glm::vec2 p)const;
    float walkHeight(glm::vec2 p) const;
    bool passable(glm::vec2 p) const;
    glm::vec2 walk(glm::vec2 start,glm::vec2 delta) const;
    glm::vec3 closestWater(glm::vec3 eye) const;
    bool lineOfSight(glm::vec3 a,glm::vec3 b) const;
    Mesh pavilion, granite, pot;
    std::array<std::vector<Inst>,plantKinds> plants;
    std::vector<Inst> autumnFloor;
    std::vector<glm::vec3> obstacles; // horizontal x,z, radius
    std::vector<glm::vec2> shore;
    const HeightField& field;
private:
    struct Grid;
    std::unique_ptr<Grid> grid;
};
}
