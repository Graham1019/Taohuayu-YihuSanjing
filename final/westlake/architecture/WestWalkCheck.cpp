// Exercise the shipping collision path against the complete scene, including the trees,
// tea table, ferry landings and max-height filtering for floors above other floors.
#include "West.hpp"
#include "geo/Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <string>
#include <optional>
#include <vector>

namespace {
using glm::vec2;
struct Frame {
    vec2 p,u,v;
    explicit Frame(vec2 origin,vec2 axis={1,0})
        :p(origin),u(glm::normalize(axis)),v(-u.y,u.x){}
    vec2 operator()(float x,float z)const{return p+x*u+z*v;}
};
struct Survey {
    const wl::World& world;
    int routes=0,walked=0,waypoints=0,stood=0;
    float distance=0;
    explicit Survey(const wl::World& w):world(w){}

    void station(const char* id){
        ++waypoints;
        auto& eye=world.views.at(id).eye;
        vec2 p(eye.x,eye.z);
        float y=world.surface(p,eye.y-.9f);
        if(!std::isfinite(y)||!world.clear(p,y)||eye.y-y>2.1f){
            std::fprintf(stderr,"Cannot stand at %s (%.2f, %.2f), eye %.2f, surface %.2f\n",
                         id,p.x,p.y,eye.y,y);
        }else ++stood;
    }

