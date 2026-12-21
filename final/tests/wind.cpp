#include "Wind.hpp"
#include "HeightField.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace grove;
using V=glm::vec3;
using Q=glm::quat;
constexpr V eye(0,2.2f,3);
constexpr double h=1./120.;
Q rotation(const Inst& a) { return Q(a.rotation.w,V(a.rotation)); }
void check(bool pass,const char* reason) {
    if(!pass) throw std::runtime_error(reason);
}
void equal(V a,V b,float tolerance,const char* reason) {
    check(glm::length(a-b)<=tolerance,reason);
}
WindInput drag(double dt,double x,double y,int w=1280,int height=720) {
    return WindInput{true,x*w*dt,y*height*dt,w,height,{0,0,-1},{1,0,0}};
}
std::size_t missing(const std::vector<Inst>& flowers) {
    std::size_t n=0;
    for(const auto& f:flowers) {
        unsigned mask=unsigned(f.bloom.w);
        check(float(mask)==f.bloom.w && mask<32,"invalid missing mask");
        for(;mask;mask&=mask-1) ++n;
    }
    return n;
}
void accounting(const Wind& wind,const std::vector<Inst>& flowers) {
    auto c=wind.stats();
    check(wind.particles().size()<=wind.capacity(),"pool overflow");
    check(c.released==missing(flowers),"detachment mask and event count disagree");
    check(c.released==c.flying+c.grounded+c.recycled,"inconsistent particle lifecycle");
    check(c.flying+c.grounded==wind.particles().size(),"particles not drawn exactly once");
}
std::vector<Inst> sources(const HeightField& field,V offset=V(0)) {
    const auto tree=growTree(20261214u);
    std::vector<Inst> result;
    for(V at : {V(0),V(4.1f,0,-2),V(-4.1f,0,-2),V(0,0,-5)}) {
        at+=offset;
        at.y=field.heightAt(at.x,at.z).value();
        for(const auto& f:tree.flowers) {
            Inst a;
            a.posScale=glm::vec4(f.p+at,f.scale);
            a.rotation={f.q.x,f.q.y,f.q.z,f.q.w};
            a.bloom={f.delay,f.duration,f.seed,0};
            a.misc={at.y,1.4f,0,0};
            result.push_back(a);
        }
    }
    return result;
}

void gestureTest(const HeightField& ground) {
    std::vector<Inst> blank;
    Wind sim;
    sim.reset(blank);
    double dt=1./60;
    sim.update(dt,0,-1,eye,drag(dt,0,0),ground,blank);
    equal(sim.userWind(),V(0),0,"stationary press produced a gust");
    auto sample=[&](WindInput input) {
        sim.clearGesture();
        for(int i=1;i<=60;++i) sim.update(dt,float(dt*i),-1,eye,input,ground,blank);
        return sim.userWind();
    };
    V gentle=sample(drag(dt,.24,0));
    equal(gentle,V(9.5f*.24f*(1.f-std::exp(-1.f/.14f)),0,0),1.e-5f,"incorrect exponential response");
    equal(gentle,sample(drag(dt,.24,0,2560,1440)),1.e-6f,"DPI changed velocity");
    equal(gentle,-sample(drag(dt,-.24,0)),1.e-6f,"horizontal reversal");
    V faster=sample(drag(dt,.65,0));
    check(faster.x>2.f*gentle.x,"drag speed has no effect");
    auto top=drag(dt,0,-.24);
    top.forward=V(0,-1,0);
    equal(sample(top),V(0,0,-gentle.x),1.e-5f,"top view produced an unstable basis");
    top.right=V(0,0,1);
    equal(sample(top),V(gentle.x,0,0),1.e-5f,"yaw fallback ignored camera right");
    check(glm::length(sample(drag(dt,1.e6,-1.e6)))<=9.0001f,"wind cap exceeded");
    for(int i=1;i<=60;++i) sim.update(dt,float(dt*i),-1,eye,drag(dt,0,0),ground,blank);
    check(glm::length(sim.userWind())<.01f,"stationary hold did not decay");
    V release=sample(drag(dt,.8,0));
    sim.clearGesture(true);
    equal(sim.userWind(),release,0,"pause changed visible wind");
    sim.update(0,0,-1,eye,{},ground,blank);
    equal(sim.userWind(),release,0,"pause advance mutated gust");
    for(int i=1;i<=24;++i) sim.update(dt,float(dt*i),-1,eye,{},ground,blank);
    equal(sim.userWind(),release*std::exp(-1.f),1.e-5f,"incorrect release decay");
    sim.clearGesture();
    equal(sim.userWind(),V(0),0,"stale input after focus loss");
    sim.update(.2,2,-1,eye,drag(.2,.4,0),ground,blank);
    equal(sim.userWind(),V(3.8f*(1.f-std::exp(-.1f/.14f)),0,0),1.e-5f,"speed used capped interval");
    sim.update(50,50,-1,eye,drag(.01,1,0),ground,blank);
    equal(sim.userWind(),V(0),0,"inactive time produced a wind spike");
    sim.update(dt,51,-1,eye,drag(dt,0,1,0,0),ground,blank);
    equal(sim.userWind(),V(0),0,"zero window size generated a wind spike");
    sim.update(dt,52,-1,eye,drag(dt,std::numeric_limits<double>::quiet_NaN(),0),ground,blank);
    equal(sim.userWind(),V(0),0,"nonfinite pointer input");
}

