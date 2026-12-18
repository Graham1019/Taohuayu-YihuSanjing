#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>

namespace wl::willowLane {
// The approach in photo T05. Positive x follows the path to the canal.
// Planting and masonry work in the same local frame, in metres.
inline constexpr glm::vec2 origin{575.94f,379.38f},endPoint{540.06f,337.52f};
inline constexpr float start=-.057f,end=43.036f,edge=2.196f;
struct Course {float center,halfWidth;};
inline constexpr std::array<Course,3> courses{{{-4.104f,.321f},{-5.146f,.321f},{-8.004f,.263f}}};
inline float clearance(float z){
    float space=100.f;
    for(auto c:courses)space=std::min(space,std::abs(z-c.center)-c.halfWidth);
    return space;
}
} // namespace wl::willowLane
