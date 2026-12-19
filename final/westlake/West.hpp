#pragma once
#include "Model.hpp"
#include "FramePlates.hpp"
#include "QuyuanViews.hpp"
#include "geo/Geo.hpp"
#include "RidgeShadow.hpp"
#include "SkyVolume.hpp"
#include "Controls.hpp"
#include "Environment.hpp"
#include <array>
#include <unordered_map>
#include <filesystem>
#include <memory>

namespace wl {
using grove::Controls;
using grove::CameraPose;
using grove::Seasons;
using grove::WindInput;
using glm::mat4;
constexpr unsigned seed=20261218;
constexpr float farClip=14500;
constexpr int cloudSide=80;
constexpr int waveSide=192,waveFrames=160;
inline float nearClip(float y){return y<10?.11f:y<70?.26f:y<340?.85f:3.f;}
inline vec2 xz(vec3 p){return {p.x,p.z};}
inline vec3 at(vec2 p,float y){return {p.x,y,p.y};}
inline const char* sites[]={"sudi","quyuan","pinghu","duanqiao","liulang","huagang","leifeng","shuangfeng","jingci","santan"};
CameraPose glide(const View&,float phase);
struct Weather {
    int sky=0, hour=0;
    // -1 selects the ordinary four-position light. [0,1] pins a
    // particular sunset/night mixture without stopping the simulation.
    float twilight=-1;
    // Still receiving a light dusting through lake fog. Leaving this
    // phase keeps the stored snow and ground moisture.
    bool clearing=false;
    vec4 target()const;
    vec4 coverTarget()const;
    void flurries(bool snap=false);
    void evening(float proportion,bool snap=false);
    float visibility=1, snow=0, wet=0, windSpeed=1.28f;
    // Integrals, not current velocity times scene age. A gust at minute
    // twelve must not move twelve minutes of clouds in a single frame.
    double fetch=0;
    glm::dvec2 gust{0};
    vec4 cover{1,0,0,0}; // clear, rain, mist, snow
    vec4 light{1,0,0,0}; // day, sunset, night, sunrise
    void set(int weather,int time,bool snap=false);
    void step(double dt,vec4 season);
    vec3 sun(vec4 season)const;       // shadow key
    vec3 dayAxis(vec4 season)const;
    vec3 moonAxis()const;
    vec3 wind(vec3 gust)const;
};
struct Animal {
    vec2 p{}, v{};
    float length=.4f, depth=.15f, phase=0;
};
struct Cruise {
    std::vector<vec2> samples;
    std::vector<float> metres;
    vec2 position{},heading{};
    vec3 dock[2]{};
    float distance=0, speed=0, direction=1, yawOffset=0, paddle=0, elapsed=0;
    // Course sign is separate from the direction a passenger is seated.
    float facing=1, turn=0, previousDrive=0;
    bool aboard=false, automatic=false;
    void toggle();
    bool docked() const {return !automatic&&speed==0&&(distance<=.001f||distance>=metres.back()-.001f);}
    void build(Model& m);
    void sample();
    void pilot(Controls& c,float dt);
    void board(Controls& c,bool resume=false);
};
struct Crown {
    unsigned group,index;
};
// The first contact is shared by the wooden striker, metal glint and sound.
struct Strike {
    vec3 offset;
    float sinceContact;
};
Strike strike(float age);
// A trail belongs to the lake, not the display camera or its screen space.
// Gait phase survives a stop. Only an actual displacement on a walked
// surface can add a contact. Accumulation and redistribution use sim time.
struct Footfall {
    vec3 p{};
    vec2 axis{1,0};
    float side=1, pressure=0, moisture=0;
};
struct Trail {
    static constexpr size_t capacity=96;
    std::vector<Footfall> stamps;
    vec3 last{};
    double phase=0;
    unsigned serial=0;
    bool right=false,sheltered=false,stone=false;
    void settle(const Weather& weather,float dt);
};
struct World {
    Model model;
    Relief relief;
    SkyVolume skyVolume;
    Weather weather;
    Trail trail;
    Cruise cruise;
    std::vector<unsigned char> leaves, noise, lunar, epigraphy, cloudNoise, waveNoise, swatches;
    std::vector<unsigned char> dawnPixels;
    std::vector<Animal> fish;
    std::vector<Deck> fishQuays; // solid waterside platforms inside the shoal's reach
    std::vector<vec4> rings,finMarks;
    vec3 tea{}, bell{}, bird{}, cat{};
    vec4 boatWake{};
    vec2 shoal{}, disturbance{};
    std::unordered_map<std::string,View> views;
    std::unordered_map<int,std::vector<unsigned>> solidGrid,deckGrid;
    std::unordered_map<int,std::vector<Crown>> groves;
    std::vector<std::vector<vec3>> shoots;
    unsigned driftBase=0,aloft=0,down=0,afloat=0;
    std::vector<vec4> contacts;
    static constexpr int observerKinds=5;
    unsigned observerBase=0,coachGroup=0,windowGroup=0,visitorEnd=0;
    bool visitors=true;
    bool studio=false,frameLines=true,quyuanPage=false;
    bool observerSpace(vec2 p,float floor)const;
    bool visitorsShown(bool value,Controls&);
    unsigned boatGroup=0,fishGroup=0,birdGroup=0,mooringGroup=0,catGroup=0,scullGroup=0,heronGroup=0;
    float scare=0, catAge=12, bellAge=60, tourTime=0, poseTime=0;
    unsigned bellSerial=0,tapSerial=0,catSerial=0;
    int site=2,wing=-1;
    bool panel=false,guided=false,oneShot=false,grey=false,chart=false;
    vec3 visitor{};
    std::string current="tea";
    void build(const std::filesystem::path& dir);
    void setView(const std::string&,Controls&,bool walk=false);
    void effect(int index,Seasons&,bool snap=false);
    void applyPlate(int index,Seasons&,bool snap=false);
    void tour(Controls&,Seasons&,float seconds);
    CameraPose followBird(float time,float elapsed)const;
    void animate(float seconds);
    WindInput control(Controls&,float dt,double gestureSeconds);
    void leaveTrail(vec2 a,vec2 b,float oldFloor,float newFloor,vec2 facing,bool fast);
    void update(Controls&,float dt,float time,vec4 season);
    bool water(vec2 p);
    bool ring(vec3 p);
    bool greet(vec3 listener);
    bool shelter(vec3 p)const;
    float obstruction(vec3 source,vec3 listener)const;
    float surface(vec2 p,float maxHeight=10000)const;
    bool clear(vec2 p,float y)const;
    vec2 walk(vec2 start,vec2 delta,float& feet)const;
    bool land(Controls& c,vec2 request);
    void disembark(Controls&);
    int district(vec2 xz)const;
    void stepFish(float dt,float t);
    void assemble();
    void prepareDrift();
    unsigned shadeGroup=0,islandMooring=0;
    void hangShades();
    void flutter(vec3 eye,float time,vec4 season,vec3 gust);
};
std::unique_ptr<World> create(const std::filesystem::path& assets);
mat4 lens(const CameraPose& camera,float aspect);
vec3 unproject(const CameraPose& camera,int w,int h,float x,float y,float z);
}

