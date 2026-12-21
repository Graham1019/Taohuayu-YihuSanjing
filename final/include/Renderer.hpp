#pragma once
#include "Controls.hpp"
#include "Portal.hpp"
#include <memory>
namespace wl { struct World; }
namespace grove {
struct Frame {
    int width=1920, height=1080;
    CameraPose camera;
    float seconds=0, bloom=-1;
    bool pigment=true, transmission=true;
    glm::vec3 sun{}, hand{};
    glm::vec4 season{1,0,0,0};
    float focus=0, aperture=0, exposure=1;
    bool mist=true;
    int inspection=0;
    Place place=Place::Islet;
    wl::World* west=nullptr;
    std::uint64_t sceneEpoch=1;
    Pixel pointer{};
    float uiSeconds=0,pixelScale=1;
    glm::vec4 passage{-1,1,.5f,.5f};
    bool hideSelection=false,resetSelection=false,teaPassage=false;
    // A non-zero presentation target belongs to the active photo session.
    // Both rectangles are integer pixels measured from the upper left.
    unsigned deliver=0;
    glm::ivec4 gate{0},printBox{0};
};
struct DrawStats {
    unsigned visible=0, wood[3]{}, flowers[3]{}, leaves[3]{};
    unsigned draws=0, shadows=0, instances=0, foliage[2]{}, flush[3]{};
    std::uint64_t triangles=0, shadowTriangles=0, uploaded=0;
};
struct Work : DrawStats {
    DrawStats reflected{}, mainPass{};
    unsigned flightBytes=0, waterFaces=0, flakes=0, drift=0, fallen=0;
    unsigned eaveDrops=0,vapor=0,rootStamps=0;
    int reflectW=0, reflectH=0, samples=0, shadowSize=0;
    double stages[5]{}; // CPU submission wall time including driver waits, ms
};
class Renderer {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Renderer(const std::filesystem::path& assets,const Garden&,const Mesh&,bool economical,bool cache=true,int samples=4);
    ~Renderer();
    // Stage immutable terrain while its owner is still parked. All GL work
    // stays on the context thread. Activation only selects a prepared set.
    void prepareWorld(const Garden&,Place);
    void primePipelines(const Frame&,const Garden&,const Wind&);
    bool stageWest(wl::World&,unsigned byteBudget);
    void cancelWest();
    void activate(const Garden&,Place);
#ifdef CG_PORTAL_TEST
    void failNextGroveStage();
    void forceDualTest(bool);
    bool dualCoverage() const;
    bool pendingCoverage() const;
    std::vector<glm::u8vec2> identities() const;
#endif
    Pick pick(Pixel)const;
    unsigned selectionMap()const;
    glm::vec4 selectionSample()const; // explicit inspection only
    unsigned residentBlocks()const;
    unsigned meshArrays()const;
    void setQuality(bool economical,int samples);
    Work draw(const Frame&,const Garden&,const Wind&,const unsigned* queries=nullptr);
    int shadowSize()const;
    int samples()const;
    // Resolved depth of the last presented world, before any UI.
    float readDepth(int x,int y,bool* water=nullptr) const;
};
}
