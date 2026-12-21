#pragma once
#include "Grove.hpp"
#include <string>
#include <array>
#include <utility>
namespace wl {
using grove::Mesh;
using grove::Vertex;
using glm::vec2;
using glm::vec3;
using glm::vec4;
constexpr vec2 templeEast{.992f,-.126f};
constexpr float strikerHeight=11.92f, suspension=15.043f;
constexpr float beamPart=-18.f, ropePart=-19.f;
enum Kind { Earth=0, Grass, Cliff, Paving, Stone, Timber, Lacquer, Tile, Wall, Bronze, Gold, Window, Lantern, Ceramic, Wood, Moss, Pot, Fish, Bird, Hull, Glass, Inscription, Drifter, Tabby, Heron, Observer, Snowdrift, Coach, Glazing, Foliage=32 };
// p,n,uv,color (sRGB albedo),kind,part. Two sided geometry; per vertex ambient occlusion can tint color.
// Static batches are authored directly in world space. All LODs share a pivot and footprint.
// Base distance is horizontal metres to the padded box. 'far' can be 1e6.
struct Batch {
    Mesh mesh;
    float near=0, far=1e6f;
    bool casts=true; // shadow map
    std::vector<unsigned char> lamplight{};
    float feature=0; // metres, screen-space promotion for additive details only
    const char* label=nullptr; // static diagnostic label, never an asset identifier
    bool courtReceiver=false; // first-bounce transfer for the Quyuan court
};
struct Instance {
    vec4 posScale{0,0,0,1};
    vec4 rotation{0,0,0,1}; // quaternion xyzw
    vec4 info{0}; // per-instance data
};
struct Group {
    std::vector<Batch> levels;
    std::vector<Instance> instances;
    vec3 center{};
    float radius=1; // prototype sphere in local space. LOD based on world distance to surface.
    float lensReach=0; // opt-in metre cap for small plants/rocks resolved beyond the ordinary last ring
    bool shelter=false; // opaque fixed solids also belong to the precipitation depth map
    bool projected=false; // replacement cuts at 1080p in prototype metres, from centre
    float contactRadius=0; // small moving foliage receivers, in unscaled local metres
    float lodBlend=0; // fractional half width for a single opt-in crown
    vec4 overhang{0}; // local sphere of hand-built tips, radius 0 disables it
    // Only a split, shedding grove needs to remember its old windfall sequence.
    std::vector<unsigned> driftKeys{};
    unsigned driftKey(unsigned group,unsigned index)const{
        return driftKeys.empty()?index*29173u+group*55817u:driftKeys.at(index);
    }
};
// Convex rectangular floor, possibly sloping along axis u. v=(-u.y,u.x).
struct Deck {
    vec2 center{}, u{1,0}, halfSize{1,1};
    float y=1, slope=0; // y at center, y += dot(p-center,u)*slope
};
struct WallSegment {
    vec2 a{},b{};
    float radius=.1f, bottom=-2, top=8; // use a=b for trunk, pillar
};
struct Canopy {
    vec2 center{}, u{1,0}, halfSize{1,1};
    float height=4; // average roof height
};
struct View {
    std::string id;
    vec3 eye{}, target{};
    float fov=43; // vertical degrees
};
// A few existing trees around the inlet share their original draw batch.
// Resolve the lens independently at these particular planted positions.
struct CrownRange {
    size_t group;
    unsigned instance;
    std::array<float,4> limits;
    float width;
    const char* label;
};
struct Model {
    std::filesystem::path studioRoot;
    std::vector<Batch> batches;
    std::vector<Group> groups;
    std::vector<CrownRange> crownRanges;
    std::array<size_t,4> planterGroup{}; // 1-based prototype slots, allocated only at Huagang
    std::vector<Deck> decks;
    std::vector<WallSegment> walls;
    // xz, trunk radius, signed crown radius (negative for evergreen).
    // Only used for diffuse ground occlusion, never for collision or picks.
    std::vector<vec4> roots;
    // Position and radiant area of clustered lantern geometry. Used for
    // subpixel lamp footprints only. Never inserted into the pick mask.
    std::vector<vec4> lampCentres;
    // Point and mounting height for the small, open-air street lamps.
    std::vector<vec4> pathLights;
    std::vector<Canopy> roofs;
    std::vector<View> views;
    void add(Mesh&& mesh,float near=0,float far=1.e6f,bool casts=true,float feature=0,const char* label=nullptr){
        if(!mesh.indices.empty())batches.push_back({std::move(mesh),near,far,casts,{},feature,label});
    }
};
constexpr int swatchSide=512,finishCount=8,fishPatterns=9,bayCount=8;
constexpr int porchCount=13;
constexpr int swatchCount=finishCount+fishPatterns+bayCount+porchCount;
std::vector<unsigned char> loadSwatches(const std::filesystem::path& root);
constexpr int spraySide=512,sprayLayers=16,sprayMips=6,cortexSide=1024,cortexLayers=5;
constexpr size_t shootBytes(){
    size_t total=cortexSide*cortexSide*cortexLayers*4;
    for(int i=0;i<sprayMips;i++)total+=(spraySide>>i)*(spraySide>>i)*sprayLayers*4;
    return total;
}
std::vector<unsigned char> loadShoots(const std::filesystem::path& root);
Mesh loadStudioMesh(const Model&,const std::string& id);
void appendStudio(const Model&,Mesh&,const std::string& id,vec3 origin,vec2 eastAxis={1,0});
void geography(Model&,const std::filesystem::path& assetDir);
void loadDaylight(Model&,bool complete=false);
void architecture(Model&);
void villaArchitecture(Model&);
void assembleStageEquipment(Model&);
void shoreLamps(Model&);
void lamplight(Model&);
void flora(Model&);
void carpPot(Model&,vec2 feet,float y,float scale,float heading,int variant);
}
