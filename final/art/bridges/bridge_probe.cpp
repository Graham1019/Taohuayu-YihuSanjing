// Exercise actual World movement plus straight clearances in the assembled
// scene. The smaller openings are not ferry routes. Link with liborchard.
#include "West.hpp"
#include "architecture/BridgeChannel.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <vector>

namespace {
using glm::vec2;
struct Check {
    wl::World& world;
    int runs=0,stops=0,blocked=0,anchors=0,hits=0;
    int lanes=0,shadows=0,samples=0,detours=0;
    double distance=0.;

    void track(const char* label,const std::vector<vec2>& path){
        ++runs;
        auto p=path.front();
        float feet=world.surface(p);
        for(size_t j=1;j<path.size();++j){
            const auto a=path[j-1],b=path[j];
            int n=std::max(1,int(std::ceil(glm::distance(a,b)/.047f)));
            for(int i=1;i<=n;++i){
                auto requested=glm::mix(a,b,float(i)/n);
                const float y=feet;
                auto next=world.walk(p,requested-p,feet);
                ++samples;
                if(!std::isfinite(next.x+next.y+feet)||!world.clear(next,feet)||
                   glm::distance(next,requested)>.007f||feet-y>.3651f||feet-y<-.4201f){
                    std::printf("blocked %s at %.3f %.3f h %.3f aiming %.3f %.3f\n",
                                label,p.x,p.y,y,requested.x,requested.y);
                    ++stops;
                    return;
                }
                distance+=glm::distance(p,next);
                p=next;
            }
        }
    }

    void both(const char* key,std::vector<vec2> path){
        track(key,path);
        std::reverse(path.begin(),path.end());
        track(key,path);
    }

    void solid(vec2 q){
        ++anchors;
        if(!world.clear(q,world.surface(q)))++blocked;
    }

    void cross(const char* name,const wl::Span& s,float a,float b,float z,float barrier,float end){
        const vec2 u=glm::normalize(s.axis),v(-u.y,u.x);
        auto point=[&](float along,float side){return s.center+u*along+v*side;};
        const int r=runs,t=stops,w=anchors,c=blocked;
        // The outer lanes may contain one of the existing visitors. Make
        // a short lateral pass without moving the nominal endpoints.
        for(float offset:{-z,0.f,z}){
            std::vector<vec2> path{point(a,offset)};
            std::vector<std::pair<float,float>> intervals;
            if(offset!=0.f&&world.visitors){
                for(float x=a;x<=b;x+=.035f){
                    vec2 q=point(x,offset);
                    if(world.observerSpace(q,world.surface(q)))continue;
                    if(intervals.empty()||x-intervals.back().second>2.81f)intervals.emplace_back(x,x);
                    else intervals.back().second=x;
                }
            }
            if(!intervals.empty())detours+=2;
            for(auto [l,r]:intervals){
                if(l-1.26f>a)path.push_back(point(l-1.26f,offset));
                path.push_back(point(std::max(l-.32f,a),0.f));
                path.push_back(point(std::min(r+.32f,b),0.f));
                if(r+1.26f<b)path.push_back(point(r+1.26f,offset));
            }
            path.push_back(point(b,offset));
            both(name,path);
        }
        for(float side:{-barrier,barrier})for(int j=-60;j<=60;++j)
            solid(point(end*j/60.f,side));
        std::printf("crossing %s tracks %d/%d rail %d/%d\n",
                    name,runs-r-stops+t,runs-r,blocked-c,anchors-w);
    }

    void lane(const char* name,wl::Span s,float offset,float halfBeam,float depth){
        s.axis=glm::normalize(s.axis);
        s.center+=s.axis*offset;
        channel::Reach reach{s,halfBeam,depth};
        reach.measure(world.model);
        ++lanes;
        if(reach.bed<0.f&&reach.bed> -10.f&&reach.soffit>.08f&&reach.soffit<5.f)++hits;
        int n=0;
        for(int j=-12;j<=12;++j){
            const auto pos=s.center+(s.width*.47f*j/12.f)*vec2(-s.axis.y,s.axis.x);
            if(world.shelter({pos.x,.071f,pos.y}))++n;
        }
        if(n==25)++shadows;
        std::printf("reach %s half-width %.3f radius %.3f bed %.5f clear %.5f sheltered %d/25\n",
                    name,halfBeam,depth,reach.bed,reach.soffit,n);
    }

