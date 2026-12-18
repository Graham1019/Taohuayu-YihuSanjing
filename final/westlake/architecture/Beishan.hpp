#pragma once
#include "geo/Geo.hpp"
namespace wl {
inline glm::vec2 promenadeEdge(float x){
    float lo=-1892,hi=-1848;
    for(int j=0;j<15;j++){
        float z=(lo+hi)*.5f;
        if(bankDistance({x,z})>0)lo=z;else hi=z;
    }
    return {x,hi+.067f};
}
} // namespace wl
