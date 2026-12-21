#pragma once
#include "Overlay.hpp"
#include "PetalJourney.hpp"
#include "Environment.hpp"
#include <filesystem>
#include <string>
namespace grove {
namespace fs=std::filesystem;
struct Options {
    unsigned trees=0;
    int width=1920,height=1080,view=1,light=0,msaa=4,season=0;
    double seconds=0,captureAt=0;
    std::string scenario="live";
    fs::path log, snapshots, record, verify, capture, album, track, stills, wave;
    bool pointer=false,grey=false,seasonSet=false,intent=false;
    int weather=-1,hour=-1;
    std::string lake;
    fs::path survey,slate,restore;
    bool eco=false,vsync=true,open=false,clean=false,smoke=false,hidden=false;
    bool tour=false,transmission=true,pigment=true,cache=true,sound=true,passes=false;
    Options(int argc,char** argv);
    bool fixedPixels()const{
        return !restore.empty()||!record.empty()||(hidden&&(!capture.empty()||!survey.empty()));
    }
};
struct Metric {
    double start=0,wall=0,work=0,swap=0,time=0,bloom=0,ram=-1;
    int width=0,height=0,trees=0;
    Work render;
    glm::vec3 hand{},eye{};
    WindStats wind;
    glm::vec4 season{1,0,0,0};
    int mode=0;
    unsigned audio=0;
    std::uint64_t events=0;
    double threadMs=-1;
    glm::vec3 direction{};
    float fov=0,focus=0,aperture=0;
    bool paused=false,transmission=true,pigment=true;
    int lighting=0;
    Place place=Place::Islet;
    std::uint64_t epoch=0,passage=0;
    float passageTime=-1;
    unsigned meshArrays=0,blocks=0;
    int mouseX=-1,mouseY=-1;
    float seasonProgress=1;
    bool pendingBloom=false;
    int site=-1,sky=-1,hour=-1,aboard=0,sheltered=0;
    float wet=0,snow=0,breeze=0,fetch=0,boatPosition=0,vesselSpeed=0,visibility=0,bell=0;
    glm::vec4 cover{0},light{0};
    unsigned leavesInAir=0,leavesOnLake=0,rings=0,siteSeed=0;
    std::string station{};
};
double cpuMilliseconds();
class Meter {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Meter(const Options&,const Renderer&,const Garden&,double bootSeconds,int samples,const Frame&,int season);
    ~Meter();
    const unsigned* begin();
    void end();
    void add(const Metric&);
    void save();
};
// Save the clean back buffer and the exact lens/environment used to draw it.
void photoWindow(Options&);
void recoverLake(const fs::path&,Frame&,Controls&,Clock&,Seasons&,Wind&);
fs::path postcard(const fs::path& album,const Frame&,const Renderer&,bool eco,const Controls&,const Seasons&);
glm::vec3 unproject(const Frame&,int x,int y,float depth);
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
    static constexpr double duration=117., demonstration=188., walkDuration=60.;
    double prev=-1;
    PetalJourney petal;
    bool captured=false,following=false,dip=false;
    float focus=0,aperture=0;
    void move(const std::string&,double t,double dt,Controls&,Clock&,Garden&,Wind&,Display&,Frame&,Seasons&);
};
void circuit(CameraPose& camera,float fraction);
void ascent(Controls& c,const Scene& scene,float t);
void exercise(const std::string&,double t,double dt,Controls&,Clock&,Garden&,Display&,int& change);
}