    void walk(const std::string& name,vec2 a,vec2 b,float level=10000,std::optional<vec2> via={}){
        ++routes;
        auto feet=world.surface(a,level+.33f);
        vec2 corner=via.value_or(b);
        int n=std::max(1,int(std::ceil(glm::distance(a,corner)/.066f)));
        int m=via?std::max(1,int(std::ceil(glm::distance(corner,b)/.066f))):0;
        vec2 p=a;
        for(int i=0;i<=n+m;i++){
            auto target=i<=n?glm::mix(a,corner,float(i)/n):glm::mix(corner,b,float(i-n)/m);
            float previous=feet;
            auto next=world.walk(p,target-p,feet);
            if(!std::isfinite(next.x+next.y+feet)||!world.clear(next,feet)||
               glm::distance(next,target)>.007f||feet-previous>.3651f||previous-feet>.4201f){
                std::fprintf(stderr,"Stop on %s at (%.3f, %.3f), feet %.3f, target (%.3f, %.3f)\n",
                             name.c_str(),p.x,p.y,previous,target.x,target.y);
                return;
            }
            distance+=glm::distance(next,p);
            p=next;
        }
        ++walked;
    }
    bool run(){
        for(auto id:{"sudi-walk","quyuan-walk","pinghu-walk","duanqiao-walk","liulang-walk",
                     "huagang-walk","leifeng-walk","shuangfeng-walk","jingci-walk","santan-walk",
                     "jingci-bell","jingci-strike","leifeng-balcony","pinghu-windows","pinghu-fret","huagang-fish","santan-pond"})
            station(id);

        // At the two measured quarter-width lanes and on the centreline, in both directions.
        for(size_t i=0;i<wl::spans.size();i++){
            const auto& bridge=wl::spans[i];
            Frame f(bridge.center,bridge.axis);
            float half=bridge.length*.5f+(i<6?10.28f:1.25f);
            for(int lane:{-1,0,1})for(float sign:{-1.f,1.f}){
                float z=lane*.26f*bridge.width;
                std::string id="bridge "+std::to_string(i+1)+" lane "+std::to_string(lane);
                walk(id+(sign>0?" northbound":" southbound"),f(-sign*half,z),f(sign*half,z));
            }
        }
        Frame x(wl::anchor("xiling"),{.6796f,.7336f});
        walk("Xiling",x(-36,0),x(36,0));
        Frame ph({-342.56f,-1039.71f},{1,-1});
        walk("behind maples",ph(0,-11),ph(-9,-11));
        walk("moon hall",ph(-9,-10.6f),ph(-9,-7));
        walk("moon sill",ph(-9,-7),ph(-7.68f,-7));
        walk("tea in",ph(0,-16),ph(0,9.4f));
        walk("tea out",ph(0,9.4f),ph(0,-16));
        walk("moon terrace",ph(0,9.4f),ph(6.54f,9.4f));
        walk("lotus arch",{-1714,-881.3f},{-1675,-881.3f});
        Frame yd(wl::anchor("yudai"),{.955f,-.298f});
        walk("Yudai",yd(-31,0),yd(31,0));
        walk("fish terrace",{-871.24f,1355.38f},{-874.4f,1355.3f});
        Frame ww({541.51f,339.19f},{.65f,.7599f});
        walk("willow bridge",ww(-6.62f,0),ww(42,0));
        Frame lf(wl::anchor("leifeng"));
        walk("south stair",lf(3.63f,94),lf(3.63f,28.31f),6.49f);
        walk("tower gate",lf(.69f,34),lf(.69f,14.6f),40.22f);
        walk("gallery",lf(0,-9.22f),lf(3.04f,-9.22f),82.88f);
        walk("side stair",lf(29.785f,10.47f),lf(29.785f,-7.04f),40.22f);
        Frame jc({-70.55f,1484.96f},{.992f,-.126f}),tower(wl::anchor("bell"),jc.u);
        walk("temple gate",jc(0,-31),jc(0,27),4.55f);
        walk("temple steps",jc(1,30),jc(1,58),5.01f);
        walk("bell access",tower(0,14.28f),tower(0,1.72f),5);
        walk("bell ground floor",tower(8.9f,0),tower(1.35f,0),5.006f);
        Frame wx(wl::anchor("woxin"),{.836f,.5487f});
        walk("moon door",wx(0,-7.33f),wx(0,3.81f));
        walk("three bends 1",{-463.83f,533.27f},{-458.05f,523.27f});
        walk("three bends 2",{-458.05f,523.27f},{-449.46f,526.47f});
        walk("three bends 3",{-449.46f,526.47f},{-441.945f,509.405f});
        // Follow the centre of the wooden walkway through the bend. The shorter chord
        // crosses the inside handrail before turning into the northern half.
        walk("south crossing",{-436.11f,497.43f},{-428.53f,480.551f},1.074f,vec2(-433.57f,488.97f));
        walk("centre south",{-401.05f,424.74f},{-391.05f,401.42f});
        walk("centre north",{-387.66f,393.75f},{-379.997f,383.656f});
        walk("north zigzag 1",{-369.55f,358.62f},{-367.03f,352.04f});
        walk("north zigzag 2",{-367.03f,352.04f},{-372.79f,349.42f});
        walk("north zigzag 3",{-372.79f,349.42f},{-370.19f,343.55f});
        std::printf("West Lake walk samples %d/%d, %.1f m, clear stations %d/%d\n",
                    walked,routes,distance,stood,waypoints);
        return routes==77&&walked==routes&&waypoints==17&&waypoints==stood;
    }
    bool garden(){
        // Independent of the original route count. Use the shipping collision
        // filters, including visitors, and survey each span in both directions.
        auto both=[&](const std::string& name,vec2 a,vec2 b){
            walk(name+"-A",a,b);
            walk(name+"-B",b,a);
        };
        auto chain=[&](std::string name,std::vector<vec2> path){
            for(size_t i=1;i<path.size();i++)both(name+std::to_string(i),path[i-1],path[i]);
        };
        // The two arches remain single runs, checked uphill and downhill.
        chain("chang",{{501.97f,1023.81f},{497.09f,1036.17f},{498.42f,1044.09f},{500.63f,1051.48f},
                       {503.72f,1053.36f},{506.56f,1056.84f},{499.64f,1070.51f},{512.9f,1100.95f},
                       {512.23f,1106.83f},{510.87f,1109.71f},{508.74f,1125.13f},{510.98f,1126.77f}});
        chain("lotus",{{-1726.17f,-896.5f},{-1726.17f,-885.82f},{-1718.4f,-885.82f},
                       {-1718.4f,-881.3f},{-1695.f,-881.3f},{-1684.4f,-881.3f},
                       {-1672.3f,-881.3f},{-1672.3f,-886.05f},{-1656.35f,-886.05f}});
        Frame yd(wl::anchor("yudai"),{.955f,-.298f}),wx(wl::anchor("woxin"),{.836f,.5487f}),
              ge({-1685.56f,-904.17f},{.998f,.058f}),
              north({103.396f,-1863.891f},{.994f,-.112f}),pav(wl::anchor("xiying"),vec2(497.09f,1036.17f)-wl::anchor("xiying"));
        for(float k:{-1.f,0.f,1.f}){
            both("Yudai",yd(-24,1.19f*k),yd(24,1.19f*k));
            both("moon",wx(k*.27f,-5.31f),wx(k*.27f,3.74f));
            both("Yingxun",ge(k*.34f,-12.2f),ge(k*.34f,12.2f));
            both("Xiying",pav(-1.33f,k*.393f),pav(5.72f,k*.393f));
        }
        both("north-inland",north(-4.43f,-.739f),north(3.04f,-.739f));
        both("north-shoreward",north(-4.43f,.711f),north(4.22f,.711f));
        both("wings",wx(-11.28f,0),wx(11.28f,0));
        // The inner ends of the angled wing galleries have structural posts.
        // Traverse inboard of both, then test the narrower lane between them.
        both("imprint-seats",wx(-7.19f,1.324f),wx(7.19f,1.324f));
        both("imprint-near",wx(-5.65f,1.79f),wx(5.65f,1.79f));
        both("lotus-T-north",{-1656.35f,-886.05f},{-1657.41f,-891.90f});
        both("lotus-T-south",{-1656.35f,-886.05f},{-1649.67f,-852.48f});
        both("imprint-stone",wx(-7.19f,3.725f),wx(7.19f,3.725f));
        std::printf("West Lake garden samples %d/%d, %.1f m\n",walked,routes,distance);
        return routes==78&&walked==routes;
    }
};
}
int main(int argc,char** argv){
    try{
        std::filesystem::path assets="final/assets";
        bool garden=false;
        for(int i=1;i<argc;i++){
            if(std::string(argv[i])=="--garden")garden=true;
            else assets=argv[i];
        }
        auto world=wl::create(assets);
        Survey survey(*world);
        return (garden?survey.garden():survey.run())?0:1;
    }catch(const std::exception& e){
        std::fprintf(stderr,"%s\n",e.what());
        return 2;
    }
}
