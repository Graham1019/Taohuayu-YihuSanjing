#include "Model.hpp"
#include "geo/Geo.hpp"
#include "Beishan.hpp"
#include "JuniperTrail.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <utility>

// The same survey frame drives geometry, shadows, navigation and camera positions.
// Horizontal axes are east and south. The lake surface is at y = 0 m.
namespace wl {
namespace {
constexpr float pi=3.14159265358979323846f, tau=2*pi;
constexpr vec3 up{0,1,0};
constexpr vec2 east{1,0}, south{0,1};
vec2 turn(vec2 p){ return {-p.y,p.x}; }
vec2 unit(float a){ return {cosf(a),sinf(a)}; }
vec2 xz(vec3 p){ return {p.x,p.z}; }
vec3 at(vec2 p,float y=0){ return {p.x,y,p.y}; }
float sq(float x){return x*x;}
float noise(int i){
    auto n=std::uint32_t(i);
    n ^= n >> 16; n *= 0x7feb352du;
    n ^= n >> 15; n *= 0x846ca68bu;
    n ^= n >> 16; return float(n&65535)/65535;
}
vec3 rgb(unsigned v){
    return vec3((v>>16)&255u,(v>>8)&255u,v&255u)*(1.f/255);
}
struct Paint {
    vec3 c;
    float k,t;
    Paint(unsigned v,Kind kind=Stone,float part=-1):c(rgb(v)),k(kind),t(part){}
    Paint shade(float a)const{ auto out=*this; out.c*=a; return out; }
};
const Paint dark(0x332520,Timber), cedar(0x6d4027,Timber), oak(0x865537,Timber),
    pine(0x413429,Timber), beams(0x573027,Lacquer), rouge(0x8a3124,Lacquer),
    cinnabar(0xaa412b,Lacquer), scarlet(0xa23423,Lacquer), teak(0x74432a,Lacquer),
    ivory(0xe4decb,Wall), ocher(0xd9943f,Wall), tile(0x42474b,Tile),
    ridge(0x666562,Tile), burnt(0x302f2f,Tile), ash(0x8f8d83,Stone),
    marble(0xc2bdac,Stone), granite(0xa7a596,Stone), shadow(0x464843,Stone),
    joint(0x545752,Stone), slate(0x8e8e85,Paving), moss(0x515643,Moss),
    gold(0xb6893f,Gold), brass(0xa57b46,Bronze), bronze(0x695436,Bronze),
    patina(0x44665d,Bronze), silk(0xc84d28,Lantern), lamp(0xf7c27b,Lantern),
    paper(0xaf9981,Window), glass(0x55483b,Window), ink(0x1d1b18,Lacquer);

struct Frame {
    vec2 p,u,v;
    explicit Frame(vec2 center,vec2 x=east):p(center),u(glm::normalize(x)),v(turn(u)){}
    vec2 operator()(float a,float b)const{ return p+u*a+v*b; }
    vec3 operator()(float a,float y,float b)const{ return at((*this)(a,b),y); }
    Frame move(float a,float b)const{ return Frame((*this)(a,b),u); }
    Frame rotate(float r)const{ return Frame(p,cosf(r)*u+sinf(r)*v); }
    Frame face(float a,float b,float side=1)const{ return Frame((*this)(a,b),u*side); }
};
struct Site {
    Model& world;
    Mesh s,m,d,f; // silhouette, medium joinery, close geometry and fine ornament
    explicit Site(Model& w):world(w){}
    void finish(float far=1800,float mid=300,float close=92,float fine=32,const char* label=nullptr){
        // Four nested sets. Never use the radius of the entire building
        // as the error of a single joint, mullion or tile.
        world.add(std::move(s),0,far,true,0,label);
        world.add(std::move(m),0,mid,true,.151f,label);
        world.add(std::move(d),0,close,true,.062f,label);
        world.add(std::move(f),0,fine,false,.024f,label);
    }
    void floor(Frame a,float w,float z,float y,float slope=0){
        world.decks.push_back({a.p,a.u,{w*.5f,z*.5f},y,slope});
    }
    void wall(vec2 a,vec2 b,float radius,float low,float high){
        world.walls.push_back({a,b,radius,low,high});
    }
    void solid(Frame a,float w,float depth,float low,float high){
        for(float k:{-1.f,1.f}){
            wall(a(-w*.5f,k*depth*.5f),a(w*.5f,k*depth*.5f),.08f,low,high);
            wall(a(k*w*.5f,-depth*.5f),a(k*w*.5f,depth*.5f),.08f,low,high);
        }
    }
    void roof(Frame a,float w,float depth,float y){
        world.roofs.push_back({a.p,a.u,{w*.5f,depth*.5f},y});
    }
};
void view(Model& model,const char* id,vec3 eye,vec3 aim,float fov=43){
    model.views.push_back({id,eye,aim,fov});
}
void tri(Mesh& mesh,vec3 a,vec3 b,vec3 c,Paint mat){
    // A hip end can collapse to one point. A fused cross product may
    // round away from zero even for identical operands on arm64.
    if(a==b||b==c||a==c)return;
    auto n=glm::cross(b-a,c-a);
    if(glm::dot(n,n)<1.e-16f)return;
    n=glm::normalize(n);
    auto i=std::uint32_t(mesh.vertices.size());
    auto add=[&](vec3 p,vec2 st){mesh.vertices.push_back({p,n,st,mat.c,mat.k,mat.t});};
    add(a,{0,0});add(b,{1,0});add(c,{.5f,1});
    mesh.indices.insert(mesh.indices.end(),{i,i+1,i+2});
}
void face(Mesh& mesh,vec3 a,vec3 b,vec3 c,vec3 d,Paint mat,float ao0=1,float ao1=1){
    // At a circular opening cut by a sill, one of the trapezoid ends can collapse.
    if(a==b||b==c||a==c||c==d||a==d){
        tri(mesh,a,b,c,mat);
        tri(mesh,a,c,d,mat);
        return;
    }
    auto n=glm::cross(c-a,d-b);
    if(glm::dot(n,n)<1.e-16f)return;
    n=glm::normalize(n);
    auto i=std::uint32_t(mesh.vertices.size());
    auto add=[&](vec3 p,vec2 st,float ao){mesh.vertices.push_back({p,n,st,mat.c*ao,mat.k,mat.t});};
    add(a,{0,0},ao0);add(b,{1,0},ao0);add(c,{1,1},ao1);add(d,{0,1},ao1);
    mesh.indices.insert(mesh.indices.end(),{i,i+1,i+2,i,i+2,i+3});
}
// A parallelepiped from three half-axes. Signs can be interchanged for flipped façades.
void block(Mesh& mesh,vec3 p,vec3 x,vec3 y,vec3 z,Paint mat,int mask=63){
    auto a=p-x-y-z,b=p+x-y-z,c=p+x+y-z,d=p-x+y-z;
    auto e=p-x-y+z,f=p+x-y+z,g=p+x+y+z,h=p-x+y+z;
    if(mask&1)face(mesh,e,f,g,h,mat,.91f,1);
    if(mask&2)face(mesh,b,a,d,c,mat,.91f,1);
    if(mask&4)face(mesh,a,e,h,d,mat,.91f,1);
    if(mask&8)face(mesh,f,b,c,g,mat,.91f,1);
    if(mask&16)face(mesh,h,g,c,d,mat);
    if(mask&32)face(mesh,a,b,f,e,mat.shade(.83f));
}
void box(Mesh& mesh,Frame a,float y,float w,float ht,float depth,Paint mat,int mask=63){
    block(mesh,at(a.p,y),at(a.u)*(.5f*w),up*(.5f*ht),at(a.v)*(.5f*depth),mat,mask);
}
void plank(Mesh& mesh,vec3 p,vec3 q,float width,float ht,Paint mat,int mask=63){
    auto dir=q-p;
    auto n=xz(dir);
    if(glm::dot(n,n)<1.e-8f)return;
    block(mesh,(p+q)*.5f,dir*.5f,up*(ht*.5f),at(turn(glm::normalize(n)))*(.5f*width),mat,mask);
}
// Orthonormal section, including skew struts and stair stringers.
void beam(Mesh& mesh,vec3 p,vec3 q,float width,float ht,Paint mat,int mask=63){
    auto dir=q-p;
    if(glm::dot(dir,dir)<1.e-9f)return;
    auto n=glm::cross(dir,up);
    if(glm::dot(n,n)<1.e-8f)n=vec3(0,0,1);
    n=glm::normalize(n);
    auto y=glm::normalize(glm::cross(n,dir));
    block(mesh,(p+q)*.5f,dir*.5f,y*(ht*.5f),n*(width*.5f),mat,mask);
}
// Each profile segment has its own normals across the section. Only the azimuth is smoothed.
void tube(Mesh& mesh,vec3 a,vec3 b,float r0,float r1,int count,Paint mat,int caps=0,
          float angle=0,bool smooth=true){
    auto v=b-a;
    float len=glm::length(v);
    if(len<.0001f)return;
    v/=len;
    vec3 u=std::abs(v.x)<.9f?vec3(1,0,0):vec3(0,0,1);
    vec3 z=glm::normalize(glm::cross(u,v));
    u=glm::cross(v,z);
    const auto base=std::uint32_t(mesh.vertices.size());
    vec3 prev{};
    for(int i=0;i<=count;i++){
        float t=float(i)/count,theta=angle+t*tau;
        auto rad=u*cosf(theta)+z*sinf(theta);
        auto p=a+rad*r0,q=b+rad*r1;
        if(smooth){
            auto n=glm::normalize(rad*len+v*(r0-r1));
            mesh.vertices.push_back({p,n,{t,0},mat.c*.96f,mat.k,mat.t});
            mesh.vertices.push_back({q,n,{t,1},mat.c,mat.k,mat.t});
            if(i){
                unsigned l=base+unsigned(i-1)*2;
                mesh.indices.insert(mesh.indices.end(),{l,l+1,l+3,l,l+3,l+2});
            }
        } else if(i) face(mesh,a+prev*r0,b+prev*r1,q,p,mat);
        prev=rad;
    }
    if(caps){
        for(int i=0;i<count;i++){
            auto h=[&](float t){return u*cosf(t)+z*sinf(t);};
            auto x=h(angle+float(i)*tau/count),y=h(angle+float(i+1)*tau/count);
            if(caps&1)tri(mesh,a,a+x*r0,a+y*r0,mat.shade(.83f));
            if(caps&2)tri(mesh,b,b+y*r1,b+x*r1,mat);
        }
    }
}
void drum(Mesh& m,vec2 p,float a,float b,float r0,float r1,int n,Paint mat,int caps=0,
          float angle=0,bool smooth=true){
    tube(m,at(p,a),at(p,b),r0,r1,n,mat,caps,angle,smooth);
}
void lathe(Mesh& m,vec2 p,float y,float s,int n,Paint mat,std::initializer_list<vec2> yr,
           int caps=2,float angle=0,bool smooth=true){
    auto i=yr.begin();
    for(auto j=i+1;j!=yr.end();i=j,++j){
        drum(m,p,y+i->x*s,y+j->x*s,i->y*s,j->y*s,n,mat,
             (caps&1 && i==yr.begin()?1:0)|(caps&2 && j+1==yr.end()?2:0),angle,smooth);
    }
}
void ledge(Site& h,Frame a,float y,float w,float depth,Paint mat,float thick=.28f,
           bool walk=true,bool far=true){
    box(far?h.s:h.m,a,y-thick*.5f,w,thick,depth,mat);
    if(walk)h.floor(a,w,depth,y);
}
void stairs(Site& h,vec2 from,vec2 to,float low,float high,float width,Paint mat=granite,
            bool cheek=true){
    float run=glm::distance(from,to),rise=high-low;
    if(run<.15f)return;
    Frame a((from+to)*.5f,to-from);
    int n=std::max(1,int(std::ceil(fabsf(rise)/.153f)));
    h.floor(a,run,width,(low+high)*.5f,rise/run);
    float t=run/n,r=rise/n;
    for(int i=0;i<n;i++){
        float top=low+(i+1)*r;
        box(h.m,a.move((i+.5f)*t-run*.5f,0),top-.5f*(fabsf(r)+.18f),t+.01f,
            fabsf(r)+.18f,width,mat.shade(.96f+.07f*noise(i)),31);
        box(h.d,a.move(i*t-run*.5f+.035f,0),top-.032f,.12f,.062f,width+.005f,mat.shade(1.09f),31);
    }
    if(cheek)for(float k:{-1.f,1.f}){
        float z=k*(width*.5f+.11f);
        plank(h.m,a(-run*.5f,low,z),a(run*.5f,high,z),.24f,.33f,mat);
    }
}

#include "ArchitectureViews.inl"
#include "Causeways.inl"
#include "Timberwork.inl"
#include "Gardens.inl"
#include "Towers.inl"
#include "Temple.inl"
#include "Islands.inl"
#include "ChangVilla.inl"
#include "Peaks.inl"
} // namespace

void architecture(Model& model){
    cameras(model);
    causeways(model);
    gardens(model);
    towers(model);
    monastery(model);
    islands(model);
    summits::build(model);
}
void assembleStageEquipment(Model& model){
    mountHeads(model);
}
void villaArchitecture(Model& model){
    changVilla(model);
}
} // namespace wl
