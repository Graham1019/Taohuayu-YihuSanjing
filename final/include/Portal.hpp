#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace grove {
enum class Place : unsigned { Islet, Grove, Stress, WestLake };
inline const char* placeName(Place place) {
    return place==Place::Islet?"islet":place==Place::Grove?"grove":place==Place::WestLake?"westlake":"stress";
}

struct Pixel {
    int x=-1,y=-1;
    explicit operator bool()const{return x>=0&&y>=0;}
    glm::vec2 uv(int width,int height)const{return {(x+.5f)/width,(y+.5f)/height};}
};
// GLFW positions use logical units from the top left. The resolved scene and
// GL use the full, bottom-left framebuffer (also when its aspect has changed).
inline Pixel mapCursor(double x,double y,int w,int h,int fw,int fh) {
    if(!(x>=0&&x<w&&y>=0&&y<h)||w<=0||h<=0||fw<=0||fh<=0)return {};
    return {std::min(fw-1,int(std::floor(x*fw/w))),fh-1-std::min(fh-1,int(std::floor(y*fh/h)))};
}

// Negative and movie viewports may be a pixel smaller than the backing
// store. Restore the logical unit system expected by gestures and panels.
// Extra pixels are above and to the right of our lower-left GL viewport.
inline void fitCursor(double& x,double& y,int h,int fw,int fh,int extraX,int extraY){
    if(fw<=0||fh<=0||(!extraX&&!extraY))return;
    x=x*(fw+extraX)/fw;
    y=(y*(fh+extraY)-double(h)*extraY)/fh;
}

// The red coverage plane belongs to the scene-local object (stone or
// travel book), the green one is always the teapot. Blue and alpha are
// separate visible coverages for the West Lake bell and its double pendulum.
enum class Pick { None, Stone, Lake, Sky, Teapot, Book, Bell, Striker };
struct ShortPress {
    static constexpr double radius=4.,limit=.28;
    Pick target=Pick::None;
    std::uint64_t epoch=0;
    double started=0,x=0,y=0;
    bool pending()const{return target!=Pick::None;}
    void cancel(){target=Pick::None;}
    void begin(Pick hit,std::uint64_t world,double now,double u,double v) {
        target=hit;epoch=world;started=now;x=u;y=v;
    }
    bool within(double u,double v) {
        // Once the pointer has crossed the threshold it stays a drag.
        if(std::hypot(u-x,v-y)>radius)cancel();
        return pending();
    }
    bool eligible(std::uint64_t world,double now,double u,double v){
        return within(u,v)&&epoch==world&&now>=started&&now-started<=limit;
    }
    Pick finish(Pick hit,std::uint64_t world,double now,double u,double v) {
        const Pick accepted=eligible(world,now,u,v)&&target==hit?hit:Pick::None;
        cancel();
        return accepted;
    }
};

// Advance at most one boundary at a time. In particular, the outgoing veil
// must have been presented once at full opacity, and a resolved incoming
// colour + depth must have been presented before anything is uncovered.
struct Passage {
    enum class Phase { Idle, Closing, Covered, Landing, Opening };
    static constexpr double cover=.76, transfer=.91, reveal=1.06, duration=2.08;
    Phase phase=Phase::Idle;
    double time=0;
    std::uint64_t serial=0;
    Place destination=Place::Grove;
    glm::vec2 origin{.5f};
    bool busy()const{return phase!=Phase::Idle;}
    Pick object=Pick::None;
    bool accepted(Place from,glm::vec2 uv,Pick by=Pick::Stone){
        if(busy())return false;
        if(from==Place::Islet&&by==Pick::Stone)destination=Place::Grove;
        else if(from==Place::Grove&&by==Pick::Stone)destination=Place::Islet;
        else if(from==Place::Islet&&by==Pick::Teapot)destination=Place::WestLake;
        else if(from==Place::WestLake&&by==Pick::Teapot)destination=Place::Islet;
        else return false;
        object=by;
        phase=Phase::Closing;time=0;origin=uv;++serial;
        return true;
    }
    // True exactly once per successful request. The host commits ownership
    // immediately before drawing that frame. No time debt on window resume.
    bool advance(double seconds) {
        if(!busy()||!(seconds>0))return false;
        time+=std::min(.1,seconds);
        if(phase==Phase::Closing&&time>=cover)phase=Phase::Covered;
        else if(phase==Phase::Covered&&time>=transfer){
            phase=Phase::Landing;time=transfer;
            return true;
        }else if(phase==Phase::Landing)time=std::min(time,transfer);
        else if(phase==Phase::Opening&&time>=duration)cancel();
        return false;
    }
    void presented(){if(phase==Phase::Landing)phase=Phase::Opening;}
    void cancel(){phase=Phase::Idle;time=0;}
    glm::vec4 visual()const {
        return {busy()?float(time):-1.f,destination!=Place::Islet?1.f:-1.f,origin.x,origin.y};
    }
};
}
