#include "Detail.hpp"
#include <stdexcept>
#include <iostream>
int main(){
    wl::Lens l{{0,3,0},{0,0,-1},{1,0,0},{0,1,0},.07438f,.66625f,.11f,1600,false};
    auto select=[&](float z,float far,float feature,bool retain=false,float from=0){
        return wl::detailVisibility(l,{0,3,-z},{1,1,1},from,far,feature,retain).keep;
    };
    auto require=[](bool ok){if(!ok)throw std::runtime_error("West lens regression");};
    require(select(192,47,.024f)&&select(144,91,.062f)&&select(144,31,.024f));
    require(!select(192,47,0)&&!select(-202,47,.024f)&&select(.14f,47,.024f));
    require(!select(70,47,.024f,false,47));
    require(!select(248,47,.024f)&&select(248,47,.024f,true));
    require(!wl::detailVisibility(l,{98,3,-120},{1,1,1},0,31,.024f,false).keep);
    l.height=480;require(!select(192,47,.024f));
    l.height=1600;l.tanY=0;require(!select(192,47,.024f)&&select(32,47,.024f));
    l.tanY=.5f;require(!select(192,47,.024f));
    std::cout<<"zoom, depth, culling, near-plane, orthographic fallback, resolution and hysteresis OK\n";
}
