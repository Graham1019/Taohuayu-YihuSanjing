// Run against a matching liborchard.a and the unpacked runtime assets.
// This diagnostic calls the public walking, visibility and rain APIs only.
#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

using glm::vec2;
using glm::vec3;
struct Frame {
    vec2 o,x,y;
    explicit Frame(vec2 p,vec2 u={1,0}):o(p),x(normalize(u)),y(-x.y,x.x){}
    vec2 operator()(float u,float v) const {return o+x*u+y*v;}
};
struct Check {
    wl::World& world;
    int passed=0,total=0;
    double metres=0;
    void route(const std::string& name,std::vector<vec2> stops,float level=10000){
        for(bool reverse:{false,true}){
            ++total;
            if(reverse)std::reverse(stops.begin(),stops.end());
            auto p=stops.front();
            float feet=world.surface(p,level+.34f);
            bool good=world.clear(p,feet);
            double distance=0;
            float maxStep=0;
            int steps=0;
            for(size_t i=1;i<stops.size()&&good;++i){
                auto a=stops[i-1],b=stops[i];
                int n=std::max(1,int(std::ceil(length(b-a)/.047f)));
                for(int k=1;k<=n;++k){
                    auto target=mix(a,b,float(k)/n);
                    float y=feet;
                    auto q=world.walk(p,target-p,feet);
                    good=std::isfinite(q.x+q.y+feet)&&world.clear(q,feet)&&length(q-target)<.003f&&
                        feet-y<.3651f&&feet-y>-.4201f;
                    if(!good){
                        std::fprintf(stderr,"%s stopped at %.5f %.5f floor %.5f -> %.5f %.5f\n",
                                     name.c_str(),p.x,p.y,y,target.x,target.y);
                        break;
                    }
                    maxStep=std::max(maxStep,std::abs(feet-y));
                    distance+=length(q-p);
                    p=q;
                    ++steps;
                }
            }
            std::printf("%s,%d,%d,%d,%d,%.4f,%.5f\n",name.c_str(),world.visitors,reverse,good,steps,distance,maxStep);
            if(good){++passed;metres+=distance;}
        }
    }
    void roof(const std::string& name,vec2 x,float level,bool inside,bool walk=true){
        ++total;
        const float floor=world.surface(x,level+.34f);
        const bool rain=world.shelter(vec3(x.x,level+1.53f,x.y));
        const bool ok=rain==inside && (!walk || (std::abs(floor-level)<.05f&&world.clear(x,floor)));
        if(ok)++passed;
        else std::fprintf(stderr,"%s level %.5f expected %.5f shelter %d\n",name.c_str(),floor,level,rain);
        std::printf("%s,%d,-1,%d,0,0,%.5f\n",name.c_str(),world.visitors,ok,walk?std::abs(floor-level):0.f);
    }
    void all(){
        Frame j(wl::fromWGS(120.13634815,30.223045725),{.99696786f,.0778145f});
        route("JY-tea",{j(4.841f,.026f),j(3.021f,0),j(.37f,0),j(.02f,-1.045f),
            j(0,-3.27f),j(.19f,-5.33f),j(.027f,-6.874f)},179.193f);
        route("JY-sill",{j(.27f,-1.051f),j(-1.36f,-1.052f),j(-1.33f,1.844f),
            j(2.641f,1.754f),j(2.614f,.051f),j(4.721f,0)},179.193f);
        Frame f(wl::fromWGS(120.140120525,30.216755075),{.82348163f,-.56734294f});
        route("JY-apron",{f(6.45f,30.04f),f(6.45f,21.414f),f(6.45f,12.77f),
            f(6.45f,-1.284f),f(6.45f,-8.01f)},232.69f);
        Frame ph({-342.56f,-1039.71f},{1,-1});
        route("PH-through",{ph(.32f,-11.44f),ph(.32f,-6.314f),ph(.21f,-1.178f),ph(.35f,2.672f),
             ph(.28f,7.533f)},1.15f);
        route("PH-fret",{ph(-9.108f,-7),ph(-10.13f,-5.77f),ph(-10.13f,-5.1f),
             ph(-10.25f,-2.82f),ph(-9.14f,-2.82f),ph(-9.49f,.73f),ph(-9.61f,3.18f),
             ph(-8.784f,3.21f),ph(-8.799f,4.67f),ph(-9.065f,5.63f)},1.15f);
        Frame ll({810.5f,354.8f},{.135f,.991f});
        route("LL-through",{ll(.025f,-17.62f),ll(.025f,19.17f)});
        for(float x:{-7.73f,-4.584f,4.584f,7.73f})
            route("LL-side-"+std::to_string(int(x)),{ll(x,-3.42f),ll(x,3.42f)});
        constexpr float decks[]={49.85f,61.49f,68.933f,76.041f,82.88f};
        constexpr float walls[]={12.011f,9.404f,8.963f,8.572f,7.905f};
        constexpr float galleries[]={15.371f,12.031f,11.633f,11.053f,10.582f};
        const vec2 tower(1.417f,1231.969f);
        for(int i=0;i<5;++i){
            float radius=.5f*(walls[i]+galleries[i]-.439f)/std::cos(.392699082f);
            std::vector<vec2> ring;
            for(int j=0;j<=8;++j){
                float angle=(j+.5f)*.7853981634f;
                ring.emplace_back(tower+radius*vec2(std::cos(angle),std::sin(angle)));
                if(j<8){
                    auto key=std::to_string(i+1)+"-"+std::to_string(j+1);
                    roof("LF-corner-"+key,ring.back(),decks[i],true);
                    float a=j*.7853981634f;
                    float centre=.5f*(walls[i]+galleries[i]-.439f);
                    roof("LF-side-"+key,tower+centre*vec2(std::cos(a),std::sin(a)),decks[i],true);
                }
            }
            route("LF-gallery-"+std::to_string(i+1),ring,decks[i]);
        }
        Frame lf(tower);
        roof("LF-exposed",lf(.535f,22.08f),49.85f,false);
        roof("PH-hall",ph(0,0),1.15f,true);
        roof("PH-fret",ph(-9.108f,-7),1.15f,true);
        roof("PH-quay",ph(-2.31f,10.728f),1.15f,false);
        roof("LL-gate",ll(0,.1f),1.2679731f,true);
        roof("JY-temple",f(6.45f,21.414f),231.38f,true);
        roof("JY-court",f(6.45f,10.f),231.38f,false);
        route("LF-museum",{lf(.69f,34),lf(.69f,14.6f)},40.22f);
        route("LF-stair",{lf(29.785f,10.47f),lf(29.785f,-7.04f)},40.22f);
        route("LF-field",{lf(.481f,17.222f),lf(.481f,25.819f),lf(-6.378f,25.819f)},49.85f);
        route("LF-east-landing",{lf(29.783f,9.29f),lf(26.4f,9.29f),lf(17.8f,6.08f)},49.85f);
        route("LF-west-landing",{lf(-29.783f,9.29f),lf(-26.4f,9.29f),lf(-17.8f,6.08f)},49.85f);
        Frame gate({-70.55f,1484.96f},wl::templeEast);
        roof("NP-inside",gate(0,-7.58f),6.536f,true);
        roof("NP-forecourt",gate(.027f,-17.38f),5.458f,false);
        roof("NP-west",gate(-17.f,-19.69f),5.273f,true);
        route("NP-threshold",{gate(.017f,-14.64f),gate(.17f,-9.01f),gate(-.13f,.22f),gate(.073f,13.07f)},6.536f);
        route("NP-west-approach",{gate(-17.f,-23.74f),gate(-17.f,-20.39f),gate(-16.35f,-19.33f),
             gate(-18.07f,-19.331f)},5.273f);
        route("NP-west-sides",{gate(-14.441f,-21.054f),gate(-14.441f,-15.955f),gate(-19.53f,-15.955f),
             gate(-19.53f,-20.421f)},5.273f);
        for(auto start:{vec2(.294f,-49.121f),vec2(.294f,-52.128f),vec2(.294f,-62.821f),
                        vec2(1.712f,-49.121f),vec2(4.31f,-43.71f),vec2(-6.35f,-43.71f)})
            route("NP-gate-"+std::to_string(start.x)+"_"+std::to_string(start.y),
                  {gate(start.x,start.y),gate(0,-8.f)});
    }
};
int main(int argc,char**argv){
    if(argc!=2 && argc!=3){std::fprintf(stderr,"usage: architecture_walk <asset directory> [report.csv]\n");return 2;}
    auto world=wl::create(std::filesystem::path(argv[1]));
    Check test{*world};
    if (argc==3 && !std::freopen(argv[2],"w",stdout))return 3;
    std::puts("route,visitors,reverse,passed,steps,metres,max_step");
    for(bool visitors:{false,true}){
        world->visitors=visitors;
        test.all();
    }
    std::fprintf(stderr,"Architecture route/roof %d/%d %.3f m\n",test.passed,test.total,test.metres);
    return test.passed==test.total?0:1;
}
