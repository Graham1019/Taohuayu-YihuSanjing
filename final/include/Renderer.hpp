#pragma once
#include "Controls.hpp"
#include <memory>
namespace grove {
struct Frame {
    int width=1920, height=1080;
    CameraPose camera;
    float seconds=0, bloom=-1;
    bool pigment=true, transmission=true;
    glm::vec3 sun{}, hand{};
};
struct Work {
    unsigned visible=0, wood[3]{}, flowers[3]{}, leaves[3]{};
    unsigned draws=0, shadows=0;
    std::uint64_t triangles=0, shadowTriangles=0, uploaded=0;
};
class Renderer {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Renderer(const std::filesystem::path& assets,const Garden&,bool economical,bool cache=true);
    ~Renderer();
    void reloadTerrain(const Garden&);
    Work draw(const Frame&,const Garden&,const Wind&);
    int shadowSize()const;
};
}
