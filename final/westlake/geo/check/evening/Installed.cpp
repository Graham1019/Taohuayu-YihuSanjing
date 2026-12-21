// Post-install check using the unmodified World and the actual lamp geometry.
#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv)try {
    using namespace wl;
    if(argc!=3)throw std::runtime_error("Usage: installed assetdir placement.tsv");
    World w;
    w.build(argv[1]);
    std::ifstream f(argv[2]);
    std::string id;
    struct Post {vec2 p,u;float h;};
    constexpr Post sites[]={
#include "geo/ShoreLamps.inl"
    };
    size_t k=0,index=0;
    vec2 p,u;
    float h;
    float error=0,verge=100,sink=100,walkError=0;
    while(f>>id>>index>>p.x>>p.y>>u.x>>u.y>>h){
        const auto& path=paths().at(index);
        const float y=ground(p);
        const vec2 lake(-u.y,u.x);
        const vec2 centre=p-lake*(.71f+path.width*.5f);
        if(k>=std::size(sites)||glm::distance(p,sites[k].p)>.0001f||glm::distance(u,sites[k].u)>.0001f||
           std::abs(h-sites[k].h)>.0001f)
            throw std::runtime_error("Runtime table differs at "+id);
        ++k;
        int found=0;
        for(auto lamp:w.model.pathLights){
            float delta=glm::distance(lamp,vec4(p.x,y+h,p.y,h));
            if(delta<.001f){error=std::max(error,delta);++found;}
        }
        if(found!=1)throw std::runtime_error("Expected one installed source at "+id);
        if(w.clear(p,y)||!w.clear(centre,ground(centre))||pathDistance(centre)>-.89f)
            throw std::runtime_error("Column or path clearance error at "+id);
        // The stone plinth extends .181 m towards the path. Probe the bare
        // ground just outside it and the four corners of its buried base.
        for(float a:{-.173f,.173f})for(float b:{-.173f,.173f}){
            const vec2 q=p+a*u+b*lake;
            sink=std::min(sink,ground(q)-(y-.121f));
        }
        for(float a:{-.181f,.181f})for(float b:{-.181f,.181f}){
            verge=std::min(verge,pathDistance(p+a*u+b*lake));
        }
        for(float sign:{-1.f,1.f}){
            float feet=w.surface(centre);
            const vec2 delta=u*sign*1.50f;
            const vec2 q=w.walk(centre,delta,feet);
            if(glm::distance(q,centre+delta)>.04f)std::cerr<<"Walk near "<<id<<" "<<sign<<" "<<glm::distance(q,centre+delta)<<"\n";
            walkError=std::max(walkError,glm::distance(q,centre+delta));
        }
    }
    if(!k||k!=std::size(sites)||error>.001f||sink<0||verge<.35f||walkError>.04f)
        throw std::runtime_error("Unexpected lamp count, footprint or walk result");
    std::cout<<std::setprecision(9)<<"Installed "<<k<<" centre residual "<<error
        <<" m; plinth to path "<<verge<<" m; buried base "<<sink
        <<" m; walk residual "<<walkError<<" m\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
