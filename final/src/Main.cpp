#include "Experiment.hpp"
#include "Audio.hpp"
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
#ifdef _WIN32
#include <windows.h>
#endif

namespace grove {
#ifdef CG_MAC_INPUT_TEST
void startWindowTest();
#endif
namespace {
using namespace glm;
using Timer=std::chrono::steady_clock;
constexpr char title[]=u8"桃花源 · 一屿四时    /    Peach Blossom Spring";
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
    if(o.record.empty()||!o.sound)return {};
    auto path=o.record;path+=".wav";
    if(path.has_parent_path())fs::create_directories(path.parent_path());
    return path;
}
struct Session {
    Options opt;
    GLFWwindow* window;
    Garden garden;
    Wind wind;
    Renderer renderer;
    Overlay overlay;
    Audio audio;
    Seasons seasons;
    Controls controls;
    Display display;
    Clock clock;
    Frame frame;
    Tour route;
    bool touring=false,discontinuity=true,autoRun=false;
    int requested=-1;
    bool bloomPending=false,savePhoto=false,focusOn=false,armed=false,drawn=false;
    float focusPlane=1.f;
    double pressTime=0,originX=0,originY=0,notifyUntil=0;
    std::u32string note;
    void notify(std::u32string message,double seconds=2.6){
        note=std::move(message);notifyUntil=glfwGetTime()+seconds;
    }
    bool canRest()const{
        vec3 p=controls.camera.eye;
        return garden.island&&distance(vec2(p.x,p.z),hall)<1.69f&&p.y>deck+.32f&&p.y<deck+2.26f;
    }
    int preset=1;
    double lastSwitch=0,tourTime=0,resetAt=0;
    vec3 smokeBefore{};bool dollyPending=false;
    std::size_t captured=0;
    std::ofstream events,tracking;
    bool pointerLocked=false,firstRelative=false;