    bool inspect(){
        const wl::Span east{{-1653.4306f,-871.7632f},{7.1995f,36.5472f},40.535f,2.196f,3.53f,1.078f};
        const wl::Span west{{-1764.4691f,-881.277f},{2.903f,16.76f},18.567f,1.95f,3.368f,1.078f};
        const wl::Span jade{wl::anchor("yudai"),{.955f,-.298f},32.f,9.4f,4.6f,1.205f};
        const auto start=vec2(499.64f,1070.51f),south=vec2(512.9f,1100.95f);
        auto dir=glm::normalize(south-start);
        const wl::Span sunset{start+dir*14.02f,dir,10.44f,2.698f,4.07f,.942f};
        cross("east",east,-20.27f,19.42f,.529f,1.18f,19.2f);
        cross("west",west,-4.87f,12.91f,.479f,1.057f,4.86f);
        cross("jade",jade,-22.f,22.f,1.653f,4.566f,15.861f);
        cross("sunset",sunset,-7.2f,6.96f,.501f,1.241f,5.198f);
        const char* keys[]={"yingbo","suolan","wangshan","yadi","dongpu","kuahong","jindai","duan"};
        for(unsigned i=0;i<wl::spans.size();++i){
            if(i==6)continue;
            auto s=wl::spans[i];
            float half=.5f*s.length+(i==7?0.f:8.55f);
            cross(keys[i],s,-half,half,s.width*.264f,s.width*.5f-.035f,i==7?24.97f:s.length*.499f);
        }
        auto u=glm::normalize(jade.axis);
        for(float x:{-3.732f,-1.872f,1.872f,3.732f})for(float z:{-3.016f,3.016f})
            solid(jade.center+x*u+z*vec2(-u.y,u.x));
        for(float sign:{-1.f,1.f}){
            auto p=[&](float x,float z){return jade.center+x*u+z*vec2(-u.y,u.x);};
            bool occupied=false;
            for(float x=-1.1f;x<2.992f;x+=.032f){
                auto q=p(x,sign*3.83f);
                if(world.visitors&&!world.observerSpace(q,world.surface(q)))occupied=true;
            }
            std::vector<vec2> path{p(-4.1f,0),p(-1.1f,0),p(-1.1f,sign*3.83f)};
            if(occupied){
                path.push_back(p(.61f,sign*3.83f));
                path.push_back(p(.61f,sign*2.337f));
                path.push_back(p(2.991f,sign*2.337f));
                detours+=2;
            }else path.push_back(p(2.991f,sign*3.83f));
            path.push_back(p(2.991f,sign*1.021f));
            path.push_back(p(4.12f,0));
            both("gallery",path);
        }
        // No per-corner reset at the T or any of the twelve mitres.
        both("causeway-T",{{501.97f,1023.81f},{497.09f,1036.17f},{498.42f,1044.09f},
             {500.63f,1051.48f},{503.72f,1053.36f},{506.56f,1056.84f},start,south,
             {512.23f,1106.83f},{510.87f,1109.71f},{508.74f,1125.13f},{510.98f,1126.77f}});
        both("sunset-spur",{{491.366f,1035.527f},{497.09f,1036.17f},{498.42f,1044.09f}});
        lane("east",east,0,.7f,2.17f);
        lane("west",west,0,.7f,2.17f);
        lane("sunset",sunset,0,1.42f,2.349f);
        lane("jade-left",jade,-5.972f,1.42f,5.7f);
        lane("jade",jade,0,1.42f,5.7f);
        lane("jade-right",jade,6.072f,1.42f,5.7f);
        std::printf("summary visitors %d walks %d/%d samples %d metres %.3f detours %d rails %d/%d "
                    "lanes %d/%d shelter %d/%d\n",world.visitors,runs-stops,runs,samples,distance,detours,
                    blocked,anchors,hits,lanes,shadows,lanes);
        return stops==0&&blocked==anchors&&hits==lanes&&shadows==lanes;
    }
};
}

int main(int argc,char** argv){
    auto world=wl::create(std::filesystem::path(argc>1?argv[1]:"final/assets"));
    bool ok=true;
    for(bool enabled:{false,true}){
        world->visitors=enabled;
        ok=Check{*world}.inspect()&&ok;
    }
    return ok?0:1;
}
