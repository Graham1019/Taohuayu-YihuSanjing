// Deterministic peach tree synthesis. All geometry is generated once per prototype.
#include "Grove.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace grove {
namespace {
using V = glm::vec3;
using Q = glm::quat;
using Index = std::uint32_t;
constexpr float pi = 3.14159265358979323846f;
constexpr float turn = 2.f * pi;
constexpr float golden = 2.39996323f;
constexpr V up{0.f, 1.f, 0.f};
constexpr V axisX{1.f, 0.f, 0.f};
V dir(float a) { return {std::cos(a), 0, std::sin(a)}; }
V unit(V v, V fallback=up) {
    float d=glm::dot(v,v);
    return d<1.e-16f ? fallback : v*(1.f/std::sqrt(d));
}
V normalTo(V v) {
    return unit(glm::cross(std::abs(v.y)>.85f ? axisX:up, v));
}
Q basis(V x,V y) {
    V z=unit(glm::cross(x,y));
    return glm::normalize(glm::quat_cast(glm::mat3(x,unit(glm::cross(z,x)),z)));
}
struct Rand {
    std::uint32_t x;
    explicit Rand(std::uint32_t seed):x(seed^0x68bc21ebu) {
        if(!x) x=1;
        for(int i=0;i<5;++i) next();
    }
    std::uint32_t next() {
        x^=x<<13; x^=x>>17; x^=x<<5; return x;
    }
    float operator()(float lo=0,float hi=1) {
        return lo+(hi-lo)*float(next()>>8)*(1.f/16777216.f);
    }
    int count(int lo,int hi) { return lo+int(next()%std::uint32_t(hi-lo+1)); }
};
void tri(Mesh& m,Index a,Index b,Index c) {
    m.indices.push_back(a); m.indices.push_back(b); m.indices.push_back(c);
}
void quad(Mesh& m,Index a,Index b,Index c,Index d) {
    tri(m,a,b,c); tri(m,c,d,a);
}
V pink(float u, float v) {
    V base=glm::mix(V(.81f,.19f,.31f),V(.995f,.705f,.765f),glm::smoothstep(0.f,.50f,u));
    V tint=glm::mix(base,V(1,.879f,.893f),glm::smoothstep(.28f,1.f,u));
    return tint*(1.f-.031f*v*v);
}

// A shared parameter grid. Position functions use u along the organ and v
// across [-1,1]. Symmetric differences preserve curvature at low LODs.
template<typename Shape,typename Color>
void blade(Mesh& m, int countU,int countV,Material kind,int part,Shape shape,Color color) {
    const Index base=Index(m.vertices.size());
    for(int i=0;i<=countU;++i) {
        float u=float(i)/countU;
        // Concentrate samples along the round outer edge, not the narrow base.
        if(kind==Petal && countU>4) u=1.f-(1.f-u)*(1.f-u);
        for(int j=0;j<=countV;++j) {
            float v=2.f*j/countV-1.f;
            V du=shape(std::min(u+.001f,1.f),v)-shape(std::max(u-.001f,0.f),v);
            V dv=shape(u,v+.001f)-shape(u,v-.001f);
            // Avoid dependence on the area of a tiny filament or blade.
            V n=unit(glm::cross(unit(dv),unit(du)));
            m.vertices.push_back({shape(u,v),n,{u,.5f+.5f*v},color(u,v),float(kind),float(part)});
            if(i<countU && j<countV) {
                Index k=base+i*(countV+1)+j;
                quad(m,k,k+1,k+countV+2,k+countV+1);
            }
        }
    }
}

void petal(Mesh& m,int lod,int part) {
    // Every petal is stored along +X. The shader folds and rotates about
    // the flower centre, and the particle system uses the same local axes.
    float shift=std::sin(1.2f+part*2.17f);
    float length=.052f+.00055f*shift;
    float width=.0219f+.00036f*std::cos(part*2.85f);
    if(lod==2) {
        Index k=Index(m.vertices.size());
        auto add=[&](V p,float u,float v) {
            m.vertices.push_back({p,up,{u,v},pink(.16f+.84f*u,2*v-1),Petal,float(part)});
        };
        add({0,0,0},0,.5f);
        add({length*.59f,.003f,-width*1.15f},.60f,0);
        add({length,.006f,0},1,.50f);
        add({length*.62f,.004f,width*1.15f},.62f,1);
        quad(m,k,k+3,k+2,k+1);
        return;
    }
    auto shape=[=](float u,float v) {
        float spread=std::pow(std::sin(pi*std::pow(.047f+.909f*u,1.28f)),.60f);
        spread*=.60f+.40f*glm::smoothstep(.025f,.415f,u);
        float rim=glm::smoothstep(.62f,1.f,u);
        float crease=std::exp(-v*v*28.f);
        float x=.0017f+(length-.0017f)*u+rim*(.0013f*(1.f-.17f*v*v)-.0018f*crease);
        float y=.0069f*u*u-.0022f*std::sin(pi*u)+.0032f*v*v*spread
               +rim*(.0014f*std::sin(4.8f*v+.25f*part)+.0005f*v*shift);
        float z=width*v*spread*(1.f+.021f*v*shift)+.00059f*shift*u*u;
        return V(x,y,z);
    };
    blade(m,lod==0?12:3,lod==0?8:2,Petal,part,shape,pink);
}

// An ellipsoid built from an octahedron, with smooth vertex normals.
void orb(Mesh& m,V center,V size,V color,Material kind) {
    static const V poles[6]={{1,0,0},{0,0,-1},{-1,0,0},{0,0,1},{0,1,0},{0,-1,0}};
    Index k=Index(m.vertices.size());
    for(V d:poles) m.vertices.push_back({center+size*d,unit(d/size),{.5f,.5f},color,float(kind),-1});
    for(Index j=0;j<4;++j) {
        tri(m,k+4,k+j,k+(j+1)%4);
        tri(m,k+5,k+(j+1)%4,k+j);
    }
}
// Two staggered pentagonal rings round each anther without bringing the
// cost of a UV sphere to every flower.
void anther(Mesh& m,V p,V tint,Q q) {
    Index k=Index(m.vertices.size());
    V size(.00176f,.00124f,.00113f);
    auto add=[&](V n) {
        V c=tint*(.89f+.11f*n.y);
        m.vertices.push_back({p+q*(size*n),q*unit(n/size),{.5f,.5f},c,Pollen,-1});
    };
    add(axisX); add(-axisX);
    for(int row=0;row<2;++row) for(int j=0;j<5;++j) {
        float a=(j+.5f*row)*turn/5;
        add(V((1-2*row)*.4472136f,.8944272f*std::cos(a),.8944272f*std::sin(a)));
    }
    for(Index j=0;j<5;++j) {
        Index a=k+2+j, b=k+2+(j+1)%5;
        tri(m,k,a,b); tri(m,k+1,b+5,a+5);
        quad(m,b,a,a+5,b+5);
    }
}
void stamens(Mesh& m) {
    for(int i=0;i<23;++i) {
        float a=i*golden;
        V radial=dir(a);
        float r=i==0 ? 0.f : .015f*std::sqrt(float(i)/22);
        float h=i==0 ? .024f : .023f-.44f*r+.0026f*std::cos(i*4.92f);
        float width=i==0?.00072f:.00037f;
        V head=radial*r+up*h;
        V tint=i==0?V(.88f,.93f,.52f):V(1.f,.958f,.818f);
        Index base=Index(m.vertices.size());
        for(int k=0;k<=3;++k) {
            float t=float(k)/3;
            V center=up*(h*t)+radial*(r*(.39f+.61f*t*t));
            V col=glm::mix(V(.943f,.467f,.456f),tint,t);
            for(int j=0;j<3;++j) {
                V n=dir(a+j*(turn/3));
                m.vertices.push_back({center+width*n,n,{t,.5f},col,Filament,-1});
                if(k<3) {
                    Index p=base+k*3+j,q=base+k*3+(j+1)%3;
                    quad(m,p,p+3,q+3,q);
                }
            }
        }
        V pollen=i==0 ? V(.851f,.914f,.548f) : V(1.f,.74f+.12f*std::sin(a),.21f);
        V axis=unit(glm::cross(up,radial)+up*(.6f*std::sin(a)));
        Q q=basis(axis,unit(up+.68f*radial))*glm::angleAxis(.59f,axisX);
        anther(m,head,pollen,q);
    }
}
void calyx(Mesh& m) {
    for(int i=0;i<5;++i) {
        V a=dir((i+.47f)*turn/5),b=glm::cross(a,up);
        auto shape=[=](float u,float v) {
            float w=.0065f*std::sin(pi*(.17f+.81f*u));
            float h=-.0105f+.0075f*std::sin(2.21f*u)+.0013f*v*v;
            return a*(.002f+.012f*u)+b*w*v+up*h;
        };
        blade(m,5,2,Sepal,-1,shape,[](float u,float) {
            return glm::mix(V(.35f,.285f,.072f),V(.62f,.27f,.217f),u);
        });
    }
    // A rounded receptacle connects the converging sepals to the pedicel
    // and closes the centre between the filament bases.
    constexpr Index sides=11;
    Index base=Index(m.vertices.size());
    for(Index i=0;i<4;++i) {
        float u=float(i)/3;
        float theta=-1.30f+u*2.32f;
        float r=.00935f*std::cos(theta);
        V color=glm::mix(V(.46f,.24f,.14f),V(.76f,.25f,.33f),u);
        for(Index j=0;j<sides;++j) {
            V side=dir(j*turn/sides);
            V p=side*r+up*(-.0045f+.0075f*std::sin(theta));
            V normal=unit(side*std::cos(theta)+up*(1.25f*std::sin(theta)));
            m.vertices.push_back({p,normal,{u,float(j)/sides},color,Sepal,-1});
            if(i<3) {
                Index k=base+i*sides+j,l=base+i*sides+(j+1)%sides;
                quad(m,k,k+sides,l+sides,l);
            }
        }
    }
    Index top=Index(m.vertices.size());
    m.vertices.push_back({up*.002f,up,{1,.5f},V(.91f,.44f,.35f),Sepal,-1});
    m.vertices.push_back({up*-.012f,-up,{0,.5f},V(.46f,.24f,.14f),Sepal,-1});
    for(Index j=0;j<sides;++j) {
        Index a=base+j,b=base+(j+1)%sides;
        tri(m,top,b+3*sides,a+3*sides);
        tri(m,top+1,a,b);
    }
}

struct Budget { int rows,sides; };
using Detail = std::array<Budget,3>;
constexpr Detail trunkDetail{{{33,24},{17,13},{9,8}}};
constexpr Detail leaderDetail{{{23,12},{15,8},{6,5}}};
constexpr Detail lateralDetail{{{10,7},{6,5},{3,3}}};
constexpr Detail fruiting{{{6,5},{4,3},{2,3}}};

// The biological anchor belongs to the continuous axis. At each LOD use
// the corresponding chord on the actual parent mesh for the first ring.
struct Junction {
    V position{};
    std::array<V,3> inset{};
    V axis{};
    float radius=0;
};
struct Path {
    std::vector<V> p;
    Junction root{};
    V knot(int i,int lod) const {
        return (i==0 && lod>=0) ? p[0]+root.inset[lod] : p[i];
    }
    // Uniform Catmull-Rom through authored knots. Clamp the two end tangents
    // to the first and last chord to avoid overshoot at the root or tip.
    V point(float t,int lod=-1) const {
        const int last=int(p.size())-1;
        t=glm::clamp(t,0.f,1.f)*last;
        int i=std::min(int(t),last-1);
        float f=t-i;
        V a=knot(i,lod), b=p[i+1],m=i==0 ? b-a : .5f*(b-knot(i-1,lod));
        V n=i+1==last ? b-a : .5f*(p[i+2]-a);
        return a+f*(m+f*(3.f*(b-a)-2.f*m-n+f*(2.f*(a-b)+m+n)));
    }
    V tangent(float t, float reach=.001f,int lod=-1) const {
        return unit(point(t+reach,lod)-point(t-reach,lod));
    }
    V onMesh(float t,int rows,int lod) const {
        int i=std::min(int(t*rows),rows-1);
        return glm::mix(point(float(i)/rows,lod),point(float(i+1)/rows,lod),t*rows-i);
    }
    Junction junction(float t,const Detail& detail,float radius=0) const {
        Junction j{point(t)};
        j.axis=tangent(t,.055f);
        j.radius=radius;
        for(int i=0;i<3;++i) j.inset[i]=onMesh(t,detail[i].rows,i)-j.position;
        return j;
    }
};
struct Section {
    float radius, tip, flute, phase, flare;
    V tint;
    Material kind;
    bool collar;
    float size(float t) const {
        float r=tip+(radius-tip)*std::pow(1.f-t,.81f)*(1.f+flare*std::exp(-18.f*t));
        // Tuck the base ring into the supporting branch, while retaining
        // the thicker collar just above it. The exposed trunk flares instead.
        if(collar) r*=1.f-.73f*std::exp(-1200.f*t*t);
        return r;
    }
};
void sweep(Mesh& m,const Path& path,Budget b,const Section& wood,int lod) {
    const Index base=Index(m.vertices.size());
    const int lastRow=b.rows, n=b.sides;
    const int stride=n+(wood.kind==Bark?1:0);
    // A branch cannot bend faster than the radius of its own cross-section.
    // Average the tangent over approximately one radius on either side.
    float reach=glm::clamp(wood.radius/std::max(.05f,glm::distance(path.p.front(),path.p.back())),.015f,.21f);
    V axis=path.tangent(0,reach,lod),a=normalTo(axis);
    V previous=path.point(0,lod);
    float length=0;
    for(int i=0;i<=lastRow;++i) {
        float t=float(i)/lastRow;
        V p=path.point(t,lod);
        length+=glm::distance(p,previous);
        previous=p;
        axis=path.tangent(t,reach,lod);
        // Project the previous ring axis into the new normal plane.
        V side=unit(glm::cross(axis,a),normalTo(axis));
        a=unit(glm::cross(side,axis));
        float radius=wood.size(t);
        float rough=wood.flute*(.75f+.25f*std::cos(turn*t*2.f));
        float slope=(wood.size(std::max(0.f,t-.01f))-wood.size(std::min(1.f,t+.01f))) /
                    std::max(.0001f,glm::distance(path.point(t-.01f,lod),path.point(t+.01f,lod)));
        for(int j=0;j<stride;++j) {
            float phi=turn*(j%n)/n;
            float phase=phi*5.f+wood.phase+t*1.7f;
            float flute=rough*(std::sin(phase)+.58f*std::sin(3.f*phi-wood.phase+t*4.1f));
            float grad=rough*(5.f*std::cos(phase)+1.74f*std::cos(3.f*phi-wood.phase+t*4.1f));
            V radial=std::cos(phi)*a+std::sin(phi)*side;
            V normal=unit(radial-grad*glm::cross(axis,radial)+slope*axis);
            V surface=p+radius*(1.f+flute)*radial;
            if(path.root.radius>0 && t<.24f) {
                // Smooth the transition at the collar using the local axis
                // of the parent. This does not require re-meshing a union.
                V d=surface-path.knot(0,lod);
                V tangent=path.root.axis;
                V offset=d-glm::dot(tangent,d)*tangent;
                float distance=std::abs(glm::length(offset)-path.root.radius);
                V inherited=unit(offset,normal);
                float alignment=glm::smoothstep(-.31f,.20f,glm::dot(normal,inherited));
                float blend=alignment*(1.f-glm::smoothstep(.06f,.24f,t))*
                            (1.f-glm::smoothstep(.0f,.78f*path.root.radius,distance));
                normal=unit(glm::mix(normal,inherited,.72f*blend));
            }
            V tint=wood.tint*(1.f+.43f*flute+.063f*std::sin(phi*3.f+t*4.f+wood.phase));
            m.vertices.push_back({surface,normal,{length,float(j)/n},tint,float(wood.kind),-1});
            if(i<lastRow && j<n) {
                Index k=base+i*stride+j,l=base+i*stride+(j+1)%stride;
                quad(m,k,l,l+stride,k+stride);
            }
        }
    }
    if(wood.tip>=.004f) {
        Index k=Index(m.vertices.size());
        m.vertices.push_back({previous,axis,{length,.5f},wood.tint*1.17f,float(wood.kind),-1});
        for(int j=0;j<n;++j) tri(m,k,base+lastRow*stride+j,base+lastRow*stride+(j+1)%stride);
    }
}

// A petiole or pedicel actually spans the node and the receptacle. At very
// small angular widths the far LOD reduces a small tube to a two-sided vane.
struct Node {
    const Path& shoot;
    float t;
    V center;
};
void connector(TreeModel& tree,const Node& node,V b,float width,V color) {
    for(int level=0;level<3;++level) {
        // Keep the far end fixed at its actual blossom/leaf; only the point
        // on the simplified branch adapts to that LOD's centreline chords.
        V a=node.shoot.onMesh(node.t,fruiting[level].rows,level);
        V axis=unit(b-a), u=normalTo(axis),v=glm::cross(axis,u);
        Mesh& m=tree.wood[level];
        Index k=Index(m.vertices.size());
        int n=level==0?4:(level==1?3:2);
        for(int j=0;j<n;++j) {
            V radial=std::cos(turn*j/n)*u+std::sin(turn*j/n)*v;
            V normal=level==2?v:radial;
            m.vertices.push_back({a+width*radial,normal,{0,0},color,Stem,-1});
            m.vertices.push_back({b+width*.78f*radial,normal,{1,1},color*1.11f,Stem,-1});
            if(j+1<n || level!=2) {
                Index left=k+2*j,right=k+2*((j+1)%n);
                quad(m,left,right,right+1,left+1);
            }
        }
    }
}

// Structural guides, in metres. Each arm gives a fork parameter on the
// trunk, azimuth relative to the prevailing lean, horizontal reach, rise,
// arch height and hanging tendency. The side branches are grown from these
// guides, not copied or transformed from a common skeleton.
struct Arm {
    float fork, azimuth, reach, rise, arch, hang;
};
struct Habit {
    float height, lean, bow, girth;
    Arm arms[6];
};
constexpr Habit habits[]={
    // Old tree leaning over the path, with a low counterpoised bough.
    {1.39f,.92f,.16f,.245f,{
        {1,-22,1.47f,.64f,.41f,1}, {.59f,159,1.78f,1.18f,.20f,.45f},
        {.73f,-136,1.25f,1.94f,-.21f,0}, {.87f,63,1.06f,1.52f,-.11f,.12f},
        {.85f,-86,1.24f,.52f,.31f,.78f}}},
    // A low spreading crown with long, nearly level arms.
    {1.02f,.24f,-.22f,.198f,{
        {1,15,1.43f,1.14f,.06f,.14f}, {.58f,137,1.89f,.91f,.37f,.52f},
        {.75f,-131,1.41f,1.06f,.26f,.25f}, {.94f,83,1.92f,.93f,.34f,.35f},
        {.85f,-53,1.83f,.81f,.27f,.42f}, {.91f,-176,.95f,1.27f,.08f,.02f}}},
    // A tall leader winding back above one compact fan of younger shoots.
    {1.72f,.22f,.34f,.166f,{
        {1,100,.55f,1.84f,-.24f,.01f}, {.53f,44,1.05f,1.04f,.1f,.31f},
        {.68f,-61,1.04f,1.73f,-.08f,.15f}, {.84f,179,1.11f,1.28f,.04f,.15f}}},
    // Low fork, strongly asymmetric twin stems.
    {1.50f,.78f,-.27f,.215f,{
        {1,-12,.98f,1.59f,-.24f,.06f}, {.45f,186,1.51f,2.02f,-.07f,.12f},
        {.57f,125,1.77f,1.02f,.35f,.66f}, {.78f,-108,1.16f,.79f,.12f,.36f},
        {.92f,56,1.22f,.47f,.23f,.63f}}},
    // High umbrella. Cascading tips hang from the outer limbs.
    {1.92f,.48f,.24f,.208f,{
        {1,31,1.26f,.57f,.41f,.93f}, {.67f,93,1.52f,.94f,.29f,.83f},
        {.73f,-136,1.82f,.63f,.35f,.94f}, {.85f,-45,1.67f,.55f,.33f,.96f},
        {.91f,164,1.45f,1.05f,.26f,.43f}}},
    // Airy open vase with gaps between the principal scaffolds.
    {1.14f,.20f,-.14f,.181f,{
        {1,71,1.07f,1.62f,-.07f,.06f}, {.53f,-36,1.48f,1.45f,-.24f,.01f},
        {.64f,182,1.48f,1.38f,-.12f,.03f}, {.89f,-116,1.53f,1.67f,-.09f,.09f}}}
};

struct Nursery {
    TreeModel tree;
    Rand rng;
    const Habit& habit;
    float spread,stature,heading;
    V bark;
    struct Spur { Junction root; float angle, hang, delay; };
    std::vector<Spur> spurs;
    explicit Nursery(std::uint32_t seed):rng(seed),habit(habits[seed%6u]) {
        spread=rng(.94f,1.05f);
        stature=rng(.97f,1.06f);
        heading=seed%6u==0 ? pi+.63f : rng(0,turn);
        bark=V(.351f,.244f,.188f)*rng(.83f,1.09f);
        tree.flowers.reserve(1600); tree.leaves.reserve(720);
    }
    Section branch(const Path& path,float radius,float tip,float flute,float flare,
                V color,Material kind,const Detail& detail) {
        Section s{radius,tip,flute,rng(0,turn),flare,color,kind,kind==Bark && path.p.front().y>0};
        for(int i=0;i<3;++i) sweep(tree.wood[i],path,detail[i],s,i);
        return s;
    }
    bool clear(V p, float scale) const {
        // Reject blossoms of two intersecting shoots much closer than the radius
        // of a single blossom. Neighbouring petals may still overlap naturally.
        for(auto it=tree.flowers.rbegin();it!=tree.flowers.rend();++it) {
            V d=p-it->p;
            float r=.0285f*(it->scale+scale);
            if(glm::dot(d,d)<r*r) return false;
        }
        return true;
    }
    void flower(const Node& node,V radial,V axis,float delay) {
        float lean=rng(-.12f,.47f);
        float tilt=rng(.01f,.53f);
        V normal=unit(radial+axis*lean+up*tilt);
        float length=rng(.025f,.047f);
        V p=node.center+length*normal;
        float scale=rng(.88f,1.27f);
        if(!clear(p,scale)) return;
        V start=normalTo(normal);
        V x=glm::angleAxis(rng(0,turn),normal)*start;
        Site s;
        s.p=p; s.q=basis(x,normal); s.scale=scale;
        s.delay=glm::clamp(delay+rng(-.18f,.18f),0.f,3.f);
        s.duration=rng(1.45f,2.4f);
        s.seed=rng();
        tree.flowers.push_back(s);
        connector(tree,node,p,.00195f*scale,V(.46f,.242f,.185f));
    }
    void leaf(const Node& node,V radial,V axis,float delay) {
        float slope=rng(.25f,.99f);
        float tilt=rng(-.47f,.17f);
        V x=unit(radial+axis*slope+up*tilt);
        V normal=glm::angleAxis(rng(-.88f,.88f),x)*unit(up+.18f*radial);
        V z=unit(glm::cross(x,normal),normalTo(x));
        normal=unit(glm::cross(z,x));
        Site s;
        s.p=node.center+x*rng(.017f,.032f);
        s.q=basis(x,normal);
        s.scale=rng(.63f,1.12f);
        s.delay=glm::clamp(delay+rng(-.16f,.35f),0.f,3.f);
        s.duration=rng(1.6f,2.7f);
        // Smaller, fresher foliage tends to grow toward the shoot tip.
        s.seed=glm::clamp(.73f*rng()+.27f*node.t,0.f,.999f);
        s.scale*=1.f-.22f*glm::smoothstep(.67f,.99f,s.seed);
        tree.leaves.push_back(s);
        connector(tree,node,s.p+.001f*x,.00185f*s.scale,V(.378f,.363f,.145f));
    }