    Session(Options o,GLFWwindow* win,const fs::path& dir):
        opt(std::move(o)),window(win),garden(opt.trees),wind(4096),
        renderer(dir,garden,opt.eco,opt.cache,opt.msaa),overlay(dir),
        audio(opt.sound&&!opt.hidden&&opt.snapshots.empty(),waveFile(opt)){
        seasons.set(garden.island?opt.season:0,true);
        autoRun=opt.hidden||opt.smoke||opt.tour||!opt.snapshots.empty()||!opt.record.empty()||!opt.capture.empty()||opt.scenario!="live";
        frame.pigment=opt.pigment;frame.transmission=opt.transmission;display.lighting=opt.light;
        display.clean=opt.clean;
        if(opt.open)clock.bloom=garden.layout.lastBloom+2;
        wind.reset(garden.layout.flowers);
        choose(opt.view);
        if(opt.tour)startTour();
        glfwGetWindowSize(window,&controls.width,&controls.height);
        glfwGetFramebufferSize(window,&frame.width,&frame.height);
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
        std::cout<<"Geometry trees="<<garden.layout.trees.size()<<" flowers="<<garden.layout.flowers.size()
                 <<" leaves="<<garden.layout.leaves.size()<<" lastBloom="<<garden.layout.lastBloom
                 <<" macro="<<garden.macro<<" leaf="<<garden.leaf<<" particleCapacity="<<wind.capacity()<<'\n';
        for(unsigned i=0;i<prototypes;++i){
            auto& a=garden.shapes[i];
            std::cout<<"prototype="<<i<<" flowers="<<a.flowers.size()<<" leaves="<<a.leaves.size()
                     <<" wood="<<a.wood[0].indices.size()/3<<','<<a.wood[1].indices.size()/3<<','<<a.wood[2].indices.size()/3<<'\n';
        }
        install();
    }
    void event(const std::string& label){
        if(events.is_open())events<<std::fixed<<std::setprecision(6)<<glfwGetTime()<<" "<<label<<'\n';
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
        preset=id;armed=false;focusOn=false;
        controls.closeUp=id==3||id==4||(id>=8&&id<=11);
        controls.camera=viewFor(id,garden,float(clock.time),wind.userWind());
        controls.mode=Controls::Mode::Flight;
        if(garden.island&&id==1)controls.setOrbit();
        controls.clearPointer();event("camera "+std::to_string(id));
    }
    void startTour(){
        boundary();
        if(!garden.island)requested=0;
        route={};tourTime=0;touring=true;controls.paused=false;
        bloomPending=false;seasons.set(0,true);focusOn=false;
        controls.mode=Controls::Mode::Flight;controls.closeUp=false;
        note.clear();event("tour start");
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
    void boundary(){
        cursor(false);armed=false;controls.cancelAll();wind.clearGesture();discontinuity=true;
    }
    void replay(){
        cursor(false);
        clock.bloom=0;wind.reset(garden.layout.flowers);controls.paused=false;
        controls.clearPointer();discontinuity=true;event("reset");
    }
#include "Visitor.inl"
    static Session& get(GLFWwindow* w){return *static_cast<Session*>(glfwGetWindowUserPointer(w));}
    void install(){
        glfwSetWindowUserPointer(window,this);
        glfwSetKeyCallback(window,[](GLFWwindow*w,int key,int,int action,int){get(w).key(key,action);});
        glfwSetMouseButtonCallback(window,[](GLFWwindow*w,int b,int action,int){
            double x,y;glfwGetCursorPos(w,&x,&y);get(w).button(b,action,x,y);
        });
        glfwSetCursorPosCallback(window,[](GLFWwindow*w,double x,double y){get(w).motion(x,y);});
        glfwSetScrollCallback(window,[](GLFWwindow*w,double,double value){get(w).wheel(value);});
        glfwSetWindowFocusCallback(window,[](GLFWwindow*w,int yes){
            auto& s=get(w);
            if(!s.autoRun||(s.opt.tour&&!s.touring&&!s.opt.hidden)){
                s.controls.focused=yes!=0;s.boundary();s.event("focus "+std::to_string(yes));
            }
        });
        glfwSetCursorEnterCallback(window,[](GLFWwindow*w,int){
            auto& s=get(w);
            if(!s.touring&&!s.pointerLocked){
                // Restoring the cursor can emit enter/leave after button-up.
                // Discard just the old rotation anchor and let the gust decay.
                auto& c=s.controls;
                s.armed=false;c.left=c.sampled=false;c.dx=c.dy=0;
            }
        });
        glfwSetWindowSizeCallback(window,[](GLFWwindow*w,int width,int height){
            auto& s=get(w);s.controls.width=width;s.controls.height=height;s.boundary();s.event("window "+std::to_string(width)+" "+std::to_string(height));
        });
        glfwSetFramebufferSizeCallback(window,[](GLFWwindow*w,int width,int height){
            auto& s=get(w);s.frame.width=width;s.frame.height=height;s.boundary();s.event("framebuffer "+std::to_string(width)+" "+std::to_string(height));
        });
    }
    void tracePetal(double t,const Inst& body){
        if(!tracking.is_open())return;
        auto& e=route.petal.source;
        auto& field=garden.field;
        auto p=body.posScale,q=body.rotation;
        float gap=1.e6f;
        static std::array<Mesh,5> surfaces{
            makePetal(0,0),makePetal(0,1),makePetal(0,2),makePetal(0,3),makePetal(0,4)};
        for(auto& v:surfaces.at(e.part).vertices){
            auto location=vec3(p)+rotationOf(body)*(v.p*p.w);
            gap=std::min(gap,location.y-field.heightAt(location.x,location.z).value_or(-1.e6f));
        }
        vec3 centre=vec3(p)+rotationOf(body)*(vec3(.03f,.003f,0)*p.w);
        float solid=garden.island?garden.island->surface(centre.x,centre.z):field.heightAt(centre.x,centre.z).value_or(-15.f);
        float lake=lakeHeight({centre.x,centre.z},float(clock.time),wind.userWind());
        unsigned splashes=0;
        for(auto& splash:wind.frameSplashes())if(splash.id==e.id)++splashes;
        tracking<<t<<','<<clock.time<<','<<e.id<<','<<e.flower<<','<<e.part<<','<<e.time<<','
                <<int(garden.layout.flowers.at(e.flower).bloom.w)<<','<<p.x<<','<<p.y<<','<<p.z<<','<<p.w<<','
                <<q.x<<','<<q.y<<','<<q.z<<','<<q.w<<','<<wind.groundedAge(e.id)<<','<<gap<<','
                <<e.pose.posScale.x<<','<<e.pose.posScale.y<<','<<e.pose.posScale.z<<','
                <<centre.x<<','<<centre.y<<','<<centre.z<<','<<wind.floatingAge(e.id)<<','
                <<centre.y-lake<<','<<centre.y-solid<<','<<splashes<<','<<clock.time-8.<<'\n';
    }
    void resizeGrove(){
        if(requested<0)return;
        double begin=glfwGetTime();
        bool wasOpen=clock.bloom>=garden.layout.lastBloom;
        garden.plant(requested);
        renderer.reloadTerrain(garden);
        wind.reset(garden.layout.flowers);
        if(wasOpen)clock.bloom=garden.layout.lastBloom+1;
        seasons.set(0,true);bloomPending=false;
        display.lighting=0;frame.pigment=true;frame.transmission=true;
        choose(requested?7:1);
        boundary();
        lastSwitch=(glfwGetTime()-begin)*1000;
        event("scale "+std::to_string(requested)+" cpu_ms "+std::to_string(lastSwitch));
        requested=-1;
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
        if(at(1.85)){key(GLFW_KEY_P,GLFW_PRESS);key(GLFW_KEY_3,GLFW_PRESS);clock.bloom=garden.layout.lastBloom+1;}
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
        if(opt.seconds>=17&&garden.island){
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
        if(opt.seconds>=17&&at(16.8)&&!garden.island)throw std::runtime_error("Did not restore island");
        resetAt=t;
    }
    std::string inspection() {
        struct Shot { const char* label;int id; float bloom; int light;bool tint,pass; int season=0; };
        static const Shot shots[]={
            {"summer",1,30,0,true,true,1},{"autumn",1,30,0,true,true,2},{"winter",1,30,0,true,true,3},
            {"lotus",26,30,0,true,true,1},{"lotus-detail",27,30,0,true,true,1},{"summer-path",18,30,0,true,true,1},{"fall-path",18,30,0,true,true,2},
            {"winter-stairs",12,30,0,true,true,3},{"winter-eave",14,30,0,true,true,3},{"winter-tea",23,30,0,true,true,3},
            {"winter-elder",16,30,0,true,true,3},{"winter-grove",2,30,0,true,true,3},{"autumn-rear",15,30,0,true,true,2},
            {"bell",21,30,0,true,true},{"ceiling",22,30,0,true,true},{"tea",23,30,0,true,true},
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
        seasons.set(garden.island?view.season:0,true);
        display.help=std::string(view.label)=="help";
        display.clean=!display.help&&std::string(view.label)!="prompt";
        frame.pigment=view.tint;frame.transmission=view.pass;display.lighting=view.light;
        clock.time=4;clock.bloom=view.bloom;
        if(view.bloom==-2){auto a=garden.layout.flowers[garden.macro].bloom;clock.bloom=a.x+.5f*a.y;}
        choose(view.id);
        if(std::string(view.label)=="side") {
            auto a=garden.layout.stone;
            controls.camera.look(vec3(a.posScale)+rotationOf(a)*vec3(3.61f,2.05f,3.13f),vec3(a.posScale)+vec3(0,1.51f,0));
        }
        if(captured==std::size(shots))glfwSetWindowShouldClose(window,GLFW_TRUE);
        return view.label;
    }

    void loop(Timer::time_point init) {
#ifdef CG_MAC_INPUT_TEST
        startWindowTest();
#endif
        int samples=renderer.samples();
        Meter meter(opt,renderer,garden,std::chrono::duration<double>(Timer::now()-init).count(),samples);
        std::unique_ptr<Movie> movie;
        if(!opt.record.empty()){
            // Warm shaders and targets with the clock held. The resulting frames
            // are not recorded or included in timing-only measurements.
            frame.camera=controls.camera;frame.season=seasons.weights;
            frame.sun=daylight(frame.season).sun;
            auto w=renderer.draw(frame,garden,wind);
            overlay.draw(frame,w,wind,garden,display);
            glFinish();
            movie=std::make_unique<Movie>(opt.record,frame.width,frame.height);
        }
        double begin=glfwGetTime(),previous=begin;
        double last=begin,elapsed=0;
        auto count=0u;double average=.016;
        std::uint64_t peak=0;
        while(!glfwWindowShouldClose(window)){
            double start=glfwGetTime();
            double cpu=opt.log.empty()?-1:cpuMilliseconds();
            elapsed=start-begin;
            if(opt.seconds>0&&elapsed>=opt.seconds)break;
            glfwPollEvents();
            if(frame.width<=0||frame.height<=0||(!autoRun&&!controls.focused)||glfwGetWindowAttrib(window,GLFW_ICONIFIED)){
                boundary();glfwWaitEventsTimeout(.08);previous=glfwGetTime();continue;
            }
            double raw=start-previous;
            double dt=Clock::timestep(raw,discontinuity);
            if(raw>1.){cursor(false);controls.cancelAll();wind.clearGesture();}
            discontinuity=false;previous=start;
            std::string label;
            if(!opt.snapshots.empty()){label=inspection();dt=0;}
            else {
                if(opt.smoke)smoke(elapsed,dt);
                if(touring){
                    resizeGrove();
                    if(opt.tour)tourTime=elapsed;else tourTime+=dt;
                    double total=opt.scenario=="proof"?Tour::demonstration:
                                 opt.scenario=="journey"?PetalJourney::duration:Tour::duration;
                    if(tourTime>=total)endTour();
                    else{
                        route.move(opt.scenario,tourTime,dt,controls,clock,garden,wind,display,frame,seasons);
                        if(route.dip)touch(.48*controls.width,.73*controls.height);
                    }
                }else if(!opt.smoke){
                    if(opt.scenario=="climate"&&garden.island){
                        int target=int((elapsed+3.5)/4.)%4;
                        if(seasons.destination!=target)season(target);
                    }
                    if(!opt.tour)exercise(opt.scenario,elapsed,dt,controls,clock,garden,display,requested);
                }
            }
            resizeGrove();
            bool physical=!touring&&!opt.smoke&&opt.scenario=="live";
            auto input=controls.step(dt,garden.field,physical?raw:dt,garden.island.get());
            if(dollyPending){
                if(distance(smokeBefore,controls.camera.eye)<.3f)throw std::runtime_error("Wheel did not dolly");
                dollyPending=false;event("wheel displacement verified");
            }
            if(!controls.paused){
                seasons.advance(dt);
                if(bloomPending&&seasons.transition>=1){
                    clock.start();bloomPending=false;event("bloom resumed");
                }
                clock.advance(dt);
                wind.update(dt,float(clock.time),seasons.weights.x>.9999f?float(clock.bloom):-1.f,controls.camera.eye,input,garden.field,garden.layout.flowers,garden.island.get());
            }
            if(touring&&route.following){
                if(const auto* body=route.petal.follow(controls,clock,garden,wind)){
                    route.captured=true;
                    tracePetal(elapsed,*body);
                }
                route.focus=route.petal.focus;route.aperture=1.f;
            }
            frame.camera=controls.camera;frame.seconds=float(clock.time);frame.bloom=float(clock.bloom);
            frame.season=seasons.weights;frame.hand=wind.userWind();frame.inspection=display.lighting;
            frame.sun=garden.island&&!display.lighting?daylight(frame.season).sun:keyLight(display.lighting,garden);
            frame.focus=controls.mode==Controls::Mode::Orbit?length(controls.orbitTarget-controls.camera.eye):0;
            frame.aperture=frame.focus>0?1.f:0.f;
            if(touring){frame.focus=route.focus;frame.aperture=route.aperture;}
            if(focusOn){frame.focus=focusPlane;frame.aperture=1.12f;}
            display.paused=controls.paused;display.initialHint=!touring&&elapsed<8&&!opt.open;
            display.canRest=canRest();display.mode=controls.mode;display.season=seasons.destination;
            display.pickedFocus=focusOn;display.touring=touring;display.eco=opt.eco;
            display.notice=glfwGetTime()<notifyUntil?note:U"";
            display.volume=audio.volume();display.muted=audio.muted();display.device=audio.ready();
            if(opt.sound&&(audio.ready()||!opt.record.empty())){
                const auto& c=frame.camera;
                vec3 shore=garden.island?garden.island->closestWater(c.eye):vec3(0);
                audio.update(elapsed,{c.eye,c.right(),shore,frame.season,controls.paused,
                    controls.mode==Controls::Mode::Walk,bool(garden.island)},wind);
            }
            display.frameMs=float(average*1000);
            const unsigned* queries=meter.begin();
            Work r=renderer.draw(frame,garden,wind,queries);
            drawn=true;
            if(savePhoto){
                savePhoto=false;
                try{
                    auto path=postcard(opt.album,frame,renderer,opt.eco);
                    event("photo "+path.u8string());
                    notify(U"留影已保存    ·    图片 / 一屿四时");
                }catch(const std::exception& ex){
                    std::cerr<<"Could not save photograph: "<<ex.what()<<'\n';
                    notify(U"保存失败，请检查图片文件夹");
                    if(opt.smoke)throw;
                }
            }
            unsigned ui=overlay.draw(frame,r,wind,garden,display);r.draws+=ui>0;r.triangles+=ui;
            meter.end();
            if(!label.empty())saveFrame(opt.snapshots/(label+".ppm"),frame.width,frame.height);
            if(!opt.capture.empty()&&elapsed>=opt.captureAt){
                saveFrame(opt.capture,frame.width,frame.height);
                std::cout<<"Captured t="<<elapsed<<" visible="<<r.visible<<" framesize="<<frame.width<<"x"<<frame.height
                         <<" airborne="<<wind.stats().flying<<'\n';
                opt.capture.clear();
                if(opt.seconds==0)glfwSetWindowShouldClose(window,GLFW_TRUE);
            }
            if(movie){
                int w,h;glfwGetFramebufferSize(window,&w,&h);
                if(w!=opt.width||h!=opt.height)throw std::runtime_error("Movie requires a fixed-size framebuffer");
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
            meter.add({elapsed,(end-last)*1000,(swap-start)*1000,(end-swap)*1000,clock.time,clock.bloom,
                       -1,frame.width,frame.height,int(garden.layout.trees.size()),r,frame.hand,frame.camera.eye,wind.stats(),
                       frame.season,int(controls.mode),audio.active(),audio.events(),cpu,frame.camera.forward(),
                       frame.camera.fov,frame.focus,frame.aperture,controls.paused,frame.transmission,frame.pigment,display.lighting});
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
    if(!glfwInit())throw std::runtime_error("Cannot initialise GLFW");
    struct Terminate {~Terminate(){glfwTerminate();}} terminate;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES,0); // Multisampling belongs to the HDR world, not the HUD.
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    std::unique_ptr<GLFWwindow,decltype(&glfwDestroyWindow)> window(glfwCreateWindow(960,540,title,nullptr,nullptr),glfwDestroyWindow);
    if(!window)throw std::runtime_error("OpenGL 3.3 Core is required. Check your graphics driver.");
    auto* w=window.get();glfwMakeContextCurrent(w);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("OpenGL function loading failed");
    glfwSwapInterval(options.vsync?1:0);
    int fw,fh;glfwGetFramebufferSize(w,&fw,&fh);
    int width=int(std::round(960.*options.width/std::max(fw,1))),height=int(std::round(540.*options.height/std::max(fh,1)));
    if(options.scenario=="live"&&!options.tour&&options.log.empty()&&options.snapshots.empty()&&!options.smoke){
        int x,y,sw,sh;glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(),&x,&y,&sw,&sh);
        float fit=std::min({1.f,.90f*sw/width,.88f*sh/height});
        width=int(width*fit);height=int(height*fit);
    }
    glfwSetWindowSize(w,width,height);
    if(!options.hidden)glfwShowWindow(w);
    glfwPollEvents();glfwGetFramebufferSize(w,&fw,&fh);
    glfwGetWindowSize(w,&width,&height);
    std::cout<<glGetString(GL_VENDOR)<<" | "<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)
             <<" | logical "<<width<<"x"<<height<<" -> framebuffer "<<fw<<"x"<<fh<<std::endl;
    Session app(options,w,root);
    app.loop(init);
    return 0;
}
}
#ifdef _MSC_VER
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
    std::cerr<<"Peach Blossom Spring: "<<e.what()<<std::endl;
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
