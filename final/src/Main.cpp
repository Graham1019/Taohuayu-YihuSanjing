#include "Experiment.hpp"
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
constexpr char title[]=u8"桃花源  ·  Peach Blossom Spring";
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
    Garden g(24);
    out<<"stone_vertices="<<rock.vertices.size()<<" trees="<<g.layout.trees.size()
       <<" flowers="<<g.layout.flowers.size()<<" leaves="<<g.layout.leaves.size()<<"\n";
    if(!out)throw std::runtime_error("Failed asset inspection");
}

struct Session {
    Options opt;
    GLFWwindow* window;
    Garden garden;
    Wind wind;
    Renderer renderer;
    Overlay overlay;
    Controls controls;
    Display display;
    Clock clock;
    Frame frame;
    Tour route;
    bool touring=false,discontinuity=true,autoRun=false;
    unsigned requested=0;
    int preset=1;
    double lastSwitch=0,tourTime=0,resetAt=0;
    vec3 smokeBefore{};bool dollyPending=false;
    std::size_t captured=0;
    std::ofstream events,tracking;
    bool pointerLocked=false,firstRelative=false;

    Session(Options o,GLFWwindow* win,const fs::path& dir):
        opt(std::move(o)),window(win),garden(opt.trees),wind(4096),
        renderer(dir,garden,opt.eco,opt.cache,opt.msaa),overlay(dir){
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
                tracking<<"wall_s,sim_s,id,flower,part,released_s,mask,x,y,z,scale,qx,qy,qz,qw,landed_s,min_gap_m,source_x,source_y,source_z\n";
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
        preset=id;
        controls.camera=viewFor(id,garden,float(clock.time),wind.userWind());
        controls.mode=Controls::Mode::Flight;
        if(garden.island&&id==1)controls.setOrbit();
        controls.clearPointer();event("camera "+std::to_string(id));
    }
    void startTour(){
        boundary();
        route={};tourTime=0;touring=true;controls.paused=false;
        display.clean=false;display.help=false;display.statistics=false;
        discontinuity=true;
    }
    void endTour(){
        touring=false;
        controls.cancelAll();wind.clearGesture();display={};frame.pigment=frame.transmission=true;
        if(route.firstCount&&route.firstCount!=garden.layout.trees.size())requested=route.firstCount;
        choose(1);
    }
    void boundary(){
        cursor(false);controls.cancelAll();wind.clearGesture();discontinuity=true;
    }
    void replay(){
        cursor(false);
        clock.replay();wind.reset(garden.layout.flowers);controls.paused=false;
        controls.clearPointer();discontinuity=true;event("reset");
    }
    void key(int code,int action){
        const bool press=action==GLFW_PRESS;
        if(code==GLFW_KEY_ESCAPE&&press){boundary();glfwSetWindowShouldClose(window,1);return;}
        if(press&&code==GLFW_KEY_F4){if(touring)endTour();else startTour();return;}
        if(touring||action==GLFW_REPEAT||!controls.focused)return;
        switch(code) {
            case GLFW_KEY_W:controls.forward=press;break;
            case GLFW_KEY_S:controls.back=press;break;
            case GLFW_KEY_A:controls.west=press;break;
            case GLFW_KEY_D:controls.east=press;break;
            case GLFW_KEY_E:controls.lift=press;break;
            case GLFW_KEY_Q:controls.lower=press;break;
            case GLFW_KEY_LEFT_SHIFT:case GLFW_KEY_RIGHT_SHIFT:
                controls.shift=press||glfwGetKey(window,code==GLFW_KEY_LEFT_SHIFT?GLFW_KEY_RIGHT_SHIFT:GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS;break;
        }
        if(!press)return;
        event("key "+std::to_string(code));
        if(code>=GLFW_KEY_0&&code<=GLFW_KEY_9)choose(code-GLFW_KEY_0);
        else if(code==GLFW_KEY_COMMA||code==GLFW_KEY_PERIOD)choose(code==GLFW_KEY_COMMA?10:11);
        else if(code==GLFW_KEY_G&&garden.island){boundary();controls.stepOn(*garden.island);}
        else if(code==GLFW_KEY_V&&garden.island){boundary();controls.mode=Controls::Mode::Flight;}
        else if(code==GLFW_KEY_F&&garden.island){
            vec3 p=controls.camera.eye;
            if(distance(vec2(p.x,p.z),hall)<1.71f&&std::abs(p.y-deck)<2.4f){
                boundary();
                if(controls.mode==Controls::Mode::Rest)controls.mode=Controls::Mode::Walk;
                else controls.rest(*garden.island);
            }
        }
        else if(code==GLFW_KEY_B){clock.start();controls.paused=false;event("bloom");}
        else if(code==GLFW_KEY_R)replay();
        else if(code==GLFW_KEY_SPACE){controls.paused=!controls.paused;boundary();}
        else if(code==GLFW_KEY_F1){display.clean=false;display.help=!display.help;}
        else if(code==GLFW_KEY_H)display.clean=!display.clean;
        else if(code==GLFW_KEY_F2){display.clean=false;display.statistics=!display.statistics;}
        else if(code==GLFW_KEY_F3){
            unsigned n=unsigned(garden.layout.trees.size());
            requested=n<24?24:n<64?64:n<128?128:n<256?256:n<512?512:24;
            display.statistics=true;display.clean=false;
        } else if(code==GLFW_KEY_P)frame.pigment=!frame.pigment;
        else if(code==GLFW_KEY_T)frame.transmission=!frame.transmission;
        else if(code==GLFW_KEY_L)display.lighting=(display.lighting+1)%4;
    }
    static Session& get(GLFWwindow* w){return *static_cast<Session*>(glfwGetWindowUserPointer(w));}
    void install(){
        glfwSetWindowUserPointer(window,this);
        glfwSetKeyCallback(window,[](GLFWwindow*w,int key,int,int action,int){get(w).key(key,action);});
        glfwSetMouseButtonCallback(window,[](GLFWwindow*w,int b,int action,int){
            auto& s=get(w);
            if(s.touring||!s.controls.focused||(b!=GLFW_MOUSE_BUTTON_LEFT&&b!=GLFW_MOUSE_BUTTON_RIGHT))return;
            if(b==GLFW_MOUSE_BUTTON_RIGHT&&action==GLFW_PRESS)s.cursor(true);
            double x,y;glfwGetCursorPos(w,&x,&y);
            s.controls.button(b==GLFW_MOUSE_BUTTON_RIGHT,action==GLFW_PRESS,x,y);
            if(b==GLFW_MOUSE_BUTTON_RIGHT&&action==GLFW_RELEASE)s.cursor(false);
            s.event("button "+std::to_string(b)+" "+std::to_string(action));
        });
        glfwSetCursorPosCallback(window,[](GLFWwindow*w,double x,double y){
            auto& s=get(w);
            if(s.touring)return;
            if(s.firstRelative){
                // Some platforms report a synthetic move to the window centre
                // on capture. Preserve genuine small first deltas.
                auto& c=s.controls;
                if(std::abs(x-c.x)>.18*c.width||std::abs(y-c.y)>.18*c.height)c.sampled=false;
                s.firstRelative=false;
            }
            s.controls.motion(x,y);
        });
        glfwSetScrollCallback(window,[](GLFWwindow*w,double,double value){
            auto& s=get(w);
            if(s.controls.focused&&!s.touring){s.controls.scroll+=value;s.event("wheel "+std::to_string(value));}
        });
        glfwSetWindowFocusCallback(window,[](GLFWwindow*w,int yes){
            auto& s=get(w);
            if(!s.autoRun){
                s.controls.focused=yes!=0;s.boundary();s.event("focus "+std::to_string(yes));
            }
        });
        glfwSetCursorEnterCallback(window,[](GLFWwindow*w,int){
            auto& s=get(w);
            if(!s.touring&&!s.pointerLocked){
                // Restoring the cursor can emit enter/leave after button-up.
                // Discard just the old rotation anchor and let the gust decay.
                auto& c=s.controls;
                c.left=c.sampled=false;c.dx=c.dy=0;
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
        auto& e=route.source;
        auto& field=garden.field;
        auto p=body.posScale,q=body.rotation;
        float gap=1.e6f;
        static std::array<Mesh,5> surfaces{
            makePetal(0,0),makePetal(0,1),makePetal(0,2),makePetal(0,3),makePetal(0,4)};
        for(auto& v:surfaces.at(e.part).vertices){
            auto location=vec3(p)+rotationOf(body)*(v.p*p.w);
            gap=std::min(gap,location.y-field.heightAt(location.x,location.z).value_or(-1.e6f));
        }
        tracking<<t<<','<<clock.time<<','<<e.id<<','<<e.flower<<','<<e.part<<','<<e.time<<','
                <<int(garden.layout.flowers.at(e.flower).bloom.w)<<','<<p.x<<','<<p.y<<','<<p.z<<','<<p.w<<','
                <<q.x<<','<<q.y<<','<<q.z<<','<<q.w<<','<<wind.groundedAge(e.id)<<','<<gap<<','
                <<e.pose.posScale.x<<','<<e.pose.posScale.y<<','<<e.pose.posScale.z<<'\n';
    }
    void resizeGrove(){
        if(!requested)return;
        double begin=glfwGetTime();
        bool wasOpen=clock.bloom>=garden.layout.lastBloom;
        garden.plant(requested);
        renderer.reloadTerrain(garden);
        wind.reset(garden.layout.flowers);
        if(wasOpen)clock.bloom=garden.layout.lastBloom+1;
        if(preset==7||touring||opt.scenario=="scale")choose(touring&&requested==route.firstCount?1:7);
        boundary();
        lastSwitch=(glfwGetTime()-begin)*1000;
        event("scale "+std::to_string(requested)+" cpu_ms "+std::to_string(lastSwitch));
        requested=0;
    }
    // Run a short, deterministic input exercise in a real GL window. No assumptions
    // about OS-level devices are made by this path.
    void smoke(double t,double dt) {
        auto at=[&](double mark){return resetAt<=mark&&t>=mark;};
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
        resetAt=t;
    }
    std::string inspection() {
        struct Shot { const char* label;int id; float bloom; int light;bool tint,pass; };
        static const Shot shots[]={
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
        if(!opt.record.empty())movie=std::make_unique<Movie>(opt.record,frame.width,frame.height);
        double begin=glfwGetTime(),previous=begin;
        double last=begin,elapsed=0;
        auto count=0u;double average=.016;
        std::uint64_t peak=0;
        while(!glfwWindowShouldClose(window)){
            double start=glfwGetTime();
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
            else if(touring){
                if(opt.tour)tourTime=elapsed;else tourTime+=dt;
                if(tourTime>=Tour::duration)endTour();
                else route.move(tourTime,dt,controls,clock,garden,wind,display,frame,requested);
            }else if(opt.smoke)smoke(elapsed,dt);
            else exercise(opt.scenario,elapsed,dt,controls,clock,garden,display,requested);
            resizeGrove();
            bool physical=!touring&&!opt.smoke&&opt.scenario=="live";
            auto input=controls.step(dt,garden.field,physical?raw:dt,garden.island.get());
            if(dollyPending){
                if(distance(smokeBefore,controls.camera.eye)<.3f)throw std::runtime_error("Wheel did not dolly");
                dollyPending=false;event("wheel displacement verified");
            }
            if(!controls.paused){
                clock.advance(dt);
                wind.update(dt,float(clock.time),float(clock.bloom),controls.camera.eye,input,garden.field,garden.layout.flowers,garden.island.get());
            }
            if(touring&&tourTime>=92&&tourTime<101)
                if(const auto* body=route.follow(controls.camera,garden,wind,float(clock.time)))tracePetal(elapsed,*body);
            frame.camera=controls.camera;frame.seconds=float(clock.time);frame.bloom=float(clock.bloom);
            frame.hand=wind.userWind();frame.inspection=display.lighting;frame.sun=keyLight(display.lighting,garden);
            frame.focus=controls.mode==Controls::Mode::Orbit?controls.orbitRadius:0;
            frame.aperture=frame.focus>0?1.f:0.f;
            display.paused=controls.paused;display.initialHint=!touring&&elapsed<6&&!opt.open;
            display.frameMs=float(average*1000);
            meter.begin();
            Work r=renderer.draw(frame,garden,wind);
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
            double swap=glfwGetTime();
            glfwSwapBuffers(window);
            double end=glfwGetTime();
            if(count==0)std::cout<<"First swap "<<std::chrono::duration<double,std::milli>(Timer::now()-init).count()<<" ms after launch"<<std::endl;
            average=.96*average+.04*(end-start);
            peak=std::max<std::uint64_t>(peak,wind.stats().flying);
            meter.add({elapsed,(end-last)*1000,(swap-start)*1000,(end-swap)*1000,clock.time,clock.bloom,
                       -1,frame.width,frame.height,int(garden.layout.trees.size()),r,frame.hand,frame.camera.eye,wind.stats()});
            last=end;
            if(count%120==0&&opt.smoke)event("smoke draw "+std::to_string(count));
            ++count;
        }
        cursor(false);
        if(movie)movie->finish(elapsed);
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