    // Fruiting wood is the final level. A slightly twisted sequence of nodes
    // carries alternating blossom buds and narrow leaves on short stalks.
    void shoot(const Junction& root,V direction,float size,float delay) {
        V start=root.position;
        V side=normalTo(direction);
        float bend=rng(-.115f,.115f),lift=rng(-.075f,.081f);
        V mid=start+size*(.46f*direction+bend*side+lift*up);
        V end=start+size*direction;
        end.y=std::max(.79f,end.y);
        Path path{{start,mid,end},root};
        branch(path,.0053f*size+.002f,.00124f,.022f,.12f,
               V(.481f,.273f,.20f)*rng(.85f,1.04f),Stem,fruiting);
        int count=int(std::round(size*rng(15.1f,20.1f)));
        float phase=rng(0,turn);
        float step=rng(2.13f,2.60f);
        float density=rng(.12f,.43f);
        for(int i=0;i<count;++i) {
            float t=(i+rng(.50f,.94f))/count;
            Node node{path,t,path.point(t)};
            V axis=path.tangent(t);
            V n=unit(glm::cross(axis,side));
            float angle=phase+step*i+rng(-.26f,.26f);
            V radial=glm::angleAxis(angle,axis)*n;
            float bloom=delay+.55f*t;
            flower(node,radial,axis,bloom);
            if(i==count-1 || rng()<density) {
                V other=glm::angleAxis(rng(1.45f,3.68f),axis)*radial;
                leaf(node,other,axis,bloom);
            }
        }
    }
    void lateral(const Junction& root,float azimuth,float run,float rise,float delay,int count,float hang) {
        V start=root.position;
        V radial=dir(azimuth),side=glm::cross(up,radial);
        float sway=rng(-.13f,.13f);
        float dip=rng(-.12f,.09f)+.13f*hang;
        V end=start+run*radial+rise*up;
        end.y=std::max(1.34f,end.y);
        V lower=glm::mix(start,end,.32f)+sway*side+dip*up;
        V upper=glm::mix(start,end,.64f)+(.03f-.37f*sway)*side+(.55f*dip+.08f*hang)*up;
        Path path{{start,lower,upper,end},root};
        float radius=rng(.018f,.031f);
        branch(path,radius,.0041f,.043f,.42f,bark*1.1f,Bark,lateralDetail);
        float sign=rng()<.5f?1.f:-1.f;
        float first=rng(.12f,.38f);
        float tilt=rng(-.24f,.28f);
        for(int i=0;i<count;++i) {
            float f=float(i)/(count-1);
            float t=first+(1.f-first)*std::pow(f,.76f);
            auto node=path.junction(t,lateralDetail);
            float offset=(i+1==count)?rng(-.55f,.55f):sign*rng(.48f,1.87f);
            float lift=tilt+rng(.30f,1.55f)-hang*(.83f+1.47f*t);
            if(rng()<.12f) lift=rng(-.38f,.14f);
            V direction=unit(dir(azimuth+offset)+lift*up+.40f*path.tangent(t));
            float length=rng(.40f,.81f);
            float wait=delay+.33f*t+rng(-.22f,.24f);
            shoot(node,direction,length,wait);
            sign=-sign;
        }
    }
    void leader(const Junction& root,const Arm& arm,int count) {
        V start=root.position;
        float azimuth=heading+arm.azimuth*pi/180.f+rng(-.07f,.07f);
        V radial=dir(azimuth),side=glm::cross(up,radial);
        float run=spread*arm.reach;
        float rise=stature*arm.rise;
        float swing=rng(-.24f,.29f);
        float bend=arm.arch;
        V offset=run*radial+rise*up;
        Path path{{start,start+.18f*offset+(.082f+.50f*bend)*up+swing*.61f*side,
                   start+.42f*offset+bend*up+swing*side,
                   start+.64f*offset+(.86f*bend-.053f)*up-swing*.16f*side,
                   start+.85f*offset+.49f*bend*up+swing*.30f*side,start+offset},root};
        float radius=habit.girth*rng(.31f,.45f);
        auto stem=branch(path,radius,.013f,.081f,.47f,bark,Bark,leaderDetail);
        float sign=rng()<.5f ? -1.f:1.f;
        float delay=rng(.10f,1.21f);
        for(int i=0;i<count;++i) {
            float f=float(i)/(count-1);
            float t=i+1==count ? 1.f : .21f+.71f*f+rng(-.06f,.06f);
            auto p=path.junction(t,leaderDetail,stem.size(t));
            float angle=azimuth+(i==count-1 ? rng(-.5f,.5f):sign*rng(.63f,1.88f));
            float reach=spread*rng(.47f,.83f);
            float hang=glm::clamp(arm.hang*(.33f+1.08f*t)+rng(-.25f,.22f),0.f,1.f);
            float climb=stature*rng(.33f,.88f)-.77f*hang;
            float wait=delay+.38f*t+rng(-.25f,.22f);
            // Alternate dense spur clusters with sparse gaps on the same arm.
            int shoots=(i%3==0 ? rng.count(2,4) : rng.count(5,8));
            lateral(p,angle,reach,climb,wait,shoots,hang);
            // Short fruiting spurs on old wood, clustered around alternating
            // branch junctions, leave intervals of exposed bark.
            if((i&1)==1 || (i==count-1 && arm.hang>.7f))
                spurs.push_back({p,angle+pi,hang,wait});
            sign=-sign;
        }
    }
    TreeModel grow() {
        float angle=heading;
        V lean=dir(angle),side=glm::cross(up,lean);
        V top=lean*habit.lean+up*(habit.height*stature);
        float bow=habit.bow;
        Path trunk{{-.20f*up,.033f*lean+.016f*up,.28f*top+.051f*lean+.62f*bow*side,
                    .5f*top-.057f*lean+bow*side,.70f*top+.046f*lean+.34f*bow*side,
                    .85f*top+.10f*lean-.042f*side,top}};
        auto trunkSection=branch(trunk,habit.girth,.070f,.118f,.30f,bark,Bark,trunkDetail);
        int roots=rng.count(6,9);
        for(int i=0;i<roots;++i) {
            float a=angle+turn*i/roots+rng(-.18f,.18f);
            V radial=dir(a),lateral=glm::cross(up,radial);
            float reach=rng(.51f,.89f);
            float bend=rng(-.14f,.14f);
            V base=glm::mix(.227f*up,trunk.point(.29f),.35f);
            Path root{{base,
                       glm::mix(base,.18f*radial,.68f)+(.036f+.12f*bend)*up,
                       (.61f*reach)*radial+.71f*bend*lateral-(.025f+.19f*bend)*up,
                       reach*radial+bend*lateral-.145f*up}};
            float radius=rng(.072f,.12f);
            branch(root,radius,.013f,.086f,.2f,bark*.91f,Bark,{{{9,8},{6,6},{3,4}}});
        }
        int arms=0;
        for(const Arm& arm:habit.arms) if(arm.reach>0) ++arms;
        int count=arms==6 ? 4 : (arms==5 ? 5 : 6);
        for(const Arm& arm:habit.arms)
            if(arm.reach>0) leader(trunk.junction(arm.fork,trunkDetail,trunkSection.size(arm.fork)),arm,count);
        for(const auto& group:spurs) {
            int n=rng.count(2,4);
            for(int j=0;j<n;++j) {
                float spurAngle=group.angle+rng(-1.36f,1.36f);
                V direction=unit(dir(spurAngle)+up*(rng(-.12f,1.2f)-group.hang));
                float size=rng(.24f,.45f);
                shoot(group.root,direction,size,group.delay+rng(-.27f,.10f));
            }
        }
        if(habit.girth>.20f) {
            // A branch collar on older trees where a former scaffold broke off.
            V p=trunk.point(.46f);
            V d=unit(dir(heading-1.73f)+.38f*up);
            Path scar{{p,p+habit.girth*.58f*d,p+habit.girth*.93f*d+.026f*up}};
            branch(scar,.072f,.028f,.089f,.30f,bark*.91f,Bark,{{{5,11},{4,7},{2,4}}});
        }
        return std::move(tree);
    }
};

void validLod(int lod) {
    if(lod<0 || lod>2) throw std::out_of_range("botany LOD must be 0, 1 or 2");
}
} // namespace

