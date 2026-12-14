#pragma once
#include "Renderer.hpp"
#include <string>
namespace grove {
struct Display {
    bool help=false,statistics=false,paused=false,subtitles=false,clean=false,initialHint=true;
    int lighting=0;
    float frameMs=0;
    std::u32string title, caption;
};
class Overlay {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    explicit Overlay(const std::filesystem::path&);
    ~Overlay();
    unsigned draw(const Frame&,const Work&,const Wind&,const Garden&,const Display&);
};
}
