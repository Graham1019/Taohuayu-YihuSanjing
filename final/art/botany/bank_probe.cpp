// Segment the vegetation geometry independently of the colour render.
// Run bank_probe.py with the same orchard library and shaders as the viewer.
// This is a diagnostic only. No static buildings, depth history, water,
// occluded-surface shading, antialiasing, mips or reflection pass here.
#include "West.hpp"
#if __has_include("Detail.hpp")
#include "Detail.hpp"
#define BOTANY_OPTICAL_GROUPS 1
#endif
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

// The CPU plant kernel shares one floating-leaf function with the shader.
// Exclude floating litter (49), so no sampled waterline is needed here.
inline glm::vec3 waterline(glm::vec2){throw std::logic_error("Unexpected floater");}
#include "deform.inl"

namespace {
using namespace wl;
namespace fs=std::filesystem;
vec3 pose(const Instance& i,vec3 v){
    auto q=vec3(i.rotation);
    v*=i.posScale.w;
    return vec3(i.posScale)+v+2.f*cross(q,cross(q,v)+i.rotation.w*v);
}
std::ofstream csv(const fs::path& dest,const std::string& header){
    std::ofstream out(dest);
    if(!out)throw std::runtime_error("Cannot create "+dest.string());
    out<<header<<"\n"<<std::setprecision(9);
    return out;
}
bool leaf(int kind){return (kind>=33&&kind<=42)||kind==53;}
bool pond(int kind){return (kind>=44&&kind<=46)||kind==50||kind==52;}
float cross2(const vec2 a,const vec2 b){return a.x*b.y-a.y*b.x;}
struct Pixel {
    unsigned index=0,group=0;
    int kind=0,part=0,lod=-1;
    float depth=1e6f;
};
struct Viewport {
    std::string name;
    int w=0,h=0;
    vec3 eye{},dir{},right{},up{};
    float f=0,tangent=0;
    mimic::Plant kernel;
    std::vector<Pixel> depth;
    bool read(){
        float fovy;
        int season,climate,hour;
        if(!(std::cin>>name>>w>>h>>eye.x>>eye.y>>eye.z>>dir.x>>dir.y>>dir.z>>fovy>>season>>climate>>hour>>kernel.seconds))return false;
        Weather weather;
        weather.set(climate,hour,true);
        kernel.snow=weather.snow;
        kernel.wind=weather.wind(vec3(0));
        kernel.season=vec4(0);kernel.season[season]=1;
        dir=normalize(dir);
        right=normalize(cross(dir,vec3(0,1,0)));
        up=normalize(cross(right,dir));
        tangent=std::tan(glm::radians(fovy)*.5f); f=h*.5f/tangent;
        depth.assign(size_t(w)*h,{});
        return true;
    }
    vec3 project(vec3 world)const{
        vec3 d=world-eye;
        float z=dot(d,dir);
        if(z<=.11f)return {0,0,z};
        return {w*.5f+f*dot(d,right)/z,h*.5f-f*dot(d,up)/z,z};
    }
    void cover(vec3 pa,vec3 pb,vec3 pc,const Vertex& v0,const Vertex& v1,const Vertex& v2,
               Pixel src,const std::vector<unsigned char>& atlas){
        if(std::min({pa.z,pb.z,pc.z})<.11f)return;
        vec2 a(pa),u=vec2(pb)-a,v=vec2(pc)-a;
        float area=cross2(u,v);
        if(std::abs(area)<1e-6f)return;
        int x0=std::max(0,int(std::ceil(std::min({pa.x,pb.x,pc.x})-.5f)));
        int x1=std::min(w-1,int(std::floor(std::max({pa.x,pb.x,pc.x})-.5f)));
        int y0=std::max(0,int(std::ceil(std::min({pa.y,pb.y,pc.y})-.5f)));
        int y1=std::min(h-1,int(std::floor(std::max({pa.y,pb.y,pc.y})-.5f)));
        if(x0>x1||y0>y1)return;
        bool cutout=leaf(src.kind);
        int minAlpha=src.kind==53?48:123;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            vec2 p=vec2(x+.5f,y+.5f)-a;
            float b=cross2(p,v)/area, c=cross2(u,p)/area;
            if(b<0||c<0||b+c>1)continue;
            float e=(1.f-b-c)/pa.z;
            b/=pb.z;c/=pc.z;
            auto& dst=depth[x+w*y];
            src.depth=1.f/(b+c+e);
            if(src.depth>=dst.depth)continue;
            if(cutout){
                vec2 uv=(e*v0.uv+b*v1.uv+c*v2.uv)*src.depth*1024.f;
                size_t tap=4*((int(uv.x)&1023)+1024*(int(uv.y)&1023));
                if(atlas[tap+3]<minAlpha)continue;
#ifdef BOTANY_OPTICAL_GROUPS
                if(uv.x>1024.f){
                    vec2 q=glm::fract(uv/256.f),a=glm::abs(2.f*q-1.f);
                    float tooth=std::sin(38.f*q.x+17.12f*q.y)*std::sin(49.281f*q.y-13.f*q.x);
                    if(std::max(a.x,a.y)+.211f*std::max(0.f,a.x+a.y-1.2f)+.042f*tooth>.958f)continue;
                }
#endif
            }
            dst=src;
        }
    }
    void mark(World& world,unsigned ordinal){
        auto& g=world.model.groups[ordinal];
        if(g.levels.empty())return;
        float lens=std::clamp(tangent/.472f,.35f,1.247f);
        float maxD=g.levels.back().far;
#ifdef BOTANY_OPTICAL_GROUPS
        if(g.lensReach>0.f){
            lens=instanceBias(tangent,h,false);
            maxD=instanceCut(maxD,g.lensReach,lens);
        }
#endif
        for(unsigned idx=0;idx<g.instances.size();++idx){
            const auto& ins=g.instances[idx];
            const auto& base=ins.posScale;
            vec3 p=vec3(base)+base.w*g.center;
            float r=base.w*g.radius+.38f;
            vec3 d=p-eye;
            float z=dot(d,dir);
            float horizontal=maxD+r-.38f;
            if(d.x*d.x+d.z*d.z>horizontal*horizontal)continue;
            if(z<=-r||std::abs(dot(d,up))>r+(z+r)*tangent||std::abs(dot(d,right))>r+(z+r)*tangent*w/h)continue;
            float dist=std::max(0.f,distance(eye,vec3(base))-base.w*g.radius)*lens;
            int lod=0;
            while(lod<int(g.levels.size())&&g.levels[lod].far<=dist)++lod;
            if(lod>=int(g.levels.size()))continue;
            const auto& m=g.levels[lod].mesh;
            std::vector<vec3> projected;
            projected.reserve(m.vertices.size());
            for(const auto& v:m.vertices){
                vec3 q=pose(ins,v.p),n=v.n,c=v.color;
                if(v.kind!=49)kernel.mimicPlant(q,n,c,v.uv,v.kind,v.part,ins.info,base);
                projected.push_back(project(q));
            }
            for(unsigned i=0;i<m.indices.size();i+=3){
                auto a=m.indices[i],b=m.indices[i+1],c=m.indices[i+2];
                const auto& first=m.vertices[a];
                if(first.kind==49)continue;
                cover(projected[a],projected[b],projected[c],first,m.vertices[b],m.vertices[c],
                    {idx,ordinal,int(first.kind),first.part>.6f,lod},world.leaves);
            }
        }
    }
    void record(World& wld,const fs::path& out){
        for(auto j=wld.visitorEnd;j<wld.driftBase;++j)mark(wld,j);
        using Key=std::tuple<unsigned,unsigned,int,int>;
        struct Extents {
            int n=0,x0=99999,x1=-1,y0=99999,y1=-1,lod=-1;
            void add(int x,int y,int level){
                ++n;
                x0=std::min(x,x0);x1=std::max(x,x1);
                y0=std::min(y,y0);y1=std::max(y,y1);
                lod=level;
            }
        };
        std::map<Key,Extents> table;
        auto columns=csv(out/(name+"-columns.csv"),"x,top_pond,pond_pixels,stalk_pixels,spent_blade_pixels,green_blade_pixels");
        for(int x=0;x<w;++x){
            int top=h,count=0,stalk=0,spent=0,green=0;
            for(int y=0;y<h;++y){
                auto& s=depth[x+w*y];
                if(s.lod<0)continue;
                table[{s.group,s.index,s.kind,s.part}].add(x,y,s.lod);
                if(pond(s.kind)){
                    top=std::min(top,y);++count;
                    if(s.kind==46&&s.part)++spent;
                    if(s.kind==50||(s.kind==46&&!s.part))++stalk;
                    if(s.kind==44)++green;
                }
            }
            columns<<x<<','<<top<<','<<count<<','<<stalk<<','<<spent<<','<<green<<'\n';
        }
        auto groups=csv(out/(name+"-visible.csv"),"group,index,kind,blade,lod,x,y,z,scale,pixels,x0,x1,y0,y1");
        for(auto& [key,d]:table){
            auto [j,idx,kind,part]=key;
            auto& b=wld.model.groups[j].instances[idx].posScale;
            groups<<j<<','<<idx<<','<<kind<<','<<part<<','<<d.lod<<','<<b.x<<','<<b.y<<','<<b.z<<','<<b.w
                  <<','<<d.n<<','<<d.x0<<','<<d.x1<<','<<d.y0<<','<<d.y1<<'\n';
        }
    }
};
#ifdef BOTANY_OPTICAL_GROUPS
void motion(World& world,const fs::path& out){
    auto move=csv(out/"sway.csv",
        "group,kind,season,instance,total,shown,moving,toggled,peak_m,base_m,margin_m");
    auto support=csv(out/"support.csv",
        "group,index,lod,x,z,scale,reach,shelter,casts,tangents,min_gap_m,max_gap_m");
    Weather forecast;
    forecast.set(1,0,true);
    mimic::Plant summer{};
    summer.wind=forecast.wind(vec3(0));summer.snow=forecast.snow;
    for(unsigned j=world.visitorEnd;j<world.driftBase;++j){
        const auto& g=world.model.groups[j];
        if(g.levels.empty()||g.instances.empty()||!g.levels.front().mesh.studioKey)continue;
        const auto& mesh=g.levels.front().mesh;
        bool solid=mesh.vertices.front().kind==15;
        if(g.shelter&&!solid)continue;
        if(solid){
            for(size_t k=0;k<g.levels.size();++k){
                auto& layer=g.levels[k];
                auto& m=layer.mesh;
                if(!g.shelter||!layer.casts||m.studioTangents.size()!=m.vertices.size())
                    throw std::runtime_error("Unlit bank or missing blocker");
                for(auto& v:m.vertices)
                    if(v.part!=241||v.kind!=15)throw std::runtime_error("Mixed stone and foliage shader family");
                for(unsigned idx=0;idx<g.instances.size();++idx){
                    auto& ins=g.instances[idx];
                    vec4 b=ins.posScale;
                    float low=1.e6f,high=-1.e6f;
                    for(auto& v:m.vertices){
                        vec3 p=pose(ins,v.p);
                        float gap=p.y-ground(xz(p));
                        low=std::min(low,gap);
                        high=std::max(high,gap);
                    }
                    support<<j<<','<<idx<<','<<k<<','<<b.x<<','<<b.z<<','<<b.w<<','<<g.lensReach<<','
                           <<g.shelter<<','<<layer.casts<<','<<m.studioTangents.size()<<','<<low<<','<<high<<'\n';
                }
            }
        }
        // Deterministic sample of different roots. Only the nearest-level
        // vertices are inspected. Seasonal collapse hides complete organs.
        for(size_t idx=0;idx<g.instances.size();idx+=std::max<size_t>(1,g.instances.size()/4)){
            auto& ins=g.instances[idx];
            const auto& b=ins.posScale;
            if(b.x> -1495||b.x< -1805||b.z> -768||b.z< -949)continue;
            for(int season:{1,2}){
                struct Entry {
                    float peak=0,base=0,margin=1e6f;
                    int n=0,shown=0,moving=0,toggled=0;
                };
                std::map<int,Entry> stats;
                summer.season=vec4(0);
                summer.season[season]=1;
                for(auto& v:mesh.vertices){
                    int kind=int(v.kind);
                    if(kind==49)continue;
                    auto at=[&](float t){
                        vec3 p=pose(ins,v.p),n=(pose(ins,v.n)-vec3(b))/b.w,c=v.color;
                        summer.seconds=t;
                        summer.mimicPlant(p,n,c,v.uv,v.kind,v.part,ins.info,b);
                        if(!std::isfinite(dot(p,n))||!std::isfinite(dot(c,c)))
                            throw std::runtime_error("Bad wind deformation");
                        return p;
                    };
                    vec3 p=at(2.15f),q=at(3.97f);
                    auto& s=stats[kind];
                    ++s.n;
                    bool skip=p==vec3(b);
                    if(skip!=(q==vec3(b)))++s.toggled;
                    if(skip)continue;
                    ++s.shown;
                    float d=distance(p,q);
                    if(d>.001f)++s.moving;
                    s.peak=std::max(s.peak,d);
                    if(v.p.y<.001f)s.base=std::max(s.base,d);
                    vec3 center=vec3(b)+g.center*b.w;
                    float radius=.38f+g.radius*b.w;
                    s.margin=std::min(s.margin,radius-std::max(distance(p,center),distance(q,center)));
                }
                for(auto& [kind,s]:stats)
                    move<<j<<','<<kind<<','<<season<<','<<idx<<','<<s.n<<','<<s.shown
                        <<','<<s.moving<<','<<s.toggled<<','<<s.peak<<','<<s.base<<','
                        <<(s.shown?s.margin:0)<<'\n';
            }
        }
    }
}
#endif
void inventory(World& world,const fs::path& out){
    auto shore=csv(out/"wet.csv","x,z,nx,nz,length,terrain,bank,path");
    for(const auto& batch:world.model.batches){
        const auto& m=batch.mesh;
        if(m.vertices.empty()||m.vertices.front().kind>Paving)continue;
        for(size_t i=0;i<m.indices.size();i+=3){
            auto& a=m.vertices[m.indices[i]];
            if(a.kind!=Earth||a.part!=3.f||a.p.x> -1580.f||a.p.x< -1815.f||a.p.z> -805.f||a.p.z< -943.f)continue;
            std::array<vec3,3> q={a.p,m.vertices[m.indices[i+1]].p,m.vertices[m.indices[i+2]].p};
            for(int k=0;k<3;++k){
                auto x=q[k],y=q[(k+1)%3],other=q[(k+2)%3];
                if(std::abs(x.y)>.012f||std::abs(y.y)>.012f||other.y>-.012f)continue;
                vec2 d=xz(y-x),u=xz(x);float length=glm::length(d);
                if(length<.001f)continue;
                vec2 land=vec2(-d.y,d.x)/length;
                if(dot(land,xz(other-x))>0)land=-land;
                int count=std::max(1,int(std::ceil(length/.583f)));
                for(int n=0;n<count;++n){
                    vec2 v=u+d*((n+.5f)/count);
                    shore<<v.x<<','<<v.y<<','<<land.x<<','<<land.y<<','<<length/count<<','
                         <<ground(v)<<','<<bankDistance(v)<<','<<pathDistance(v)<<'\n';
                }
            }
        }
    }
    auto groups=csv(out/"groups.csv","group,lod,n,verts,tris,near,far,kinds,radius,ymin,ymax,degenerate,wrong_organ");
    auto plants=csv(out/"garden.csv","group,index,x,y,z,scale,hue,phase,paint,species,turn,ground,bank,path");
    for(unsigned j=world.visitorEnd;j<world.driftBase;++j){
        auto& g=world.model.groups[j];
        int lod=0;
        for(const auto& level:g.levels){
            const auto& m=level.mesh;
            int bad=0,wrong=0;
            float lo=1e6f,hi=-1e6f;
            std::set<int> kinds;
            for(auto& v:m.vertices){
                lo=std::min(lo,v.p.y);hi=std::max(hi,v.p.y);
                kinds.insert(int(v.kind));
                if(!std::isfinite(dot(v.p,v.n))||std::abs(1.f-length(v.n))>.004f)
                    throw std::runtime_error("Invalid vertex");
            }
            for(size_t k=0;k<m.indices.size();k+=3){
                auto& a=m.vertices.at(m.indices[k]);
                auto& b=m.vertices.at(m.indices[k+1]);
                auto& c=m.vertices.at(m.indices[k+2]);
                if(length(cross(b.p-a.p,c.p-a.p))<1e-11f)++bad;
                if(a.kind!=b.kind||a.kind!=c.kind||
                   ((leaf(int(a.kind))||a.kind==43)&&(a.part!=b.part||a.part!=c.part)))++wrong;
            }
            groups<<j<<','<<lod++<<','<<g.instances.size()<<','<<m.vertices.size()<<','<<m.indices.size()/3
                  <<','<<level.near<<','<<level.far<<',';
            for(auto i:kinds)groups<<i<<' ';
            groups<<','<<g.radius<<','<<lo<<','<<hi<<','<<bad<<','<<wrong<<'\n';
        }
        for(size_t k=0;k<g.instances.size();++k){
            auto& i=g.instances[k];auto b=i.posScale;auto p=xz(vec3(b));
            if(!(b.x< -1450&&b.x> -1800&&b.z> -960&&b.z< -755))continue;
            plants<<j<<','<<k<<','<<b.x<<','<<b.y<<','<<b.z<<','<<b.w<<','<<i.info.x<<','<<i.info.y
                  <<','<<i.info.z<<','<<i.info.w<<','<<-2*std::atan2(i.rotation.y,i.rotation.w)<<','<<ground(p)
                  <<','<<bankDistance(p)<<','<<pathDistance(p)<<'\n';
        }
    }
}
}
int main(int argc,char** argv){
    try{
        if(argc!=3)throw std::runtime_error("bank_probe assets out");
        fs::path out=argv[2];fs::create_directories(out);
        auto w=wl::create(argv[1]);inventory(*w,out);
#ifdef BOTANY_OPTICAL_GROUPS
        motion(*w,out);
#endif
        std::ofstream map(out/"branch-atlas.rgba",std::ios::binary);
        map.write(reinterpret_cast<const char*>(w->leaves.data()),w->leaves.size());
        Viewport v;
        while(v.read())v.record(*w,out);
        return 0;
    }catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}
}
