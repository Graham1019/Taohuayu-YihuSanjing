#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <glm/gtc/quaternion.hpp>

// Procedural companions to the permanent trees. These drifting copies do not
// remove the original trees' foliage. The original two worlds use their own
// independent blossom-release masks and integration in Wind.cpp.
namespace wl {
using namespace glm;
namespace {
constexpr float tau=6.28318530718f;
int block(float x){return int(std::floor(x/32));}
int cell(int x,int z){return z*1024+x;}
float unit(unsigned k){
    k^=k>>16;k*=0x7feb352du;k^=k>>15;k*=0x846ca68bu;k^=k>>16;
    return (k>>8)*(1.f/16777216.f);
}
Group blade(const Model& model,int kind){
    Group g;g.radius=.77f;
    // Both prototypes have the same silhouette and pivot. Convert physical
    // dimensions in the Blender display tray to a unit blade. Flight and
    // contact calculations below continue to use a length in metres.
    for(int i=0;i<2;++i){
        auto& b=g.levels.emplace_back();
        b.near=i?7.3f:0.f;
        b.far=i?45.f:7.3f;
        const float length=kind?.112f:.052f;
        appendStudio(model,b.mesh,"lakeside/spin-"+std::to_string(kind)+"-"+std::to_string(i),
                     vec3(.134f*(1-kind),0,0));
        for(auto& v:b.mesh.vertices){
            v.p/=length;
            if(v.kind!=Drifter||glm::length(v.p)>g.radius)throw std::runtime_error("Bad drifting blade");
        }
    }
    return g;
}
}
void World::prepareDrift(){
    driftBase=unsigned(model.groups.size());shoots.resize(driftBase);
    for(unsigned j=0;j<driftBase;j++){
        const auto& g=model.groups[j];
        if(g.instances.empty()||g.levels.empty())continue;
        auto& sprouts=shoots[j];
        int species=int(g.instances.front().info.w+.5f);
        if(species<34||species>37)continue;
        auto& mesh=g.levels.front().mesh;
        for(unsigned k=0;k<mesh.vertices.size();k++){
            const auto& v=mesh.vertices[k];
            if(int(v.kind)!=species&&v.kind!=42&&v.kind!=50)continue;
            if(v.p.y<1.72f)continue;
            // Reservoir sampling of real points in the highest detail crown.
            constexpr size_t count=151;
            if(sprouts.size()<count)sprouts.push_back(v.p);
            else{
                auto i=size_t(unit(k*7+31)*float(k+1));
                if(i<count)sprouts[i]=v.p;
            }
        }
        if(sprouts.empty())continue;
        for(unsigned i=0;i<g.instances.size();i++){
            vec3 t=vec3(g.instances[i].posScale);
            groves[cell(block(t.x),block(t.z))].push_back({j,i});
        }
    }
    for(int i=0;i<3;i++)model.groups.push_back(blade(model,i));
}
void World::flutter(vec3 eye,float t,vec4 season,vec3 gust){
    aloft=down=afloat=0;contacts.clear();
    for(unsigned i=0;i<3;++i)model.groups[driftBase+i].instances.clear();
    if(season.w>.999f||grey)return;
    const float wind=weather.windSpeed;
    const float storm=clamp(length(gust)*.136f,0.f,1.f);
    const vec2 breeze(.91f,.42f);
    const int x=block(eye.x),z=block(eye.z);
    for(int j=z-2;j<=z+2;j++)for(int k=x-2;k<=x+2;k++){
        auto it=groves.find(cell(k,j));
        if(it==groves.end())continue;
        for(auto owner:it->second){
            const auto& group=model.groups[owner.group];
            const auto& a=group.instances[owner.index];
            vec3 base(a.posScale);
            float d=distance(eye,base);
            if(d>43||base.y<eye.y-32)continue;
            const auto& from=shoots[owner.group];
            quat rotation(a.rotation.w,a.rotation.x,a.rotation.y,a.rotation.z);
            int species=int(a.info.w+.5f);
            bool bloom=species==37&&season.x>season.z;
            int style=bloom?0:species==35?1:2;
            auto& list=model.groups[driftBase+style].instances;
            float odds=bloom?season.x:season.z*(species==36?.311f:.734f)+.031f*season.y;
            int number=bloom?22:14;
            if(odds<.001f)continue;
            const unsigned key=group.driftKey(owner.group,owner.index);
            for(int i=0;i<number;i++){
                const unsigned s=key+i*137u;
                float keep=odds*(.61f+.42f*storm+.19f*weather.cover.y)-unit(s);
                if(keep<=0)continue;
                auto v=from[size_t(unit(s+1)*from.size())];
                vec3 tip=base+rotation*(v*a.posScale.w);
                float height=tip.y-base.y;
                float color=unit(s+2);
                float vt=(bloom?.577f:.93f)+.61f*unit(s+3);
                float period=height/vt+5.38f+2.45f*color;
                float age=std::fmod(t+unit(s+4)*period,period);
                float airTime=std::min(height/vt+.24f,age);
                float span=airTime-.25f*(1.f-std::exp(-4.f*airTime));
                float phase=1.7f*airTime+unit(s+5)*tau;
                float range=sin(phase)*(.27f+.35f*color);
                vec2 spread=(breeze*(.313f+.069f*unit(s+8))*wind)*span;
                spread+=vec2(-breeze.y,breeze.x)*range*(1.f-std::exp(-airTime*2.f));
                float y=tip.y-span*vt;
                float lift=smoothstep(0.f,1.25f,y-base.y);
                spread+=xz(gust)*(.129f*lift*std::min(1.f,airTime));
                vec2 p=xz(tip)+spread;
                float groundY=surface(p,tip.y);
                // Continue over a retaining wall to the plane of the water.
                float contact=max(0.f,groundY);
                float landing=max(0.f,tip.y-contact)/vt+.25f;
                float delay=age-landing;
                bool afloatHere=groundY<=0;
                if(delay>=0&&afloatHere){
                    vec2 slide=p+breeze*(.024f*wind*delay);
                    if(ground(slide)<-.027f)p=slide;
                    if(delay<1.72f&&contacts.size()<6)contacts.emplace_back(xz(tip)+spread,delay,bloom?.127f:.28f);
                }
                y=tip.y-(age-.25f*(1.f-std::exp(-4.f*age)))*vt;
                float h=max(0.f,y-contact);
                if(h<.075f&&shelter(at(p,contact+.25f)))continue;
                float flight=smoothstep(.005f,.215f,h);
                float size=(bloom?.052f:species==36?.086f:.112f)*(.81f+.46f*color)*
                    smoothstep(0.f,.163f,age)*smoothstep(0.f,1.216f,period-age)*smoothstep(0.f,.103f,keep)*
                    (1.f-smoothstep(33.f,43.f,d));
                // Smoothly clear the near plane instead of clipping the
                // petiole off a petal passing the observer's eye.
                if(flight>.0f)
                    size*=mix(1.f,smoothstep(.154f,.61f,distance(eye,at(p,y))),flight);
                if(size<.004f)continue;
                y=max(y,contact+(afloatHere?.0012f:.008f)+size*.062f);
                float yaw=unit(s+7)*tau+airTime*(.31f+.52f*color);
                float pitch=flight*(.91f*sin(2.81f*phase)+.376f*cos(3.78f*phase));
                float roll=flight*(.782f+cos(phase*2.87f)*1.769f);
                quat orientation=angleAxis(yaw,vec3(0,1,0))*angleAxis(pitch,vec3(0,0,1))*angleAxis(roll,vec3(1,0,0));
                vec3 paint=bloom?mix(vec3(1.23f,.39f,.421f),vec3(1.22f,.924f,.911f),color):
                    mix(vec3(1.18f,.771f,.176f),vec3(.571f,.154f,.048f),color);
                if(style==1)paint*=vec3(1.11f,.48f,.64f);
                if(!bloom)paint=mix(paint,vec3(.498f,.654f,.17f),season.y);
                if(delay<0)++aloft;else if(afloatHere)++afloat;else ++down;
                // Negative contact weight selects the water triangle.
                // Landed leaves retain the original footprint and snow rule.
                float contactWeight=afloatHere?flight-1.f:flight;
                list.push_back({vec4(at(p,y),size),{orientation.x,orientation.y,orientation.z,orientation.w},{paint,contactWeight}});
            }
        }
    }
}
}
