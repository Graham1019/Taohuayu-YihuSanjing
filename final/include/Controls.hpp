#pragma once
#include "World.hpp"
#include "Wind.hpp"
namespace grove {
struct CameraPose {
    glm::vec3 eye{0,1.8f,10.6f};
    float yaw=0, pitch=0, fov=44;
    void look(glm::vec3 from, glm::vec3 to, float degrees=44);
    glm::vec3 forward() const;
    glm::vec3 right() const;
    glm::mat4 matrix(float aspect) const;
    void confine(const HeightField&);
};
CameraPose viewFor(int id,const Garden&,float time,glm::vec3 hand);
CameraPose groveEntrance(const Garden&,float aspect=16.f/9.f);
glm::vec3 keyLight(int id,const Garden&);
struct Controls {
    enum class Mode { Flight, Orbit, Walk, Rest };
    CameraPose camera;
    Mode mode=Mode::Flight;
    glm::vec3 orbitTarget{0,2.08f,0};
    float orbitRadius=74, approach=0, orbitPitch=0, clearance=-20;
    void stepOn(const Scene&);
    void arrive(const Scene&,bool stair);
    void arriveGrove(const Garden&);
    void stand();
    void rest(const Scene&);
    void setOrbit();
    int width=1,height=1;
    bool left=false,right=false,focused=true,paused=false,closeUp=false;
    bool forward=false,back=false,east=false,west=false,lift=false,lower=false;
    bool shift=false,sampled=false;
    double x=0,y=0,dx=0,dy=0,windX=0,windY=0,scroll=0;
    // Keep a clean discontinuity between gestures, including loss of pointer capture.
    void clearPointer();
    void cancelAll();
    void button(bool wind,bool down,double x,double y);
    void motion(double x,double y);
    WindInput step(double dt,const HeightField& field,double gestureSeconds=0,const Scene* scene=nullptr,
                   const Garden* valley=nullptr);
};
struct Clock {
    double time=0,bloom=-1;
    static double timestep(double interval,bool interrupted){
        // Focus and resizing are explicit boundaries. A consistently slow
        // renderer still needs bounded progress instead of permanent stasis.
        return interrupted||interval<=0?0:(interval>.1?.1:interval);
    }
    void start() { if(bloom<0) bloom=0; }
    void replay(){ time=0; bloom=0; }
    void advance(double dt) { time+=dt; if(bloom>=0)bloom+=dt; }
};
}
