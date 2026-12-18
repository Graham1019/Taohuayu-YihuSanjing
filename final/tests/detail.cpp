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
    for(float z:{47.9f,48.f,48.1f,48.5f,49.f}){
        bool near=select(z,47,0,true),other=select(z,78,0,false,47);
        require(near!=other);
    }
    require(!select(79.f,78,.024f,true,47));
    require(!select(248,47,.024f)&&select(248,47,.024f,true));
    require(!wl::detailVisibility(l,{98,3,-120},{1,1,1},0,31,.024f,false).keep);
    l.height=480;require(!select(192,47,.024f));
    l.height=1600;l.tanY=0;require(!select(192,47,.024f)&&select(32,47,.024f));
    l.tanY=.5f;require(!select(192,47,.024f));
    float wide=wl::instanceBias(.472f,1080,false);
    float tele=wl::instanceBias(.081f,1600,false);
    require(wide==1.f&&wl::instanceCut(92,238,wide)==92);
    require(wl::instanceCut(92,238,tele)==238&&wl::instanceCut(92,0,tele)==92);
    require(wl::instanceBias(.214f,480,false)>wl::instanceBias(.214f,1080,false));
    require(wl::instanceBias(.18f,1080,true)>wl::instanceBias(.18f,1080,false));
    l.tanY=.07438f;
    float prior=0;int fading=0;
    for(int j=0;j<160;++j){
        float z=271.f-float(j);
        auto result=wl::detailVisibility(l,{0,3,-z},{1,1,1},0,47,.024f,prior>0);
        require(result.coverage>=prior);
        if(result.coverage>0&&result.coverage<1)++fading;
        prior=result.coverage;
    }
    require(fading>26&&prior==1.f);
    std::cout<<"zoom, depth, culling, near plane, resolution, fade, hysteresis and bounded shore groups OK\n";
}
