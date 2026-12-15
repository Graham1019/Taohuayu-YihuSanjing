#include "PetalJourney.hpp"
#include <algorithm>
#include <cmath>

namespace grove {
namespace {
using namespace glm;
vec3 centreOf(const Inst& petal) {
    return vec3(petal.posScale)+rotationOf(petal)*(vec3(.03f,.003f,0)*petal.posScale.w);
}
// Convert a world-space wind cue to logical mouse movement in the changing
// camera basis. No force, particle position or integration step is overridden.
void drag(Controls& c,double dt,vec3 cue) {
    bool down=dot(cue,cue)>0;
    if(c.right!=down)c.button(true,down,c.width*.5,c.height*.5);
    if(down) {
        vec3 f=normalize(c.camera.forward()*vec3(1,0,1));
        c.motion(c.x+dt*c.width*dot(c.camera.right(),cue),c.y-dt*c.height*dot(f,cue));
    }
}
}
void PetalJourney::start(Controls& c,Clock& clock,Garden& g,Wind& wind) {
    *this={};
    c.cancelAll();c.paused=false;c.mode=Controls::Mode::Flight;
    wind.reset(g.layout.flowers);
    clock.time=8.;clock.bloom=g.layout.lastBloom+2.;
    c.camera=viewFor(3,g,float(clock.time),wind.userWind());
}
void PetalJourney::drive(double dt,Controls& c,Clock& clock,Garden& g,Wind& wind) {
    if(!source.id)c.camera=viewFor(3,g,float(clock.time),wind.userWind());
    vec3 cue(0);
    if(clock.time>=10.&&(!source.id||clock.time-source.time<.31)&&clock.time<13.)cue={-.505f,0,.62f};
    // Leave the first ring alone. Then curve the second drag along the
    // shore, so a cluster already at the edge can spread out in the eddy.
    if(source.id&&clock.time<21.9) {
        float wet=wind.floatingAge(source.id);
        if(wet>.8f)cue=mix(vec3(.438f,0,-.76f),vec3(.81f,0,-.44f),smoothstep(3.2f,4.2f,wet));
    }
    drag(c,dt,cue);
}
const Inst* PetalJourney::follow(Controls& c,Clock& clock,Garden& g,Wind& wind) {
    float now=float(clock.time);
    if(!source.id) {
        c.camera=viewFor(3,g,now,wind.userWind());
        c.camera.fov+=5.5f*smoothstep(8.65f,10.36f,now);
        focus=.255f*g.layout.flowers.at(g.macro).posScale.w;
        for(const auto& e:wind.frameReleases())if(e.flower==g.macro){
            source=e;origin=c.camera;wind.highlight(e.id);
            break;
        }
        if(!source.id)return nullptr;
    }
    const Inst* particle=wind.track(source.id);
    if(particle)last=centreOf(*particle);
    if(landed<0&&wind.groundedAge(source.id)>=0)landed=now;
    float age=std::max(0.f,now-source.time);
    float handoff=smoothstep(.055f,1.43f,age);
    float above=smoothstep(.13f,2.36f,age);
    float water=smoothstep(1.14f,3.13f,age);
    float drift=smoothstep(3.51f,7.46f,age);
    float pull=landed<0?0:smoothstep(.69f,3.63f,now-landed);
    vec3 start=centreOf(source.pose);
    vec3 a=origin.eye-start;
    vec3 side=mix(vec3(-.093f,.093f,.196f),vec3(-.177f,.091f,.139f),above);
    vec3 b=mix(side,vec3(-.051f,.273f,.325f),water);
    b=mix(b,vec3(.067f,.204f,.28f),drift);
    // Rise above the wet shelf as the eye backs out over the open side
    // of the cove. The point of stranding varies with the input cadence.
    b=mix(b,vec3(-.54f,.82f,2.21f),pull);
    vec3 offset=normalize(mix(normalize(a),normalize(b),handoff))*mix(length(a),length(b),handoff);
    vec3 aim=mix(a+origin.forward()*length(a),vec3(0),handoff);
    aim+=vec3(.065f,.432f,-.135f)*pull;
    c.camera.look(last+offset,last+aim,mix(origin.fov,37.f,handoff)+2.4f*pull);
    c.camera.confine(g.field);
    focus=dot(last-c.camera.eye,c.camera.forward());
    return particle;
}
}