void sparseInputTest(const HeightField& field) {
    // Cursor events at 60 Hz, independently sampled by the display. At 240
    // Hz three of every four frames contain no cursor event at all.
    for(int hz : {30,60,120,144,240}) {
        Wind sim;
        std::vector<Inst> flowers;
        sim.reset(flowers);
        int previous=0;
        for(int i=1;i<=hz;++i) {
            int events=(60*i)/hz;
            auto input=drag((events-previous)/60.0,.75,0);
            sim.update(1./hz,float(i)/hz,-1,eye,input,field,flowers);
            previous=events;
        }
        std::cout<<"displayHz="<<hz<<" cursorHz=60 gust="<<sim.userWind().x<<'\n';
        check(std::abs(sim.userWind().x-7.125f)<.12f,"coalesced pointer events lost displacement");
    }
}

void attachmentTest(const HeightField& field,std::vector<Inst> flowers) {
    Wind sim(1);
    sim.reset(flowers);
    for(int i=1;i<=120;++i) sim.update(h,float(i*h),.05f,eye,drag(h,.93,0),field,flowers);
    check(!sim.stats().released,"an unopened bud shed a petal");
    for(int i=121;i<=360 && !sim.stats().released;++i)
        sim.update(h,float(i*h),20,eye,drag(h,.93,0),field,flowers);
    Release event=sim.lastRelease();
    check(event.id==1 && sim.track(1),"no release in a strong gust");
    const auto& f=flowers.at(event.flower);
    check(unsigned(f.bloom.w)==(1u<<event.part),"wrong source bit cleared");
    V at(f.posScale);
    V pivot=at+sway(at,f.misc.x,f.misc.y,event.time,sim.userWind());
    equal(V(event.pose.posScale),pivot,1.e-6f,"unswayed emission origin");
    check(glm::length(pivot-at)>.0001f,"test did not exercise a moving anchor");
    check(event.pose.posScale.w==f.posScale.w && event.pose.bloom.z==f.bloom.z,
          "scale or colour seed changed on release");
    Q expected=rotation(f)*petalRotation(float(event.part),1.f,f.bloom.z);
    check(unsigned(event.pose.misc.w)==event.part,"lost source petal variation");
    for(int lod=0;lod<2;++lod)for(const auto& vertex:makePetal(lod,int(event.part)).vertices) {
        V p=pivot+expected*(vertex.p*f.posScale.w);
        const auto& particle=sim.particles().at(0);
        equal(V(particle.posScale)+rotation(particle)*(vertex.p*particle.posScale.w),p,2.e-6f,
              "particle appeared with a discontinuous pose");
    }
    for(int i=1;i<=60;++i)
        sim.update(h,event.time+float(i*h),20,eye,drag(h,.93,0),field,flowers);
    check(sim.stats().released==1 && sim.stats().blocked>0,"full pool case not exercised");
    accounting(sim,flowers);
    sim.reset(flowers);
    check(!sim.lastRelease().id && !sim.track(1) && sim.particles().empty() && !missing(flowers),
          "reset failed to restore attachment state");
    equal(sim.userWind(),V(0),0,"reset retained a gust");
    Wind disabled(0);
    disabled.reset(flowers);
    for(int i=1;i<=120;++i) disabled.update(h,float(i*h),20,eye,drag(h,.93,0),field,flowers);
    check(!disabled.stats().released && disabled.stats().blocked>0,"zero capacity released petals");
    accounting(disabled,flowers);
}

