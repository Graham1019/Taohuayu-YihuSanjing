#include "Wind.hpp"
#include "HeightField.h"
#include "Lake.hpp"
#include "Scene.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

namespace grove {
namespace {
using V = glm::vec3;
using Q = glm::quat;
constexpr V up(0,1,0);
constexpr V centre(.030f,.003f,0);
constexpr double step = 1.0 / 120.0;
constexpr float h = float(step);

// Compile the exact GLSL formulas a second time with GLM's vector operations.
namespace math {
using glm::vec3;
using glm::vec4;
using glm::sin;
using glm::cos;
using glm::max;
using glm::mix;
using glm::dot;
using glm::clamp;
#include "../assets/shaders/wind.glsl"
}

Q quat(glm::vec4 q) { return Q(q.w,q.x,q.y,q.z); }
glm::vec4 components(Q q) { return {q.x,q.y,q.z,q.w}; }
V unit(V x, V fallback) {
    float d = glm::dot(x,x);
    return std::isfinite(d) && d > 1.e-8f ? x/std::sqrt(d) : fallback;
}
V limit(V x, float maximum) {
    float d = glm::dot(x,x);
    if(!std::isfinite(d)) return V(0);
    return d>maximum*maximum ? x*(maximum/std::sqrt(d)) : x;
}

// Independent generator for each Poisson clock. Sampling motion parameters
// never changes the future event stream, including in a saturated pool.
struct Random {
    std::uint32_t state;
    double next() {
        state ^= state<<13; state ^= state>>17; state ^= state<<5;
        return (double(state)+.5) / 4294967296.0;
    }
    double exponential() { return -std::log(next()); }
    float between(float a, float b) { return a+(b-a)*float(next()); }
};

struct Body {
    Inst pose;
    std::uint64_t id;
    V centreWorld, velocity, omega;
    float phase, spin, massFactor, scale, lifetime, grounded=-1, age=0;
    float floating=-1,strandHeight=0;
    bool stranded=false;
};

// Both wind and rendering use the HW2 heightfield's h00--h11 diagonal.
// This is its piecewise planar face normal, not a smoothed shading normal.
V groundNormal(const HeightField& field, V p) {
    const auto& cfg = field.config();
    const unsigned n=cfg.subdivisions;
    float u=glm::clamp((p.x/cfg.size+.5f)*n,0.f,float(n));
    float v=glm::clamp((p.z/cfg.size+.5f)*n,0.f,float(n));
    unsigned x=std::min(unsigned(u),n-1), z=std::min(unsigned(v),n-1);
    float a=field.sample(x,z), d=field.sample(x+1,z+1);
    float b=field.sample(x+1,z), c=field.sample(x,z+1);
    float cell=cfg.size/n;
    return glm::normalize(v-z>=u-x ? V(c-d,cell,a-c) : V(a-b,cell,b-d));
}

// Exact support over the vertices of the rendered curved mesh. Sampling
// heightAt at each transformed XZ point also handles cells straddling a ridge.
float support(const HeightField& field, const std::vector<V>& vertices, const Body& p, Q q) {
    float floor=-std::numeric_limits<float>::infinity();
    for(V v:vertices) {
        V offset = q*(v*p.pose.posScale.w);
        auto y=field.heightAt(p.centreWorld.x+offset.x,p.centreWorld.z+offset.z);
        if(y) floor=std::max(floor,*y-offset.y);
    }
    return floor+.00045f;
}

void fly(Body& p, Q& q, V air, float t) {
    V n=q*up, longAxis=q*V(1,0,0), side=q*V(0,0,1);
    V relative=air-p.velocity;
    float speed=glm::length(relative);
    V direction=speed>1.e-6f ? relative/speed : V(0);
    float incidence=glm::dot(n,direction);
    // Effective area depends on the instantaneous orientation. Mass and
    // area both scale quadratically, so uniform size cancels in A/m.
    float area=.00145f*(.13f+.87f*std::abs(incidence));
    float mass=.000015f*p.massFactor;
    float drag=.5f*1.225f*1.21f*area/mass;
    // Analytic quadratic drag over one step with frozen air and orientation.
    float factor=drag*speed*h;
    p.velocity+=relative*(factor/(1.f+factor));

    // A bounded side force gives occasional glides. A damped angular model
    // combines a pressure-alignment torque and flutter about the local axes.
    float wobble=std::sin(6.4f*t+p.phase);
    float drive=std::min(speed,1.f);
    V glide=(n-incidence*direction)*incidence*std::min(18.f,6.f*speed*speed);
    p.velocity+=h*(V(0,-9.81f,0)+glide+side*(1.35f*wobble*drive));
    p.centreWorld+=h*p.velocity;
    V spin=side*p.spin + longAxis*(3.1f*wobble) + n*(1.6f*std::cos(3.2f*t+p.phase));
    V torque=glm::cross(n,direction)*(10.f*incidence);
    p.omega=limit(p.omega+h*(3.9f*(drive*spin-p.omega)+torque),10.f);
    // World-space angular velocity left-multiplies the orientation.
    q=glm::normalize(q+(.5f*h)*(Q(0,p.omega)*q));
}

bool advance(Body& p, const HeightField& field, const std::vector<V>& vertices, V hand, float t) {
    constexpr float slide=.36f, fade=1.4f;
    p.age+=h;
    Q q=quat(p.pose.rotation);
    if(p.grounded<0) {
        fly(p,q,worldWind(p.centreWorld,t,hand),t);
        auto y=field.heightAt(p.centreWorld.x,p.centreWorld.z);
        if(!y || p.age>24.f) return false;
        if(p.centreWorld.y < *y+.085f*p.scale) {
            float floor=support(field,vertices,p,q);
            if(p.centreWorld.y<=floor) {
                p.grounded=0;
                p.centreWorld.y=floor;
            }
        }
    } else {
        p.grounded+=h;
        if(p.grounded>=p.lifetime) return false;
        if(p.grounded<slide) {
            V n=groundNormal(field,p.centreWorld);
            // Remove inward velocity, damp tangential slip, choose the
            // closest side so that a face-down petal need not flip over.
            p.velocity=limit(p.velocity-glm::dot(p.velocity,n)*n,2.3f)*std::exp(-12.f*h);
            p.centreWorld+=h*p.velocity;
            if(!field.heightAt(p.centreWorld.x,p.centreWorld.z)) return false;
            V from=q*up;
            if(glm::dot(from,n)<0) n=-n;
            Q align=glm::normalize(Q(1.f+glm::dot(from,n),glm::cross(from,n)));
            q=glm::normalize(glm::slerp(q,align*q,1.f-std::exp(-21.f*h)));
            p.centreWorld.y=support(field,vertices,p,q);
        } else if(p.grounded>p.lifetime-fade) {
            p.pose.posScale.w=p.scale*glm::smoothstep(0.f,fade,p.lifetime-p.grounded);
            p.centreWorld.y=support(field,vertices,p,q);
        } else {
            return true; // static resting contacts need no integration
        }
    }
    p.pose.rotation=components(q);
    p.pose.posScale=glm::vec4(p.centreWorld-q*(centre*p.pose.posScale.w),p.pose.posScale.w);
    return true;
}

// An impact is recorded once, when a body changes from Air to Lake. The
// visible ring list is independently bounded. Nearby rings have priority over
// very distant ones; new faraway petals cannot flicker out a fresh near ring.
using XZ=glm::vec2;
XZ horizontal(V p) { return {p.x,p.z}; }
struct Impulses {
    std::vector<glm::vec4> rings;
    std::vector<Splash> frame;
    XZ pending{};
    float quiet=0;
    std::uint64_t hero=0, serial=0;
    bool touchPending=false;

