#pragma once
#include <cstdint>
struct RenderCounters {
    inline static std::uint64_t draws=0,triangles=0,flowers=0,leaves=0;
    static void reset(){draws=triangles=flowers=leaves=0;}
    static void submit(unsigned indices){++draws;triangles+=indices/3;}
};
