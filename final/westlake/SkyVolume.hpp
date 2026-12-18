#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace wl {
// Static hemispherical visibility. The direct solar/lunar shadow, the
// moving leaves, lamps and actual weather are evaluated separately.
// 16 intervals per brick, including a shared wall of lattice points for
// continuous trilinear interpolation. The CPU baker and GPU share this ABI.
struct SkyVolume {
    static constexpr int brick=8,cells=16,side=cells+1;
    static constexpr int baseX=-2688,baseY=-2,baseZ=-2112;
    // South of z=1856 m the only receivers are on the high shoulders
    // above Nanping. Append 176 rows elevated one vertical band. The
    // lake pages keep their keys, including for older visibility files.
    static constexpr int width=448,height=16,lakeRows=496,depth=lakeRows+176;
    static int startRow(int z){return z<lakeRows?0:height;}
    static constexpr int bank=16,cap=bank*bank*16;
    static constexpr int plane=bank*side,rowBytes=side*4;
    static constexpr int bytes=rowBytes*side*side;
    static constexpr unsigned count=width*height*depth;
    static constexpr uint32_t version=0x31564c57; // WLV1, little endian
    static int page(int x,int y,int z) {
        y-=startRow(z);
        if(x<0||y<0||z<0||x>=width||y>=height||z>=depth)return -1;
        return x+width*(y+height*z);
    }
    static int slab(int k){return k/(bank*bank);}
    static size_t offset(int k,int y,int z) {
        return size_t(4)*((k%bank)*side+plane*((k/bank%bank)*side+y+plane*(slab(k)*side+z)));
    }

    std::vector<uint16_t> grid;
    std::vector<unsigned char> data;
    int entries=0,planes=0;
    void load(const std::filesystem::path& dir);
};
} // namespace wl
