#include "Audio.hpp"
#include "Lake.hpp"
#include "Pavilion.hpp"
#include "Scene.hpp"
#include "Wind.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace fs=std::filesystem;
using namespace grove;
using V=glm::vec3;
void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}
struct SampleFile {
    fs::path path;
    SampleFile() {
        std::string stamp=std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        path=fs::temp_directory_path()/fs::u8path(u8"一屿 试听 "+stamp+".wav");
        check(!fs::exists(path),"audio fixture already exists");
    }
    ~SampleFile(){std::error_code ec;fs::remove(path,ec);}
};
constexpr int rate=48000;
struct Recording {
    std::vector<std::int16_t> pcm;
    Recording(const fs::path& path,int n) {
        check(fs::file_size(path)==44+std::uintmax_t(4)*n,"PCM length mismatch");
        std::ifstream input(path,std::ios::binary);
        char header[44]{};
        check(bool(input.read(header,sizeof(header))),"short RIFF header");
        auto read=[&](unsigned first,unsigned count) {
            unsigned value=0;
            for(unsigned i=0;i<count;++i)value|=unsigned(static_cast<unsigned char>(header[first+i]))<<(8*i);
            return value;
        };
        check(std::string(header,4)=="RIFF"&&std::string(header+8,8)=="WAVEfmt "&&std::string(header+36,4)=="data",
              "not a WAVE recording");
        check(read(4,4)==36u+4u*n&&read(16,4)==16&&read(20,2)==1&&read(22,2)==2&&read(24,4)==rate&&
              read(28,4)==4*rate&&read(32,2)==4&&read(34,2)==16&&read(40,4)==4u*n,"unexpected recording format");
        pcm.resize(n*2);
        check(bool(input.read(reinterpret_cast<char*>(pcm.data()),std::streamsize(4)*n)),"short PCM block");
    }
    double rms(double a,double b,unsigned side=0)const {
        double power=0;
        auto start=std::size_t(a*rate),end=std::size_t(b*rate);
        for(auto i=start;i<end;++i) {
            double sample=pcm.at(2*i+side)/32768.;
            power+=sample*sample;
        }
        return std::sqrt(power/double(end-start));
    }
};

void timeline(const HeightField& f) {
    std::vector<Inst> flowers;
    Wind wind;
    wind.reset(flowers);
    SampleFile file;
    Audio a(false,file.path);
    check(!a.ready()&&!a.muted()&&a.volume()>0&&a.volume()<1,"bad disabled state");
    check(a.events()==0&&a.active()==0,"uninitialized voices");
    float volume=a.volume();
    a.adjust(3);check(a.volume()==1,"volume high clamp");
    a.adjust(-3);check(a.volume()==0,"volume low clamp");
    a.adjust(volume);a.adjust(std::numeric_limits<float>::quiet_NaN());
    check(a.volume()==volume,"invalid delta changed volume");
    unsigned peak=0;
    constexpr double dt=1./60;
    for(int i=0;i<60*9;++i) {
        double t=i*dt;
        SoundState state;
        state.eye={0,22,65};state.shore={0,0,65};
        if(t>=2&&t<4){state.eye={-18,.24f,5};state.shore={-17,0,5};}
        if(t>=4) {
            state.eye=pavilionBell()+V(.22f,-1.62f,-2.f);
            state.shore={-.8f,0,7.55f};
        }
        if(i==60||i==120)a.toggleMute();
        if(i==150)check(wind.touch({-17.35f,5}),"no deliberate disturbance");
        if(i>=420)state.paused=true;
        WindInput drag{};
        if(t>=4.35&&t<6)drag={true,1280*dt,0,1280,720};
        wind.update(dt,float(t),-1,state.eye,drag,f,flowers);
        a.update(t,state,wind);
        if(i==150)check(a.events()==1,"tap was not an audio cue");
        peak=std::max(peak,a.active());
    }
    a.finish(9.);
    check(a.events()>=3&&a.events()<7&&peak>0&&peak<=12,"cue budget or clock mismatch");
    check(a.playbackFrames()==0,"recording opened device");
    Recording r(file.path,9*rate);
    double quiet=r.rms(.2,.99),muted=r.rms(1.25,2.),gust=r.rms(4.9,6.);
    double left=r.rms(2.5,2.54,0),right=r.rms(2.5,2.54,1);
    check(quiet>.0005&&muted==0&&r.rms(7.45,9.)==0,"muted / paused timeline contains sound");
    check(right>1.28*left,"right-hand water sound did not pan right");
    check(gust>quiet*1.5,"no response to gust");
    int high=0;
    for(auto s:r.pcm)high=std::max(high,std::abs(int(s)));
    check(high<32000&&high>240,"empty or clipped sound");
    std::cout<<"offline_wav_frames="<<r.pcm.size()/2<<" events="<<a.events()<<" peak_voices="<<peak
             <<" quiet_rms="<<quiet<<" gust_rms="<<gust<<" muted_rms="<<muted
             <<" tap_right_over_left="<<right/left<<" peak_pcm="<<high<<'\n';
}
void repeatedFrames(const HeightField& f) {
    std::vector<Inst> flowers;
    SoundState state;
    state.eye={-18,.3f,4};
    state.season={0,0,0,1};
    Audio audio(false);
    Wind wind;
    auto contact=[&]() {
        wind.reset(flowers);
        check(wind.touch({-18,4}),"deliberate touch refused after reset");
        wind.update(1./60.f,0.f,-1,state.eye,{},f,flowers);
    };
    contact();
    audio.update(.1,state,wind);
    check(audio.events()==1,"initial touch did not sound");
    audio.update(.9,state,wind);
    state.paused=true;
    audio.update(1.8,state,wind);
    contact();
    audio.update(2.,state,wind);
    state.paused=false;
    audio.update(2.9,state,wind);
    check(audio.events()==1,"stale or paused touch repeated");
    contact();
    audio.update(3.7,state,wind);
    check(audio.events()==2,"new touch after reset suppressed");
}
void distance(){
    auto run=[](float offset) {
        SampleFile f;
        Wind wind;
        Audio audio(false,f.path);
        SoundState st;
        st.eye=pavilionBell()+V(offset,0,0);
        st.shore={-3,0,14};
        st.season={0,0,0,1}; // no bird calls in this fixture
        for(int i=0;i<240;++i)audio.update(i/30.,st,wind);
        audio.finish(8.);
        return audio.events();
    };
    check(run(2.f)==1&&run(50.f)==0,"bell has no spatial range");
}
}
int main() try {
    HeightField field;
    timeline(field);
    distance();
    repeatedFrames(field);
    std::cout<<"Audio checks passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Audio test failed: "<<e.what()<<'\n';
    return 1;
}
