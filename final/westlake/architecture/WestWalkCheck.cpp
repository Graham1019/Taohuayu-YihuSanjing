// Exercise the shipping collision path against the complete scene, including the trees,
// tea table, ferry landings and max-height filtering for floors above other floors.
#include "West.hpp"
#include "BridgeChannel.hpp"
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
    double distance=0;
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

    // One route needs one continuous traversal, including all its corners.
    // Never reset the height, teleport, or slide past a failed step.
    void trace(const std::string& name,const std::vector<vec2>& stops,float level=10000){
        ++routes;
        vec2 p=stops.front();
        auto feet=world.surface(p,level+.33f);
        for(size_t j=1;j<stops.size();j++){
            vec2 a=stops[j-1],b=stops[j];
            int n=std::max(1,int(std::ceil(glm::distance(a,b)/.066f)));
            for(int i=j==1?0:1;i<=n;i++){
                auto target=glm::mix(a,b,float(i)/n);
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
        }
        ++walked;
    }
    void walk(const std::string& name,vec2 a,vec2 b,float level=10000,std::optional<vec2> via={}){
        if(via)trace(name,{a,*via,b},level);
        else trace(name,{a,b},level);
    }
    bool peaks(){
        // Separate hill walks. Each trace is continuous in both directions.
        // The low wood tea deck and the pavilion are two different places.
        int before=routes,passed=walked;
        double metres=distance;
        auto both=[&](const std::string& label,std::vector<vec2> path){
            trace(label,path);
            std::reverse(path.begin(),path.end());
            trace(label+" return",path);
        };
        Frame f(wl::fromWGS(120.140120525,30.216755075),{.82348163f,-.56734294f});
        both("Fuxing east",{f(40.13f,31.1f),f(39.8f,31.1f),f(32.8f,30.17f),
             f(6.45f,29.95f),f(6.45f,-8.57f)});
        both("Fuxing west",{f(-38.617f,9.682f),f(-39.708f,15.473f),f(-37.798f,20.369f),
             f(-33.485f,24.916f),f(-27.975f,27.622f),f(-11.1f,27.94f),f(-10.3f,27.94f),
             f(6.45f,28.2f),f(6.45f,-8.58f)});
        both("Fuxing side court",{f(-23.1f,6),f(-11.32f,6),f(-10.95f,3.366f),f(2.4f,3.366f),f(6.45f,-1.812f)});
        both("Fuxing gallery",{f(6.45f,3.91f),f(21.585f,3.91f),f(21.585f,20.09f)});
        both("Fuxing upper steps",{f(-2.97f,-7.774f),f(15.925f,-7.774f)});
        Frame t(wl::fromWGS(120.13634815,30.223045725),{.99696786f,.0778145f});
        Frame p(wl::fromWGS(120.1367616,30.2226942),{3.465f,-4.112535f});
        auto turn=wl::fromWGS(120.1364366,30.2230265);
        both("Jiuyao east porch",{turn,t(4.878f,.126f),t(4.022f,0),t(4.021f,-5.33f),
             t(.53f,-4.358f),t(.027f,-6.874f)});
        both("Jiuyao loop",{t(.02f,-6.872f),t(-.78f,-4.276f),t(-3.936f,-3.961f),
             t(-4.01f,4.096f),t(3.961f,4.12f),t(3.967f,.035f),t(4.878f,.126f),turn});
        both("Jiuyao deck to pavilion",{t(.027f,-6.874f),t(.53f,-4.358f),t(4.021f,-5.33f),
             t(4.022f,0),t(4.878f,.126f),turn,wl::fromWGS(120.1364767,30.222984),
             wl::fromWGS(120.1364856,30.2229031),wl::fromWGS(120.1365439,30.2228514),
             wl::fromWGS(120.1365555,30.2226817),wl::fromWGS(120.136637,30.2226395),
             p(-3.906f,-.29f),p(-2.689f,-.29f),p(0,0)});
        both("Jiuyao pavilion",{p(-7.953f,-1.791f),p(-3.906f,-.29f),p(-2.689f,-.29f),p(0,0),p(1.948f,0)});
        std::printf("West Lake summit samples %d/%d, %.1f m\n",walked-passed,routes-before,distance-metres);
        return routes-before==18&&walked-passed==18;
    }
    bool yue(){
        // Use the normal walk resolver continuously on every leg, in
        // both directions, including stairway to the upper deck.
        auto pair=[&](const std::string& name,std::vector<vec2> route){
            trace(name,route);
            std::reverse(route.begin(),route.end());
            trace(name+" return",route);
        };
        Frame site({-1346.018f,-906.991f},{.22f,.9755f});
        Frame boat(site(.14f,26.871f),std::cos(-.476f)*site.u+std::sin(-.476f)*site.v);
        vec2 axis=glm::normalize(vec2(54.04f,-3.74f)),side(-axis.y,axis.x);
        for(float z:{-1.46f,0.f,1.46f}){
            std::vector<vec2> route;
            for(float x:{0.f,8.f,28.f,42.f,51.f}){
                auto p=vec2(-18.58f,-10.04f)+x*axis+side*z;
                route.push_back(site(p.x,p.y));
            }
            pair("Chang, Su causeway",route);
        }
        pair("Chang, gate",{site(4.48f,-11.63f),site(4.48f,-7.67f),site(4.48f,-5.204f)});
        pair("Yue, barge",{site(-5.319f,8.932f),boat(6.38f,-1.887f),
            boat(6.406f,-1.421f),boat(6.08f,-1.871f),boat(-6.273f,-1.913f),
            boat(-7.684f,-1.751f),boat(-8.525f,-1.222f),boat(-8.525f,.722f),
            boat(-8.167f,.722f),boat(-6.122f,.722f),boat(-5.274f,.722f),
            boat(-4.582f,.021f),boat(4.739f,.021f)});
        pair("Yue, catwalk",{{-1460.77f,-745.84f},{-1454.37f,-747.58f},
            {-1449.63f,-748.97f},{-1436.76f,-721.32f},{-1408.69f,-726.57f},{-1383.24f,-637.81f}});
        float shallow=-10.f;
        for(int i=0;i<=150;++i)for(int j=0;j<=27;++j)
            shallow=std::max(shallow,wl::ground(boat(-9.f+i*.12f,-2.306f+4.612f*j/27)));
        for(auto p:{vec2(-1403.2f,-916.18f),vec2(-1432.16f,-722.18f),
                    vec2(-1471.f,-761.f),vec2(-1450.5f,-724.f)}){
            ++waypoints;
            float h=world.surface(p);
            if(std::isfinite(h)&&world.clear(p,h))++stood;
            else std::fprintf(stderr,"Yue viewpoint obstructed at (%.2f,%.2f) h %.3f\n",p.x,p.y,h);
        }
        // Test landing from free flight as well as walking in from the road.
        // A perimeter alone would admit a descent inside closed model volumes.
        int blocked=0,interior=0;
        for(float x=-24.91f;x<10.62f;x+=.142f)for(float z=-5.f;z<=5.254f;z+=.149f){
            bool solid=(x> -24.79f&&x< -10.15f&&z> -4.7935f&&z<5.1275f)||
                       (x> -10.16f&&x< -3.278f&&z> -4.8305f&&z<4.5685f)||
                       (x> -3.29f&&x<6.89f&&z> -4.851f&&z<5.247f)||
                       (x>6.837f&&x<10.167f&&z> -4.7685f&&z<3.973f)||
                       (x>6.886f&&x<10.61f&&z>1.84f&&z<std::min(5.247f,5.247f-(x-8.961f)*.84f));
            if(!solid)continue;
            auto p=site(x,z);
            ++interior;
            if(!world.clear(p,world.surface(p)))++blocked;
        }
        std::printf("Chang, blocked interior drops %d/%d\n",blocked,interior);
        std::printf("West Lake Yue, visitors %s, %d/%d paths, %.1f m, %d/%d stations, minimum water depth %.3f m\n",
                    world.visitors?"on":"off",walked,routes,distance,stood,waypoints,-shallow);
        return blocked==interior&&interior>16000&&routes==12&&walked==routes&&stood==4&&shallow<-.314f;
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
        walk("lotus arch",{-1657.44f,-892.05f},{-1649.61f,-852.28f});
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
    bool approaches(){
        // Use the original endpoints and count every lane once per direction.
        // With visitors on, steer inboard of the bicycle and the small groups
        // waiting by the chain and the entrance steps. All tests share the
        // production walk and visitor-collision code.
        const bool occupied=world.visitors;
        int blocked=0,rerouted=0;
        auto both=[&](const std::string& label,std::vector<vec2> points,bool bypass=false){
            for(auto p:{points.front(),points.back()}){
                float y=world.surface(p);
                if(!world.clear(p,y)){
                    std::fprintf(stderr,"Blocked endpoint on %s (%.3f, %.3f) at %.3f\n",
                                 label.c_str(),p.x,p.y,y);
                    ++blocked;
                }
            }
            trace(label+"-A",points);
            std::reverse(points.begin(),points.end());
            trace(label+"-B",points);
            if(bypass)rerouted+=2;
        };
        Frame su(wl::spans[3].center,wl::spans[3].axis);
        auto approach=[&](float x,float offset){
            // Surveyed approach line from -135.0 to -25.637 along this axis.
            return su(x,-1.739f+1.403f*((x+135.f)/109.363f)+offset);
        };
        for(float lane:{-2.24f,-1.28f,0.f,1.28f,2.24f}){
            std::vector<vec2> stops{su(-135.f,-1.739f+lane)};
            auto add=[&](float x,float offset){stops.push_back(approach(x,offset));};
            if(occupied&&lane<0){
                add(-108,lane);add(-105.1f,-.767f);add(-102.3f,-.767f);add(-99,lane);
                add(-88.2f,lane);add(-85.6f,-.908f);add(-76.3f,-.908f);add(-73.7f,lane);
                if(lane<-2){
                    add(-58,lane);add(-55.7f,-1.219f);add(-52.9f,-1.219f);add(-50.5f,lane);
                }
                add(-47,lane);add(-45.1f,-.758f);add(-42.3f,-.758f);add(-40,lane);
            }else if(occupied&&lane>0){
                if(lane>2){
                    add(-76,lane);add(-72.9f,1.136f);add(-61.2f,1.278f);add(-58,lane);
                }
                add(-53,lane);add(-50.1f,.774f);add(-47.4f,.774f);add(-44.7f,lane);
                if(lane>2){
                    add(-37.6f,lane);add(-34.5f,1.105f);add(-30.4f,1.105f);
                }
            }
            auto end=su(-18.64f,-.1655f+lane);
            stops.push_back(su(-25.637f,-.336f+lane));
            stops.push_back(end);
            both("iron chain "+std::to_string(lane),stops,occupied&&lane!=0);
            both("stone taper "+std::to_string(lane),{end,su(-17.f,.57f*lane),su(-5.35f,.57f*lane)});
        }
        Frame temple({-70.55f,1484.96f},{.992f,-.126f});
        for(float lane:{-.53f,0.f,.53f})
            both("temple gate "+std::to_string(lane),{temple(lane,-35.6f),temple(lane,15.88f)});
        for(float lane:{-3.44f,-1.89f,1.89f,3.44f}){
            std::vector<vec2> stops{temple(lane,-33.85f)};
            if(occupied&&lane<-3){
                stops.push_back(temple(lane,-20.7f));
                stops.push_back(temple(-2.127f,-18.39f));
                stops.push_back(temple(-2.127f,-15.37f));
                stops.push_back(temple(lane,-13.01f));
            }else if(occupied&&lane>3){
                stops.push_back(temple(lane,-28.7f));
                stops.push_back(temple(2.724f,-26.58f));
                stops.push_back(temple(2.724f,-23.9f));
                stops.push_back(temple(lane,-21.93f));
            }
            stops.push_back(temple(lane,-10.39f));
            both("temple landing "+std::to_string(lane),stops,occupied&&std::abs(lane)>3);
        }
        std::printf("West Lake approaches, visitors %s, %d/%d, %.1f m, %d detours, %d blocked endpoints\n",
                    occupied?"on":"off",walked,routes,distance,rerouted,blocked);
        return routes==34&&walked==routes&&!blocked;
    }
    bool lotus(){
        // Keep the original walk and garden counters comparable. Follow every
        // bend in order and cross the oblique branch opening from both sides.
        for(auto id:{"quyuan","quyuan-fir","quyuan-lotus","quyuan-walk"})station(id);
        auto both=[&](const std::string& name,vec2 a,vec2 b){
            walk(name+"-A",a,b);
            walk(name+"-B",b,a);
        };
        auto chain=[&](std::string name,std::vector<vec2> path){
            for(size_t i=1;i<path.size();i++)both(name+std::to_string(i),path[i-1],path[i]);
        };
        chain("Jiuqu",{{-1529.58f,-773.77f},{-1528.83f,-820.07f},{-1506.96f,-820.30f},
                       {-1502.40f,-820.35f},{-1502.01f,-826.89f},{-1496.59f,-827.15f},
                       {-1496.59f,-842.81f},{-1492.59f,-842.81f},{-1493.23f,-849.75f},
                       {-1487.17f,-850.65f},{-1488.20f,-859.90f},{-1491.17f,-864.52f},
                       {-1488.58f,-882.11f},{-1486.63f,-900.37f},{-1486.14f,-904.97f}});
        both("branch",{-1506.96f,-820.30f},{-1500.82f,-782.43f});
        chain("Z",{{-1755.22f,-897.84f},{-1747.41f,-897.92f},{-1747.26f,-904.04f},
                   {-1741.57f,-903.89f},{-1741.58f,-901.01f},{-1730.98f,-900.96f}});
        Frame east({-1653.4306f,-871.7632f},{7.1995f,36.5472f});
        Frame west({-1764.4691f,-881.277f},{2.903f,16.76f});
        // The middle lane is always tested unchanged. A person resting by
        // a parapet can occupy an outer lane. Mark occupied intervals using
        // the same footprints as movement, then walk around them without
        // changing the original endpoints or skipping any collision check.
        int detours=0;
        auto arch=[&](std::string name,Frame f,float north,float south,float lane){
            std::vector<std::pair<float,float>> occupied;
            if(world.visitors&&lane!=0){
                int count=int(std::ceil((south-north)/.056f));
                for(int i=0;i<=count;i++){
                    float x=glm::mix(north,south,float(i)/count);
                    auto p=f(x,lane);
                    if(world.observerSpace(p,world.surface(p)))continue;
                    if(occupied.empty()||x-occupied.back().second>2.8f)occupied.emplace_back(x,x);
                    else occupied.back().second=x;
                }
            }
            std::vector<vec2> route{f(north,lane)};
            for(auto interval:occupied){
                float a=interval.first,b=interval.second;
                float narrow=.193f*lane;
                if(a-1.3f>north)route.push_back(f(a-1.3f,lane));
                route.push_back(f(std::max(north,a-.29f),narrow));
                route.push_back(f(std::min(south,b+.29f),narrow));
                if(b+1.3f<south)route.push_back(f(b+1.3f,lane));
            }
            if(!occupied.empty())detours+=2;
            route.push_back(f(south,lane));
            name+=" "+std::to_string(lane);
            trace(name+"-A",route);
            std::reverse(route.begin(),route.end());
            trace(name+"-B",route);
        };
        for(float lane:{-.516f,0.f,.516f}){
            arch("east arch",east,-20.677f,19.858f,lane);
            arch("west arch",west,-5.236f,13.331f,lane);
        }
        Frame q({-1697.8f,-893.4f},{.998f,.058f}),stage(q.p,{.98915f,.14695f});
        chain("passage",{stage(-5.865f,-6.25f),stage(-5.865f,0),stage(5.948f,0),
                         q(5.951f,2.006f),q(16.08f,2.006f)});
        chain("tea",{q(12.159f,-7.856f),q(12.159f,2.006f),q(16.08f,2.006f),
                     q(16.08f,4.409f),vec2(-1682.67237f,-888.09684f)});
        both("garden wall",q(5.951f,-8.15f),q(5.951f,2.006f));
        std::printf("West Lake lotus samples, visitors %s, %d/%d, %.1f m, clear stations %d/%d, %d detours\n",
                    world.visitors?"on":"off",walked,routes,distance,stood,waypoints,detours);
        return routes==70&&walked==routes&&waypoints==4&&waypoints==stood;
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
        Frame q({-1697.8f,-893.4f},{.998f,.058f}),stage(q.p,{.98915f,.14695f});
        chain("lotus",{{-1657.44f,-892.05f},{-1649.61f,-852.28f}});
        chain("west",{{-1762.26f,-868.13f},{-1765.43f,-886.41f}});
        chain("north",{{-1659.71f,-931.18f},{-1665.82f,-915.79f}});
        chain("south",{{-1755.37f,-794.46f},{-1751.29f,-814.86f}});
        chain("terrace",{q(5.951f,-8.15f),q(5.951f,2.006f),q(16.26f,2.006f)});
        chain("angle",{{-1529.58f,-773.77f},{-1528.83f,-820.07f},{-1506.96f,-820.3f}});
        Frame yd(wl::anchor("yudai"),{.955f,-.298f}),wx(wl::anchor("woxin"),{.836f,.5487f}),
              north({103.396f,-1863.891f},{.994f,-.112f}),pav(wl::anchor("xiying"),vec2(497.09f,1036.17f)-wl::anchor("xiying"));
        for(float k:{-1.f,0.f,1.f}){
            both("Yudai",yd(-24,1.19f*k),yd(24,1.19f*k));
            both("moon",wx(k*.27f,-5.31f),wx(k*.27f,3.74f));
            both("Yingxun",stage(-6.22f,k*.34f),stage(6.78f,k*.34f));
            both("Xiying",pav(-1.33f,k*.393f),pav(5.72f,k*.393f));
        }
        both("north-inland",north(-4.43f,-.739f),north(3.04f,-.739f));
        both("north-shoreward",north(-4.43f,.711f),north(4.22f,.711f));
        both("wings",wx(-11.28f,0),wx(11.28f,0));
        // The inner ends of the angled wing galleries have structural posts.
        // Traverse inboard of both, then test the narrower lane between them.
        both("imprint-seats",wx(-7.19f,1.324f),wx(7.19f,1.324f));
        both("imprint-near",wx(-5.65f,1.79f),wx(5.65f,1.79f));
        both("lotus-Z",{-1755.22f,-897.84f},{-1747.41f,-897.92f});
        both("lotus-angle",{-1496.59f,-827.15f},{-1496.59f,-842.81f});
        both("imprint-stone",wx(-7.19f,3.725f),wx(7.19f,3.725f));
        std::printf("West Lake garden samples %d/%d, %.1f m\n",walked,routes,distance);
        return routes==78&&walked==routes;
    }
};
}
int main(int argc,char** argv){
    try{
        std::filesystem::path assets="final/assets";
        bool channels=false,garden=false,lotus=false,approaches=false,yue=false,peaks=false;
        for(int i=1;i<argc;i++){
            if(std::string(argv[i])=="--garden")garden=true;
            else if(std::string(argv[i])=="--lotus")lotus=true;
            else if(std::string(argv[i])=="--approaches")approaches=true;
            else if(std::string(argv[i])=="--yue")yue=true;
            else if(std::string(argv[i])=="--peaks")peaks=true;
            else if(std::string(argv[i])=="--channels")channels=true;
            else assets=argv[i];
        }
        auto world=wl::create(assets);
        if(channels)return channel::check(world->model)?0:1;
        if(approaches||lotus||yue||peaks){
            auto test=[&](bool shown){
                world->visitors=shown;
                Survey survey(*world);
                if(peaks)return survey.peaks();
                if(yue)return survey.yue();
                return lotus?survey.lotus():survey.approaches();
            };
            bool empty=test(false);
            bool full=test(true);
            return empty&&full?0:1;
        }
        Survey survey(*world);
        return (garden?survey.garden():survey.run())?0:1;
    }catch(const std::exception& e){
        std::fprintf(stderr,"%s\n",e.what());
        return 2;
    }
}
