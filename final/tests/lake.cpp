#include "Lake.hpp"
#include "Scene.hpp"
#include "Wind.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace {
using namespace grove;
using V=glm::vec3;
using XZ=glm::vec2;
constexpr double step=1./120.;
constexpr V eye(-.6f,.95f,1.f);
void check(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
WindInput drag(double dt,float speed) {
    return {true,dt*speed*1280,0,1280,720,{0,0,-1},{1,0,0}};
}
glm::quat q(const Inst& i){return {i.rotation.w,V(i.rotation)};}
V centre(const Inst& a) {return V(a.posScale)+q(a)*(V(.030f,.003f,0)*a.posScale.w);}
TerrainConfig bank(int shape) {
    TerrainConfig cfg;
    // Controlled contact fixtures. The second has a beach starting at x=2.3.
    if(shape==0) cfg.heightFunction=[](float,float){return -1.f;};
    if(shape==1) cfg.heightFunction=[](float x,float){return std::clamp((x-2.3f)*.45f,-1.f,.5f);};
    if(shape==2) cfg.heightFunction=[](float,float){return .5f;};
    return cfg;
}
std::vector<Inst> branch() {
    // Real flower orientations and timing on a compact overwater test rack.
    auto tree=growTree(20261214u);
    std::vector<Inst> result;
    for(auto& f:tree.flowers) {
        Inst i;
        i.posScale=glm::vec4(V(-.8f,.71f,0)+.115f*f.p,f.scale);
        i.rotation={f.q.x,f.q.y,f.q.z,f.q.w};
        i.bloom={f.delay,f.duration,f.seed,0};
        result.push_back(i);
    }
    return result;
}
void waves() {
    float peak=0,err=0,peakNormal=0;
    for(int i=0;i<4000;++i) {
        float a=i*.4547f,t=i*.025f;
        XZ at{17.f*std::sin(a*3.5f),15.f*std::cos(1.3f*a)};
        V hand=9.f*std::cos(.072f*i)*V(std::cos(a),0,std::sin(a));
        V n=lakeNormal(at,t,hand);
        V wave=lakeWave(at,t,hand);
        check(std::isfinite(wave.x)&&std::abs(wave.x)<.0163f,"excessive wave");
        check(n.y>.998f&&std::abs(glm::length(n)-1)<.000002f,"invalid water normal");
        peak=std::max(peak,std::abs(wave.x));
        constexpr float dx=.004f;
        for(int axis=0;axis<2;++axis) {
            XZ d{};d[axis]=dx;
            float slope=(lakeHeight(at+d,t,hand)-lakeHeight(at-d,t,hand))/(2*dx);
            err=std::max(err,std::abs(slope-wave[axis+1]));
        }
        float age=ringSeconds*i/4000;
        XZ off=lakeRing({0,.73f*age-.02f},{0,0,age,.23f});
        peakNormal=std::max(peakNormal,glm::length(off));
        check(glm::length(lakeRing(at,{at,age,.23f}))==0,"ring singularity");
    }
    check(peak>.010f&&err<.00012f,"wave gradient does not match height");
    check(peakNormal>.04f&&peakNormal<.231f,"invisible or excessive impulse");
    check(glm::length(lakeRing({1.3f,0},{0,0,ringSeconds,.23f}))==0,"expired ring");
    std::cout<<"height_peak_m="<<peak<<" derivative_error="<<err<<" impulse_peak="<<peakNormal<<'\n';
}

// One real petal surface, isolated from the rest of the pool. A gust pushes it
// to the positive X side of a controlled inlet; only the approach is scripted.
void tracked(const std::vector<Inst>& original) {
    HeightField field(bank(1));
    Scene water(field);
    auto source=original;
    Wind sim(1);
    sim.reset(source);
    sim.highlight(1);
    int taps=0,splashes=0;
    float released=-1,landed=-1,tapped=-1,stranded=-1,settling=-1;
    V firstWater{},firstBank{};
    float maxFloatingError=0;
    for(int k=1;k<120*25;++k) {
        float t=float(k*step);
        bool emit=released<0, blowing=landed>=0&&t-landed>.55f;
        sim.update(step,t,emit?20.f:-1.f,eye,emit||blowing ? drag(step,1) : WindInput{},field,source,&water);
        if(released<0&&sim.stats().released) {
            released=t;
            auto& rel=sim.lastRelease();
            check(rel.id==1&&unsigned(source.at(rel.flower).bloom.w)==(1u<<rel.part),"wrong real source bit");
            sim.clearGesture();
        }
        for(auto& e:sim.frameSplashes()) {
            if(!e.id){++taps;continue;}
            ++splashes;
            check(e.id==1&&landed<0&&released>=0&&released<t,"duplicate or unowned water entry");
            check(std::abs(lakeHeight({e.position.x,e.position.z},e.time,sim.userWind())-e.position.y)<.00001f,
                  "event below the lake");
            check(!sim.ripples().empty()&&sim.ripples().front().w>.1f,"no initial ring");
            landed=t;firstWater=e.position;
        }
        if(auto* a=sim.track(1)) {
            V p=centre(*a);
            check(std::isfinite(glm::dot(p,p))&&std::abs(glm::length(q(*a))-1)<.00002f,"lost rigid pose");
            check(p.y>-.022f,"sank to the lake bed");
            if(sim.floatingAge(1)>=0) {
                check(landed>=0&&sim.groundedAge(1)<0&&stranded<0,"invalid water phase");
                if(t-landed>.23f&&tapped<0) {
                    check(!sim.touch({std::numeric_limits<float>::infinity(),0}),"accepted invalid touch");
                    check(sim.touch({p.x-.06f,p.z})&&!sim.touch({p.x,p.z}),"touch cooldown failed");
                    tapped=t;
                }
                if(t-landed>.5f) {
                    float y=lakeHeight({p.x,p.z},t,sim.userWind());
                    float error=std::abs(y-p.y);
                    maxFloatingError=std::max(maxFloatingError,error);
                    V n=lakeNormal({p.x,p.z},t,sim.userWind());
                    check(error<.009f&&std::abs(glm::dot(n,q(*a)*V(0,1,0)))>.998f,"floating pose drifted");
                }
            }
            if(sim.groundedAge(1)>=0) {
                check(landed>=0&&tapped>0,"unexpected first hit on land");
                if(stranded<0) {stranded=t;firstBank=p;}
                settling=glm::length(XZ(p.x-firstBank.x,p.z-firstBank.z));
                check(settling<.001f&&p.x<2.37f,"stranded petal crossed into land");
            }
        }
    }
    check(taps==1&&splashes==1&&sim.stats().splashes==1,"missing or repeated water impulses");
    check(sim.stats().beached==1&&settling>=0&&stranded-landed>1&&firstBank.x-firstWater.x>.8f,"drift did not reach bank");
    check(sim.particles().empty()&&sim.ripples().empty()&&sim.stats().recycled==1,"tracked systems did not expire");
    std::cout<<"test_rack first_release_s="<<released<<" splash_s="<<landed<<" tap_s="<<tapped
             <<" beach_s="<<stranded<<" drift_x="<<firstBank.x-firstWater.x
             <<" water_centre_offset_max_m="<<maxFloatingError<<'\n';
}
void limit(const std::vector<Inst>& original,bool dry) {
    HeightField field(bank(dry?2:0));
    Scene target(field);
    auto source=original;
    Wind sim(73);
    sim.reset(source);
    std::unordered_set<std::uint64_t> entered;
    std::size_t peak=0;
    for(int k=1;k<=60*48;++k) {
        double dt=1./60.;
        WindInput input=drag(dt,(k/40)%2?.98f:-.98f);
        // Verify that the distant island portrait still responds to wind.
        V camera=k<120?V(0,22,65):eye;
        sim.update(dt,float(k*dt),k<60*26?30.f:-1.f,camera,input,field,source,&target);
        if(k==119) check(sim.stats().released>0,"no shedding from the island portrait");
        for(auto& e:sim.frameSplashes())
            check(e.id&&entered.insert(e.id).second,"an ID splashed twice");
        auto w=sim.stats();
        check(w.flying+w.floating+w.grounded==sim.particles().size(),"double counted state");
        check(w.released==w.recycled+sim.particles().size()&&w.splashes==entered.size(),"lifecycle mismatch");
        check(w.ripples==sim.ripples().size()&&w.ripples<=maxRipples,"visible ring budget exceeded");
        peak=std::max(peak,w.ripples);
        for(auto& body:sim.particles()) {
            float y=centre(body).y;
            check(std::isfinite(y)&&y>(dry?.48f:-.02f),"missed first support");
        }
    }
    auto w=sim.stats();
    check(w.blocked>0&&w.released>sim.capacity()&&w.recycled==w.released&&w.ripples==0,"failed saturation cleanup");
    check(dry ? !w.splashes : w.splashes==w.released&&peak==maxRipples,"incorrect ground / lake priority");
    std::cout<<(dry ? "dry" : "wet")<<" rack released="<<w.released<<" blocked="<<w.blocked
             <<" recycled="<<w.recycled<<" splash_events="<<w.splashes<<" peak_rings="<<peak<<'\n';
    sim.reset(source);
    check(!sim.stats().released&&!sim.stats().splashes&&!sim.stats().beached&&sim.ripples().empty(),"reset failed");
    for(auto& f:source) check(f.bloom.w==0,"reset left a missing petal");
}
}

int main() try {
    waves();
    auto real=branch();
    tracked(real);
    limit(real,false);
    limit(real,true);
    std::cout<<"Lake checks passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"Lake test failed: "<<e.what()<<'\n';
    return 1;
}