    explicit Impulses(std::size_t n) {
        rings.reserve(maxRipples);
        frame.reserve(n+1);
    }
    void reset() {
        rings.clear(); frame.clear(); quiet=0; touchPending=false; hero=0;
    }
    void age() {
        quiet=std::max(0.f,quiet-h);
        for(auto& r:rings) r.z+=h;
        rings.erase(std::remove_if(rings.begin(),rings.end(),[](glm::vec4 r) {
            return r.z>=ringSeconds;
        }),rings.end());
    }
    void add(XZ p, XZ eye, float power) {
        glm::vec4 added(p,0,power);
        if(rings.size()<maxRipples) { rings.push_back(added); return; }
        // A tracked petal (0.16) is protected for its full lifetime.
        auto priority=[&](glm::vec4 r) {
            if(r.w==.16f) return 1.e8f;
            XZ delta=XZ(r)-eye;
            float ageBias=1.f-glm::smoothstep(.56f,ringSeconds,r.z);
            return r.w>.16f ? 1.f+ageBias : ageBias/(1.f+glm::dot(delta,delta));
        };
        auto retire=std::min_element(rings.begin(),rings.end(),[&](auto a,auto b) {
            return priority(a)<priority(b);
        });
        if(power>=.16f || priority(added)>priority(*retire)*(retire->z<.45f?7.f:1.08f))
            *retire=added;
    }
    void splash(const Body& body,V eye,float t,float y) {
        V p(body.centreWorld.x,y,body.centreWorld.z);
        frame.push_back({body.id,t,p,++serial});
        float force=std::min(1.f,.42f*std::abs(body.velocity.y)+.35f*body.scale);
        add(horizontal(p),horizontal(eye),body.id==hero?.16f:.066f+.044f*force);
    }
    bool tap(XZ point,std::vector<Body>& live) {
        if(quiet>0 || touchPending || !std::isfinite(glm::dot(point,point)))return false;
        quiet=.24f;
        pending=point; touchPending=true;
        add(point,point,.23f);
        // A touch pushes nearby floating petals outward. The flow then
        // damps the additional speed naturally; grounded ones stay put.
        for(auto& p:live) if(p.floating>=0) {
            V out=p.centreWorld-V(point.x,p.centreWorld.y,point.y);
            float r=glm::length(out);
            if(r<1.2f) p.velocity+=unit(out,V(1,0,0))*(.44f*(1-glm::smoothstep(0.f,1.2f,r)));
        }
        return true;
    }
    void begin(float t,V hand) {
        frame.clear();
        if(touchPending) {
            frame.push_back({0,t,{pending.x,lakeHeight(pending,t,hand),pending.y},++serial});
            touchPending=false;
        }
    }
};

// Height offset required to keep both displayed petal meshes tangent to
// the local water plane. The contact patch is only about five cm wide.
float tangentOffset(const std::vector<V>& vertices,float scale,Q q,V n) {
    V local=glm::conjugate(q)*n;
    float extent=0;
    for(auto v:vertices) extent=std::max(extent,-glm::dot(v,local));
    return extent*scale/n.y;
}
V faceNormal(V wave) { return glm::normalize(V(-wave.y,1,-wave.z)); }
Q approach(Q q,V n,float rate) {
    V from=q*up;
    if(glm::dot(from,n)<0) n=-n;
    Q align=glm::normalize(Q(1.f+glm::dot(from,n),glm::cross(from,n)));
    return glm::normalize(glm::slerp(q,align*q,1.f-std::exp(-rate*h)));
}
// Only the pavilion has a walkable, roofed lower storey. Elsewhere an
// overhead triangle is a solid boulder, even on an abrupt sideways hit.
float contactSurface(const Scene& scene,float x,float z,float ceiling) {
    XZ radial=XZ(x,z)-hall;
    return scene.surface(x,z,glm::dot(radial,radial)<25.f?ceiling:1.e5f);
}
V islandNormal(const Scene& scene,V p) {
    constexpr float eps=.012f;
    auto level=[&](float x,float z) {
        float s=contactSurface(scene,p.x+x,p.z+z,p.y+.095f);
        return glm::clamp(s,p.y-.055f,p.y+.055f);
    };
    return glm::normalize(V(level(-eps,0)-level(eps,0),2*eps,level(0,-eps)-level(0,eps)));
}
// Check both real petal meshes against terrace, steps, banks and soil at
// initial contact and final rest. A narrower set suffices during a slide.
float islandSupport(const Scene& scene,const std::vector<V>& vertices,
                    const Body& p,Q q,bool precise) {
    float floor=-1.e5f;
    auto stride=precise ? 1u : 7u;
    float bound=p.centreWorld.y+.095f*p.scale;
    for(std::size_t i=0;i<vertices.size();i+=stride) {
        V offset=q*(vertices[i]*p.pose.posScale.w);
        auto y=contactSurface(scene,p.centreWorld.x+offset.x,p.centreWorld.z+offset.z,bound);
        if(y<=bound) floor=std::max(floor,y-offset.y);
    }
    return floor<-1.e4f ? p.centreWorld.y : floor+.00045f;
}

void touchDown(Body& p,float t,float level,float supported,Impulses& impulses,V eye,WindStats& counts) {
    // Can be called from direct flight or a short slip off the edge of a
    // wet stone. After beaching, a body never returns to this transition.
    p.floating=0;
    p.grounded=-1;
    ++counts.splashes;
    impulses.splash(p,eye,t,level);
    p.centreWorld.y=supported;
    p.velocity=limit(V(p.velocity.x,0,p.velocity.z)*.12f,.54f);
    p.lifetime+=4.5f;
}
void strand(Body& p,WindStats& counts) {
    ++counts.beached;
    p.velocity=V(0);
    p.lifetime=std::min(4.85f,std::max(1.4f,p.lifetime-p.floating));
    p.scale=p.pose.posScale.w;
    p.grounded=0;
    p.floating=-1;
    p.stranded=true;
    // Keep the last wet position instead of reprojecting the petal onto
    // the top of a cliff just because one vertex overhangs that triangle.
    p.strandHeight=p.centreWorld.y;
}

float rideHeight(const Body& p,Q q,const std::vector<V>& vertices,V n,float seconds) {
    float weight=glm::smoothstep(.08f,.30f,seconds);
    float ride=(glm::dot(q*up,n)>0.f?.0035f:.0052f)*p.pose.posScale.w;
    if(weight<1) ride=glm::mix(tangentOffset(vertices,p.pose.posScale.w,q,n),ride,weight);
    return ride;
}
// A soft disk contact in the surface film keeps a drifting petal from
// tunnelling straight through one already caught on the bank. Snapshot
// previous positions so deleting a particle cannot invalidate a link.
struct SurfaceFilm {
    struct Entry {
        XZ centre;
        float radius;
        bool fixed;
        std::uint64_t id;
        int next;
    };
    static constexpr int side=128,slots=side*side;
    std::array<int,slots> first{};
    std::vector<Entry> bodies;
    explicit SurfaceFilm(std::size_t n){ bodies.reserve(n); }
    static int index(float x) {return int(std::floor(x/.092f));}
    static unsigned hash(int x,int z) {
        // Tiled addressing gives nine distinct neighbourhood lists. Distant
        // tiles may share lists, but a contact still requires true proximity.
        return (std::uint32_t(x)&(side-1))+side*(std::uint32_t(z)&(side-1));
    }
    void sample(const std::vector<Body>& live) {
        bodies.clear();
        if(live.size()<2)return;
        first.fill(-1);
        for(auto& b:live)if(b.floating>=0||b.stranded) {
            XZ p=horizontal(b.centreWorld);
            auto& start=first[hash(index(p.x),index(p.y))];
            bodies.push_back({p,.027f*b.pose.posScale.w,b.stranded,b.id,start});
            start=int(bodies.size()-1);
        }
    }
    void redirect(const Body& b,V& next) const {
        if(bodies.size()<2)return;
        XZ p=horizontal(next),v=horizontal(b.velocity),correction(0);
        int x=index(p.x),z=index(p.y);
        int budget=32;
        for(int j=z-1;j<=z+1&&budget>0;++j)for(int i=x-1;i<=x+1&&budget>0;++i) {
            for(int k=first[hash(i,j)];k>=0&&budget>0;k=bodies[k].next) {
                --budget;
                auto& a=bodies[k];
                if(a.id==b.id)continue;
                XZ d=p-a.centre;
                float gap=.027f*b.pose.posScale.w+a.radius;
                float r2=glm::dot(d,d);
                if(r2>=gap*gap)continue;
                float r=std::sqrt(r2);
                XZ n=r>.00001f?d/r:XZ(b.id<a.id?-1.f:1.f,0);
                correction+=n*((gap-r)*(a.fixed?.96f:.52f));
                if(a.fixed) {
                    // Divert some of the incoming flow around the stuck
                    // blade. Only a solid surface can end the drift.
                    XZ tangent(-n.y,n.x);
                    if(glm::dot(v,tangent)<0)tangent=-tangent;
                    correction+=tangent*(h*.69f*std::max(0.f,-glm::dot(v,n)));
                }
            }
        }
        next+=limit(V(correction.x,0,correction.y),.69f*h);
    }
};

// Rigid impact followed by drag in a weak surface current. Once stranded,
// a body cannot repeatedly leave and re-enter the lake as wave crests pass.
void drift(Body& p,Q& q,const Scene& scene,const std::vector<V>& vertices,
           V hand,float t,WindStats& counts,const SurfaceFilm& film) {
    V here=p.centreWorld;
    float sw=std::sin(.47f*t+.63f*here.x+.38f*here.z+p.phase);
    V current(.033f+.034f*sw,0,-.045f+.043f*std::cos(.35f*t-.33f*here.x+.31f*here.z));
    current+=.044f*hand;
    p.velocity=glm::mix(current,p.velocity,std::exp(-4.2f*h));
    V next=here+h*p.velocity;
    film.redirect(p,next);
    V wave=lakeWave(horizontal(next),t,hand);
    V n=faceNormal(wave);
    // Test the centre, the leading edge and the four principal extremities
    // of the flexible blade. At capped surface speeds a tick moves < 1 cm.
    const float span=p.pose.posScale.w;
    V tip=unit(p.velocity,V(0))*(.025f*span);
    V u=q*V(.026f*span,0,0),v=q*V(0,0,.022f*span);
    for(V offset:{V(0),tip,u,-u,v,-v}) {
        if(scene.surface(next.x+offset.x,next.z+offset.z)>=wave.x-.0008f) {
            strand(p,counts);
            return;
        }
    }
    float turn=(.095f*p.spin+.14f*sw)*h;
    q=approach(glm::angleAxis(turn,n)*q,n,18.f);
    next.y=wave.x+rideHeight(p,q,vertices,n,p.floating);
    p.centreWorld=next;
}

bool islandAdvance(Body& p,const Scene& scene,const std::vector<V>& vertices,
                   V hand,float t,V eye,Impulses& impulses,WindStats& counts,const SurfaceFilm& film) {
    constexpr float slide=.36f,fade=1.4f;
    p.age+=h;
    Q q=quat(p.pose.rotation);
    if(p.floating>=0) {
        p.floating+=h;
        if(p.floating>=p.lifetime) return false;
        if(p.floating>p.lifetime-fade)
            p.pose.posScale.w=p.scale*glm::smoothstep(0.f,fade,p.lifetime-p.floating);
        drift(p,q,scene,vertices,hand,t,counts,film);
    } else if(p.grounded>=0) {
        p.grounded+=h;
        if(p.grounded>=p.lifetime) return false;
        if(p.stranded) {
            if(p.grounded>p.lifetime-fade)
                p.pose.posScale.w=p.scale*glm::smoothstep(0.f,fade,p.lifetime-p.grounded);
            V wave=lakeWave(horizontal(p.centreWorld),t,hand);
            V n=faceNormal(wave);
            q=approach(q,n,18.f);
            p.centreWorld.y=std::max(p.strandHeight*.25f,
                wave.x+rideHeight(p,q,vertices,n,p.grounded));
        } else if(p.grounded<slide) {
            V n=islandNormal(scene,p.centreWorld);
            p.velocity=limit(p.velocity-glm::dot(p.velocity,n)*n,2.3f)*std::exp(-12.f*h);
            V before=p.centreWorld;
            p.centreWorld+=h*p.velocity;
            q=approach(q,n,21.f);
            float floor=islandSupport(scene,vertices,p,q,p.grounded+h>=slide);
            // Do not glide up a steep discontinuity or fall into a lower
            // storey. A petal carried to the lip comes to rest on the rim.
            if(std::abs(floor-before.y)>.045f||
               contactSurface(scene,p.centreWorld.x,p.centreWorld.z,before.y+.095f*p.scale)>before.y+.095f*p.scale) {
                p.velocity=V(0);p.centreWorld=before;
                floor=islandSupport(scene,vertices,p,q,true);
            }
            p.centreWorld.y=floor;
            if(floor<.018f+.045f*p.scale) {
                V wave=lakeWave(horizontal(p.centreWorld),t,hand);
                float water=wave.x+tangentOffset(vertices,p.scale,q,faceNormal(wave));
                float level=scene.surface(p.centreWorld.x,p.centreWorld.z);
                if(level<wave.x && water>floor)
                    touchDown(p,t,wave.x,water,impulses,eye,counts);
            }
        } else if(p.grounded>p.lifetime-fade) {
            p.pose.posScale.w=p.scale*glm::smoothstep(0.f,fade,p.lifetime-p.grounded);
            float floor=islandSupport(scene,vertices,p,q,false);
            p.centreWorld.y=std::max(floor,p.centreWorld.y-.0035f);
        } else return true;
    } else {
        V before=p.centreWorld;
        fly(p,q,worldWind(p.centreWorld,t,hand),t);
        V at=p.centreWorld;
        if(p.age>24.f || !std::isfinite(glm::dot(at,at))) return false;
        float y=contactSurface(scene,at.x,at.z,before.y+.095f*p.scale);
        // A side wall may rise much more than the petal's span in one
        // horizontal substep. Keep the last valid XZ instead of lifting the
        // petal to the top or letting it fall through the solid.
        if(y>before.y+.095f*p.scale) {
            p.velocity.x=p.velocity.z=0;
            p.centreWorld.x=at.x=before.x;
            p.centreWorld.z=at.z=before.z;
            y=contactSurface(scene,at.x,at.z,before.y+.095f*p.scale);
        }
        bool close=at.y<y+.08f*p.scale;
        bool shallows=at.y<.018f+.045f*p.scale;
        if(close || shallows) {
            float hard=close ? islandSupport(scene,vertices,p,q,true) : -1.e5f;
            float water=-1.e5f;
            V wave{};
            if(shallows) {
                wave=lakeWave(horizontal(at),t,hand);
                if(y<wave.x) water=wave.x+tangentOffset(vertices,p.scale,q,faceNormal(wave));
            }
            if(water>hard && at.y<=water) {
                // Keep the exact first-entry event even if all eight visible
                // wave slots already carry stronger or more relevant packets.
                touchDown(p,t,wave.x,water,impulses,eye,counts);
            } else if(at.y<=hard) {
                p.grounded=0;
                p.centreWorld.y=hard;
            }
        }
    }
    p.pose.rotation=components(q);
    p.pose.posScale=glm::vec4(p.centreWorld-q*(centre*p.pose.posScale.w),p.pose.posScale.w);
    return true;
}

using CellKey=std::uint64_t;
CellKey key(int x, int z) {
    return (CellKey(std::uint32_t(x))<<32) | std::uint32_t(z);
}
constexpr float width=5.f;
int cell(float x) { return int(std::floor(x/width)); }
struct Cell {
    V centreWorld{};
    std::vector<std::size_t> members;
};
struct Region {
    const Cell* cell;
    double cumulative;
};
struct Candidate {
    std::size_t index;
    double cumulative;
};
} // namespace

V worldWind(V p,float t,V hand) { return math::worldWind(p,t,hand); }
V sway(V p,float y,float phase,float t,V hand) { return math::sway(p,y,phase,t,hand); }
float bloomProgress(float t,glm::vec4 bloom) { return math::bloomProgress(t,bloom); }
Q petalRotation(float part,float progress,float seed) {
    return quat(math::petalRotation(part,progress,seed));
}

Inst attachedPetal(const Inst& flower,unsigned part,float time,float bloomTime,V hand) {
    Inst pose=flower;
    V anchor=V(flower.posScale);
    V offset=sway(anchor,flower.misc.x,flower.misc.y,time,hand);
    float progress=bloomProgress(bloomTime,flower.bloom);
    Q local=petalRotation(float(part),progress,flower.bloom.z);
    pose.posScale=glm::vec4(anchor+offset,flower.posScale.w);
    pose.rotation=components(glm::normalize(quat(flower.rotation)*local));
    pose.bloom.w=0;
    pose.misc.w=float(part); // Select the very same petal surface after detachment.
    return pose;
}

struct Wind::Impl {
    std::size_t maxBodies, flowerCount=0;
    std::array<std::vector<V>,5> vertices;
    std::vector<Body> live;
    std::vector<Inst> draw;
    std::vector<Release> frame;
    std::unordered_map<CellKey,Cell> grid;
    std::vector<Region> regions;
    std::vector<Candidate> nearSites;
    std::uint64_t epoch=0;
    Impulses waves;
    SurfaceFilm film;
    WindStats counts;
    Release last;
    V hand{}, previousHand{}, forward{0,0,-1};
    double backlog=0, next=0, nextNear=0;
    std::array<V,4> recent{};
    unsigned samples=0,cursor=0;
    V pending{};
    bool held=false;
    Random events{0x51d73493u}, detail{0xa15d32b7u}, motion{0xd5ce3a7bu};

