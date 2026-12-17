#pragma once
#include "Renderer.hpp"
#include <string>
namespace grove {
struct Display {
    bool help=false,statistics=false,paused=false,subtitles=false,clean=false,initialHint=true;
    int lighting=0;
    unsigned selection=0,batches=0;
    glm::vec2 pointer{-1.f};
    bool pressing=false;
    float frameMs=0,volume=0;
    bool muted=false,device=false,canRest=false,pickedFocus=false,touring=false,eco=false;
    int season=0,panelHover=-1;
    Controls::Mode mode=Controls::Mode::Flight;
    std::u32string notice;
    std::u32string title, caption;
};
class Overlay {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Overlay(const std::filesystem::path&,const Mesh& stone);
    ~Overlay();
    unsigned draw(const Frame&,const Work&,const Wind&,const Garden&,Display&);
};
}
