#include "Experiment.hpp"
#include "West.hpp"
#include "LakePanel.inl"
#include <future>
#include <stb_image.h>
#include "Audio.hpp"
#include "Pavilion.hpp"
#include "Egret.hpp"
#include "Lake.hpp"
#include "ExecutableDirectory.h"
#include "AssetIndex.hpp"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <array>
#include <memory>
#include <cmath>
#include <chrono>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <map>
#include <utility>
#include <type_traits>
#ifdef _WIN32
#include <windows.h>
#endif

namespace grove {
#ifdef CG_MAC_INPUT_TEST
void startWindowTest(GLFWwindow* viewer,bool showcase);
#endif
namespace {
using namespace glm;
using Timer=std::chrono::steady_clock;
constexpr char title[]=u8"桃花源 · 壶中西湖    /    West Lake in a Teapot";
void verifyAssets(const fs::path& root,const fs::path& record) {
    std::ofstream out(record);
    if(!out)throw std::runtime_error("Cannot write verification report");
    std::uint32_t table[256]{};
    for(unsigned i=0;i<256;++i){
        std::uint32_t v=i;
        for(int k=0;k<8;++k)v=(v>>1)^((v&1u)?0xedb88320u:0u);
        table[i]=v;
    }
    std::array<char,32768> buffer{};
    for(const auto& entry:assetList){
        auto file=root/entry.path;
        if(!fs::is_regular_file(file)||fs::file_size(file)!=entry.size)
            throw std::runtime_error(std::string("Missing or truncated: ")+entry.path);
        std::ifstream in(file,std::ios::binary);
        std::uint32_t crc=0xffffffffu;
        while(in){
            in.read(buffer.data(),buffer.size());
            for(std::streamsize i=0;i<in.gcount();++i)
                crc=(crc>>8)^table[(crc^static_cast<unsigned char>(buffer[i]))&255u];
        }
        if(!in.eof()||(~crc)!=entry.crc32)
            throw std::runtime_error(std::string("Bad CRC: ")+entry.path);
        out<<entry.path<<" "<<entry.size<<" crc32-ok\n";
    }
    auto rock=makeStone(root);
    Garden g(0);
    out<<"stone_vertices="<<rock.vertices.size()<<" trees="<<g.layout.trees.size()
       <<" flowers="<<g.layout.flowers.size()<<" leaves="<<g.layout.leaves.size()<<"\n";
    if(!out)throw std::runtime_error("Failed asset inspection");
}

fs::path waveFile(const Options& o){
    if(!o.sound||(o.record.empty()&&o.wave.empty()))return {};
    auto path=o.wave;
    if(path.empty()){path=o.record;path+=".wav";}
    if(path.has_parent_path())fs::create_directories(path.parent_path());
    return path;
}
#include "InputTrack.inl"
struct Visit {
    Place place;
    std::unique_ptr<Garden> live;
    Wind wind{4096};
    Seasons seasons;
    Controls controls;
    Clock clock;
    Frame frame;
    int preset=1,storedLight=0;
    bool bloomPending=false,focusOn=false,firstVisit=true,hasAnchor=false;
    float focusPlane=1.f;
    vec2 anchor{0};
    Garden& world()const{return *live;}
    Visit(Place id,unsigned count,const Mesh& stele):
        place(id),live(id==Place::WestLake?std::make_unique<Garden>(Garden::NoGrove{}):std::make_unique<Garden>(id==Place::Islet?0:id==Place::Grove?defaultCount:count,&stele)){
        wind.reset(world().layout.flowers);
    }
};
static_assert(std::is_nothrow_swappable_v<Visit>);
struct Session : Visit {
    Options opt;
    InputTrack track;
    int mark=-1;
    GLFWwindow* window;
    Mesh stele;
    std::array<std::unique_ptr<Visit>,4> rooms;
    Place rangeOrigin=Place::Islet;
    std::uint64_t epoch=1;
    Passage crossing;
    ShortPress pressCandidate;
    Frame presented;
    int logicalWidth=0,logicalHeight=0;
    bool inside=false,recheckOrigin=false,transitionStart=false,responsePending=false;
    double pointerX=-1,pointerY=-1;
    fs::path assetRoot;
    std::future<std::unique_ptr<wl::World>> incoming;
    std::unique_ptr<wl::World> west;
    bool lakeReady=false,lakeError=false;
    double lakeStart=0;
    Renderer renderer;
    Overlay overlay;
    Audio audio;
    Display display;
    Tour route;
    bool qualityToggle=false,shoreline=false,touring=false,discontinuity=true;
    int requested=-1;
    bool savePhoto=false,drawn=false,initialNegative=false;
    int savePlate=-1;
    double notifyUntil=0;
    std::u32string note;
    void notify(std::u32string message,double seconds=2.6){
        note=std::move(message);notifyUntil=glfwGetTime()+seconds;
    }
    bool canRest()const{
        vec3 p=controls.camera.eye;
        return world().island&&distance(vec2(p.x,p.z),hall)<1.69f&&p.y>deck+.32f&&p.y<deck+2.26f;
    }
    double lastSwitch=0,tourTime=0,resetAt=0;
    vec3 smokeBefore{};bool dollyPending=false;
    std::size_t captured=0;
    std::ofstream events,tracking;
    bool pointerLocked=false,firstRelative=false;
    // These vetoes outlive a reset of camera input. They never restart a
    // previous gesture when a modal page, pause or passage ends.
    unsigned heldShift=0;
    bool heldRight=false;
    int extraX=0,extraY=0;
    void imagePointer(double& x,double& y)const{
        fitCursor(x,y,controls.height,frame.width,frame.height,extraX,extraY);
    }
    void nativePointer(double& x,double& y)const{
        glfwGetCursorPos(window,&x,&y);
        imagePointer(x,y);
    }

