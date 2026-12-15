#include "Controls.hpp"
#include "Environment.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <iostream>
#include <cmath>
#include <stdexcept>
using namespace grove;
using glm::vec2;
using glm::vec3;
void check(bool a,const char* s){if(!a)throw std::runtime_error(s);}
int main(int argc,char** argv)try{
    auto stele=makeStone(argc>1?std::filesystem::u8path(argv[1]):std::filesystem::path("final/assets"));
    Garden g(0,&stele);auto& scene=*g.island;
    check(g.layout.trees.size()>=6,"Missing shore grove");
    for(auto& tr:g.layout.trees){
        vec3 p(tr.pose.posScale);
        std::cout<<"tree "<<p.x<<","<<p.z<<" height="<<p.y<<" slope="<<glm::degrees(std::acos(normalAt(g.field,{p.x,p.z}).y))<<"\n";
        check(p.y>0&&std::abs(p.y-g.field.heightAt(p.x,p.z).value())<1.e-5f,"root contact");
    }
    std::cout<<"shore samples="<<scene.shore.size()<<" pavilion="<<scene.pavilion.indices.size()/3<<" granite="<<scene.granite.indices.size()/3<<"\n";
    auto path=[&](std::initializer_list<vec2> points){
        vec2 p=*points.begin();check(scene.passable(p),"invalid start");
        float ascent=0;int n=0;
        for(auto q:points){
            vec2 d=q-p;
            int steps=std::max(1,int(std::ceil(length(d)/.022f)));
            for(int i=0;i<steps;++i){
                vec2 next=scene.walk(p,d/float(steps));
                if(length(p+d/float(steps)-next)>.00015f){
                    std::cerr<<"blocked toward="<<q.x<<","<<q.y<<" at="<<p.x<<","<<p.y<<" y="<<scene.walkHeight(p)<<" actual="<<scene.surface(p.x,p.y,6.1f)<<"\n";
                    throw std::runtime_error("walk route blocked");
                }
                ascent+=std::max(0.f,scene.walkHeight(next)-scene.walkHeight(p));p=next;++n;
            }
            check(length(p-q)<.003f,"wrong endpoint");
        }
        std::cout<<"walk "<<n<<" samples toward="<<p.x<<","<<p.y<<" ascent="<<ascent<<"\n";
    };
    path({landing,{1.34f,5.83f},{4.16f,5.21f},{5.42f,4.51f},{5.86f,3.58f},hall,hall+9.7f*outward,{5.42f,4.51f},{4.16f,5.21f},{1.34f,5.83f},landing});
    path({landing,{-2.31f,5.4f},{-4.84f,3.15f},{-7.84f,3.91f},{-9.67f,2.12f},{-10.21f,.11f},{-13.32f,-.37f},{-14.32f,-2.64f},{-12.28f,-5.28f},{-9.06f,-6.66f}});
    path({landing,{1.34f,5.83f},vec2(4.16f,5.17f),{7.04f,6.83f},{10.2f,6.26f},{12.4f,3.95f},{14.75f,2.71f},{16.02f,.05f},
                    {14.39f,-3.15f},{11.74f,-5.4f},{8.33f,-7.25f},{5.63f,-8.86f},{2.91f,-9.51f},{-.8f,-9.58f},{-4.22f,-8.15f},{-6.63f,-6.86f},{-9.06f,-6.66f}});
    path({{-13.5f,-.42f},{-15.f,1.04f},{-17.2f,1.52f},{-18.95f,.95f}});
    for(int i=0;i<20;i++){
        vec2 q=hall+outward*(2.325f+.35f*i);
        float target=4.65f-i*.17f;
        check(std::abs(scene.surface(q.x,q.y,target+.1f)-target)<.032f,"missing tread");
        check(std::abs(scene.walkHeight(q)-target)<.011f,"stair ramp");
    }
    check(std::abs(scene.surface(hall.x,hall.y,6.42f)-4.65f)<.03f&&scene.surface(hall.x,hall.y)>8.f,"pavilion distinct levels");
    for(auto p:scene.obstacles)check(!scene.passable({p.x,p.y}),"solid entered");
    check(!scene.passable({3,17})&&!scene.passable(marker),"land bounds");
    for(auto& v:scene.granite.vertices)check(std::isfinite(v.p.y)&&std::abs(glm::length(v.n)-1)<.001f,"rock normals");
    float crown=scene.surface(marker.x,marker.y);
    check(crown>3.47f&&crown<4.1f&&scene.orbitFloor(marker)>crown+.12f,"missing stone envelope");
    std::cout<<"stone crown="<<crown<<" m orbit height="<<scene.orbitFloor(marker)<<" m\n";
    Controls c;c.width=1280;c.height=720;
    c.camera=viewFor(1,g,0,{});c.setOrbit();
    for(int i=0;i<9;i++){c.scroll=5;c.step(.016,g.field,.016,&scene);}
    float worst=0,dy=0;
    for(float pitch:{.28f,-.12f,-.65f,-1.1f}){
        c.orbitPitch=pitch;
        for(int i=0;i<3600;i++){
            auto old=c.camera.eye;
            c.dx=1280.*6.283185307/3600./4.54;
            c.step(1./60,g.field,1./60,&scene);
            glm::mat4 vp=c.camera.matrix(16.f/9.f),mirror=vp*glm::scale(glm::mat4(1),vec3(1,-1,1));
            auto p=vp*glm::vec4(c.orbitTarget,1);
            worst=std::max(worst,glm::length(vec2(p))/p.w);
            if(i)dy=std::max(dy,std::abs(old.y-c.camera.eye.y));
            glm::vec4 water(-4.5f,0,-5,1);
            check(glm::length(vp*water-mirror*water)<1.e-5f,"mirror plane");
            auto front=vp*glm::vec4(1,3,2,1),reflected=mirror*glm::vec4(1,-3,2,1);
            check(glm::length(front-reflected)<1.e-5f,"reflection involution");
        }
    }
    std::cout<<"orbit sweep max NDC="<<worst<<" max height step="<<dy<<" m\n";
    check(dy<.05f,"unstable orbit clearance");
    check(worst<.0001f,"orbit lost its point of interest");
    Seasons seasons;
    auto* island=g.island.get();auto* leaf=g.layout.leaves.data();
    for(int change:{1,3,2,3,0}){
        auto before=seasons.weights;seasons.set(change);
        check(glm::length(before-seasons.weights)<1.e-6f,"abrupt season switch");
        for(int j=0;j<103;++j){
            seasons.advance(1./60);
            auto w=seasons.weights;
            check(std::abs(w.x+w.y+w.z+w.w-1.f)<1.e-5f&&glm::all(glm::greaterThanEqual(w,glm::vec4(0))),"season weights");
            check(std::abs(glm::length(grove::daylight(w).sun)-1.f)<1.e-5f,"sun direction");
        }
    }
    seasons.advance(5.);
    check(seasons.weights.x==1&&g.island.get()==island&&g.layout.leaves.data()==leaf,"season reallocates island");
    std::cout<<"Island support and path checks passed\n";return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
