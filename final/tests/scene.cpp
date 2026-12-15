#include "Controls.hpp"
#include <algorithm>
#include <iostream>
#include <cmath>
#include <stdexcept>
using namespace grove;
using glm::vec2;
using glm::vec3;
void check(bool a,const char* s){if(!a)throw std::runtime_error(s);}
int main()try{
    Garden g(0);auto& scene=*g.island;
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
    std::cout<<"Island support and path checks passed\n";return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
