#include "Audio.hpp"
#include "Lake.hpp"
#include "Pavilion.hpp"
#include "Portal.hpp"
#include "Scene.hpp"
#include "Wind.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>
#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
#elif defined(_WIN32)
#include <windows.h>
#include <mmsystem.h>
#endif

// Original, sample-free soundscape. All timing in the synthesizer is in
// seconds or complete stereo frames. The device never owns a scene object.
namespace grove {
namespace {
namespace fs=std::filesystem;
using V=glm::vec3;
using Pair=glm::vec2;
using Sample=std::int16_t;
constexpr unsigned rate=48000,block=512,polyphony=12,idleFrames=rate*3/4;
constexpr float dt=1.f/rate, tau=6.28318530718f;
constexpr std::uint32_t maxFrames=(0xffffffffu-36u)/4u;
struct Random {
    std::uint32_t seed=0x2a03d937u;
    float number(){
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return float(seed>>8)*(1.f/16777216.f);
    }
    float noise() {return number()*2.f-1.f;}
};
float fade(float x){return glm::smoothstep(0.f,1.f,x);}
float attenuation(V from,V to,float scale){
    V r=from-to; return scale/std::sqrt(scale*scale+glm::dot(r,r));
}
Pair pan(float x) {
    float w=glm::clamp(x,-.92f,.92f);
    return {std::sqrt(.5f-.5f*w),std::sqrt(.5f+.5f*w)};
}
Pair spatial(V location,const SoundState& listener,float distanceScale){
    V d=location-listener.eye;
    float projection=glm::dot(d,listener.right)/std::sqrt(.02f+glm::dot(d,d));
    return pan(projection)*attenuation(location,listener.eye,distanceScale);
}
enum class Kind { Chime, Bird, Touch, Petal, Turf, StoneStep, Snow, Seal, Bronze, Oar, Eave, Tabby };
struct Cue {
    Kind kind=Kind::Bird;
    Pair gain{0};
    float pitch=1.f;
    float shape=.5f;
    float resume=0;
    float wet=0,snowpack=0;
};
struct Target {
    float level=0,feedback=0,wind=0;
    Pair leaf{0},water{0},bell{0};
    float shower=0,eaves=0,obstruction=0;
};
struct Message {
    Target target;
    std::array<Cue,4> cues{};
    unsigned count=0;
    bool releaseWorld=false;
};

// The event clock and listener remain on the viewer thread. The same bounded
// messages drive the output callback and the wall-synchronous PCM recorder.
struct Director {
    Random rng;
    bool initialized=false,travelling=false,wasIsland=true,wasQuiet=false,wasMuted=false;
    V previous{};
    bool foot=false,approachingBell=false;
    float distance=0;
    unsigned bellSerial=0,tapSerial=0,catSerial=0,soleSerial=0;
    int lastStroke=0;
    double eave=0;
    double nextBird=3.14,nextBell=6.3,bellRest=0,nextDrop=0,nextStep=0,previousTime=0;
    std::uint64_t total=0,lastSplash=0,epoch=0,lastPassage=0;
    Message direct(double t,const SoundState& state,const Wind& flow,float level) {
        Message msg;
        auto& target=msg.target;
        const bool changed=initialized&&(state.sceneEpoch!=epoch||state.island!=wasIsland);
        const bool wake=initialized&&t-previousTime>double(idleFrames)/rate;
        const bool crossing=state.passage!=0;
        const bool accepted=crossing&&lastPassage!=state.passage;
        const bool quiet=state.paused||crossing;
        const bool resumeLake=state.lake.live&&!quiet&&(wasQuiet||(wasMuted&&level>0));
        wasMuted=level<=0;
        // A restored wind pool may still expose the impacts it reported on
        // its last frame. Consume their serials without replaying them.
        const auto& impacts=flow.frameSplashes();
        if(changed)lastSplash=impacts.empty()?0:impacts.back().serial;
        const bool fresh=!impacts.empty()&&impacts.back().serial!=lastSplash;
        if(fresh)lastSplash=impacts.back().serial;
        if(changed||wake||(!quiet&&wasQuiet)){
            previous=state.eye;
            distance=0;foot=travelling=false;nextStep=t+.18;
            nextBird=t+3.14;nextBell=t+6.3;bellRest=t+1.15;nextDrop=t+.25;
        }
        msg.releaseWorld=changed||wake||accepted||(state.lake.live&&quiet&&!wasQuiet);
        epoch=state.sceneEpoch;wasIsland=state.island;wasQuiet=quiet;previousTime=t;
        auto emit=[&](Kind kind,V p,float range,float gain,float variation,float wet=0,float pack=0){
            if(level<=0||msg.count>=msg.cues.size()) return;
            Cue c;
            c.kind=kind;
            c.gain=spatial(p,state,range)*gain;
            c.pitch=1.f+rng.noise()*variation;
            c.shape=kind==Kind::Seal?(state.island?1.f:4.f/3.f):rng.number();
            c.wet=wet;c.snowpack=pack;
            msg.cues[msg.count++]=c;
            ++total;
        };
        V ear=state.eye;
        auto season=state.season;
        float spring=season.x,summer=season.y,autumn=season.z,winter=season.w;
        V gust=flow.userWind();
        float strength=glm::clamp(glm::length(gust)/9.f,0.f,1.f);
        target.level=state.paused?0.f:level;
        target.feedback=level; // a click is audible on pause, never through mute
        target.wind=(.35f+.83f*strength)*(.99f+.18f*autumn-.14f*summer-.25f*winter);
        // Flutter is local. The opening point over the water has much
        // less leaf rustle than a listener under a canopy.
        V tree{elder.x,8.6f,elder.y},peach{-14,3.3f,-1.5f},willow{14.3f,3.6f,4.31f};
        Pair foliage=spatial(tree,state,6.f)+spatial(peach,state,6.f)+spatial(willow,state,6.f);
        Pair direction=pan(glm::dot(gust,state.right)*.078f);
        if(!state.island) foliage=Pair(.86f);
        target.leaf=(.049f+.33f*strength)*(.82f*spring+1.18f*summer+1.10f*autumn+.09f*winter)
                   *(.62f*foliage+.33f*direction);
        if(state.island) target.water=(spatial(state.shore,state,3.9f)+Pair(.08f))*(.93f+.14f*summer-.63f*winter);
        const auto& lake=state.lake;
        if(lake.live){
            float shelter=lake.sheltered?1.f:0.f;
            float weather=(.52f+.38f*lake.wind)*(1-.39f*lake.snow-.17f*lake.fog);
            target.wind*=weather*(1-.53f*shelter);
            target.leaf*=(.66f+.58f*weather)*(1-.68f*shelter);
            float brush=attenuation(state.shore,ear,8.3f);
            target.water=Pair(.11f+.55f*brush+.068f*lake.boat)*(1-.41f*shelter-.27f*lake.snow);
            target.shower=lake.rain*(1-.78f*shelter);
            target.eaves=lake.rain*shelter;
            target.obstruction=lake.obstruction;
            target.bell=spatial(lake.chime,state,18.f)*(1-.08f*lake.rain)*(1-.534f*lake.obstruction);
        }
        if(crossing) {
            if(accepted){
                lastPassage=state.passage;
                emit(Kind::Seal,ear,1.f,.091f,.0006f);
            }
            // Both scenes reach the same soft air bed before the ownership
            // change. The mixer keeps one set of filters and one noise clock.
            const float s=state.passageTime;
            const float world=1.f-glm::smoothstep(.10f,float(Passage::cover),s)
                            +glm::smoothstep(float(Passage::reveal),float(Passage::duration)-.17f,s);
            target.wind=glm::mix(.155f,target.wind,world);
            target.water*=world;target.leaf*=world;
            target.shower*=world;target.eaves*=world;target.bell*=world;
        }
        const bool paced=lake.live&&lake.paced;
        const bool onGround=paced&&initialized&&!changed&&!wake&&soleSerial!=lake.soleSerial;
        soleSerial=lake.soleSerial;
        if(!initialized) {initialized=true;previous=ear;}
        V change=ear-previous;
        previous=ear;
        float stepLength=glm::length(Pair(change.x,change.z));
        if(quiet||!state.walking||(!paced&&stepLength>.85f)) {
            travelling=false;
            distance=0;
        } else {
            if(travelling&&!paced)distance+=stepLength;
            travelling=true;
            if(paced?onGround:(distance>(foot?.72f:.67f)&&t>=nextStep)) {
                distance=0;nextStep=t+.235;foot=!foot;
                Pair r=Pair(ear.x,ear.z)-hall;
                float a=glm::dot(r,outward);
                bool stone=state.island&&(glm::length(r)<2.4f||
                                  (a>=2.f&&a<9.23f&&std::abs(glm::dot(r,across))<=1.09f));
                if(lake.live)stone=paced?lake.soleStone:lake.stone;
                // Sample the surface once at contact. An eave crossing can't
                // change a step halfway through its decay. Snow hides the wet
                // substrate progressively, even after the sky has cleared.
                bool exposed=lake.live&&!(paced?lake.soleSheltered:lake.sheltered);
                float pack=exposed?glm::smoothstep(.10f,.58f,lake.snowpack):0.f;
                float wet=exposed?glm::smoothstep(.08f,.87f,lake.wet)*(1.f-pack):0.f;
                Kind shoe=stone?Kind::StoneStep:(!lake.live&&winter>.61f)?Kind::Snow:Kind::Turf;
                V sole=paced?lake.sole:ear+V(0,-1.55f,0)+state.right*(foot?.22f:-.22f);
                emit(shoe,sole,2.f,glm::mix(stone?.225f:.19f,.19f,pack),.13f,wet,pack);
            }
        }
        if(lake.live){
            if(changed||wake){catSerial=lake.catSerial;tapSerial=lake.tapSerial;lastStroke=int(lake.stroke/tau);eave=t+.15;}
            // An exposure restored during the pull has a valid trajectory
            // but no previous event serial in the new process. Also detect
            // the first frame at or beyond contact in simulation time.
            const bool crossed=approachingBell&&lake.bellAge>=0;
            approachingBell=lake.bellAge<0;
            if(!quiet){
                if(lake.bellAge>=0&&lake.bellAge<15.f&&(crossed||bellSerial!=lake.bellSerial||changed||wake||resumeLake)){
                    bellSerial=lake.bellSerial;
                    if(level>0&&msg.count<msg.cues.size()){
                        auto& note=msg.cues[msg.count++];
                        note.kind=Kind::Bronze;note.gain=Pair(.352f);note.resume=lake.bellAge;
                        ++total;
                    }
                }
                if(catSerial!=lake.catSerial){
                    catSerial=lake.catSerial;emit(Kind::Tabby,lake.cat,2.45f,.133f,.14f);
                }
                if(lake.tapSerial!=tapSerial){
                    tapSerial=lake.tapSerial;emit(Kind::Touch,lake.splash,9.f,.227f,.18f);
                }
                int stroke=int(lake.stroke/tau);
                if(lake.boat>.18f&&stroke>lastStroke)
                    emit(Kind::Oar,ear+V(0,-.77f,0)+state.right*1.34f,3.25f,.263f,.21f);
                lastStroke=stroke;
                if(lake.rain>.1f&&lake.sheltered&&t>=eave){
                    emit(Kind::Eave,ear+state.right*(rng.noise()*2.6f)+V(0,-.81f,0),3.2f,
                        lake.rain*(.04f+.109f*rng.number()),.46f);
                    eave=t+.055+.381*rng.number();
                }
                if(t>=nextBird&&glm::distance(lake.bird,ear)<109.f){
                    float warmth=(1.-.84f*winter)*(1.-.74f*lake.rain-.82f*lake.snow)*lake.brightness;
                    if(warmth>.06f)emit(Kind::Bird,lake.bird,26.f,.207f*warmth,.17f);
                    nextBird=t+(2.56+3.78*rng.number())*(1.+.92*lake.rain+.76*winter+.43*lake.fog);
                }
            }
            return msg;
        }
        if(quiet||!state.island)return msg;
        V bell=pavilionBell();
        if(glm::distance(bell,ear)<15.f&&t>=bellRest&&(strength>.37f||t>=nextBell)){
            emit(Kind::Chime,bell,4.5f,.127f+.164f*strength,.0009f);
            nextBell=t+15+13*rng.number();
            bellRest=t+3.7+1.75*rng.number();
        }
        if(t>=nextBird) {
            float warmth=.91f*spring+summer+.47f*autumn;
            if(warmth>.08f){
                float pick=rng.number();
                V source=pick<.34f?tree:pick<.73f?peach:willow;
                emit(Kind::Bird,source,12.f,.103f*warmth,.19f);
            }
            nextBird=t+7.3+10.5*rng.number()+5*autumn+8*winter;
        }
        // One close petal sound represents a cluster of quiet impacts.
        // A deliberate click takes priority regardless of the auto cooldown.
        if(!fresh)return msg;
        const Splash* chosen=nullptr;
        float nearest=8.5f;
        for(auto& splash:impacts){
            if(!splash.id) {chosen=&splash;break;}
            if(t<nextDrop)continue;
            float d=glm::distance(splash.position,ear);
            if(d<nearest){nearest=d;chosen=&splash;}
        }
        if(chosen) {
            bool click=chosen->id==0;
            emit(click?Kind::Touch:Kind::Petal,chosen->position,click?5.f:2.5f,click?.191f:.044f,.28f);
            nextDrop=t+.33+.34*rng.number();
        }
        return msg;
    }
};

float low(float& state,float x,float a) {state+=a*(x-state);return state;}
// Very short, irregular resonances on top of the wash suggest small
// cavities opening in the shallows. No evenly repeated "drop" sample.
struct Lap {
    float x=0,y=0,a=0,b=0;
    unsigned until=0;
    float sample(Random& rnd) {
        if(!until) {
            float r=rnd.number(),k=rnd.number();
            float theta=(365.f+1500.f*r*r)*tau*dt;
            float decay=.9976f-.0022f*r;
            a=decay*std::cos(theta); b=decay*std::sin(theta);
            y=.014f+.064f*k*k;
            until=850u+unsigned(6200.f*rnd.number());
        }
        --until;
        float u=a*x+b*y;
        y=a*y-b*x;x=u;
        return x;
    }
};
struct Air {
    float shower=0,broad=0,hiss=0,drip=0;
    float rain(float x,float showerGain,float roofGain) {
        float a=low(shower,x,.153f),b=low(broad,x,.023f),c=low(hiss,x,.72f);
        float ring=low(drip,b,.085f);
        return (.18f*(a-b)+.064f*(c-a))*showerGain+(.116f*ring+.055f*(a-b))*roofGain;
    }
    float bass=0,breeze=0,mid=0,leaf=0,foam=0,body=0,leafBody=0,edge=0;
    Lap lap;
    float sample(float x,float wind,float rustle,float wash,Random& rnd) {
        // Difference of one-pole low passes, then round off bright energy
        // above the upper corner of each bed. Distinct spatial envelopes.
        float a=low(bass,x,.0048f),b=low(breeze,x,.027f),c=low(mid,x,.084f);
        float d=low(leaf,x,.258f),e=low(foam,x,.48f);
        float air=low(body,.74f*(b-a)+.27f*(c-b),.084f);
        float fall=low(edge,.22f*(c-b)+.049f*(e-d),.19f);
        float flutter=low(leafBody,.55f*(d-c)+.23f*(e-d),.44f);
        return wind*air+rustle*flutter+wash*(fall+lap.sample(rnd));
    }
};
struct Voice {
    Cue cue{};
    unsigned age=0;
    static constexpr unsigned releaseFrames=rate/12;
    unsigned release=0;
    std::array<float,11> phase{};
    float low1=0,low2=0;
    bool sounding=false;
    float tone(unsigned i,float hz) {
        float& a=phase[i];
        a+=tau*dt*cue.pitch*hz;
        if(a>=tau) a-=tau;
        return std::sin(a);
    }
    float sample(float noise) {
        float t=dt*float(age++);
        switch(cue.kind) {
        case Kind::Seal:{
            // The stone's pair is an octave under the eave bell on the
            // outward trip, a fifth under it on return. Keep a shared overtone.
            if(t>=1.72f){sounding=false;return 0;}
            const float body=.54f*tone(0,419.15f*cue.shape)+.29f*tone(1,420.04f*cue.shape);
            const float ring=.26f*tone(2,839.6f)+.14f*tone(3,1346.1f*cue.shape);
            const float grain=low(low1,noise,.38f)-low(low2,noise,.06f);
            const float edge=.12f*tone(4,2311.f*cue.shape)+.29f*grain;
            return fade(t/.006f)*fade((1.72f-t)*4.f)*
                   (body*std::exp(-2.13f*t)+ring*std::exp(-5.6f*t)+edge*std::exp(-43.f*t));
        }
        case Kind::Bronze:{
            // An imagined large cast bronze bell. Split modes beat slowly,
            // with upper, inharmonic modes dying before the low pair.
            static constexpr float hz[]={78.9f,79.44f,123.4f,156.8f,157.71f,205.5f,263.1f,345.7f,529.8f,866.f,1358.f};
            static constexpr float env[]={.20f,.179f,.38f,.26f,.29f,.46f,.42f,.77f,1.17f,2.24f,6.1f};
            static constexpr float amp[]={.435f,.28f,.14f,.328f,.208f,.095f,.131f,.11f,.073f,.049f,.036f};
            float age=t+cue.resume;
            if(age>=15.f){sounding=false;return 0;}
            float y=0;
            for(unsigned i=0;i<11;i++){
                if(!t&&cue.resume>0)phase[i]=std::fmod(cue.resume*hz[i],1.f)*tau;
                y+=amp[i]*tone(i,hz[i])*std::exp(-age*env[i]);
            }
            y+=.376f*low(low1,noise,.47f)*std::exp(-18.f*age);
            return fade(t/.011f)*fade(15.f-age)*y;
        }
        case Kind::Oar:{
            if(t>.87f){sounding=false;return 0;}
            float grain=low(low1,noise,.239f)-low(low2,noise,.023f);
            float swing=fade(t*19)*std::exp(-4.76f*t);
            float turn=fade((t-.354f)*38.f)*std::exp(-13.f*(t-.354f));
            return (swing+turn)*grain*.87f+.064f*tone(0,132.f+103.f*t)*turn;
        }
        case Kind::Tabby:{
            if(t>.81f){sounding=false;return 0;}
            float open=fade((t-.038f)*8.2f)*fade((.745f-t)*3.6f);
            float syllable=fade((t-.093f)*5.1f)*fade((.64f-t)*3.4f);
            float hz=531.f+219.f*syllable-109.f*t+7.f*std::sin(35*t);
            float y=.62f*tone(0,hz)+(.38f+.18f*syllable)*tone(1,hz*2.003f)
                +.187f*tone(2,hz*3)+.108f*syllable*tone(3,hz*4)+.048f*noise;
            return y*open*(.83f+.17f*syllable);
        }
        case Kind::Eave:{
            if(t>.24f){sounding=false;return 0;}
            float drop=tone(0,1547.f-723.f*std::exp(-53.f*t));
            return fade(t*548.f)*(.61f*drop+.24f*noise)*std::exp(-41*t);
        }
        case Kind::Chime:{
            // Inharmonic bronze partials with a beating pair at the rim.
            // Higher resonances decay before the body of the note.
            if(t>4.6f) sounding=false;
            float y=(.58f*tone(0,838.3f)+.28f*tone(1,839.6f))*std::exp(-1.29f*t)
              +.24f*tone(2,2293.5f)*std::exp(-2.1f*t)
              +.25f*tone(3,1370.2f)*std::exp(-3.2f*t)
              +(.13f*tone(4,4277.7f)+.17f*noise)*std::exp(-69.f*t);
            return fade(t/.0035f)*fade((4.6f-t)*5.f)*y;
        }
        case Kind::Bird:{
            // Two or three phrases. Each short whistle has its own glide.
            float interval=.225f+.128f*cue.shape;
            float k=std::floor(t/interval);
            if(k>=(cue.shape<.52f?2.f:3.f)){ sounding=false;return 0; }
            float a=(t-k*interval)/(interval*(k==1.f?.40f:.41f+.38f*cue.shape));
            if(a>=1)return 0;
            float turn=1.4f*std::sin(16.75f*cue.shape);
            float contour=k==0.f?550.f*std::sin(a*3.f)-270.f*turn*a:
                         k==1.f?200.f+530.f*turn*(a-.5f):670.f*a-230.f;
            float pitch=1770.f+contour+37.f*std::sin(22*a+.64f*k)+97.f*std::sin(15*a+cue.shape*9.f);
            float env=fade(8*a)*fade((1-a)*2.6f);
            return env*(1-.18f*k)*(.81f*tone(0,pitch)+.078f*tone(1,2.02f*pitch)+.025f*noise);
        }
        case Kind::Touch: case Kind::Petal:{
            bool tap=cue.kind==Kind::Touch;
            if(t>.47f)sounding=false;
            float root=tap?497.f:1110.f;
            float rising=1.10f-.39f*std::exp(-37.f*t);
            float body=.41f*tone(0,root*rising)*std::exp(-36*t);
            float air=low(low1,noise,.41f)-low(low2,noise,.026f);
            float bubble=t-.037f-.038f*cue.shape;
            if(bubble>0) body+=.235f*tone(1,1.93f*root*rising)*std::exp(-39*bubble)*fade(240*bubble);
            float last=t-.117f;
            if(last>0) body+=.092f*tone(2,2.39f*root*rising)*std::exp(-55*last)*fade(200*last);
            return fade(t/.0041f)*(body+.57f*air*std::exp(-13*t));
        }
        default:{
            if(t>.34f)sounding=false;
            bool hard=cue.kind==Kind::StoneStep;
            float pack=cue.snowpack;
            float thump=tone(0,glm::mix(hard?135.f:96.f,96.f,pack)-std::min(38.f,310*t));
            float heel=std::exp(-38*t)*fade(215*t);
            float grit=low(low1,noise,glm::mix(hard?.48f:.27f,.27f,pack))-low(low2,noise,.042f);
            float toe=t-.063f-.044f*cue.shape;
            float crunch=toe<0?0:fade(48*toe)*std::exp(-23*toe);
            float contact=hard?.75f:cue.kind==Kind::Snow?1.63f:1.05f;
            float step=.49f*heel*thump+grit*glm::mix(contact,1.63f,pack)*(.6f*heel+crunch);
            if(cue.wet<=0)return step;
            // Water squeezed out just after heel contact. Reuse this voice's
            // noise and clock so no extra events or random draws are needed.
            float squeeze=std::max(0.f,t-.013f-.009f*cue.shape);
            float spray=fade(190.f*squeeze)*std::exp(-43.f*squeeze);
            float film=.43f*(noise-low1)+.115f*tone(1,429.f+438.f*fade(37.f*squeeze));
            return step*(1.f-.16f*cue.wet)+cue.wet*spray*film*(hard?1.f:.47f);
        }}
    }
};
struct Mixer {
    Random rng;
    Target target{},current{};
    std::array<Voice,polyphony> voices{};
    Air air[2];
    std::array<Pair,5977> tail{};
    unsigned pos=0,active=0,mod=0;
    float sway=0,spray=0,veil=0,f1=0,f2=0,f3=0;
    void retire(bool includeSeal){
        for(auto& v:voices)
            if(v.sounding&&!v.release&&(includeSeal||v.cue.kind!=Kind::Seal))
                v.release=Voice::releaseFrames;
    }
    void idle(){
        target.level=target.feedback=0;
        retire(true);
    }
    void accept(const Message& m) {
        target=m.target;
        if(m.releaseWorld||target.feedback==0)retire(target.feedback==0);
        for(unsigned i=0;i<m.count;++i) for(auto& v:voices)if(!v.sounding){
            v={};v.cue=m.cues[i];v.sounding=true;break;
        }
    }
    static Sample encode(float x) {
        float soft=x/(1+.17f*std::abs(x));
        return Sample(glm::clamp(soft,-.999f,.999f)*32767.f);
    }
    void mix(Sample* out,unsigned frames) {
        for(unsigned i=0;i<frames;++i){
            // No loops or prerecorded beds. A pair of slowly varying
            // random envelopes make the breeze and lap ebb independently.
            if((mod++&255u)==0){
                low(sway,rng.noise(),.009f);
                low(spray,rng.noise(),.022f);
                low(veil,rng.noise(),.043f);
            }
            float movement=std::max(.26f,1.f+5.1f*low(f1,sway,.00042f));
            float foam=std::max(.13f,.71f+5.9f*low(f2,spray,.00044f));
            float shiver=std::max(.08f,.59f+5.7f*low(f3,veil,.0018f));
            low(current.wind,target.wind,.00024f);
            low(current.level,target.level,.0021f);
            low(current.feedback,target.feedback,.0021f);
            current.leaf+=.00032f*(target.leaf-current.leaf);
            current.water+=.00031f*(target.water-current.water);
            current.bell+=.00073f*(target.bell-current.bell);
            low(current.obstruction,target.obstruction,.00059f);
            low(current.shower,target.shower,.00024f);low(current.eaves,target.eaves,.00024f);
            float common=rng.noise();
            Pair room;
            for(int j=0;j<2;++j)room[j]=air[j].sample(.60f*common+.76f*rng.noise(),
                current.wind*movement,current.leaf[j]*(.35f*movement+.65f*shiver),current.water[j]*foam,rng);
            if(current.shower+current.eaves>.00001f)for(int j=0;j<2;++j)
                room[j]+=air[j].rain(.298f*common+.83f*rng.noise(),current.shower,current.eaves);
            Pair accents(0),feedback(0);
            for(auto& v:voices) if(v.sounding){
                float x=v.sample(rng.noise());
                if(v.release){
                    x*=fade(float(--v.release)/float(Voice::releaseFrames));
                    if(!v.release)v.sounding=false;
                }
                if(v.cue.kind==Kind::Bronze){
                    float muffled=low(v.low2,x,.044f);
                    accents+=current.bell*v.cue.gain*glm::mix(x,muffled,.923f*current.obstruction);
                }
                else (v.cue.kind==Kind::Seal?feedback:accents)+=v.cue.gain*x;
            }
            // Two quiet, asymmetric early reflections. Both gains below
            // unity. A small dither-free floor also avoids denormal tails.
            Pair returnA=tail[(pos+1733u)%tail.size()],returnB=tail[pos];
            Pair echo=Pair(returnA.y,returnA.x)*.114f+returnB*.082f;
            tail[pos]=accents+echo;
            if(std::abs(tail[pos].x)+std::abs(tail[pos].y)<1.e-13f)tail[pos]=Pair(0);
            pos=(pos+1)%unsigned(tail.size());
            Pair sound=current.level*(room+accents+echo)+current.feedback*feedback;
            out[i*2]=encode(sound.x);
            out[i*2+1]=encode(sound.y);
        }
        active=0;for(auto& v:voices)if(v.sounding)++active;
    }
};

// Fixed single-writer/single-reader mailbox. Playback consumes no files,
// scene pointers, allocation, locks or OS calls inside the synthesis step.
struct Bus {
    static constexpr unsigned slots=128;
    std::array<Message,slots> data{};
    std::atomic<unsigned> put{0},get{0},active{0};
    std::atomic<std::uint64_t> rendered{0};
    std::atomic<bool> running{false};
    Mixer mixer;
    unsigned age=0;
    void send(const Message& msg){
        unsigned write=put.load(std::memory_order_relaxed);
        if(write-get.load(std::memory_order_acquire)==slots)return;
        data[write%slots]=msg;
        put.store(write+1,std::memory_order_release);
    }
    void fill(Sample* out) {
        unsigned next=get.load(std::memory_order_relaxed),end=put.load(std::memory_order_acquire);
        if(next!=end) {
            while(next!=end) mixer.accept(data[(next++)%slots]);
            get.store(next,std::memory_order_release);
            age=0;
        }
        // No fresh frame after a focus loss or a sleep: fade instead of
        // replaying a gust until the user returns to the window.
        if(age>idleFrames) mixer.idle();
        else age+=block;
        mixer.mix(out,block);
        active.store(mixer.active,std::memory_order_relaxed);
        rendered.fetch_add(block,std::memory_order_relaxed);
    }
};
struct Device : Bus {
#ifdef __APPLE__
    static constexpr const char* backend="AudioQueue";
    AudioQueueRef queue=nullptr;
    static void render(void* context,AudioQueueRef q,AudioQueueBufferRef b) {
        Device& d=*static_cast<Device*>(context);
        if(!d.running.load())return;
        d.fill(static_cast<Sample*>(b->mAudioData));
        b->mAudioDataByteSize=block*4;
        if(d.running.load()&&AudioQueueEnqueueBuffer(q,b,0,nullptr)!=noErr)
            d.running.store(false);
    }
    bool start(){
        AudioStreamBasicDescription f{};
        f.mSampleRate=rate;
        f.mFormatID=kAudioFormatLinearPCM;
        f.mFormatFlags=kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked;
        f.mBytesPerPacket=f.mBytesPerFrame=4;
        f.mFramesPerPacket=1;f.mChannelsPerFrame=2;f.mBitsPerChannel=16;
        if(AudioQueueNewOutput(&f,render,this,nullptr,nullptr,0,&queue)!=noErr)return false;
        for(int i=0;i<3;++i){
            AudioQueueBufferRef b=nullptr;
            if(AudioQueueAllocateBuffer(queue,block*4,&b)!=noErr)return false;
            std::fill_n(static_cast<Sample*>(b->mAudioData),block*2,Sample(0));
            b->mAudioDataByteSize=block*4;
            if(AudioQueueEnqueueBuffer(queue,b,0,nullptr)!=noErr)return false;
        }
        running.store(true);
        return AudioQueueStart(queue,nullptr)==noErr;
    }
    void stop(){
        running.store(false);
        if(queue){
            AudioQueueStop(queue,true);
            AudioQueueDispose(queue,true);
            queue=nullptr;
        }
    }
#elif defined(_WIN32)
    static constexpr const char* backend="waveOut";
    HWAVEOUT port=nullptr;
    HANDLE notify=nullptr;
    struct Slot {
        WAVEHDR desc{};
        std::array<Sample,2*block> pcm{};
        bool prepared=false;
    };
    std::array<Slot,3> buffers{};
    std::thread worker;
    bool start(){
        notify=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!notify)return false;
        WAVEFORMATEX fmt{};
        fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=rate;
        fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=rate*4;
        if(waveOutOpen(&port,WAVE_MAPPER,&fmt,reinterpret_cast<DWORD_PTR>(notify),0,
                       CALLBACK_EVENT)!=MMSYSERR_NOERROR)return false;
        for(auto& b:buffers){
            b.desc.lpData=reinterpret_cast<LPSTR>(b.pcm.data());b.desc.dwBufferLength=block*4;
            if(waveOutPrepareHeader(port,&b.desc,sizeof(WAVEHDR))!=MMSYSERR_NOERROR)return false;
            b.prepared=true;
            if(waveOutWrite(port,&b.desc,sizeof(WAVEHDR))!=MMSYSERR_NOERROR)return false;
        }
        running.store(true);
        worker=std::thread([this]{
            unsigned cursor=0;
            while(running.load()){
                DWORD status=WaitForSingleObject(notify,250);
                if(status==WAIT_FAILED) {running.store(false);return;}
                // Preserve FIFO order even after a late wake and multiple
                // completions. Nothing calls waveOut from a driver callback.
                for(std::size_t i=0;i<buffers.size()&&running.load();++i) {
                    auto& slot=buffers[cursor];
                    if(!(slot.desc.dwFlags&WHDR_DONE))break;
                    fill(slot.pcm.data());
                    if(waveOutWrite(port,&slot.desc,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
                        running.store(false);return;
                    }
                    cursor=(cursor+1)%unsigned(buffers.size());
                }
            }
        });
        return true;
    }
    void stop() {
        running.store(false);
        if(notify)SetEvent(notify);
        if(worker.joinable())worker.join();
        if(port) {
            waveOutReset(port);
            for(auto& b:buffers)if(b.prepared)waveOutUnprepareHeader(port,&b.desc,sizeof(WAVEHDR));
            waveOutClose(port);port=nullptr;
        }
        if(notify) { CloseHandle(notify);notify=nullptr; }
    }
#else
    static constexpr const char* backend="no native backend";
    bool start(){return false;}
    void stop(){}
#endif
    ~Device(){stop();}
};

struct Recording {
    std::ofstream out;
    Mixer mix;
    unsigned count=0;
    explicit Recording(const fs::path& p) {
        if(p.has_parent_path())fs::create_directories(p.parent_path());
        out.exceptions(std::ios::failbit|std::ios::badbit);
        out.open(p,std::ios::binary);
        header();
    }
    void header(){
        auto put=[&](std::uint32_t n,int bytes) {
            for(int i=0;i<bytes;++i)out.put(static_cast<char>((n>>(8*i))&255));
        };
        out.seekp(0);
        out.write("RIFF",4);put(36+count*4,4);out.write("WAVEfmt ",8);put(16,4);
        put(1,2);put(2,2);put(rate,4);put(rate*4,4);put(4,2);put(16,2);
        out.write("data",4);put(count*4,4);
    }
    void through(double t) {
        if(t>double(maxFrames)/rate)throw std::length_error("WAV exceeds RIFF PCM limit");
        auto end=static_cast<unsigned>(std::llround(t*rate));
        std::array<Sample,block*2> pcm;
        const unsigned start=count;
        while(count<end){
            unsigned n=std::min(end-count,block);
            if(count-start>idleFrames)mix.idle();
            mix.mix(pcm.data(),n);
            // Both supported platforms use little-endian, signed 16-bit PCM.
            out.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(n*4));
            count+=n;
        }
    }
    void close() {
        if(out.is_open()) {header();out.close();}
    }
    ~Recording() { try{close();}catch(...){ } }
};

fs::path preferencePath() {
#ifdef _WIN32
    std::array<wchar_t,32768> path{};
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path.data(),DWORD(path.size()));
    if(n&&n<path.size())return fs::path(path.data())/"TaohuayuanDreamscape"/"audio.txt";
#elif defined(__APPLE__)
    const char* home=std::getenv("HOME");
    if(home&&*home)return fs::path(home)/"Library"/"Preferences"/"org.taohuayuan.dreamscape.audio.txt";
#endif
    return {};
}
}
struct Audio::Impl {
    Director source;
    Device output;
    std::unique_ptr<Recording> capture;
    fs::path prefs;
    float volume=.56f;
    bool muted=false;
    double last=0;
    Impl(bool play,const fs::path& wav){
        if(!wav.empty()) capture=std::make_unique<Recording>(wav);
        // An unattended render never depends on the listener's last settings.
        if(play&&!capture)try{
            prefs=preferencePath();
            std::ifstream file(prefs);
            float v;bool m;
            if(file>>v>>m&&std::isfinite(v)&&v>=0&&v<=1){volume=v;muted=m;}
        }catch(...){}
        if(play)try {
            if(!output.start())output.stop();
        }catch(...){output.stop();}
        std::cout<<"Audio "<<Device::backend<<" "
                 <<(!play?"disabled":output.running.load()?"open":"unavailable, silent")
                 <<" 48000 Hz stereo, capture "<<(capture?"on":"off")<<'\n';
    }
    void save() const noexcept {
        if(prefs.empty())return;
        try{
            fs::create_directories(prefs.parent_path());
            std::ofstream stream(prefs);
            stream<<volume<<' '<<muted<<'\n';
        }catch(...){}
    }
};
Audio::Audio(bool play,const fs::path& wav):impl(std::make_unique<Impl>(play,wav)){}
Audio::~Audio()=default;
void Audio::update(double elapsed,const SoundState& state,const Wind& wind){
    auto& a=*impl;
    if(!std::isfinite(elapsed)||elapsed<a.last||elapsed<0)return;
    a.last=elapsed;
    auto m=a.source.direct(elapsed,state,wind,a.muted?0.f:a.volume);
    if(a.output.running.load())a.output.send(m);
    if(a.capture){
        a.capture->through(elapsed);
        a.capture->mix.accept(m);
    }
}
void Audio::finish(double elapsed){
    if(impl->capture){
        if(std::isfinite(elapsed)&&elapsed>=impl->last) impl->capture->through(elapsed);
        impl->capture->close();impl->capture.reset();
    }
}
void Audio::toggleMute(){impl->muted=!impl->muted;impl->save();}
void Audio::adjust(float delta){
    if(!std::isfinite(delta))return;
    impl->volume=glm::clamp(impl->volume+delta,0.f,1.f);
    impl->save();
}
bool Audio::ready()const{return impl->output.running.load();}
bool Audio::muted()const{return impl->muted;}
float Audio::volume()const{return impl->volume;}
unsigned Audio::active()const{
    return impl->capture?impl->capture->mix.active:impl->output.active.load(std::memory_order_relaxed);
}
std::uint64_t Audio::events()const{return impl->source.total;}
std::uint64_t Audio::playbackFrames()const{return impl->output.rendered.load(std::memory_order_relaxed);}
} // namespace grove
