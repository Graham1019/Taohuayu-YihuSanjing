#include "Flora.hpp"
#include "WillowLane.hpp"
#include "architecture/JuniperTrail.hpp"
#include "geo/Geo.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>
#include <unordered_map>

namespace wl {
namespace {
using namespace glm;

constexpr float pi = 3.14159265358979323846f;
constexpr float tau = 2.f*pi;
constexpr float phyllo = 2.39996322973f;
constexpr vec3 Y{0,1,0};
struct Seed {
    uint32_t s;
    explicit Seed(uint32_t seed):s(seed?seed:1u) {}
    uint32_t next() {
        s ^= s<<13; s ^= s>>17; s ^= s<<5;
        return s;
    }
    float operator()(float a=0,float b=1) {
        return a+(b-a)*float(next()>>8)*(1.f/16777216.f);
    }
    int index(int choices) {return int(next()%unsigned(choices));}
};

vec2 spin(float a) {return {std::cos(a),std::sin(a)};}
vec2 perp(vec2 d) {return {-d.y,d.x};}
vec3 direction(float a) {return {std::cos(a),0,std::sin(a)};}
vec3 lift(vec2 d,float h=0) {return {d.x,h,d.y};}
vec2 flat(vec3 d) {return {d.x,d.z};}
vec3 unit(vec3 d,vec3 fallback=Y) {
    return dot(d,d)<1.e-12f ? fallback : normalize(d);
}
vec2 unit(vec2 d,vec2 fallback={1,0}) {
    return dot(d,d)<1.e-12f ? fallback : normalize(d);
}

#include "LeafAtlas.inl"
#include "Shapes.inl"
#include "Trees.inl"
#include "Pond.inl"
#include "Groundcover.inl"
#include "Planting.inl"
#include "Avenue.inl"
#include "IslandSedges.inl"
#include "QuyuanDawn.inl"

} // namespace

std::vector<unsigned char> leafAtlas() {
    return Illustrator{}.generate();
}

void flora(Model& model) {
    const auto first=model.groups.size();
    Garden garden{model};
    garden.sow();
    avenue::train(model,first);
    // Existing groups own flower and leaf sources by index. Append the
    // new lotus cultivars after those groups have their permanent slots.
    garden.lotusCrowns();
    garden.transplantRoses();
    islandSedges(model);
    garden.yueBough();
    garden.windfall();
    northLanding(model);
    // Western arm of Red Fish Pond. A composed view inspired by the
    // photographic series, without asserting a surveyed camera location.
    model.views.push_back({"huagang-maple",{-927.91f,2.39f,1368.69f},
                           {-963.7f,2.58f,1354.22f},56.f});
}

} // namespace wl
