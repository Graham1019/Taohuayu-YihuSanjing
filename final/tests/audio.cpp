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
void ownership(const HeightField& field){
    std::vector<Inst> flowers;
    Wind island,forest;
    auto touch=[&](){
        island.reset(flowers);
        check(island.touch({-18,4}),"could not stage contact");
        island.update(1./60.,1.f,-1.f,{-18,1,4},{},field,flowers);
    };
    touch();
    Audio audio(false);
    SoundState st;
    st.island=false;st.walking=true;
    audio.update(0.,st,forest);
    st.eye.x=.63f;audio.update(.25,st,forest);
    // A small cross-world jump would trigger a footstep without resetting
    // distance. Both layouts use the same non-island rendering mode.
    ++st.sceneEpoch;st.eye.x=.74f;audio.update(.50,st,forest);
    check(audio.events()==0,"footstep bridged stress terrain and grove");
    st.eye.x=1.51f;audio.update(.75,st,forest);
    check(audio.events()==1,"new footsteps suppressed");
    ++st.sceneEpoch;st.island=true;st.eye={-18,.3f,4};
    audio.update(.9,st,island);audio.update(1.1,st,island);
    check(audio.events()==1,"restored island replayed old contact");
    touch();audio.update(1.28,st,island);
    check(audio.events()==2,"fresh contact suppressed on return");
}
void pausedPassage(){
    SampleFile file;
    Audio audio(false,file.path);
    Wind wind;
    SoundState st;
    st.paused=true;
    audio.update(0.,st,wind);
    st.passage=1;
    audio.update(.1,st,wind);
    st.passageTime=.1f;
    audio.update(.2,st,wind);
    audio.update(.05,st,wind); // a simulation clock cannot reset the mixer
    audio.update(1.58,st,wind); // stopped delivery, then the same request
    st.passageTime=1.01f;++st.sceneEpoch;st.island=false;
    audio.update(1.9,st,wind);
    st.passage=0;audio.update(2.35,st,wind);
    check(audio.events()==1,"suspended portal sounded more than once");
    audio.toggleMute();
    st.passage=2;st.passageTime=0;
    audio.update(2.5,st,wind);
    audio.toggleMute();
    st.passageTime=.14f;audio.update(2.64,st,wind);
    st.passageTime=.92f;++st.sceneEpoch;st.island=true;
    audio.update(3.42,st,wind);
    st.passage=0;audio.update(4.58,st,wind);
    check(audio.events()==1&&!audio.muted(),"muted press replayed on unmute");
    audio.finish(4.8);
    Recording r(file.path,int(4.8*rate));
    check(r.rms(0,.1)==0&&r.rms(.11,.20)>.004,"pause silenced accepted click");
    check(r.rms(1.20,4.8)==0,"ambient or old cue audible on pause");
}
void activeBell(){
    SampleFile file;
    Audio audio(false,file.path);
    SoundState st;
    st.eye=pavilionBell();
    st.season={0,0,0,1};
    Wind wind;
    for(int i=0;i<384;++i)audio.update(i/60.,st,wind);
    check(audio.events()==1&&audio.active()==1,"fixture did not start the eave bell");
    st.passage=1;
    audio.update(6.4,st,wind);
    st.passageTime=.05f;audio.update(6.45,st,wind);
    check(audio.active()==2,"old bell cut abruptly");
    st.passageTime=.15f;audio.update(6.55,st,wind);
    check(audio.active()==1&&audio.events()==2,"old bell leaked into the passage");
}
void lakeVisit(){
    // Same listener, changing bearing, roof occlusion, rainfall and event serials.
    auto bronze=[](float x,float wall,bool restored=false){
        SampleFile f;Wind wind;Audio audio(false,f.path);
        SoundState st;st.island=false;st.lake.live=true;
        st.lake.chime=V(x,0,0);st.lake.obstruction=wall;st.lake.brightness=0;
        for(int i=0;i<180;i++){
            if(restored){
                st.paused=i<5;
                st.lake.bellSerial=0;
                st.lake.bellAge=(std::max(i,5)-12)/60.f;
            }else if(i>=1){st.lake.bellSerial=1;st.lake.bellAge=(i-12)/60.f;}
            audio.update(i/60.,st,wind);
            if(i<12)check(audio.events()==0,"bell cue issued before impact");
        }
        check(audio.events()==1,"bell retriggered or missed");
        audio.finish(3.);
        Recording r(f.path,3*rate);
        return glm::dvec3(r.rms(.25,1.1,0),r.rms(.25,1.1,1),r.rms(2.3,2.85,1));
    };
    auto right=bronze(4.f,0),left=bronze(-4.f,0),far=bronze(85.f,0),roof=bronze(4.f,1);
    auto restored=bronze(4.f,0,true);
    check(restored.y>right.y*.89&&restored.y<right.y*1.11,"silent or doubled restored strike");
    check(right.y>right.x*2&&left.x>left.y*2,"bronze bearing not audible");
    check(far.y<right.y*.41&&roof.y<right.y*.62,"bronze distance or roof gain");
    check(right.z>right.y*.15&&right.z<right.y*.82,"missing or stuck bell decay");
    SampleFile f;Wind wind;Audio audio(false,f.path);
    SoundState st;st.island=false;auto& l=st.lake;l.live=true;l.brightness=0;
    for(int i=0;i<600;++i){
        l.rain=i>=120&&i<360?1.f:0.f;l.sheltered=i>=240&&i<360;
        if(i==360)check(audio.events()>2,"no separate eaves drops");
        l.boat=i>=360&&i<480?2.f:0.f;l.stroke=i>=360?(i-360)*.094f:0.f;
        if(i==425)++l.tapSerial;
        if(i==480)st.paused=true;
        audio.update(i/60.,st,wind);
    }
    audio.finish(10.);Recording r(f.path,10*rate);
    double dry=r.rms(.4,1.85),rain=r.rms(2.4,3.85),eaves=r.rms(4.4,5.85);
    check(rain>dry*1.5&&std::abs(rain-eaves)>.0004,"shelter or rain inaudible");
    check(r.rms(8.55,9.9)==0,"lake continues playing while paused");
    int peak=0;for(auto s:r.pcm)peak=std::max(peak,std::abs(int(s)));
    check(peak<32000&&peak>200,"lake PCM distortion");
    std::cout<<"bell_right="<<right.y<<" bell_left="<<right.x<<" far="<<far.y<<" roof="<<roof.y
             <<" dry="<<dry<<" rain="<<rain<<" eaves="<<eaves<<" peak="<<peak<<'\n';
}
void groundMemory(){
    // Same clear sky, seeded mixer, listener path and one heel strike at
    // 23/60 s. Difference the real stereo output to cancel the ambient bed.
    auto walk=[](bool stone,float wet,float pack,bool sheltered=false,bool lake=true,bool paced=false){
        SampleFile file;
        Audio audio(false,file.path);
        Wind wind;
        SoundState st;
        st.walking=true;st.island=!lake;st.season={0,0,0,1};
        st.lake.live=lake;st.lake.sheltered=sheltered;st.lake.stone=stone;
        st.lake.wet=wet;st.lake.snowpack=pack;
        st.lake.paced=paced;st.lake.soleStone=stone;st.lake.soleSheltered=sheltered;
        for(int i=0;i<48;++i){
            st.eye={.03f*std::min(i,26),1.57f,0};
            st.lake.soleSerial=i>=23?23:22;
            st.lake.sole=st.eye+V(.22f,-1.55f,0);
            audio.update(i/60.,st,wind);
            check(audio.events()==unsigned(i>=23),"ground changed footstep timing or count");
        }
        audio.finish(.8);
        return Recording(file.path,rate*4/5);
    };
    auto difference=[](const Recording& a,const Recording& b){
        constexpr int first=2*rate*23/60,last=2*rate*43/60;
        check(std::equal(a.pcm.begin(),a.pcm.begin()+first,b.pcm.begin()),"surface sounded before contact");
        double power=0;
        for(int i=first;i<last;i++){
            double d=(int(a.pcm[i])-int(b.pcm[i]))/32768.;
            power+=d*d;
        }
        return std::sqrt(power/(last-first));
    };
    auto stone=walk(true,0,0),turf=walk(false,0,0);
    auto damp=walk(true,.475f,0),wet=walk(true,1,0);
    auto snow=walk(true,1,.92f),drift=walk(false,0,.92f);
    check(walk(true,1,.92f,false,true,true).pcm==snow.pcm,"serial footfall changed the snow cue");
    check(walk(true,1,0,false,true,true).pcm==wet.pcm,"serial footfall changed the rain cue");
    double film=difference(stone,wet),half=difference(stone,damp);
    double crunch=difference(snow,turf);
    check(difference(stone,turf)>.001,"dry ground types indistinguishable");
    check(film>.0004&&half>film*.3&&half<film*.7,"residual wetness missing or abrupt");
    check(crunch>.0005&&difference(snow,drift)<.00001,"clearing sky silenced snow or exposed pavement");
    check(walk(true,1,.92f,true).pcm==walk(true,0,0,true).pcm,"snow under a roof");
    check(walk(true,1,0,true).pcm==walk(true,0,0,true).pcm,"wet step under a roof");
    check(walk(false,1,.92f,false,false).pcm==walk(false,0,0,false,false).pcm,"lake surface leaked into island");
    std::cout<<"step_wet_delta_rms="<<film<<" damp_delta_rms="<<half
             <<" snow_delta_rms="<<crunch<<'\n';
}
void roundTrips(const fs::path& preview){
    SampleFile file;
    Audio audio(false,file.path);
    Wind island,forest;
    SoundState st;
    unsigned voices=0;
    constexpr int passes=40,frames=150;
    for(int i=0;i<passes*frames;++i){
        int n=i/frames,step=i%frames;
        // 60 Hz input. A single request stays active for 125 frames. At
        // 0.917 s it changes both wind owner and listener position.
        st.sceneEpoch=n+(step>=79);
        st.island=(st.sceneEpoch%2)==0;
        st.passage=step>=24&&step<149?std::uint64_t(n+1):0;
        st.passageTime=st.passage?float(step-24)/60.f:0;
        st.eye=st.island?V(-18,.5f,4):V(.12f,1.81f,8);
        st.shore={-17,0,5};
        st.season=st.island?glm::vec4(0,0,1,0):glm::vec4(1,0,0,0);
        audio.update(i/60.,st,st.island?island:forest);
        voices=std::max(voices,audio.active());
    }
    constexpr int seconds=passes*frames/60;
    audio.finish(seconds);
    check(audio.events()==passes&&voices==1,"extra cues or overlapping portal voices");
    Recording r(file.path,seconds*rate);
    int peak=0,delta=0;
    for(std::size_t i=2;i<r.pcm.size();++i){
        peak=std::max(peak,std::abs(int(r.pcm[i])));
        delta=std::max(delta,std::abs(int(r.pcm[i])-int(r.pcm[i-2])));
    }
    check(peak<32000&&delta<4500,"excessive peak or discontinuity in portal mix");
    double source=r.rms(.04,.38),mist=r.rms(1.20,1.43),grove=r.rms(2.34,2.68);
    check(mist>.0004&&mist<source&&mist<grove,"missing or overpowering mist bed");
    if(!preview.empty())fs::copy_file(file.path,preview);
    std::cout<<"portal_transits="<<passes<<" pcm_frames="<<r.pcm.size()/2
             <<" events="<<audio.events()<<" peak_voices="<<voices<<" peak_pcm="<<peak
             <<" max_delta_pcm="<<delta<<" shore_rms="<<source
             <<" mist_rms="<<mist<<" grove_rms="<<grove<<'\n';
}
}
int main(int argc,char** argv) try {
    HeightField field;
    timeline(field);
    distance();
    repeatedFrames(field);
    ownership(field);
    pausedPassage();
    activeBell();
    lakeVisit();
    groundMemory();
    roundTrips(argc==3&&std::string(argv[1])=="--preview"?fs::u8path(argv[2]):fs::path{});
    std::cout<<"Audio checks passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Audio test failed: "<<e.what()<<'\n';
    return 1;
}
