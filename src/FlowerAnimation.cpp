#include "FlowerAnimation.h"
#include "FlowerGeometry.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace {
unsigned index(unsigned id) { if(id<1||id>15) throw std::out_of_range("Flower ID"); return id-1; }
float progress(double t,double start,double duration) { return static_cast<float>(std::clamp((t-start)/duration,0.0,1.0)); }
}
FlowerAnimation::FlowerAnimation() {
    constexpr std::array<unsigned,15> order{5,11,2,14,7,1,12,9,4,15,6,13,3,10,8};
    for(unsigned rank=0;rank<15;++rank) {
        unsigned id=order[rank];
        auto& s=schedules_[id-1];
        s.id=id;s.startDelay=rank*.42;s.bloomDuration=2.2+.2*flowerVariation(id,71);
        for(unsigned j=0;j<5;++j) s.petalOffsets[j]=.1*(1+flowerVariation(id*5+j,73));
        // One petal starts immediately; the others follow within 0.2 seconds.
        s.petalOffsets[id%5]=0;
        duration_=std::max(duration_,s.startDelay+s.bloomDuration);
    }
}
bool FlowerAnimation::start() {
    if(state_==State::Blooming||state_==State::Paused) return false;
    time_=0;state_=State::Blooming;return true;
}
void FlowerAnimation::restart() { time_=0;state_=State::Idle; }
void FlowerAnimation::togglePause() {
    if(state_==State::Blooming) state_=State::Paused;
    else if(state_==State::Paused) state_=State::Blooming;
}
void FlowerAnimation::advance(double dt,bool active) {
    if(state_!=State::Blooming||!active||!std::isfinite(dt)||dt<=0) return;
    time_=std::min(duration_,time_+std::min(dt,.1));
    if(time_>=duration_) state_=State::Finished;
}
float FlowerAnimation::flowerProgress(unsigned id) const {
    const auto& s=schedules_[index(id)];return progress(time_,s.startDelay,s.bloomDuration);
}
float FlowerAnimation::petalProgress(unsigned id,unsigned petal) const {
    const auto& s=schedules_[index(id)];if(petal>=5) throw std::out_of_range("Petal index");
    return progress(time_,s.startDelay+s.petalOffsets[petal],s.bloomDuration-s.petalOffsets[petal]);
}
bool FlowerAnimation::flowerVisible(unsigned id) const { return state_!=State::Idle&&time_>=schedules_[index(id)].startDelay; }
std::array<bool,15> FlowerAnimation::budMask() const {
    std::array<bool,15> mask{};for(unsigned id=1;id<=15;++id) mask[id-1]=!flowerVisible(id);return mask;
}
float FlowerAnimation::ease(float t) { t=std::clamp(t,0.f,1.f);return std::clamp(t*t*t*(t*(t*6-15)+10),0.f,1.f); }
float FlowerAnimation::curvature(float p) { return .12f*(1-ease(p)); }
float FlowerAnimation::angle(unsigned id,unsigned petal,float mature) const {
    float e=ease(petalProgress(id,petal));
    if(e==1) return mature;
    float closed=1.28f+.06f*flowerVariation(id*5+petal,79);
    return mature+(closed-mature)*(1-e);
}
