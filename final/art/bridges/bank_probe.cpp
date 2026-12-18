// Read-only profile of the shipping height field and signed shoreline.
// Link against liborchard, then run: bank_probe final/assets > bank.csv
// No studio mesh is loaded or authored by this diagnostic.
#include "geo/Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <string_view>
#include <vector>

namespace {
void probe(const char* key,const wl::Span& span,float extension=0.f){
    const auto u=glm::normalize(span.axis),v=glm::vec2(-u.y,u.x);
    float half=.5f*span.length+extension,width=.5f*span.width,r=.5f*span.clear;
    for(int direction:{-1,1})for(int side:{-1,1}){
        std::vector<float> distances{0.f,1.42f,r,r+.414f,half,half+.42f};
        for(int i=1;i*.125f<half+.416f;i++)distances.push_back(i*.125f);
        std::sort(distances.begin(),distances.end());
        float previous=-1;
        for(float d:distances){
            if(std::abs(d-previous)<.001f)continue;
            previous=d;
            float x=direction*d;
            for(float margin:{-.17f,0.f,.09f,.28f,.54f,.90f,1.44f,2.f,3.f,5.f,8.f}){
                float z=side*(width+margin);
                auto p=span.center+u*x+v*z;
                std::printf("%s,%d,%d,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
                    key,direction,side,x,z,margin,p.x,p.y,
                    wl::ground(p),wl::bankDistance(p),wl::pathDistance(p));
            }
        }
    }
}
} // namespace

int main(int argc,char** argv){
    try{
        wl::Model world;
        wl::geography(world,argc>1?argv[1]:"final/assets");
        if(argc==3&&std::string_view(argv[2])=="--rays"){
            glm::vec2 p;
            while(std::scanf("%f %f",&p.x,&p.y)==2)
                std::printf("%.5f,%.5f,%.5f\n",wl::ground(p),wl::bankDistance(p),wl::pathDistance(p));
            return std::ferror(stdin)?2:0;
        }
        std::puts("bridge,direction,side,x,z,margin,east,south,ground,bank,path");
        const char* keys[]={"yingbo","suolan","wangshan","yadi","dongpu","kuahong","jindai","duan"};
        for(size_t i=0;i<wl::spans.size();i++)probe(keys[i],wl::spans[i],i<6?8.55f:0.f);
        probe("xiling",{wl::anchor("xiling"),{.6796f,.7336f},47.45f,8.5f,7.4f,1.06f},11.45f);
        auto start=glm::vec2(499.64f,1070.51f);
        auto dir=glm::normalize(glm::vec2(512.9f,1100.95f)-start);
        probe("changqiao",{start+dir*14.02f,dir,10.44f,2.698f,4.07f,.942f});
        probe("yudai",{wl::anchor("yudai"),{.955f,-.298f},32.f,9.4f,4.6f,1.205f});
        return 0;
    }catch(const std::exception& e){
        std::fprintf(stderr,"bank_probe: %s\n",e.what());
        return 1;
    }
}
