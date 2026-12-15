#pragma once
#include "Overlay.hpp"
#include <filesystem>
#include <string>
namespace grove {
namespace fs=std::filesystem;
struct Options {
    unsigned trees=0;
    int width=1920,height=1080,view=1,light=0,msaa=4;
    double seconds=0,captureAt=0;
    std::string scenario="live";
    fs::path log, snapshots, record, verify, capture;
    bool eco=false,vsync=true,open=false,clean=false,smoke=false,hidden=false;
    bool tour=false,transmission=true,pigment=true,cache=true;
    Options(int argc,char** argv);
};
struct Metric {
    double start=0,wall=0,work=0,swap=0,time=0,bloom=0,ram=-1;
    int width=0,height=0,trees=0;
    Work render;
    glm::vec3 hand{},eye{};
    WindStats wind;
};
class Meter {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Meter(const Options&,const Renderer&,const Garden&,double bootSeconds,int samples);
    ~Meter();
    void begin();
    void end();
    void add(const Metric&);
    void save();
};
void saveFrame(const fs::path&,int width,int height);
class Movie {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Movie(const fs::path&,int width,int height);
    ~Movie();
    void capture(double t);
    void finish(double t);
};
struct Tour {
    static constexpr double duration=143;
    double prev=-1;
    unsigned firstCount=0;
    Release source{};
    CameraPose origin{};
    bool captured=false;
    void move(double t,double dt,Controls&,Clock&,Garden&,Wind&,Display&,Frame&,unsigned& change);
    const Inst* follow(CameraPose&,const Garden&,const Wind&,float sim);
};
void circuit(CameraPose& camera,float fraction);
void ascent(Controls& c,const Scene& scene,float t);
void exercise(const std::string&,double t,double dt,Controls&,Clock&,Garden&,Display&,unsigned& change);
}
