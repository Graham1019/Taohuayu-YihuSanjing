#include "Geo.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>

namespace wl {
#include "Anchors.inl"

glm::vec2 anchor(std::string_view id) {
    for (const auto& item : locations) if (id==item.id) return item.point;
    throw std::out_of_range("Unknown West Lake anchor: "+std::string(id));
}
namespace {
using Index=std::uint32_t;
struct Sample {
    float x,y,z,bank;
    vec2 xz() const { return {x,z}; }
    vec3 xyz() const { return {x,y,z}; }
};
struct Face {
    Index v[3], zone;
};
struct Line {
    float ax,az,bx,bz,width,flags;
};
static_assert(sizeof(Sample)==16 && sizeof(Face)==16 && sizeof(Line)==24);
struct Bounds { vec2 lo,hi; };

// Compact two-level spatial bins. The densely sampled shore uses a smaller
// cell size; distant DEM triangles do not consume a lake-wide fine grid.
struct Bins {
    std::vector<Index> starts, refs;
    int nx,nz;
    float scale;
    vec2 origin;
    Bins(float step,vec2 a,vec2 b):nx(1+int((b.x-a.x)/step)),nz(1+int((b.y-a.y)/step)),
                                  scale(1.f/step),origin(a) {}
    int cell(vec2 p) const {
        auto q=(p-origin)*scale;
        if (!(q.x>=0 && q.y>=0 && q.x<float(nx) && q.y<float(nz))) return -1;
        return int(q.x)+nx*int(q.y);
    }
    template <class Action>
    void visit(Bounds b, Action action) const {
        const auto l=glm::max((b.lo-origin)*scale,vec2(0));
        const auto h=glm::min((b.hi-origin)*scale,vec2(nx-1,nz-1));
        if (l.x>=nx||l.y>=nz||h.x<0||h.y<0) return;
        for(int j=int(l.y);j<=int(h.y);++j)for(int i=int(l.x);i<=int(h.x);++i)action(j*nx+i);
    }
    template <class GetBox>
    void build(Index n, GetBox box) {
        starts.assign(std::size_t(nx)*nz+1,0);
        for (Index i=0;i<n;++i) visit(box(i),[this](int j){++starts[j+1];});
        for (std::size_t i=1;i<starts.size();++i) starts[i]+=starts[i-1];
        if (starts.back()>24000000u) throw std::runtime_error("West Lake spatial grid exceeds budget");
        refs.resize(starts.back());
        auto write=starts;
        for (Index i=0;i<n;++i) visit(box(i),[&](int j){refs[write[j]++]=i;});
    }
};
struct Terrain {
    std::vector<Sample> verts;
    std::vector<Face> faces;
    std::vector<Track> tracks;
    std::vector<Index> crossings;
    Bins core{12,{-2910,-2190},{1630,2120}};
    Bins surrounding{76,{-10800,-7560},{8160,7920}};
    Bins route{18,{-3000,-2260},{1590,2160}};