    explicit Impl(std::size_t capacity):maxBodies(capacity),waves(capacity),film(capacity) {
        live.reserve(capacity); draw.reserve(capacity); frame.reserve(std::min<std::size_t>(capacity,72));
        regions.reserve(169);
        // Either LOD can be used when the eye approaches a resting particle.
        // Keep the support invariant under such a camera change.
        for(int part=0;part<5;++part)for(int lod=0;lod<2;++lod)
            for(const auto& v:makePetal(lod,part).vertices) vertices[part].push_back(v.p-centre);
    }
    void reset(std::vector<Inst>& flowers) {
        ++epoch;
        grid.clear(); regions.clear(); nearSites.clear();
        live.clear(); draw.clear(); frame.clear();
        waves.reset(); counts={}; last={}; forward=V(0,0,-1); clearGesture();
        events={0x51d73493u}; detail={0xa15d32b7u}; motion={0xd5ce3a7bu};
        next=events.exponential(); nextNear=detail.exponential();
        flowerCount=flowers.size();
        for(std::size_t i=0;i<flowers.size();++i) {
            auto& f=flowers[i];
            f.bloom.w=0;
            V p(f.posScale);
            auto& group=grid[key(cell(p.x),cell(p.z))];
            group.centreWorld+=p;
            group.members.push_back(i);
        }
        for(auto& entry:grid) entry.second.centreWorld/=float(entry.second.members.size());
    }