// The same gesture as a function of time, integrated at several display rates.
struct Snapshot {
    V wind, centre;
    std::size_t live;
    std::uint64_t released;
    float firstLanding;
};
Snapshot trajectory(const HeightField& field,std::vector<Inst> flowers,int fps) {
    Wind sim;
    sim.reset(flowers);
    double dt=1./fps;
    float contact=-1;
    V gust{};
    std::uint64_t previous=0;
    for(int i=0;i<fps*6;++i) {
        WindInput input{};
        switch(i/fps) {
            case 0: input=drag(dt,.73,0); break;
            case 1: input=drag(dt,0,-.54); break;
            case 2: input=drag(dt,-.68,.10); break;
            case 3: input=drag(dt,0,0); break;
            case 4: input=drag(dt,.35,0); break;
            default: break;
        }
        float t=float((i+1)*dt);
        sim.update(dt,t,20+t,eye,input,field,flowers);
        for(auto& event:sim.frameReleases()) {
            check(event.id==++previous && sim.track(event.id),"dropped a release within the frame");
            check(event.time<=t+.00001f && event.time+dt+.00001f>=t,"incorrect release timestamp");
        }
        check(previous==sim.stats().released,"release log skipped an event");
        if(i+1==fps) gust=sim.userWind();
        if(sim.stats().grounded && contact<0) contact=t;
    }
    check(sim.stats().grounded>0 && sim.stats().flying>0,"missing flight or contact");
    accounting(sim,flowers);
    V c(0);
    for(const auto& a:sim.particles()) c+=V(a.posScale);
    return {gust,c/float(sim.particles().size()),sim.particles().size(),sim.stats().released,contact};
}

void collisionTest(const HeightField& field,std::vector<Inst> flowers,V offset) {
    Mesh petal[5][2];
    for(int part=0;part<5;++part)for(int lod=0;lod<2;++lod)petal[part][lod]=makePetal(lod,part);
    Wind sim(8);
    sim.reset(flowers);
    float minimum=1.e6f, first=-1;
    bool turning=false,settled=false,sliding=false;
    V lastPosition{};
    Q original(1,0,0,0);
    for(int i=1;i<=120*40;++i) {
        float t=float(i*h);
        bool emitting=i<=120;
        sim.update(h,t,emitting?30.f:-1.f,eye+offset,emitting?drag(h,.93,0):WindInput{},field,flowers);
        if(i%30==0) accounting(sim,flowers);
        for(const auto& a:sim.particles()) {
            Q q=rotation(a);
            check(std::abs(glm::length(q)-1.f)<.00001f,"rotation drift");
            check(a.misc.w>=0&&a.misc.w<5,"invalid petal shape");
            for(auto& model:petal[unsigned(a.misc.w)])for(auto& v:model.vertices) {
                V p=V(a.posScale)+q*(v.p*a.posScale.w);
                float y=field.heightAt(p.x,p.z).value();
                check(std::isfinite(p.y) && p.y-y>=-.00002f,"a petal vertex crossed the rendered terrain");
                minimum=std::min(minimum,p.y-y);
            }
        }
        if(const auto* a=sim.track(1)) {
            if(first<0) {
                original=rotation(*a); first=t;
                check(sim.groundedAge(1)<0,"newly released particle flagged as grounded");
            }
            if(std::abs(glm::dot(original,rotation(*a)))<.86f) turning=true;
            V p(a->posScale);
            float gap=p.y-field.heightAt(p.x,p.z).value();
            if(gap<.045f && sim.stats().grounded && glm::distance(lastPosition,p)>.0001f) sliding=true;
            if(sim.groundedAge(1)>.5f && gap<.015f && glm::distance(lastPosition,p)<1.e-7f) settled=true;
            lastPosition=p;
        }
    }
    check(turning && sliding && settled,"missing tumble, contact motion or rest");
    check(minimum<.00065f,"petals do not actually touch the surface");
    check(sim.stats().recycled==8 && !sim.track(1),"particles were not recycled");
    accounting(sim,flowers);
    std::cout<<"minimum rendered vertex clearance m="<<minimum<<" after contact, recycled="
             <<sim.stats().recycled<<'\n';
}