TreeModel growTree(std::uint32_t seed) { return Nursery(seed).grow(); }
Mesh makeFlower(int lod) {
    validLod(lod);
    Mesh m;
    for(int part=0;part<5;++part) petal(m,lod,part);
    if(lod==0) {
        calyx(m);
        stamens(m);
    } else if(lod==1) {
        orb(m,V(0,-.002f,0),V(.009f,.006f,.009f),V(.753f,.253f,.337f),Sepal);
        orb(m,V(0,.006f,0),V(.009f,.007f,.009f),V(.997f,.714f,.312f),Pollen);
    }
    return m;
}
Mesh makePetal(int lod,int part) {
    validLod(lod);
    if(part<0 || part>=5) throw std::out_of_range("petal part must be between 0 and 4");
    Mesh m; petal(m,lod,part); return m;
}
Mesh makeLeaf(int lod) {
    validLod(lod);
    Mesh m;
    auto shape=[=](float u,float v) {
        float width=.0203f*std::pow(std::sin(pi*std::pow(.028f+.966f*u,.88f)),.81f);
        float rim=lod==0 ? .00062f*glm::smoothstep(0.f,.007f,width)*std::cos(22.f*pi*u)*std::pow(std::abs(v),6.f):0;
        float x=.155f*u;
        float y=.016f*std::sin(pi*u)-.016f*u*u+.002f*v*u
               +(.0038f*std::abs(v)+.0018f*v*std::sin(3.f*pi*u))*width/.0203f;
        float z=v*(width+rim)+.005f*std::sin(pi*u);
        return V(x,y,z);
    };
    auto tint=[](float u,float v) {
        V col=glm::mix(V(.456f,.564f,.202f),V(.259f,.459f,.112f),u);
        float rib=std::exp(-v*v*180.f)*(1.f-u);
        return col*(1.f+.16f*rib-.085f*v*v);
    };
    blade(m,lod==0 ? 22 : (lod==1 ? 5:2),lod==0 ? 6 : (lod==1 ? 2:1),Leaf,-1,shape,tint);
    return m;
}
} // namespace grove