    void clearGesture(bool freeze=false) {
        if(!freeze)hand=V(0);
        previousHand=hand;pending=V(0);
        samples=cursor=0; held=false; backlog=0;
    }

    V gesture(const WindInput& input,double seconds) {
        V right=unit(V(input.right.x,0,input.right.z),glm::cross(forward,up));
        forward=unit(V(input.forward.x,0,input.forward.z),glm::cross(up,right));
        if(!input.active || input.width<=0 || input.height<=0 || seconds<1.e-6) return V(0);
        float sx=float(input.dx/(input.width*seconds));
        float sy=float(-input.dy/(input.height*seconds));
        V v=9.5f*(sx*glm::cross(forward,up)+sy*forward);
        return std::isfinite(glm::dot(v,v)) ? v : V(0);
    }
    void filter() {
        // A logical motion event can span multiple rendered frames. Recover
        // the average over four fixed ticks BEFORE applying the speed cap.
        V target(0);
        if(held) {
            recent[cursor]=pending;
            cursor=(cursor+1)%4;
            samples=std::min(4u,samples+1);
            for(unsigned i=0;i<samples;++i) target+=recent[i];
            target=limit(target/float(samples),9.f);
        }
        pending=V(0);
        previousHand=hand;
        hand=target+(hand-target)*std::exp(-h/(held ? .14f : .40f));
    }