void focusTest(const HeightField& field) {
    // One fully open blossom in front of the lens, one outside the
    // simulation horizon. This exercises the local rate without a tree ID.
    std::vector<Inst> sites(2);
    sites[0].posScale=glm::vec4(0,2,0,1);
    sites[0].bloom=glm::vec4(0,1,.75f,0);
    sites[1]=sites[0]; sites[1].posScale.z=-26;
    Wind sim;
    sim.reset(sites);
    const V p(sites[0].posScale);
    for(int i=1;i<=480;++i) {
        float t=65.f+float(i*h);
        V camera=p+sway(p,0,0,t,sim.userWind())+V(0,0,.27f);
        sim.update(h,t,20,camera,drag(h,.81,0),field,sites);
    }
    check(sites[0].bloom.w>0,"no detachment on a strongly blown close-up");
    check(sites[1].bloom.w==0,"emission outside the source horizon");
    accounting(sim,sites);
}

void longevityTest(const HeightField& field,std::vector<Inst> flowers) {
    Wind sim(96);
    sim.reset(flowers);
    auto capacity=sim.particles().capacity();
    for(int i=1;i<=30*65;++i) {
        double dt=1./30.;
        sim.update(dt,float(i*dt),30,eye,drag(dt,(i/120)%2 ? .94:-.94,0),field,flowers);
        if(i%30==0) {
            accounting(sim,flowers);
            check(sim.particles().capacity()==capacity,"particle buffer grew across generations");
        }
    }
    check(sim.stats().recycled>sim.capacity()*4 && sim.stats().blocked>0,"too few pool cycles");
    std::cout<<"65s pool="<<sim.capacity()<<" released="<<sim.stats().released
             <<" blocked="<<sim.stats().blocked<<" recycled="<<sim.stats().recycled<<'\n';
}
}

int main() try {
    HeightField field;
    auto flowers=sources(field);
    gestureTest(field);
    sparseInputTest(field);
    attachmentTest(field,flowers);
    Snapshot reference=trajectory(field,flowers,120);
    for(int fps:{30,60,120,144}) {
        Snapshot s=trajectory(field,flowers,fps);
        equal(s.wind,reference.wind,.0001f,"frame-rate dependent wind");
        check(std::abs(double(s.released)-double(reference.released))<=2,"frame-rate dependent shedding");
        equal(s.centre,reference.centre,.055f,"frame-rate dependent trajectories");
        check(std::abs(s.firstLanding-reference.firstLanding)<.04f,"frame-rate dependent collision time");
        std::cout<<"displayHz="<<fps<<" gust="<<s.wind.x<<" released="<<s.released<<" live="<<s.live
                 <<" firstContact="<<s.firstLanding<<" centroidDelta="<<glm::distance(s.centre,reference.centre)<<'\n';
    }
    V hill(18,0,-44);
    collisionTest(field,flowers,V(0));
    collisionTest(field,sources(field,hill),hill);
    focusTest(field);
    longevityTest(field,flowers);
    std::cout<<"Wind checks passed using "<<flowers.size()<<" real blossom sites.\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Wind test failed: "<<e.what()<<'\n';
    return 1;
}
