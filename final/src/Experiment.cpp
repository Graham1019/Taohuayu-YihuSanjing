#include "Experiment.hpp"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <cstring>
#ifdef __APPLE__
#include <mach/mach.h>
#elif defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#endif

namespace grove {
namespace {
double residentMiB(){
#ifdef __APPLE__
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count=MACH_TASK_BASIC_INFO_COUNT;
    if(task_info(mach_task_self(),MACH_TASK_BASIC_INFO,reinterpret_cast<task_info_t>(&info),&count)==KERN_SUCCESS)
        return double(info.resident_size)/1048576.;
#elif defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters)))return double(counters.WorkingSetSize)/1048576.;
#endif
    return -1;
}
void prepare(const fs::path& path){if(path.has_parent_path())fs::create_directories(path.parent_path());}
}
Options::Options(int argc,char** argv){
    for(int i=1;i<argc;++i){
        std::string key=argv[i];
        auto grab=[&]()->std::string{
            if(++i>=argc)throw std::invalid_argument("Missing value for "+key);
            return argv[i];
        };
        if(key=="--trees"){trees=unsigned(std::stoul(grab()));if(!trees)throw std::invalid_argument("Positive tree count required");}
        else if(key=="--view")view=std::stoi(grab());
        else if(key=="--light")light=std::stoi(grab());
        else if(key=="--seconds")seconds=std::stod(grab());
        else if(key=="--width")width=std::stoi(grab());
        else if(key=="--height")height=std::stoi(grab());
        else if(key=="--samples")msaa=std::stoi(grab());
        else if(key=="--case")scenario=grab();
        else if(key=="--log")log=fs::u8path(grab());
        else if(key=="--snapshots")snapshots=fs::u8path(grab());
        else if(key=="--capture")capture=fs::u8path(grab());
        else if(key=="--at")captureAt=std::stod(grab());
        else if(key=="--record")record=fs::u8path(grab());
        else if(key=="--verify-assets")verify=fs::u8path(grab());
        else if(key=="--eco"){eco=true;msaa=0;}
        else if(key=="--no-vsync")vsync=false;
        else if(key=="--stream")cache=false;
        else if(key=="--full")open=true;
        else if(key=="--clean")clean=true;
        else if(key=="--smoke")smoke=true;
        else if(key=="--hidden")hidden=true;
        else if(key=="--tour")tour=true;
        else if(key=="--no-transmission")transmission=false;
        else if(key=="--no-pigment")pigment=false;
        else throw std::invalid_argument("Unknown option "+key);
    }
    if(captureAt<0||!std::isfinite(captureAt)||width<320||height<180||width>8192||height>8192||trees>maxCount||
       (msaa!=0&&msaa!=2&&msaa!=4)||view<0||view>25||light<0||light>3||seconds<0||!std::isfinite(seconds))
        throw std::invalid_argument("Unsupported window, sample, view, light, duration or tree count");
    if(scenario!="live"&&scenario!="static"&&scenario!="wind"&&scenario!="walk"&&scenario!="bloom"&&
       scenario!="circuit"&&scenario!="ascent"&&scenario!="mixed"&&scenario!="wide"&&scenario!="scale"&&scenario!="cycles")
        throw std::invalid_argument("Unsupported experiment: "+scenario);
    if(scenario!="live"){
        open=scenario!="bloom"&&scenario!="mixed";
        clean=true;
        if(seconds==0)seconds=scenario=="scale"?22:16;
    }
    if(smoke&&seconds==0)seconds=8;
    if(tour&&seconds==0)seconds=Tour::duration;
}

struct Meter::Impl {
    Options opt;
    struct Sample { Metric m; double gpu=-1; };
    std::vector<Sample> frames;
    static constexpr unsigned capacity=32;
    GLuint slots[capacity]{};
    std::deque<std::pair<std::size_t,GLuint>> outstanding;
    unsigned cursor=0;
    int bits=0;
    double lastRam=-2,ram=-1;
    bool active=false;
    Impl(const Options& o,const Renderer& r,const Garden& g,double boot,int samples):opt(o){
        frames.reserve(32768);
        glGetQueryiv(GL_TIME_ELAPSED,GL_QUERY_COUNTER_BITS,&bits);
        if(bits>0)glGenQueries(capacity,slots);
        if(!opt.log.empty()){
            prepare(opt.log);
            auto info=opt.log;info+=".txt";
            std::ofstream meta(info);
            meta<<"renderer="<<glGetString(GL_RENDERER)<<"\nvendor="<<glGetString(GL_VENDOR)
                <<"\napi="<<glGetString(GL_VERSION)<<"\nglsl="<<glGetString(GL_SHADING_LANGUAGE_VERSION)
                <<"\nseed="<<forestSeed<<"\nquality="<<(opt.eco?"eco":"full")<<"\nshadow="<<r.shadowSize()
                <<"\nsamples="<<samples<<"\nvsync_requested="<<int(o.vsync)<<"\ncase="<<o.scenario
                <<"\ntrees="<<o.trees<<"\nflowers="<<g.layout.flowers.size()<<"\nleaves="<<g.layout.leaves.size()
                <<"\nboot_ms="<<boot*1000<<"\nquery_bits="<<bits<<"\ncache="<<int(opt.cache)<<"\n";
            if(!meta)throw std::runtime_error("Cannot write render conditions");
        }
        std::cout<<"Ready in "<<boot*1000<<" ms, timer bits "<<bits<<", MSAA "<<samples<<", shadow "<<r.shadowSize()<<std::endl;
    }
    void poll(){
        while(!outstanding.empty()){
            auto [i,id]=outstanding.front();
            GLint ready=0;glGetQueryObjectiv(id,GL_QUERY_RESULT_AVAILABLE,&ready);
            if(!ready||i>=frames.size())break;
            GLuint64 duration=0;glGetQueryObjectui64v(id,GL_QUERY_RESULT,&duration);
            if(duration>0&&duration<10000000000ull)frames[i].gpu=duration/1e6;
            outstanding.pop_front();
        }
    }
    ~Impl(){if(bits>0)glDeleteQueries(capacity,slots);}
};
Meter::Meter(const Options& o,const Renderer&r,const Garden&g,double b,int samples):
    impl(std::make_unique<Impl>(o,r,g,b,samples)){}
Meter::~Meter()=default;
void Meter::begin(){
    auto& a=*impl;
    if(!a.bits||a.opt.log.empty())return;
    a.poll();
    if(a.outstanding.size()==a.capacity)return;
    glBeginQuery(GL_TIME_ELAPSED,a.slots[a.cursor]);a.active=true;
}
void Meter::end(){
    auto& a=*impl;
    if(!a.active)return;
    glEndQuery(GL_TIME_ELAPSED);
    a.outstanding.emplace_back(a.frames.size(),a.slots[a.cursor]);
    a.cursor=(a.cursor+1)%a.capacity;a.active=false;
}
void Meter::add(const Metric& m){
    auto& a=*impl;
    if(a.opt.log.empty())return;
    if(m.start-a.lastRam>.4){a.ram=residentMiB();a.lastRam=m.start;}
    a.frames.push_back({m});a.frames.back().m.ram=a.ram;
}
void Meter::save(){
    auto& a=*impl;
    if(a.opt.log.empty())return;
    a.poll();
    std::ofstream out(a.opt.log);
    out<<"index,start_s,frame_ms,cpu_submit_ms,swap_ms,gpu_ms,rss_mib,width,height,trees,visible,tree0,tree1,tree2,flower0,flower1,flower2,leaf0,leaf1,leaf2,draws,shadow_draws,triangles,shadow_triangles,instance_bytes,sim_s,bloom_s,wind_x,wind_z,flying,grounded,released,recycled,blocked,eye_x,eye_y,eye_z\n";
    out<<std::fixed<<std::setprecision(5);
    std::size_t i=0;
    for(auto& s:a.frames){
        auto& m=s.m;auto& r=m.render;auto& p=m.wind;
        out<<i++<<','<<m.start<<','<<m.wall<<','<<m.work<<','<<m.swap<<','<<s.gpu<<','<<m.ram<<','<<m.width<<','<<m.height<<','<<m.trees<<','<<r.visible;
        for(auto j:r.wood)out<<','<<j;
        for(auto j:r.flowers)out<<','<<j;
        for(auto j:r.leaves)out<<','<<j;
        out<<','<<r.draws<<','<<r.shadows<<','<<r.triangles<<','<<r.shadowTriangles<<','<<r.uploaded<<','<<m.time<<','<<m.bloom<<','<<m.hand.x<<','<<m.hand.z
           <<','<<p.flying<<','<<p.grounded<<','<<p.released<<','<<p.recycled<<','<<p.blocked
           <<','<<m.eye.x<<','<<m.eye.y<<','<<m.eye.z<<'\n';
    }
    if(!out)throw std::runtime_error("Failed writing measurements");
}
void saveFrame(const fs::path& path,int w,int h){
    prepare(path);
    std::vector<std::uint8_t> pixels(std::size_t(w)*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream file(path,std::ios::binary);
    file<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y)file.write(reinterpret_cast<const char*>(pixels.data()+std::size_t(y)*w*3),w*3);
    if(!file)throw std::runtime_error("Cannot save image");
}

// The movie uses only frames drawn by the live interactive loop. Each sample
// keeps its wall-clock slot. Slow frames are held, never played back faster.
struct Movie::Impl {
    struct Item { std::vector<char> bytes; int number=0; double time=0; };
    struct Slot { GLuint pbo;int number;double time; };
    int width,height,expected=0,submitted=0;
    std::size_t bytes;
    std::ofstream raw,stamps;
    std::thread writer;
    std::deque<Item> queue;
    std::deque<Slot> waiting;
    std::mutex mutex;
    std::condition_variable signal;
    bool closed=false;
    GLuint buffers[3]{};
    Impl(const fs::path& path,int w,int h):width(w),height(h),bytes(std::size_t(w)*h*4){
        prepare(path);raw.open(path,std::ios::binary);
        auto side=path;side+=".csv";stamps.open(side);
        if(!raw||!stamps)throw std::runtime_error("Unable to open movie stream");
        stamps<<"slot,wall_seconds\n";
        glGenBuffers(3,buffers);
        for(auto b:buffers) {
            glBindBuffer(GL_PIXEL_PACK_BUFFER,b);glBufferData(GL_PIXEL_PACK_BUFFER,GLsizeiptr(bytes),nullptr,GL_STREAM_READ);
        }
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
        writer=std::thread([this](){
            std::vector<char> last;
            int next=0;
            for(;;){
                std::unique_lock<std::mutex> lock(mutex);
                signal.wait(lock,[&](){return closed||!queue.empty();});
                if(closed&&queue.empty())break;
                Item item=std::move(queue.front());queue.pop_front();
                lock.unlock();signal.notify_one();
                if(last.empty())next=item.number;
                while(next<item.number){raw.write(last.data(),std::streamsize(bytes));++next;}
                if(!item.bytes.empty()){
                    raw.write(item.bytes.data(),std::streamsize(bytes));++next;
                    last=std::move(item.bytes);
                    stamps<<item.number<<','<<std::fixed<<std::setprecision(6)<<item.time<<'\n';
                }
            }
        });
    }
    void take(){
        Slot slot=waiting.front();waiting.pop_front();
        glBindBuffer(GL_PIXEL_PACK_BUFFER,slot.pbo);
        Item item;item.bytes.resize(bytes);item.number=slot.number;item.time=slot.time;
        glGetBufferSubData(GL_PIXEL_PACK_BUFFER,0,GLsizeiptr(bytes),item.bytes.data());
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
        std::unique_lock<std::mutex> lock(mutex);
        signal.wait(lock,[&](){return queue.size()<8;});
        queue.push_back(std::move(item));
        lock.unlock();signal.notify_one();
    }
    void finish(int end){
        if(!writer.joinable())return;
        while(!waiting.empty())take();
        {std::lock_guard<std::mutex> lock(mutex);queue.push_back({{},end,0});closed=true;}
        signal.notify_one();writer.join();
        raw.close();stamps.close();
    }
    ~Impl(){finish(expected);glDeleteBuffers(3,buffers);}
};
Movie::Movie(const fs::path& path,int w,int h):impl(std::make_unique<Impl>(path,w,h)){}
Movie::~Movie()=default;
void Movie::capture(double t){
    auto& a=*impl;
    int frame=a.submitted?int(std::floor(t*30)):0;
    if(frame<a.expected)return;
    if(a.waiting.size()>=3)a.take();
    GLuint b=a.buffers[a.submitted%3];
    glBindBuffer(GL_PIXEL_PACK_BUFFER,b);
    glReadPixels(0,0,a.width,a.height,GL_BGRA,GL_UNSIGNED_INT_8_8_8_8_REV,nullptr);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    a.waiting.push_back({b,frame,t});
    a.expected=frame+1;++a.submitted;
}
void Movie::finish(double t){
    impl->finish(int(std::round(t*30)));
    if(!impl->raw||!impl->stamps)throw std::runtime_error("Movie output failed");
}
}