    double nearby(V eye) {
        regions.clear();
        double total=0;
        int cx=cell(eye.x),cz=cell(eye.z);
        for(int z=cz-6;z<=cz+6;++z) for(int x=cx-6;x<=cx+6;++x) {
            auto group=grid.find(key(x,z));
            if(group==grid.end()) continue;
            const Cell& c=group->second;
            V delta=c.centreWorld-eye;
            delta.y=0;
            float r2=glm::dot(delta,delta);
            if(r2>=30.f*30.f) continue;
            float visibility=.28f+.72f*glm::smoothstep(-.42f,.68f,glm::dot(unit(delta,forward),forward));
            float radial=(.12f+.88f/(1.f+r2/109.f))*(1.f-glm::smoothstep(18.f,30.f,std::sqrt(r2)));
            total+=double(visibility*radial)*5.0*c.members.size();
            regions.push_back({&c,total});
        }
        return total;
    }

    // Rare extra proposals near the viewing ray. This keeps detachment
    // legible in macro views without scanning all flowers every frame.
    std::size_t closeSite(const std::vector<Inst>& flowers,V eye,V view,float t,V wind) {
        nearSites.clear();
        double total=0;
        int cx=cell(eye.x),cz=cell(eye.z);
        for(int z=cz-1;z<=cz+1;++z) for(int x=cx-1;x<=cx+1;++x) {
            auto group=grid.find(key(x,z));
            if(group==grid.end()) continue;
            for(auto i:group->second.members) {
                const auto& f=flowers[i];
                V p(f.posScale),delta=p-eye;
                unsigned mask=unsigned(f.bloom.w);
                // At most two losses per flower benefit from the local boost.
                // Remaining petals can still detach via the orchard-wide rate.
                if((mask&(mask-1u)) || glm::dot(delta,delta)>7.84f) continue;
                delta+=sway(p,f.misc.x,f.misc.y,t,wind);
                float r2=glm::dot(delta,delta);
                if(r2>6.25f || r2<.0001f) continue;
                float facing=glm::dot(delta,view)/std::sqrt(r2);
                if(facing<.82f) continue;
                float cone=glm::smoothstep(.82f,.99f,facing);
                float focus=glm::smoothstep(.985f,.999f,facing);
                total+=(.30*cone+1.85*focus)*std::min(1.f,.16f/r2);
                nearSites.push_back({i,total});
            }
        }
        double target=detail.next()*std::max(12.0,total);
        if(target>=total) return flowers.size();
        auto result=std::lower_bound(nearSites.begin(),nearSites.end(),target,
                                    [](const Candidate& c,double v){ return c.cumulative<v; });
        return result->index;
    }