    Session(Options o,GLFWwindow* win,const fs::path& dir,Mesh stone):
        Visit(o.trees?Place::Stress:Place::Islet,o.trees,stone),
        opt(std::move(o)),track(opt.track),window(win),stele(std::move(stone)),
        assetRoot(dir),renderer(dir,world(),stele,opt.eco,opt.cache,opt.msaa),overlay(dir,stele),
        audio(opt.sound&&!opt.hidden&&opt.snapshots.empty(),waveFile(opt)){
        seasons.set(world().island?opt.season:0,true);
        frame.pigment=opt.pigment;frame.transmission=opt.transmission;display.lighting=opt.light;
        display.clean=opt.clean;
        if(opt.open)clock.bloom=world().layout.lastBloom+2;
        firstVisit=false;
        choose(opt.view);
        if(opt.tour)startTour(opt.scenario=="shore");
        glfwGetWindowSize(window,&controls.width,&controls.height);
        glfwGetFramebufferSize(window,&frame.width,&frame.height);
        // GLFW allocates whole logical points. An odd-pixel original on a
        // 2x monitor needs one spare pixel. Keep the negative's own viewport
        // from the first HDR pass through the final readback, with no scaling.
        if(opt.fixedPixels()){
            if(frame.width<opt.width||frame.height<opt.height){
                if(opt.hidden||!opt.capture.empty()||!opt.record.empty())
                    throw std::runtime_error("Requested pixel extent does not fit this framebuffer");
                std::cerr<<"Display limited: the restored interactive view will use the available size.\n";
            }else if(frame.width!=opt.width||frame.height!=opt.height){
                extraX=frame.width-opt.width;extraY=frame.height-opt.height;
                frame.width=opt.width;frame.height=opt.height;
                std::cout<<"Exact image viewport "<<frame.width<<"x"<<frame.height<<std::endl;
            }
        }
        if(!opt.log.empty()){
            auto name=opt.log;name+=".events";
            if(name.has_parent_path())fs::create_directories(name.parent_path());
            events.open(name);
            if(!events)throw std::runtime_error("Could not open event log");
            if(opt.tour) {
                auto trace=opt.log;trace+=".tracking.csv";
                tracking.open(trace);
                if(!tracking)throw std::runtime_error("Could not open petal log");
                tracking<<"wall_s,sim_s,id,flower,part,released_s,mask,x,y,z,scale,qx,qy,qz,qw,landed_s,min_gap_m,source_x,source_y,source_z,centre_x,centre_y,centre_z,water_age_s,water_delta_m,solid_delta_m,splashes_this_frame,journey_s\n";
                tracking<<std::fixed<<std::setprecision(8);
            }
        }
        std::cout<<"Geometry trees="<<world().layout.trees.size()<<" flowers="<<world().layout.flowers.size()
                 <<" leaves="<<world().layout.leaves.size()<<" lastBloom="<<world().layout.lastBloom
                 <<" macro="<<world().macro<<" leaf="<<world().leaf<<" particleCapacity="<<wind.capacity()<<'\n';
        for(unsigned i=0;i<prototypes;++i){
            auto& a=world().shapes[i];
            std::cout<<"prototype="<<i<<" flowers="<<a.flowers.size()<<" leaves="<<a.leaves.size()
                     <<" wood="<<a.wood[0].indices.size()/3<<','<<a.wood[1].indices.size()/3<<','<<a.wood[2].indices.size()/3<<'\n';
        }
        // The valley is small and fixed. Its CPU layout, spatial index and
        // terrain VBO are staged once during launch, before the first click.
        if(place==Place::Islet)preload();
        if(place==Place::Islet){
            auto then=glfwGetTime();
            frame.camera=controls.camera;frame.season=seasons.weights;
            try{
                renderer.primePipelines(frame,world(),wind);
                event("pipelines primed in "+std::to_string(glfwGetTime()-then));
            }catch(const std::exception& e){
                event(std::string("pipeline probe deferred: ")+e.what());
                std::cerr<<"Pipeline probe deferred: "<<e.what()<<std::endl;
            }
        }
        if(!opt.lake.empty()){
            requestLake();
            while(!lakeReady&&!lakeError)pumpLake(true);
            if(!lakeReady)throw std::runtime_error("Cannot start West Lake");
            activate(Place::WestLake);
            west->setView(opt.lake,controls);
            if(opt.intent){
                int plate=wl::plateIndex(opt.lake);
                if(plate>=0)west->applyPlate(plate,seasons,true);
                else west->effect(west->site,seasons,true);
            }
            if(opt.seasonSet)seasons.set(opt.season,true);
            west->weather.set(opt.weather,opt.hour,true);west->grey=opt.grey;
            composeFrame(0,0);
            if(!opt.restore.empty()){
                recoverLake(opt.restore,frame,controls,clock,seasons,wind);
                initialNegative=true;
                focusOn=frame.aperture>0;focusPlane=frame.focus;
                composeFrame(0,0);
                notify(U"复拍已就绪   ·   空格继续游览");
            }
        }
        install();
        if(!opt.hidden&&glfwGetWindowAttrib(window,GLFW_HOVERED)){
            double x,y;nativePointer(x,y);point(x,y);
        }
    }
    void event(const std::string& label){
        if(events.is_open()){
            events<<std::fixed<<std::setprecision(6)<<glfwGetTime()<<" "<<label<<'\n';
            if(label.find("settled")!=std::string::npos)events.flush();
        }
    }
    void cursor(bool lock){
        if(pointerLocked==lock)return;
        // Set the flag before calling into the OS, which can synchronously send cursor events.
        pointerLocked=lock;firstRelative=lock;
        glfwSetInputMode(window,GLFW_CURSOR,lock?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
        event(lock?"wind capture":"wind release");
    }
    void choose(int id){
        cursor(false);
        if(place==Place::WestLake){west->setView("tea",controls);focusOn=false;invalidate();return;}
        preset=id;invalidate();focusOn=false;
        controls.closeUp=id==3||id==4||(id>=8&&id<=11);
        controls.camera=viewFor(id,world(),float(clock.time),wind.userWind());
        controls.mode=Controls::Mode::Flight;
        if(world().island&&id==1)controls.setOrbit();
        else if(place==Place::Grove&&id==1)enterView();
        controls.clearPointer();event("camera "+std::to_string(id));
    }
    void startTour(bool walk=false){
        if(place!=Place::Islet){notify(U"请在桃花屿开启导览");return;}
        boundary();invalidate();
        requested=-1;
        route={};tourTime=0;touring=true;controls.paused=false;
        shoreline=walk;focusOn=false;
        if(!walk){bloomPending=false;seasons.set(0,true);}
        controls.mode=Controls::Mode::Flight;controls.closeUp=false;
        note.clear();event(walk?"shore walk start":"tour start");
        display.clean=opt.clean;display.help=false;display.statistics=false;
        discontinuity=true;
    }
    void endTour(){
        touring=false;
        controls.cancelAll();wind.clearGesture();wind.highlight(0);
        display.title.clear();display.caption.clear();display.lighting=0;
        frame.pigment=frame.transmission=true;
        controls.closeUp=controls.camera.fov<40&&controls.camera.eye.y<8.f;
        event("tour takeover");
        notify(U"已接管镜头    ·    1 回到全景");
    }
    void boundary(bool freeze=false){
        menuHeld=menuButton=-1;
        cursor(false);pressCandidate.cancel();controls.cancelAll();wind.clearGesture(freeze||controls.paused);discontinuity=true;
    }
    void replay(){
        cursor(false);
        clock.bloom=0;wind.reset(world().layout.flowers);controls.paused=false;
        controls.clearPointer();discontinuity=true;event("reset");
    }
#include "Visits.inl"
#include "LakeVisitor.inl"
#include "LakePhoto.inl"
#include "LakeSurvey.inl"
#include "Visitor.inl"
    static Session& get(GLFWwindow* w){return *static_cast<Session*>(glfwGetWindowUserPointer(w));}
    void focusChanged(bool active){
        controls.focused=active;
        heldRight=false;heldShift=0;
        boundary();invalidate();inside=false;
        if(active&&glfwGetWindowAttrib(window,GLFW_HOVERED)){
            double x,y;nativePointer(x,y);point(x,y);
        }
        event("focus "+std::to_string(int(active)));
    }
    bool visitorMode()const{
        // Guided tours support take-over. Fixed benchmarking cases and the
        // automated regression scripts own their scene and input sequence.
        return !opt.smoke&&opt.snapshots.empty()&&(opt.scenario=="live"||opt.tour);
    }
    void install(){
        glfwSetWindowUserPointer(window,this);
        glfwSetKeyCallback(window,[](GLFWwindow*w,int key,int,int action,int){
            if(get(w).visitorMode()||key==GLFW_KEY_ESCAPE)get(w).key(key,action);
        });
        glfwSetMouseButtonCallback(window,[](GLFWwindow*w,int b,int action,int mods){
            auto& s=get(w);
            if(!s.visitorMode())return;
            // Preserve event order. A fresh OS query can already be at the
            // release location when several motion events await dispatch.
            double x=s.pointerX,y=s.pointerY;
            if(!s.inside||s.pointerLocked)s.nativePointer(x,y);
            if(b==GLFW_MOUSE_BUTTON_LEFT)s.heldRight=glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
            s.button(b,action,x,y,(mods&GLFW_MOD_SHIFT)!=0);
        });
        glfwSetCursorPosCallback(window,[](GLFWwindow*w,double x,double y){
            auto& s=get(w);
            if(s.visitorMode()){s.imagePointer(x,y);s.motion(x,y);}
        });
        glfwSetScrollCallback(window,[](GLFWwindow*w,double,double value){if(get(w).visitorMode())get(w).wheel(value);});
        glfwSetWindowFocusCallback(window,[](GLFWwindow*w,int yes){
            auto& s=get(w);
            if(!s.opt.hidden)s.focusChanged(yes!=0);
        });
        glfwSetCursorEnterCallback(window,[](GLFWwindow*w,int yes){
            auto& s=get(w);
            if(!s.pointerLocked){
                s.inside=false;
                if(yes){double x,y;s.nativePointer(x,y);s.point(x,y);}
                // Restoring the cursor can emit enter/leave after button-up.
                // Discard just the old rotation anchor and let the gust decay.
                auto& c=s.controls;
                s.menuHeld=s.menuButton=-1;s.pressCandidate.cancel();c.left=c.sampled=false;c.dx=c.dy=0;
            }
        });
        glfwSetWindowIconifyCallback(window,[](GLFWwindow*w,int yes){
            auto& s=get(w);s.boundary();s.invalidate();s.event("iconify "+std::to_string(yes));
        });
        glfwSetWindowPosCallback(window,[](GLFWwindow*w,int,int){
            auto& s=get(w);
            if(!s.opt.hidden&&!s.pointerLocked&&s.controls.focused){
                double x,y;s.nativePointer(x,y);s.point(x,y);s.pressCandidate.cancel();
            }
        });
        glfwSetWindowSizeCallback(window,[](GLFWwindow*w,int width,int height){
            auto& s=get(w);s.controls.width=width;s.controls.height=height;s.boundary();s.invalidate();s.event("window "+std::to_string(width)+" "+std::to_string(height));
        });
        glfwSetFramebufferSizeCallback(window,[](GLFWwindow*w,int width,int height){
            auto& s=get(w);s.extraX=s.extraY=0;s.frame.width=width;s.frame.height=height;s.boundary();s.invalidate();s.recheckOrigin=s.crossing.busy();s.event("framebuffer "+std::to_string(width)+" "+std::to_string(height));
        });
    }
    void tracePetal(double t,const Inst& body){
        if(!tracking.is_open())return;
        auto& e=route.petal.source;
        auto& field=world().field;
        auto p=body.posScale,q=body.rotation;
        float gap=1.e6f;
        static std::array<Mesh,5> surfaces{
            makePetal(0,0),makePetal(0,1),makePetal(0,2),makePetal(0,3),makePetal(0,4)};
        for(auto& v:surfaces.at(e.part).vertices){
            auto location=vec3(p)+rotationOf(body)*(v.p*p.w);
            gap=std::min(gap,location.y-field.heightAt(location.x,location.z).value_or(-1.e6f));
        }
        vec3 centre=vec3(p)+rotationOf(body)*(vec3(.03f,.003f,0)*p.w);
        float solid=world().island?world().island->surface(centre.x,centre.z):field.heightAt(centre.x,centre.z).value_or(-15.f);
        float lake=lakeHeight({centre.x,centre.z},float(clock.time),wind.userWind());
        unsigned splashes=0;
        for(auto& splash:wind.frameSplashes())if(splash.id==e.id)++splashes;
        tracking<<t<<','<<clock.time<<','<<e.id<<','<<e.flower<<','<<e.part<<','<<e.time<<','
                <<int(world().layout.flowers.at(e.flower).bloom.w)<<','<<p.x<<','<<p.y<<','<<p.z<<','<<p.w<<','
                <<q.x<<','<<q.y<<','<<q.z<<','<<q.w<<','<<wind.groundedAge(e.id)<<','<<gap<<','
                <<e.pose.posScale.x<<','<<e.pose.posScale.y<<','<<e.pose.posScale.z<<','
                <<centre.x<<','<<centre.y<<','<<centre.z<<','<<wind.floatingAge(e.id)<<','
                <<centre.y-lake<<','<<centre.y-solid<<','<<splashes<<','<<clock.time-8.<<'\n';
    }
    // Run a short, deterministic input exercise in a real GL window. No assumptions
    // about OS-level devices are made by this path.
    void smoke(double t,double dt) {
        auto at=[&](double mark){return resetAt<mark&&t>=mark;};
        if(at(.05))key(GLFW_KEY_B,GLFW_PRESS);
        if(at(.35))key(GLFW_KEY_B,GLFW_REPEAT);
        if(at(.60))key(GLFW_KEY_B,GLFW_PRESS);
        if(at(.82))key(GLFW_KEY_F1,GLFW_PRESS);
        if(at(1.08))key(GLFW_KEY_F1,GLFW_PRESS);
        if(at(1.2))key(GLFW_KEY_5,GLFW_PRESS);
        if(at(1.5)){key(GLFW_KEY_6,GLFW_PRESS);key(GLFW_KEY_P,GLFW_PRESS);}
        if(at(1.85)){key(GLFW_KEY_P,GLFW_PRESS);key(GLFW_KEY_3,GLFW_PRESS);clock.bloom=world().layout.lastBloom+1;}
        if(at(2.1)){key(GLFW_KEY_T,GLFW_PRESS);display.lighting=2;}
        if(at(2.5)){key(GLFW_KEY_T,GLFW_PRESS);display.lighting=0;key(GLFW_KEY_2,GLFW_PRESS);}
        if(at(2.75)){controls.button(true,true,120,120);controls.button(false,true,120,120);}
        if(t>=2.75&&t<4.6)controls.motion(controls.x+controls.width*dt*(t<3.65?.95:-.9),controls.y-dt*30);
        if(at(4.6)){controls.button(true,false,0,0);key(GLFW_KEY_W,GLFW_PRESS);}
        if(at(4.97)){key(GLFW_KEY_W,GLFW_RELEASE);controls.button(false,true,80,80);}
        if(t>=4.97&&t<5.37)controls.motion(controls.x+105*dt,controls.y+23*dt);
        if(at(5.37)){controls.button(false,false,0,0);smokeBefore=controls.camera.eye;controls.scroll=1;dollyPending=true;}
        if(at(5.50))key(GLFW_KEY_SPACE,GLFW_PRESS);
        if(at(5.6)){key(GLFW_KEY_SPACE,GLFW_PRESS);key(GLFW_KEY_7,GLFW_PRESS);}
        if(at(5.85))glfwSetWindowSize(window,controls.width-20,controls.height-12);
        if(at(6.45)){key(GLFW_KEY_R,GLFW_PRESS);key(GLFW_KEY_1,GLFW_PRESS);}
        if(at(7.1))key(GLFW_KEY_F2,GLFW_PRESS);
        if(opt.seconds>=17&&world().island){
            if(at(7.41)){key(GLFW_KEY_F2,GLFW_PRESS);key(GLFW_KEY_G,GLFW_PRESS);}
            if(at(7.65))key(GLFW_KEY_J,GLFW_PRESS);
            if(at(8.02)){
                if(distance(vec2(controls.camera.eye.x,controls.camera.eye.z),hall+9.78f*outward)>.16f)
                    throw std::runtime_error("Stair landing blocked");
                key(GLFW_KEY_I,GLFW_PRESS);key(GLFW_KEY_F,GLFW_PRESS);
                if(controls.mode!=Controls::Mode::Rest)throw std::runtime_error("No place to rest");
            }
            if(at(8.83)){
                if(controls.camera.eye.y>deck+1.22f)throw std::runtime_error("Failed seated height");
                key(GLFW_KEY_W,GLFW_PRESS);
            }
            if(at(9.01)){
                key(GLFW_KEY_W,GLFW_RELEASE);
                if(controls.mode!=Controls::Mode::Walk)throw std::runtime_error("Did not stand");
                key(GLFW_KEY_V,GLFW_PRESS);key(GLFW_KEY_5,GLFW_PRESS);
            }
            if(at(9.26)){
                if(touch(.5*controls.width,.5*controls.height))throw std::runtime_error("Tap went through monolith");
                event("solid blocked tap");choose(17);
            }
            if(at(9.48)){
                double x=controls.width*.48,y=controls.height*.73;
                auto before=wind.ripples().size();
                button(0,GLFW_PRESS,x,y);motion(x+1,y);button(0,GLFW_RELEASE,x+1,y);
                if(wind.ripples().empty()&&!before)throw std::runtime_error("Visible water did not receive tap");
            }
            if(at(9.98)){
                key(GLFW_KEY_C,GLFW_PRESS);
                if(!opt.album.empty())key(GLFW_KEY_X,GLFW_PRESS);
            }
            if(at(10.32)){key(GLFW_KEY_C,GLFW_PRESS);key(GLFW_KEY_F8,GLFW_PRESS);}
            if(at(10.91)){key(GLFW_KEY_TAB,GLFW_PRESS);key(GLFW_KEY_F6,GLFW_PRESS);}
            if(at(11.26))key(GLFW_KEY_B,GLFW_PRESS);
            if(at(11.91))key(GLFW_KEY_F5,GLFW_PRESS);
            if(at(14.95)){
                if(bloomPending||clock.bloom<0||clock.bloom>1.)throw std::runtime_error("B did not restore spring");
                key(GLFW_KEY_F4,GLFW_PRESS);
            }
            if(at(15.31)){
                auto old=controls.camera.eye;key(GLFW_KEY_W,GLFW_PRESS);
                if(touring||distance(old,controls.camera.eye)>.001f)throw std::runtime_error("Discontinuous takeover");
            }
            if(at(15.48)){key(GLFW_KEY_W,GLFW_RELEASE);key(GLFW_KEY_1,GLFW_PRESS);}
            if(at(15.87))key(GLFW_KEY_F3,GLFW_PRESS);
        }
        if(opt.seconds>=17&&at(16.18))key(GLFW_KEY_1,GLFW_PRESS);
        if(opt.seconds>=17&&at(16.8)&&!world().island)throw std::runtime_error("Did not restore island");
        if(opt.seconds>=18&&at(17.03))key(GLFW_KEY_K,GLFW_PRESS);
        if(opt.seconds>=18&&at(17.53))key(GLFW_KEY_K,GLFW_PRESS);
        if(opt.seconds>=18&&at(17.74)){
            key(GLFW_KEY_F3,GLFW_PRESS);
            key(GLFW_KEY_F9,GLFW_PRESS);
            if(requested!=-1||!touring||!shoreline)throw std::runtime_error("Walk lost input arbitration");
        }
        if(opt.seconds>=18&&at(17.92))key(GLFW_KEY_1,GLFW_PRESS);
        if(opt.seconds>=23){
            if(at(18.05))key(GLFW_KEY_F8,GLFW_PRESS);
            if(at(21.4))controls.button(true,true,45,70);
            if(t>=21.4&&t<21.85)controls.motion(controls.x+controls.width*dt,controls.y);
            if(at(21.85)){
                auto fixed=wind.userWind();
                key(GLFW_KEY_SPACE,GLFW_PRESS);
                if(length(fixed)<3.f||fixed!=wind.userWind()||!controls.paused||controls.right)
                    throw std::runtime_error("Lost gust pose on pause");
                event("winter frozen");
                if(!opt.album.empty())savePhoto=true;
            }
            if(at(22.26)){
                if(wind.userWind()!=frame.hand||length(frame.hand)<3.f)
                    throw std::runtime_error("Wind drifted while paused");
                if(!opt.album.empty())savePhoto=true;
            }
            if(at(22.49))key(GLFW_KEY_SPACE,GLFW_PRESS);
            if(at(22.87)&&length(wind.userWind())>5.f)throw std::runtime_error("Stale input after resume");
        }
        resetAt=t;
    }
    // Continuous timing-only itinerary. Reuse the public input handlers,
    // route solver and simulated mouse path without rendering a movie.
    void visit(double t,double dt){
        auto at=[&](double mark){return resetAt<mark&&t>=mark;};
        auto press=[&](double mark,int k){if(at(mark))key(k,GLFW_PRESS);};
        press(.25,GLFW_KEY_HOME);press(.5,GLFW_KEY_B);
        press(10.8,GLFW_KEY_2);
        if((t>=10.8&&t<23.)||(t>=87.5&&t<93.5))
            exercise("wind",t,dt,controls,clock,world(),display,requested);
        if(at(23.)||at(93.5))controls.button(true,false,controls.x,controls.y);
        if(at(24.)&&world().island){boundary();controls.stepOn(*world().island);event("walk from cove");}
        if(t>=24.&&t<61.&&world().island)ascent(controls,*world().island,float(t-24.));
        press(28.,GLFW_KEY_F6);press(36.,GLFW_KEY_F7);
        press(45.,GLFW_KEY_F8);press(54.,GLFW_KEY_F5);
        press(61.,GLFW_KEY_I);press(61.8,GLFW_KEY_F);
        press(64.2,GLFW_KEY_SPACE);press(65.,GLFW_KEY_SPACE);press(66.,GLFW_KEY_F);
        if(at(67.))choose(17);
        if((at(68.)||at(69.))&&!touch(.48*controls.width,.73*controls.height))
            throw std::runtime_error("Near-water pulse did not reach the bay");
        press(70.,GLFW_KEY_N);press(71.4,GLFW_KEY_F7);press(73.,GLFW_KEY_F8);
        press(75.,GLFW_KEY_B);press(75.8,GLFW_KEY_F3);press(77.,GLFW_KEY_F3);
        press(78.,GLFW_KEY_F3);press(79.,GLFW_KEY_F3);press(80.2,GLFW_KEY_F3);
        press(82.,GLFW_KEY_1);
        if(at(86.)&&(!world().island||bloomPending||clock.bloom<0))
            throw std::runtime_error("Queued spring was not restored after pressure tests");
        press(87.5,GLFW_KEY_2);press(94.,GLFW_KEY_F4);press(97.,GLFW_KEY_W);
        if(at(97.5))key(GLFW_KEY_W,GLFW_RELEASE);
        press(98.,GLFW_KEY_1);press(98.1,GLFW_KEY_R);
        press(102.,GLFW_KEY_K);press(106.,GLFW_KEY_K);
        press(110.,GLFW_KEY_5);press(110.5,GLFW_KEY_L);press(111.,GLFW_KEY_P);
        press(112.,GLFW_KEY_P);press(112.5,GLFW_KEY_HOME);press(113.,GLFW_KEY_1);
        press(113.3,GLFW_KEY_B);
        resetAt=t;
    }
    std::string inspection() {
        struct Shot { const char* label;int id; float bloom; int light;bool tint,pass; int season=0; };
        static const Shot shots[]={
            {"summer",1,30,0,true,true,1},{"autumn",1,30,0,true,true,2},{"winter",1,30,0,true,true,3},
            {"lotus",26,30,0,true,true,1},{"lotus-detail",27,30,0,true,true,1},{"summer-path",18,30,0,true,true,1},{"fall-path",18,30,0,true,true,2},
            {"winter-stairs",12,30,0,true,true,3},{"winter-eave",14,30,0,true,true,3},{"winter-tea",23,30,0,true,true,3},
            {"winter-elder",16,30,0,true,true,3},{"winter-grove",2,30,0,true,true,3},{"autumn-rear",15,30,0,true,true,2},
            {"egrets",15,30,0,true,true},{"bell",21,30,0,true,true},{"ceiling",22,30,0,true,true},{"tea",23,30,0,true,true},
            {"waterline",24,30,0,true,true},{"shallows",25,30,0,true,true},{"stairs",12,30,0,true,true},{"inside",13,30,0,true,true},{"eaves",14,30,0,true,true},
            {"rear",15,30,0,true,true},{"elder",16,30,0,true,true},{"bay",17,30,0,true,true},
            {"grove",18,30,0,true,true},{"landing",19,30,0,true,true},{"layout",20,30,0,true,true},
            {"entrance",1,30,0,true,true},{"tree",2,30,0,true,true},
            {"bud",1,-1,0,true,true},{"early",1,3.4f,0,true,true},{"wave",1,5.8f,0,true,true},
            {"flower",3,30,0,true,true},{"flower-back",8,30,0,true,true},{"flower-edge",10,30,0,true,true},
            {"leaf",4,30,0,true,true},{"leaf-back",9,30,0,true,true},{"leaf-edge",11,30,0,true,true},
            {"backlight",3,30,2,true,true},{"opaque",3,30,2,true,false},{"leaf-light",4,30,3,true,true},
            {"stone",5,30,0,true,true},{"letters",6,30,1,true,true},{"groove",6,30,1,false,true},
            {"aerial",7,30,0,true,true},{"litter",0,30,0,true,true},
            {"flower-bud",3,0,0,true,true},{"flower-half",3,-2,0,true,true},
            {"stone-unpainted",5,30,1,false,true},{"side",5,30,0,true,true},
            {"help",1,-1,0,true,true},{"prompt",1,-1,0,true,true}
        };
        const auto& view=shots[captured++];
        seasons.set(world().island?view.season:0,true);
        display.help=std::string(view.label)=="help";
        display.clean=!display.help&&std::string(view.label)!="prompt";
        frame.pigment=view.tint;frame.transmission=view.pass;display.lighting=view.light;
        clock.time=4;clock.bloom=view.bloom;
        if(view.bloom==-2){auto a=world().layout.flowers[world().macro].bloom;clock.bloom=a.x+.5f*a.y;}
        choose(view.id);
        if(std::string(view.label)=="egrets") {
            Inst a=egrets(4.f,vec3(0),Seasons::one(0))[0];
            auto p=vec3(a.posScale);
            auto q=rotationOf(a);
            controls.camera.look(p+q*vec3(.99f,.77f,1.22f),p+q*vec3(-.028f,.04f,0),42.f);
        }
        if(std::string(view.label)=="side") {
            auto a=world().layout.stone;
            controls.camera.look(vec3(a.posScale)+rotationOf(a)*vec3(3.61f,2.05f,3.13f),vec3(a.posScale)+vec3(0,1.51f,0));
        }
        if(captured==std::size(shots))glfwSetWindowShouldClose(window,GLFW_TRUE);
        return view.label;
    }

    void composeFrame(double dt,double elapsed){
        frame.west=place==Place::WestLake?west.get():nullptr;
        frame.place=place;frame.sceneEpoch=epoch;frame.teaPassage=crossing.busy()&&crossing.object==Pick::Teapot;frame.passage=crossing.visual();
        frame.uiSeconds=float(dt);frame.pixelScale=float(frame.height)/controls.height;
        frame.hideSelection=savePhoto||initialNegative;frame.resetSelection=!drawn;
        bool hover=visitorMode()&&inside&&controls.focused&&!pointerLocked&&!controls.right&&!display.help&&
            (!controls.left||pressCandidate.pending())&&!crossing.busy()&&place!=Place::Stress;
        display.panelHover=hover?menuHit(pointerX,pointerY):-1;
        frame.printBox=previewArea();
        frame.gate=ivec4(0);
        if(frame.printBox.z>0){
            const auto& lens=wl::plates[wl::plateIndex(west->current)];
            frame.gate=lakeUI::fitGate({0,0,frame.width,frame.height},float(lens.width)/lens.height);
        }
        frame.pointer=hover&&display.panelHover<0?lakeUI::mapped(frame,pointerX,pointerY,controls.width,controls.height):Pixel{};
        frame.camera=previewCamera();frame.seconds=float(clock.time);frame.bloom=float(clock.bloom);
        frame.season=seasons.weights;frame.hand=wind.userWind();frame.inspection=display.lighting;
        frame.sun=frame.west?west->weather.sun(frame.season):world().island&&!display.lighting?daylight(frame.season).sun:keyLight(display.lighting,world());
        frame.focus=controls.mode==Controls::Mode::Orbit?length(controls.orbitTarget-controls.camera.eye):0;
        frame.aperture=frame.focus>0?1.f:0.f;
        if(touring){frame.focus=route.focus;frame.aperture=route.aperture;}
        if(focusOn){frame.focus=focusPlane;frame.aperture=1.12f;}
        if(frame.west&&west->chart){
            west->visitor=controls.camera.eye;
            frame.camera=lakeUI::chartCamera(aspect());
            frame.focus=frame.aperture=0;frame.pointer={};
        }
        if(frame.west&&west->guided){
            display.title=lakeUI::titles[west->site];display.caption=lakeUI::intent[west->site];
        }else if(frame.west){display.title.clear();display.caption.clear();}
        display.paused=controls.paused;display.initialHint=epoch==1&&!touring&&elapsed<8&&!opt.open;
        display.canRest=canRest();display.mode=controls.mode;display.season=seasons.destination;
        display.pickedFocus=focusOn;display.touring=touring;display.eco=opt.eco;
        display.notice=glfwGetTime()<notifyUntil?note:U"";
        display.volume=audio.volume();display.muted=audio.muted();display.device=audio.ready();
    }
    void presentedNow(){
        crossing.presented();
        drawn=!crossing.busy()&&!display.help&&frame.passage.x<0;
        presented=frame;logicalWidth=controls.width;logicalHeight=controls.height;
    }
#ifdef CG_PORTAL_TEST
#include "../tests/passage_gl.inl"
#endif
    void loop(Timer::time_point init) {
        if(!opt.survey.empty()){survey();return;}
#ifdef CG_MAC_INPUT_TEST
        startWindowTest(window,!opt.record.empty());
#endif
        int samples=renderer.samples();
        Meter meter(opt,renderer,world(),std::chrono::duration<double>(Timer::now()-init).count(),samples,frame,seasons.destination);
        std::ofstream cameras;
        if(!opt.snapshots.empty()){
            fs::create_directories(opt.snapshots);
            cameras.exceptions(std::ios::badbit|std::ios::failbit);
            cameras.open(opt.snapshots/"cameras.csv");
            cameras<<"label,width,height,quality,msaa,shadow,reflection_w,reflection_h,forest_seed,sim_s,bloom_s,spring,summer,autumn,winter,eye_x,eye_y,eye_z,forward_x,forward_y,forward_z,vertical_fov_deg,focus_m,aperture,exposure,sun_x,sun_y,sun_z,inspection,pigment,transmission\n"<<std::setprecision(9);
        }
        std::unique_ptr<Movie> movie;
        if(!opt.record.empty()){
            // Warm shaders and targets with the clock held. The resulting frames
            // are not recorded or included in timing-only measurements.
            frame.camera=controls.camera;frame.season=seasons.weights;
            frame.sun=daylight(frame.season).sun;
            auto w=renderer.draw(frame,world(),wind);
            overlay.draw(frame,w,wind,world(),display);
            glFinish();
            movie=std::make_unique<Movie>(opt.record,frame.width,frame.height);
        }
        double begin=glfwGetTime(),previous=begin;
        event("first loop");
        double last=begin,elapsed=0;
        auto count=0u;double average=.016;
        std::uint64_t peak=0;
        while(!glfwWindowShouldClose(window)){
            double start=glfwGetTime();
            double cpu=opt.log.empty()?-1:cpuMilliseconds();
            elapsed=start-begin;
            if(opt.seconds>0&&elapsed>=opt.seconds)break;
            // A slow software renderer may take seconds between swaps. Clear
            // stale inertia, never the new key and pointer events we are about
            // to pump. Focus loss and minimize still release every held input.
            double raw=start-previous;
            if(raw>1.){pressCandidate.cancel();wind.clearGesture(controls.paused);}
            glfwPollEvents();
            if(frame.width<=0||frame.height<=0||controls.width<=0||controls.height<=0||!controls.focused||glfwGetWindowAttrib(window,GLFW_ICONIFIED)){
                boundary();glfwWaitEventsTimeout(.08);previous=glfwGetTime();continue;
            }
            double dt=Clock::timestep(raw,discontinuity);
            discontinuity=false;previous=start;
            std::string label;
            if(!track.cues.empty())track.update(elapsed,*this);
            if(place==Place::Islet&&!lakeReady&&!lakeError&&
               (distance(controls.camera.eye,potCenter())<5.15f||crossing.object==Pick::Teapot))requestLake();
            if(!lakeReady&&!lakeError&&(incoming.valid()||west))pumpLake();
            if(crossing.busy())advancePassage(dt);
            else if(!opt.snapshots.empty()){label=inspection();dt=0;}
            else {
                if(opt.smoke)smoke(elapsed,dt);
                else if(opt.scenario=="visit")visit(elapsed,dt);
                if(touring){
                    resizeGrove();
                    if(opt.tour)tourTime=elapsed;else tourTime+=dt;
                    double total=shoreline?Tour::walkDuration:opt.scenario=="proof"?Tour::demonstration:
                                 opt.scenario=="journey"?PetalJourney::duration:Tour::duration;
                    if(tourTime>=total)endTour();
                    else{
                        route.move(shoreline?"shore":opt.scenario,tourTime,dt,controls,clock,world(),wind,display,frame,seasons);
                        if(route.dip)touch(.48*controls.width,.73*controls.height);
                    }
                }else if(place==Place::WestLake){
                    if(west->guided&&!controls.paused)west->tour(controls,seasons,float(dt));
                }else if(!opt.smoke&&opt.scenario!="visit"){
                    if(opt.scenario=="climate"&&world().island){
                        int target=int((elapsed+3.5)/4.)%4;
                        if(seasons.destination!=target)season(target);
                    }
                    if(!opt.tour)exercise(opt.scenario,elapsed,dt,controls,clock,world(),display,requested);
                }
            }
            resizeGrove();
            if(qualityToggle){
                qualityToggle=false;opt.eco=!opt.eco;invalidate();
                renderer.setQuality(opt.eco,opt.msaa?opt.msaa:4);
                samples=renderer.samples();
                event(std::string("quality ")+(opt.eco?"eco":"full")+" samples "+std::to_string(samples));
                notify(opt.eco?U"均衡档    ·    K 恢复艺术档":U"艺术档    ·    K 切换均衡档");
            }
            bool physical=!touring&&!opt.smoke&&opt.scenario=="live";
            auto input=crossing.busy()?WindInput{}:
                place==Place::WestLake?west->control(controls,float(dt),physical?raw:dt):
                controls.step(dt,world().field,physical?raw:dt,world().island.get(),place==Place::Grove?&world():nullptr);
            if(dollyPending){
                if(distance(smokeBefore,controls.camera.eye)<.3f)throw std::runtime_error("Wheel did not dolly");
                dollyPending=false;event("wheel displacement verified");
            }
            if(!controls.paused&&!crossing.busy()){
                seasons.advance(dt);
                if(bloomPending&&seasons.transition>=1){
                    clock.start();bloomPending=false;event("bloom resumed");
                }
                clock.advance(dt);
                if(place==Place::WestLake)west->update(controls,float(dt),float(clock.time),seasons.weights);
                if(frame.west&&place==Place::WestLake)
                    west->weather.gust+=glm::dvec2(wl::xz(wind.userWind()))*dt;
                wind.update(dt,float(clock.time),seasons.weights.x>.9999f?float(clock.bloom):-1.f,controls.camera.eye,input,world().field,world().layout.flowers,world().island.get());
            }
            if(touring&&route.following){
                if(const auto* body=route.petal.follow(controls,clock,world(),wind)){
                    route.captured=true;
                    tracePetal(elapsed,*body);
                }
                route.focus=route.petal.focus;route.aperture=1.f;
            }
            composeFrame(dt,elapsed);
            if(opt.sound&&(audio.ready()||!opt.record.empty()||!opt.wave.empty())){
                const auto& c=frame.west&&west->chart?controls.camera:frame.camera;
                vec3 shore=world().island?world().island->closestWater(c.eye):vec3(0);
                SoundState sound{c.eye,c.right(),shore,frame.season,controls.paused,
                    controls.mode==Controls::Mode::Walk,bool(world().island),epoch,
                    crossing.busy()?crossing.serial:0,float(crossing.time)};
                if(frame.west){
                    auto& a=sound.lake;auto& w=west->weather;auto& b=west->cruise;
                    a.live=true;a.wind=w.windSpeed;a.sheltered=west->shelter(c.eye);
                    a.rain=w.cover.y;a.snow=w.cover.w;a.fog=w.cover.z;
                    a.wet=w.wet;a.snowpack=w.snow;
                    auto& trail=west->trail;
                    a.paced=true;a.sole=trail.last;a.soleSerial=trail.serial;
                    a.soleSheltered=trail.sheltered;a.soleStone=trail.stone;
                    a.brightness=1.f-w.light.z;
                    a.bird=west->bird;a.chime=west->bell;a.bellAge=wl::strike(west->bellAge).sinceContact;a.bellSerial=west->bellSerial;
                    if(a.bellAge<15.f)a.obstruction=west->obstruction(a.chime,c.eye);
                    a.tapSerial=west->tapSerial;
                    a.cat=west->cat;a.catSerial=west->catSerial;
                    if(!west->rings.empty())a.splash=wl::at(vec2(west->rings.back()),0);
                    vec2 p=wl::xz(c.eye);
                    a.stone=wl::pathDistance(p)<.2f||west->surface(p)>wl::ground(p)+.07f;
                    float range=std::max(.0f,wl::bankDistance(p));
                    sound.shore=wl::at(p+vec2(0,range),0);
                    if(b.aboard){a.boat=abs(b.speed);a.stroke=b.paddle;}
                }
                audio.update(elapsed,sound,wind);
            }
            display.frameMs=float(average*1000);
            if(savePlate>=0)takePlate(std::exchange(savePlate,-1));
            preparePreview();
            const unsigned* queries=meter.begin();
            if(extraX||extraY){
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glClear(GL_COLOR_BUFFER_BIT);
            }
            Work r=renderer.draw(frame,world(),wind,queries);
            initialNegative=false;
            resolveOrigin();
            display.selection=renderer.selectionMap();
            if(savePhoto){
                savePhoto=false;
                try{
                    auto path=postcard(opt.album,frame,renderer,opt.eco,controls,seasons);
                    event("photo "+path.u8string());
                    notify(U"留影已保存    ·    图片 / 壶中西湖");
                }catch(const std::exception& ex){
                    std::cerr<<"Could not save photograph: "<<ex.what()<<'\n';
                    notify(U"保存失败，请检查图片文件夹");
                    if(opt.smoke)throw;
                }
            }
            if(frame.printBox.z>0){
                // Finish once at window resolution, then scale that same
                // gate for the unobscured, interactive view beside the card.
                previewTarget.present(frame.gate,frame.printBox);
                frame.deliver=0;
                if(frame.pointer)frame.pointer=mapCursor(pointerX,pointerY,controls.width,controls.height,frame.width,frame.height);
            }
            display.pointer=opt.pointer&&inside&&!pointerLocked?
                vec2(pointerX/controls.width,pointerY/controls.height):vec2(-1);
            display.pressing=controls.left;
            unsigned ui=overlay.draw(frame,r,wind,world(),display);
            r.draws+=display.batches;r.triangles+=ui;
            meter.end();
            if(mark>=0){
                if(!opt.stills.empty()){
                    fs::create_directories(opt.stills);
                    auto stem=std::to_string(mark);
                    saveFrame(opt.stills/(stem+".ppm"),frame.width,frame.height);
                    auto state=renderer.selectionSample();
                    event("still "+stem+" world "+placeName(place)+" amount "+std::to_string(state.r)+
                          " hit "+std::to_string(state.a)+" mist "+std::to_string(frame.passage.x));
                }
                mark=-1;
            }
            if(!label.empty()){
                saveFrame(opt.snapshots/(label+".ppm"),frame.width,frame.height);
                auto e=frame.camera.eye,d=frame.camera.forward();
                cameras<<label<<','<<frame.width<<','<<frame.height<<','<<(opt.eco?"eco":"full")<<','
                       <<samples<<','<<renderer.shadowSize()<<','<<r.reflectW<<','<<r.reflectH<<','<<forestSeed<<','
                       <<frame.seconds<<','<<frame.bloom<<','<<frame.season.x<<','<<frame.season.y<<','<<frame.season.z<<','<<frame.season.w<<','
                       <<e.x<<','<<e.y<<','<<e.z<<','<<d.x<<','<<d.y<<','<<d.z<<','<<frame.camera.fov<<','
                       <<frame.focus<<','<<frame.aperture<<','<<frame.exposure*daylight(frame.season).exposure<<','
                       <<frame.sun.x<<','<<frame.sun.y<<','<<frame.sun.z<<','<<frame.inspection<<','<<frame.pigment<<','<<frame.transmission<<'\n';
            }
            if(!opt.capture.empty()&&elapsed>=opt.captureAt){
                saveFrame(opt.capture,frame.width,frame.height);
                std::cout<<"Captured t="<<elapsed<<" visible="<<r.visible<<" framesize="<<frame.width<<"x"<<frame.height
                         <<" airborne="<<wind.stats().flying<<'\n';
                opt.capture.clear();
                if(opt.seconds==0)glfwSetWindowShouldClose(window,GLFW_TRUE);
            }
            if(movie){
                int w,h;glfwGetFramebufferSize(window,&w,&h);
                if(w<frame.width||h<frame.height||frame.width!=opt.width||frame.height!=opt.height)
                    throw std::runtime_error("Movie requires a fixed-size image viewport");
                movie->capture(elapsed);
            }
            GLenum glError=glGetError();
            if(glError!=GL_NO_ERROR)throw std::runtime_error("OpenGL error "+std::to_string(glError));
            if(cpu>=0)cpu=cpuMilliseconds()-cpu;
            double swap=glfwGetTime();
            glfwSwapBuffers(window);
            double end=glfwGetTime();
            if(count==0)std::cout<<"First swap "<<std::chrono::duration<double,std::milli>(Timer::now()-init).count()<<" ms after launch"<<std::endl;
            average=.96*average+.04*(end-start);
            peak=std::max<std::uint64_t>(peak,wind.stats().flying);
            if(!opt.log.empty()){
                Metric sample{elapsed,(end-last)*1000,(swap-start)*1000,(end-swap)*1000,clock.time,clock.bloom,
                       -1,frame.width,frame.height,int(world().layout.trees.size()),r,frame.hand,frame.camera.eye,wind.stats(),
                       frame.season,int(controls.mode),audio.active(),audio.events(),cpu,frame.camera.forward(),
                       frame.camera.fov,frame.focus,frame.aperture,controls.paused,frame.transmission,frame.pigment,display.lighting,
                       place,epoch,crossing.busy()?crossing.serial:0,frame.passage.x,renderer.meshArrays(),renderer.residentBlocks(),
                       frame.pointer.x,frame.pointer.y,seasons.transition,bloomPending};
                sample.siteSeed=forestSeed;
                if(frame.west){
                    auto& model=*frame.west;auto& a=model.weather;
                    sample.station=model.current;sample.siteSeed=wl::seed;sample.site=model.site;
                    sample.sky=a.sky;sample.hour=a.hour;sample.aboard=model.cruise.aboard;
                    sample.sheltered=model.shelter(controls.camera.eye);sample.wet=a.wet;sample.snow=a.snow;
                    sample.breeze=a.windSpeed;sample.fetch=float(a.fetch);
                    sample.boatPosition=model.cruise.distance;sample.vesselSpeed=model.cruise.speed;
                    sample.visibility=a.visibility;sample.bell=model.bellAge;sample.cover=a.cover;sample.light=a.light;
                    sample.leavesInAir=model.aloft;sample.leavesOnLake=model.afloat;sample.rings=unsigned(model.rings.size());
                }
                meter.add(sample);
            }
            if(responsePending){
                event("passage "+std::to_string(crossing.serial)+" first response swap");
                responsePending=false;
            }
            if(crossing.phase==Passage::Phase::Landing)
                event("passage "+std::to_string(crossing.serial)+" first target swap");
            presentedNow();
            last=end;
            if(count%120==0&&opt.smoke)event("smoke draw "+std::to_string(count));
            ++count;
        }
        cursor(false);
        if(movie)movie->finish(elapsed);
        audio.finish(elapsed);
        event("audio ready "+std::to_string(int(audio.ready()))+" events "+std::to_string(audio.events())+
              " playback_samples "+std::to_string(audio.playbackFrames()));
        if(!opt.capture.empty())throw std::runtime_error("Capture time was not reached");
        meter.save();
        std::cout<<"Completed frames="<<count<<" wall="<<elapsed<<" peak_flying="<<peak
                 <<" released="<<wind.stats().released<<" tracked="<<route.captured<<" GL_errors=0\n";
        if(opt.smoke&&opt.seconds>=7&&peak==0)throw std::runtime_error("Input smoke did not release petals");
        glfwSetWindowUserPointer(window,nullptr);
    }
};
}
int run(int argc,char** argv){
    auto init=Timer::now();
    Options options(argc,argv);
    auto root=executableDirectory(fs::u8path(argv[0]))/"assets";
    if(!options.verify.empty()){verifyAssets(root,options.verify);return 0;}
    glfwSetErrorCallback([](int id,const char* text){std::cerr<<"GLFW "<<id<<": "<<text<<'\n';});
#ifdef __APPLE__
    // Assets are anchored to the executable. Keep the caller's working
    // directory for relative slates, event logs, photos and movie outputs.
    // A signed .app must never become the default capture destination.
    glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES,GLFW_FALSE);
#endif
    if(!glfwInit())throw std::runtime_error("Cannot initialise GLFW");
    struct Terminate {~Terminate(){glfwTerminate();}} terminate;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES,0); // Multisampling belongs to the HDR world, not the HUD.
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    // WGL can retain the initial drawable until the first buffer swap even
    // when GLFW already reports the new client extent. Hidden survey, photo
    // and movie jobs read that first back buffer. Size it before creation.
#ifdef _WIN32
    // Window frame constraints otherwise crop even an invisible 1080p
    // export to the desktop work area on small monitors.
    if(options.hidden)glfwWindowHint(GLFW_DECORATED,GLFW_FALSE);
    const int initialWidth=options.width,initialHeight=options.height;
#else
    // Cocoa needs a small probe window to discover the screen backing scale.
    constexpr int initialWidth=960,initialHeight=540;
#endif
    std::unique_ptr<GLFWwindow,decltype(&glfwDestroyWindow)> window(
        glfwCreateWindow(initialWidth,initialHeight,title,nullptr,nullptr),glfwDestroyWindow);
    if(!window)throw std::runtime_error("OpenGL 3.3 Core is required. Check your graphics driver.");
    auto* w=window.get();glfwMakeContextCurrent(w);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("OpenGL function loading failed");
    glfwSwapInterval(options.vsync?1:0);
    int fw,fh;glfwGetFramebufferSize(w,&fw,&fh);
    const bool exact=options.fixedPixels();
    auto points=[&](double extent){return int(exact?std::ceil(extent):std::round(extent));};
    int width=points(double(initialWidth)*options.width/std::max(fw,1));
    int height=points(double(initialHeight)*options.height/std::max(fh,1));
    if(options.scenario=="live"&&!options.tour&&options.restore.empty()&&options.record.empty()&&options.capture.empty()&&options.survey.empty()&&options.log.empty()&&options.snapshots.empty()&&!options.smoke){
        int x,y,sw,sh;glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(),&x,&y,&sw,&sh);
        float fit=std::min({1.f,.90f*sw/width,.88f*sh/height});
        width=int(width*fit);height=int(height*fit);
    }
    glfwSetWindowSize(w,width,height);
    if(!options.hidden)glfwShowWindow(w);
    glfwPollEvents();glfwGetFramebufferSize(w,&fw,&fh);
    glfwGetWindowSize(w,&width,&height);
    std::cout<<"West Lake "<<WESTLAKE_SOURCE_ID<<" | "<<glGetString(GL_VENDOR)<<" | "<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)
             <<" | logical "<<width<<"x"<<height<<" -> framebuffer "<<fw<<"x"<<fh<<std::endl;
    Session app(options,w,root,makeStone(root));
#ifdef CG_PORTAL_TEST
    (void)init;
    app.portalChecks();
#else
    app.loop(init);
#endif
    return 0;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t** wide) try {
    std::vector<std::string> names;
    std::vector<char*> pointers;
    for(int i=0;i<argc;++i)names.push_back(std::filesystem::path(wide[i]).u8string());
    for(auto& name:names)pointers.push_back(name.data());
    char** argv=pointers.data();
#else
int main(int argc,char**argv) try {
#endif
    return grove::run(argc,argv);
} catch(const std::exception& e){
    std::cerr<<"West Lake in a Teapot: "<<e.what()<<std::endl;
#ifdef _WIN32
    if(argc==1){
        int count=MultiByteToWideChar(CP_UTF8,0,e.what(),-1,nullptr,0);
        std::wstring message(std::max(1,count),L'\0');
        MultiByteToWideChar(CP_UTF8,0,e.what(),-1,message.data(),count);
        MessageBoxW(nullptr,message.c_str(),L"CGFinalProject",MB_ICONERROR|MB_OK);
    }
#endif
    return 1;
}
