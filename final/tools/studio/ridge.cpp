// Export points and the sampled terrain, in local (along, right, elevation).
#include "architecture/JuniperTrail.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace wl;
int main(int argc,char** argv){
    if(argc!=3)return 2;
    wl::Model m; geography(m,argv[1]);
    std::ofstream out(argv[2]);
    out<<std::setprecision(8);
    auto axis=trail::axis(),right=vec2(-axis.y,axis.x),c=trail::center();
    unsigned i=0;
    for(auto p:trail::points()){
        auto q=p-c;
        float h=i?ground(p)+.242f:trail::landing;
        std::cout<<"turn "<<i<<" east "<<p.x<<" south "<<p.y<<" top "<<h<<" measured "<<ground(p)
                 <<" center "<<dot(q,axis)<<','<<dot(q,right)<<'\n';
        out<<"turn,"<<dot(q,axis)<<','<<dot(q,right)<<','<<h<<'\n';
        ++i;
    }
    out<<"steps,-3.906,-0.29,"<<trail::apron<<"\n";
    out<<"rest,-2.689,-0.29,"<<trail::platform<<"\n";
    for(int j=-204;j<=16;++j){
        out<<"cut,"<<j*.25f;
        for(int k=-72;k<=48;k++){
            float y=ground(trail::site(k*.25f,j*.25f));
            out<<','<<std::lround(y*1000.f);
        }
        out<<'\n';
    }
    for(float z:{-1.45f,-.29f,.89f}){
        for(float x=-7;x<=-2.6f;x+=.3f)std::cout<<ground(trail::site(x,z))<<" ";
        std::cout<<'\n';
    }
    return out?0:1;
}