    void release(std::vector<Inst>& flowers, std::size_t id, Random& rng, V eye, float t,
                 float bloomTime, V wind, float strength) {
        auto& f=flowers[id];
        unsigned part=unsigned(rng.next()*5), mask=unsigned(f.bloom.w);
        if(mask&(1u<<part)) return;
        V anchor(f.posScale);
        V delta=anchor-eye;
        if(delta.x*delta.x+delta.z*delta.z>625.f) return;
        float mature=bloomTime-f.bloom.x-f.bloom.y;
        if(mature<0.f) return;
        float ageFactor=glm::smoothstep(0.f,1.f,mature);
        float susceptibility=.79f+.21f*f.bloom.z;
        if(rng.next()>=ageFactor*susceptibility) return;
        if(live.size()>=maxBodies) { ++counts.blocked; return; }

        Body p{};
        p.id=counts.released+1;
        p.pose=attachedPetal(f,part,t,bloomTime,wind);
        p.scale=p.pose.posScale.w;
        Q q=quat(p.pose.rotation);
        p.centreWorld=V(p.pose.posScale)+q*(centre*p.scale);
        V earlier=sway(anchor,f.misc.x,f.misc.y,t-h,previousHand);
        V now=sway(anchor,f.misc.x,f.misc.y,t,wind);
        // Braced initialization fixes the order of the two random draws.
        V kick{motion.between(.03f,.18f),motion.between(-.065f,.085f),0};
        p.velocity=(now-earlier)/h+.095f*worldWind(anchor,t,wind)+q*kick;
        p.phase=motion.between(0.f,6.2831853f);
        p.spin=motion.between(1.8f,4.7f);
        if(motion.next()<.5) p.spin=-p.spin;
        p.omega=q*V(motion.between(-2.1f,2.1f),.4f,p.spin*.72f);
        p.massFactor=motion.between(.78f,1.25f);
        p.lifetime=motion.between(5.5f,8.5f)+5.f*(1.f-strength);
        live.push_back(p);
        f.bloom.w=float(mask|(1u<<part)); // commit only after taking a pool slot
        last={p.id,id,part,t,p.pose};
        frame.push_back(last);
        ++counts.released;
    }