    explicit Terrain(const std::filesystem::path& path) {
        std::ifstream f(path,std::ios::binary);
        char magic[8]; Index n[3];
        if(!f.read(magic,sizeof magic)||std::memcmp(magic,"WLXH2026",8)||
           !f.read(reinterpret_cast<char*>(n),sizeof n)||!n[0]||!n[1]||!n[2]||
           n[0]>500000||n[1]>1000000||n[2]>50000)
            throw std::runtime_error("Bad West Lake terrain header");
        auto read=[&](auto& a,Index count) {
            a.resize(count);
            if(!f.read(reinterpret_cast<char*>(a.data()),std::streamsize(count*sizeof(a[0]))))
                throw std::runtime_error("Truncated West Lake terrain");
        };
        read(verts,n[0]);read(faces,n[1]);
        std::vector<Line> roads; read(roads,n[2]);
        if(f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected terrain data");
        for(auto s:verts) if(!(std::abs(s.x)<12000 && std::abs(s.z)<9000 &&
                             std::abs(s.y)<700 && std::abs(s.bank)<=80))
            throw std::runtime_error("Bad terrain coordinate");
        for(auto t:faces) if(t.zone>3 || t.v[0]>=n[0] || t.v[1]>=n[0] || t.v[2]>=n[0])
            throw std::runtime_error("Bad terrain triangle");
        for(auto r:roads){
            if(!(r.width>0 && r.width<20 && r.flags>=1 && r.flags<=7 &&
                 std::abs(r.ax)<3100 && std::abs(r.bx)<3100 &&
                 std::abs(r.az)<2500 && std::abs(r.bz)<2500))
                throw std::runtime_error("Bad West Lake path");
            if(int(r.flags)&4) crossings.push_back(Index(tracks.size()));
            tracks.push_back({{r.ax,r.az},{r.bx,r.bz},r.width,int(r.flags)&3});
        }
        auto extent=[this](Index i)->Bounds{
            const auto& t=faces[i];
            auto a=verts[t.v[0]].xz(),b=verts[t.v[1]].xz(),c=verts[t.v[2]].xz();
            return {glm::min(a,glm::min(b,c)),glm::max(a,glm::max(b,c))};
        };
        core.build(n[1],extent);surrounding.build(n[1],extent);
        route.build(n[2],[this](Index i)->Bounds{
            const auto& t=tracks[i];float range=40.f+.5f*t.width;
            return {glm::min(t.a,t.b)-range,glm::max(t.a,t.b)+range};
        });
    }
    vec2 sample(vec2 p) const {
        auto it=core.cell(p);
        const Bins* grid=&core;
        if(it<0){grid=&surrounding;it=grid->cell(p);}
        if(it<0)return {-3.f,-80.f};
        const auto end=grid->starts[it+1];
        for(Index i=grid->starts[it];i<end;++i){
            const auto& t=faces[grid->refs[i]];
            const Sample& a=verts[t.v[0]],&b=verts[t.v[1]],&c=verts[t.v[2]];
            // Evaluate in engine coordinates against exactly the triangles
            // sent to the GPU. The mesh winding is clockwise in the XZ plane.
            glm::dvec2 s=glm::dvec2(p)-glm::dvec2(a.xz());
            glm::dvec2 u=glm::dvec2(b.xz())-glm::dvec2(a.xz());
            glm::dvec2 v=glm::dvec2(c.xz())-glm::dvec2(a.xz());
            double j=v.x*s.y-v.y*s.x,k=s.x*u.y-s.y*u.x,det=v.x*u.y-v.y*u.x;
            if(j<0||k<0||j+k>det||det<=0) continue;
            float y=float(j/det),z=float(k/det),x=1-y-z;
            return {a.y*x+b.y*y+c.y*z,a.bank*x+b.bank*y+c.bank*z};
        }
        return {-3.f,-80.f};
    }
    float toPath(vec2 p) const {
        int it=route.cell(p);
        if (it<0)return 40;
        float best=40;
        for(Index i=route.starts[it];i<route.starts[it+1];++i){
            const Track& t=tracks[route.refs[i]];
            vec2 d=t.b-t.a,r=p-t.a;
            float f=glm::clamp(glm::dot(d,r)/std::max(glm::dot(d,d),.00001f),0.f,1.f);
            best=std::min(best,glm::length(r-d*f)-.5f*t.width);
        }
        return best;
    }
    void draw(Model&) const;
};
// One immutable physical terrain shared by the resident WestLake scene.
// It is built by the sole background model builder before the world is published.
std::unique_ptr<Terrain> surface;

struct MaterialSample {
    vec3 rgb;
    Kind kind;
};
MaterialSample soil(const Sample& s,Index zone) {
    float relief=std::sin(s.x*.018f+s.z*.012f)*std::sin(s.z*.027f-s.x*.011f);
    float detail=std::sin(s.x*.34f-s.z*.14f)*std::sin(s.z*.46f+s.x*.21f);
    float value=1.f+.033f*detail+.061f*relief;
    if(zone==3) return {value*glm::mix(vec3(.21f,.25f,.185f),vec3(.395f,.375f,.26f),
                                    glm::smoothstep(-2.f,-.05f,s.y)),Earth};
    if(zone==2) return {vec3(.41f,.416f,.405f)*value,Paving};
    if(zone==1) return {vec3(.544f,.516f,.453f)*value,Paving};
    vec3 turf=glm::mix(vec3(.32f,.406f,.196f),vec3(.17f,.247f,.145f),
                       glm::smoothstep(5.f,60.f,s.y));
    float rim=1.f-glm::smoothstep(.07f,1.2f,s.bank);
    return {value*glm::mix(turf,vec3(.345f,.31f,.22f),rim),Grass};
}

// Smaller, non-landmark public crossings. Heroes, piers and temple stairs
// belong to architecture/. No cut across a water polygon creates a dry road.
void beam(Mesh& mesh, vec3 a,vec3 b,float breadth,float depth,vec3 rgb,Kind kind) {
    vec3 x=glm::normalize(b-a);
    vec3 z=std::abs(x.y)>.999f?vec3(0,0,1):glm::normalize(glm::cross(x,vec3(0,1,0)));
    vec3 y=glm::cross(z,x);
    vec3 sides[3]={(b-a)*.5f,y*(depth*.5f),z*(breadth*.5f)};
    for(int j=0;j<3;++j) for(float sign:{-1.f,1.f}){
        auto n=glm::normalize(sides[j])*sign, center=(a+b)*.5f+sign*sides[j];
        auto u=sides[(j+1)%3],v=sign*sides[(j+2)%3];
        Index start=Index(mesh.vertices.size());
        for(vec2 q:{vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,1)})
            mesh.vertices.push_back({center+u*q.x+v*q.y,n,q,rgb,float(kind),-1});
        for(Index i:{0u,1u,2u,0u,2u,3u})mesh.indices.push_back(start+i);
    }
}
using Node=std::pair<float,float>;
using Network=std::map<Node,std::vector<Index>>;
struct Joint {
    float skew=0, extension=0, setback=0;
    bool post=true, closed=false;
};
void crossing(const Terrain& terrain,Index index,const Network& network,Model& model,Mesh& m) {
    const auto& t=terrain.tracks[index];
    vec2 d=t.b-t.a;float len=glm::length(d);
    if(len<.2f)return;
    auto u=d/len,v=vec2(-u.y,u.x);
    const vec3 stone(.51f,.485f,.449f),old(.32f,.226f,.16f);
    const float y=1.08f,w=t.width*.5f;
    auto along=[&](float s,float z,float h){
        vec2 pt=t.a+s*u+z*v;return vec3(pt.x,h,pt.y);
    };
    // A continuous mitre across adjacent segments prevents floating rails,
    // open outside corners and doubled slabs on the zigzag park walks.
    auto connection=[&](vec2 p,float sign){
        const auto& incident=network.at({p.x,p.y});
        Joint j;
        if(incident.size()==1){
            j.closed=terrain.sample(p).x<-.4f; // terminus of a fishing walk
            j.extension=j.closed?.13f:.53f;
        }else if(incident.size()==2){
            Index other=incident.front()==index?incident.back():incident.front();
            const auto& next=terrain.tracks[other];
            vec2 tangent=(next.a==p?next.b:next.a)-p;
            float run=glm::length(tangent);
            if(run>.1f && std::abs(next.width-t.width)<.02f){
                vec2 z=tangent*(sign/run);
                float limit=.47f*std::min(len,run)/w;
                j.skew=glm::clamp(-glm::dot(v,z)/std::max(.001f,1+glm::dot(u,z)),-limit,limit);
                j.post=index<other;
            }
        }else{
            // At the two junctions an unbroken rail would block the turn.
            j.setback=std::min(w+.16f,len*.43f);
        }
        return j;
    };
    Joint a=connection(t.a,-1),b=connection(t.b,1);
    float x0=-a.extension,x1=len+b.extension;
    vec3 q[]={along(x0+w*a.skew,w,y),along(x1+w*b.skew,w,y),
              along(x1-w*b.skew,-w,y),along(x0-w*a.skew,-w,y)};
    auto panel=[&](vec3 o,vec3 r,vec3 e,vec3 h){
        auto n=glm::normalize(glm::cross(r-o,e-o));
        Index start=Index(m.vertices.size());
        for(auto p:{o,r,e,h})m.vertices.push_back({p,n,{p.x,p.z},stone,float(Paving),-1});
        for(Index i:{0u,1u,2u,0u,2u,3u})m.indices.push_back(start+i);
    };
    const vec3 down(0,-.32f,0);
    panel(q[0],q[1],q[2],q[3]);
    panel(q[3]+down,q[2]+down,q[1]+down,q[0]+down);
    for(int i=0;i<4;++i){
        auto r=q[(i+1)%4];
        panel(r,q[i],q[i]+down,r+down);
    }
    model.decks.push_back({t.a+u*((x0+x1)*.5f),u,{(x1-x0)*.5f+.012f,w},y,0});
    const bool wide=t.width>4;
    auto col=wide?stone:old;
    auto mat=wide?Stone:Timber;
    for(float sign:{-1.f,1.f}){
        float z=sign*(w-.085f);
        float l=z*a.skew+a.setback,r=len+z*b.skew-b.setback;
        auto o=along(l,z,0),e=along(r,z,0);
        model.walls.push_back({{o.x,o.z},{e.x,e.z},.056f,y,y+.84f});
        for(float h:{.37f,.79f})
            beam(m,along(l,z,y+h),along(r,z,y+h),.092f,.11f,col,mat);
        int count=std::max(1,int(std::ceil((r-l)/2.4f)));
        for(int k=0;k<=count;++k){
            if((!a.post && k==0)||(!b.post && k==count))continue;
            float s=l+(r-l)*float(k)/count;
            beam(m,along(s,z,y),along(s,z,y+.91f),.14f,.14f,col,mat);
            float bed=terrain.sample(t.a+u*s+v*z).x;
            if(k%3==0 && bed<y-.31f)
                beam(m,along(s,z,bed-.34f),along(s,z,y-.12f),.24f,.24f,stone*.76f,Stone);
        }
    }
    for(float s:{0.f,len}){
        if(!(s>0?b.closed:a.closed))continue;
        auto o=along(s,-w+.085f,0),e=along(s,w-.085f,0);
        model.walls.push_back({{o.x,o.z},{e.x,e.z},.056f,y,y+.84f});
        for(float h:{.37f,.79f})
            beam(m,o+vec3(0,y+h,0),e+vec3(0,y+h,0),.092f,.11f,col,mat);
    }
}
#include "Skyline.inl"

void Terrain::draw(Model& model) const {
    std::vector<vec3> normals(verts.size(),vec3(0));
    std::map<int,std::vector<Index>> chunks;
    auto block=[](vec2 p) {
        bool coreRegion=std::abs(p.x)<2800&&std::abs(p.y)<2310;
        const float size=coreRegion?475.f:1430.f;
        return (coreRegion?0:32768)+int(std::floor(p.x/size))+128*int(std::floor(p.y/size));
    };
    for(Index i=0;i<faces.size();++i){
        const Face& t=faces[i];
        const auto a=verts[t.v[0]].xyz(),b=verts[t.v[1]].xyz(),c=verts[t.v[2]].xyz();
        auto n=glm::cross(b-a,c-a);
        float mag=glm::length(n);
        n*=1.f/std::max(1.f,mag);
        for(auto v:t.v)normals[v]+=n;
        auto p=(a+b+c)*(1.f/3.f);
        chunks[block({p.x,p.z})].push_back(i);
    }
    for(auto& n:normals) n=glm::length(n)>1.e-9f?glm::normalize(n):vec3(0,1,0);
    // A vertex bordering two materials has one shared position and normal
    // but separate shading attributes. Reuse it within each physical batch.
    // Use the centre-line station and signed offset of each causeway
    // for the courses of paving. The two ends of an interrupted reach
    // are separated by a bridge, with its own masonry coordinates.
    struct Course {vec2 start,u;float length,station;};
    std::array<std::vector<Course>,3> walks;
    for(auto& road:tracks)if(road.route==1||road.route==2){
        auto& run=walks[road.route-1];
        auto d=road.b-road.a;float span=glm::length(d);
        if(span<.001f)continue;
        float s=run.empty()?0:run.back().station+run.back().length;
        run.push_back({road.a,d/span,span,s});
    }
    vec2 grove(575.94f,379.38f),lane=vec2(540.06f,337.52f)-grove;
    walks[2].push_back({grove,glm::normalize(lane),glm::length(lane),0});
    auto along=[&](vec2 p,unsigned id){
        float best=1.e12f;vec2 coord(0);
        for(auto& road:walks[id]){
            vec2 offset=p-road.start;
            float distance=glm::dot(offset,road.u);
            vec2 gap=offset-road.u*glm::clamp(distance,0.f,road.length);
            float score=glm::dot(gap,gap);
            if(score<best){
                best=score;
                coord={glm::dot(offset,vec2(-road.u.y,road.u.x)),distance+road.station};
            }
        }
        return glm::vec3(coord,std::sqrt(best));
    };
    std::vector<Index> cache(verts.size()*7,0);
    std::vector<Index> used;
    for(const auto& c:chunks){
        Mesh mesh;
        mesh.vertices.reserve(c.second.size()*3/4+64);
        mesh.indices.reserve(c.second.size()*3);
        for(Index ti:c.second){
            const auto& t=faces[ti];
            auto row=t.zone;
            if(row==1||row==2){
                auto mid=(verts[t.v[0]].xz()+verts[t.v[1]].xz()+verts[t.v[2]].xz())/3.f;
                if(row==2){
                    auto a=along(mid,0),b=along(mid,1);
                    if(std::min(a.z,b.z)<6.f)row=a.z<b.z?4:5;
                }else if(along(mid,2).z<3.1f)row=6;
            }
            for(Index v:t.v){
                Index key=7*v+row;
                if(!cache[key]){
                    auto mat=soil(verts[v],t.zone);
                    if(!t.zone && normals[v].y<.62f) {
                        mat.kind=Cliff;mat.rgb=vec3(.296f,.29f,.219f);
                    }
                    auto uv=verts[v].xz();
                    if(row>=4)uv=vec2(along(uv,row-4));
                    mesh.vertices.push_back({verts[v].xyz(),normals[v],uv,mat.rgb,
                                             float(mat.kind),row>=4?-27.f-float(row):float(t.zone)});
                    cache[key]=Index(mesh.vertices.size());
                    used.push_back(key);
                }
                mesh.indices.push_back(cache[key]-1);
            }
        }
        for(auto k:used)cache[k]=0;
        used.clear();
        model.add(std::move(mesh));
    }
    Network network;
    for(Index i:crossings)for(vec2 p:{tracks[i].a,tracks[i].b})
        network[{p.x,p.y}].push_back(i);
    std::map<int,Mesh> bridges;
    for(Index i:crossings) {
        crossing(*this,i,network,model,bridges[block(tracks[i].a)]);
    }
    for(auto& c:bridges)model.add(std::move(c.second));
    skyline(*this,model);
}
} // namespace

float ground(vec2 p) { return surface?surface->sample(p).x:-3.f; }
float bankDistance(vec2 p) { return surface?surface->sample(p).y:-80.f; }
float pathDistance(vec2 p) { return surface?surface->toPath(p):40.f; }
const std::vector<Track>& paths(){
    if(!surface) throw std::logic_error("Build geography before enumerating paths");
    return surface->tracks;
}
void geography(Model& model,const std::filesystem::path& assetDir){
    model.studioRoot=assetDir/"studio";
    auto next=std::make_unique<Terrain>(assetDir/"WestLake.bin");
    next->draw(model);
    surface=std::move(next);
}
}
