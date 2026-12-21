#pragma once
#include "Model.hpp"
#include <array>
#include <string_view>
namespace wl {
// West Lake local frame, metres. WGS84 lon/lat reference at (120.145,30.245).
inline glm::vec2 fromWGS(double lon,double lat) {
    return {float((lon-120.145)*96250.),float((30.245-lat)*110850.)};
}
inline glm::dvec2 toWGS(glm::vec2 p) {
    return {120.145+p.x/96250.,30.245-p.y/110850.};
}
// Valid after geography(). Exact rendered terrain (lake floor if submerged),
// without built superstructures, piers or bridges. Water surface y=0.
float ground(glm::vec2 xz);
float bankDistance(glm::vec2 xz); // interpolated signed metres, positive on land; clamps at +/- 80 m
float pathDistance(glm::vec2 xz); // metres to closest path EDGE, negative on paths; clamps at +40 m
struct Span {
    glm::vec2 center, axis; // south to north (Bai: SW to NE)
    float length, width, clear, y; // overall, clear deck width, arch span, base of walking profile
};
extern const std::array<Span,8> spans; // Yingbo to Kuahong, Jindai, Duan
struct Track {
    glm::vec2 a,b;
    float width;
    int route; // 1 Su 2 Bai 3 other walks
};
const std::vector<Track>& paths();
glm::vec2 anchor(std::string_view id); // see anchors.csv; throws on unknown ids
}