    void emit(std::vector<Inst>& flowers, V eye, V view, float t, float bloomTime,
              V wind, double total) {
        if(bloomTime<0 || total<=0) return;
        float strength=std::min(1.f,glm::length(wind)/8.5f);
        double rate=.000135+.004*strength+.008*strength*strength;
        // Integrated exponential waiting times with weighted region
        // selection. A hard ceiling keeps dense-forest work independent of N.
        next-=step*std::min(13.0+400.0*strength,rate*total);
        while(next<=0) {
            next+=events.exponential();
            double target=events.next()*total;
            auto result=std::lower_bound(regions.begin(),regions.end(),target,
                                       [](const Region& c,double v){ return c.cumulative<v; });
            const auto& members=result->cell->members;
            auto id=members[std::size_t(events.next()*members.size())];
            release(flowers,id,events,eye,t,bloomTime,wind,strength);
        }
        nextNear-=step*12.0*strength*strength;
        while(nextNear<=0) {
            nextNear+=detail.exponential();
            auto id=closeSite(flowers,eye,view,t,wind);
            if(id<flowers.size()) release(flowers,id,detail,eye,t,bloomTime,wind,strength);
        }
    }

    void tick(double dt,float time,float bloomTime,V eye,const WindInput& input,
              const HeightField& ground,std::vector<Inst>& flowers,const Scene* scene) {
        frame.clear();
        waves.begin(time,hand);
        if(flowers.size()!=flowerCount) reset(flowers);
        if(!(dt>0) || !std::isfinite(time) || !std::isfinite(bloomTime)) return;
        if(dt>.25) { clearGesture(); return; }
        V raw=gesture(input,dt);
        V view=unit(input.forward,forward);
        if(held!=input.active) {
            held=input.active;
            pending=V(0); samples=cursor=0;
        }
        V emissionEye=eye;
        // At the distant island portrait the old eye-radius cull would
        // suppress the entire grove. Project the sampling centre along the
        // viewing direction only for observers looking towards the island.
        if(scene && glm::length(horizontal(eye))>23.f) {
            float ahead=-glm::dot(horizontal(eye),horizontal(forward));
            if(ahead>7.f && glm::length(horizontal(eye+ahead*forward))<22.f)
                emissionEye+=(ahead-7.f)*forward;
        }
        double total=bloomTime<0 ? 0 : nearby(emissionEye);
        double remaining=std::min(dt,.1);
        while(remaining>1.e-10) {
            double slice=std::min(step-backlog,remaining);
            pending+=raw*float(slice/step);
            remaining-=slice;
            backlog+=slice;
            if(backlog+1.e-10<step) break;
            backlog=0;
            filter();
            float t=time-float(remaining);
            waves.age();
            if(scene)film.sample(live);
            for(std::size_t i=0;i<live.size();) {
                auto& surface=vertices[unsigned(live[i].pose.misc.w)];
                bool keep=scene? islandAdvance(live[i],*scene,surface,hand,t,eye,waves,counts,film)
                               : advance(live[i],ground,surface,hand,t);
                if(keep) { ++i; continue; }
                live[i]=live.back(); live.pop_back(); ++counts.recycled;
            }
            emit(flowers,emissionEye,view,t,bloomTime-float(remaining),hand,total);
        }
        draw.clear(); counts.grounded=counts.floating=0;
        counts.ripples=waves.rings.size();
        for(const auto& p:live) {
            draw.push_back(p.pose);
            if(p.grounded>=0) ++counts.grounded;
            if(p.floating>=0) ++counts.floating;
        }
        counts.flying=live.size()-counts.grounded-counts.floating;
    }
};

Wind::Wind(std::size_t capacity):impl(std::make_unique<Impl>(capacity)) {}
Wind::~Wind()=default;
Wind::Wind(Wind&&) noexcept=default;
Wind& Wind::operator=(Wind&&) noexcept=default;
void Wind::reset(std::vector<Inst>& flowers) { impl->reset(flowers); }
void Wind::clearGesture(bool freeze) { impl->clearGesture(freeze); }
void Wind::update(double dt,float time,float bloomTime,V eye,const WindInput& input,
                  const HeightField& ground,std::vector<Inst>& flowers,const Scene* scene) {
    impl->tick(dt,time,bloomTime,eye,input,ground,flowers,scene);
}
bool Wind::touch(glm::vec2 xz) {
    if(!impl->waves.tap(xz,impl->live)) return false;
    impl->counts.ripples=impl->waves.rings.size();
    return true;
}
void Wind::highlight(std::uint64_t id) { impl->waves.hero=id; }
const std::vector<glm::vec4>& Wind::ripples()const { return impl->waves.rings; }
const std::vector<Splash>& Wind::frameSplashes()const { return impl->waves.frame; }
float Wind::floatingAge(std::uint64_t id)const {
    for(const auto& p:impl->live) if(p.id==id) return p.floating;
    return -1;
}
V Wind::userWind() const { return impl->hand; }
void Wind::restoreGust(V velocity) {
    if(glm::dot(velocity,velocity)<=100.f){impl->hand=velocity;impl->clearGesture(true);}
}
const std::vector<Inst>& Wind::particles() const { return impl->draw; }
const WindStats& Wind::stats() const { return impl->counts; }
std::uint64_t Wind::generation() const { return impl->epoch; }
std::size_t Wind::capacity() const { return impl->maxBodies; }
const Release& Wind::lastRelease() const { return impl->last; }
const std::vector<Release>& Wind::frameReleases() const { return impl->frame; }
float Wind::groundedAge(std::uint64_t id) const {
    for(const auto& p:impl->live) if(p.id==id) return p.grounded;
    return -1;
}
const Inst* Wind::track(std::uint64_t id) const {
    for(const auto& p:impl->live) if(p.id==id) return &p.pose;
    return nullptr;
}
} // namespace grove
