#pragma once
// Sampled path w1373341973 from the project survey. © OpenStreetMap
// contributors, ODbL. Do not replace either building by a summit node.
#include "geo/Geo.hpp"
namespace wl::trail {
inline glm::vec2 center(){return fromWGS(120.1367616,30.2226942);}
inline glm::vec2 axis(){return glm::normalize(glm::vec2(3.465f,-4.112535f));}
inline glm::vec2 site(float x,float s){
    auto u=axis();
    return center()+u*x+glm::vec2(-u.y,u.x)*s;
}
inline std::array<glm::vec2,7> points(){
    return {fromWGS(120.1364366,30.2230265),fromWGS(120.1364767,30.222984),
        fromWGS(120.1364856,30.2229031),fromWGS(120.1365439,30.2228514),
        fromWGS(120.1365555,30.2226817),fromWGS(120.136637,30.2226395),
        fromWGS(120.1367397,30.2226785)};
}
constexpr float platform=184.166f,apron=183.613f,landing=178.912f;
} // namespace wl::trail
