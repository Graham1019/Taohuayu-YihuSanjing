#include "World.hpp"
#include "TerrainMesh.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>

namespace grove {
namespace {
using namespace glm;
struct Random {
    std::uint32_t x;
    float operator()(float a=0,float b=1) {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        return a+(b-a)*float(x>>8)*(1.f/16777216.f);
    }
};
constexpr float tau=6.283185307f;
quat yaw(float a) { return angleAxis(a,vec3(0,1,0)); }
TerrainConfig land(unsigned n) {
    if (!n || n>maxCount) throw std::invalid_argument("tree count must be 1..512");
    TerrainConfig t;
    const float r=std::sqrt(float(n));
    t.innerRadius=std::max(24.f,4.8f*r+3);
    t.outerRadius=t.innerRadius+19;
    t.size=std::max(256.f,2.f*(t.outerRadius+52.f));
    t.subdivisions=unsigned(std::ceil(t.size));
    return t;
}
vec3 surface(const HeightField& f,vec2 p) {return {p.x,f.heightAt(p.x,p.y).value(),p.y};}

Mesh groundMesh(const HeightField& f,const Layout& l) {
    TerrainMesh base(f);
    Mesh result;
    result.indices=std::move(base.indices);
    result.vertices.reserve(base.vertices.size());
    for (const auto& v : base.vertices)
        result.vertices.push_back({v.position,v.normal,v.texCoord,vec3(1),Soil});
    // Low frequency contact darkening. Real-time occlusion comes from light-space depth.
    const auto& cf=f.config();
    auto contact=[&](vec3 center, float radius) {
        float s=cf.subdivisions/cf.size;
        int i=int((center.x+.5f*cf.size)*s),j=int((center.z+.5f*cf.size)*s);
        int w=int(std::ceil(radius*s))+1;
        for(int y=j-w;y<=j+w;++y) for(int x=i-w;x<=i+w;++x) {
            if(x<0||y<0||x>int(cf.subdivisions)||y>int(cf.subdivisions)) continue;
            auto& v=result.vertices[y*(cf.subdivisions+1)+x];
            v.color*=mix(.54f,1.f,smoothstep(0.f,radius,distance(v.p,center)));
        }
    };
    for(auto& tr:l.trees)contact(vec3(tr.pose.posScale),2.f*tr.pose.posScale.w);
    contact(vec3(l.stone.posScale),1.9f);
    return result;
}
void populate(Garden& g) {
    auto& l=g.layout;
    Random rng{forestSeed+91};
    g.grass.clear();g.rocks.clear();g.litter.clear();
    auto add=[&](std::vector<Inst>& dst,vec2 p,float size,float height) {
        auto a=instance(surface(g.field,p)+vec3(0,height,0),size,yaw(rng(0,tau)));
        a.bloom.z=rng();
        a.misc.y=rng(0,tau);a.misc.z=rng(-1,1);
        dst.push_back(a);
    };
    // Patchy banks of meadow grass. Keep heavy detail along the walkable avenue.
    for(int k=0;k<3900;++k){
        float a=rng(0,tau),r=std::pow(rng(),.69f)*24;
        vec2 c=vec2(cos(a),sin(a))*r+vec2(.25f,1);
        float mass=.45f+.34f*std::sin(c.x*1.3f+std::cos(c.y))+.20f*std::sin(c.y*.83f);
        for(int j=0;j<8;++j) {
            vec2 p=c+vec2(rng(-.8f,.8f),rng(-.8f,.8f));
            float mask=trail(p);
            if(mask>rng(.36f,1.f)||distance(p,gate)<.59f)continue;
            float size=rng(.35f,1.15f)*(.63f+.75f*mass)*(1.f-.80f*mask);
            if(size>.24f)add(g.grass,p,size,-.01f);
        }
    }
    for(int k=0;k<1250;++k) {
        float z=rng(-15,12);
        vec2 p(pathX(z)+rng(-2,2),z);
        add(g.rocks,p,rng(.008f,.055f),-.003f);
    }
    for(int k=0;k<230;++k){
        float a=rng(0,tau),r=.43f+std::pow(rng(),1.7f)*1.9f;
        vec2 p=gate+vec2(1.45f*cos(a),.9f*sin(a))*r;
        if(trail(p)>.5f)continue;
        add(g.rocks,p,rng(.025f,.24f)/(1+r),-.015f);
    }
    for(vec3 r : {vec3(-.79f,.22f,.44f),vec3(.73f,.04f,.33f),vec3(.99f,-.43f,.24f),vec3(-1.17f,.06f,.26f)})
        add(g.rocks,gate+vec2(r),r.z,-.045f);
    // A pre-existing, limited layer of pale petals on the ground, separate from live releases.
    for(auto& tr:l.trees) {
        auto t=tr.pose.posScale;
        if(length(vec2(t.x,t.z))>24)continue;
        for(int j=0;j<275;++j) {
            float a=rng(0,tau),r=rng(.45f,3.2f);
            vec2 p=vec2(t.x,t.z)+vec2(cos(a),sin(a))*r+vec2(-.2f,-.05f);
            add(g.litter,p,rng(.62f,1.07f),.005f);
        }
    }
}
// Select obstructed-free real sites for reproducible inspection, never detached display models.
std::size_t bestSite(const std::vector<Inst>& entries, unsigned first,unsigned count, bool flower) {
    float best=-1e10f;
    std::size_t index=first;
    for(unsigned i=first;i<first+count;++i) {
        auto& a=entries[i];
        vec3 p(a.posScale),n=rotationOf(a)*vec3(0,1,0);
        float score=p.z+1.6f*n.z-.9f*std::abs(p.y-2.1f)+.6f*a.posScale.w-.2f*std::abs(n.y);
        if(flower)score-=.09f*a.bloom.x;
        if(score>best){ best=score; index=i; }
    }
    return index;
}
}
float pathX(float z){return .95f*std::sin(.34f*z-.55f)+.48f*std::sin(.54f*z+.1f)-.12f;}
float trail(vec2 p){
    float w=.86f+.13f*std::cos(.74f*p.y)+.05f*std::sin(3.17f*p.y);
    return (1-smoothstep(w*.54f,w*1.43f,std::abs(p.x-pathX(p.y))))*smoothstep(-31.f,-13.f,p.y);
}
vec3 normalAt(const HeightField& f,vec2 p){
    auto h=[&](float x,float z){return f.heightAt(p.x+x,p.y+z).value_or(0);};
    return normalize(vec3(h(-.04f,0)-h(.04f,0),.08f,h(0,-.04f)-h(0,.04f)));
}
quat rotationOf(const Inst& a){return quat(a.rotation.w,vec3(a.rotation));}
vec4 packed(quat q){return {q.x,q.y,q.z,q.w};}
Inst instance(vec3 p,float scale,quat q){
    Inst a;
    a.posScale=vec4(p,scale);a.rotation=packed(q);return a;
}
Garden::Garden(unsigned n):field(land(n)){
    for(unsigned i=0;i<prototypes;++i)shapes[i]=growTree(forestSeed+1009*i);
    plant(n);
}
void Garden::plant(unsigned n){
    field=HeightField(land(n));
    Layout l;
    l.trees.reserve(n);
    l.flowers.reserve(n*1100);
    l.leaves.reserve(n*560);
    l.stone=instance(surface(field,gate),1,yaw(.18f));
    Random rng{forestSeed};
    auto plantOne=[&](vec2 p) {
        if(l.trees.size()>=n||distance(p,gate)<4.24f||std::abs(p.x-pathX(p.y))<1.55f) return;
        for(auto& other:l.trees) {
            auto t=other.pose.posScale;
            if(length(p-vec2(t.x,t.z))<3.58f) return;
        }
        if(normalAt(field,p).y<.991f)return;
        unsigned id=unsigned(l.trees.size());
        float scale=id==0?1.03f:rng(.82f,1.16f);
        quat q=yaw(id==0?.63f:rng(0,tau));
        vec3 pos=surface(field,p);
        Tree tr;
        tr.model=id<prototypes?id:unsigned(rng()*prototypes);
        tr.pose=instance(pos,scale,q);
        tr.pose.misc={pos.y,rng(0,tau),rng(-1,1),0};
        auto& model=shapes[tr.model];
        float delay=id==0?0:std::min(7.f,-.21f*p.y+.16f*std::abs(p.x))+rng(.05f,1.45f);
        auto attach=[&](const Site& s) {
            Inst a=instance(pos+q*(scale*s.p),scale*s.scale,q*s.q);
            a.bloom={s.delay+delay,s.duration,s.seed,0};
            a.misc=tr.pose.misc;
            return a;
        };
        tr.first=unsigned(l.flowers.size());tr.count=unsigned(model.flowers.size());
        vec3 low(1e9f),high(-1e9f);
        for(auto& f:model.flowers){
            auto a=attach(f);
            l.flowers.push_back(a);
            low=min(low,vec3(a.posScale)); high=max(high,vec3(a.posScale));
            l.lastBloom=std::max(l.lastBloom,a.bloom.x+a.bloom.y);
        }
        tr.leafFirst=unsigned(l.leaves.size());tr.leafCount=unsigned(model.leaves.size());
        for(auto& leaf:model.leaves)l.leaves.push_back(attach(leaf));
        low=min(low,pos-vec3(.65f,.25f,.65f)); high=max(high,pos+vec3(.65f,.25f,.65f));
        tr.center=.5f*(low+high);
        tr.radius=length(high-tr.center)+.62f;
        l.low=min(l.low,low);l.high=max(l.high,high);
        l.trees.push_back(tr);
    };
    // Frame the first bend, then fill successively larger half-discs by rejection sampling.
    for(vec2 p:{vec2(2.55f,.48f),vec2(-4.16f,-.30f),vec2(1.88f,-4.23f),vec2(-6.88f,-4.83f),
                vec2(6.68f,-1.80f),vec2(-2.46f,-7.46f),vec2(6.4f,-6.65f)})plantOne(p);
    for(unsigned trial=0;l.trees.size()<n&&trial<n*450+3000;++trial) {
        float radius=std::sqrt(float(l.trees.size()+1))*4.15f+1.8f;
        float a=rng(0,3.14159265f), r=std::sqrt(rng())*radius;
        plantOne({r*std::cos(a),.55f-r*std::sin(a)});
    }
    if(l.trees.size()!=n)throw std::runtime_error("Unable to satisfy planting constraints");
    layout=std::move(l);
    const Tree& t=layout.trees.front();
    macro=bestSite(layout.flowers,t.first,t.count,true);
    leaf=bestSite(layout.leaves,t.leafFirst,t.leafCount,false);
    soil=groundMesh(field,layout);
    populate(*this);
}

Mesh makeTuft(int lod){
    Mesh m;
    Random rng{771};
    for(int i=0;i<(lod?4:10);++i){
        float a=rng(0,tau),r=rng(0,.068f),h=rng(.048f,.19f);
        vec3 d(cos(a),0,sin(a)),b=r*d,s=vec3(-d.z,0,d.x)*rng(.002f,.0075f);
        vec3 n=normalize(vec3(-d.x,.46f,-d.z));
        vec3 c=mix(vec3(.27f,.41f,.13f),vec3(.68f,.71f,.28f),rng());
        std::uint32_t k=std::uint32_t(m.vertices.size());
        auto v=[&](vec3 p,float t){m.vertices.push_back({p,n,{t,0},c*(.52f+.54f*t),Grass});};
        v(b-s,0);v(b+s,0);
        if(!lod) {
            vec3 mid=b+vec3(0,h*.60f,0)+d*h*.12f;
            v(mid-s*.62f,.6f);v(mid+s*.62f,.6f);
            m.indices.insert(m.indices.end(),{k,k+1,k+2,k+1,k+3,k+2}); k+=2;
        }
        v(b+vec3(0,h,0)+d*h*rng(.36f,1.2f),1);
        m.indices.insert(m.indices.end(),{k,k+1,k+2});
    }
    return m;
}
Mesh makeRock(){
    Mesh m;
    Random rng{531};
    constexpr unsigned sides=9;
    for(unsigned j=0;j<=4;++j) {
        float a=.1f+j*.69f;
        for(unsigned i=0;i<sides;++i){
            float t=tau*i/sides+.28f*j;
            vec3 n=vec3(sin(a)*cos(t),cos(a),-sin(a)*sin(t));
            vec3 p=n*vec3(1,.62f,.78f)*rng(.79f,1.1f);
            m.vertices.push_back({p,normalize(n*vec3(1,1.7f,1.24f)),{0,0},vec3(.45f,.42f,.38f)*rng(.87f,1.15f),Pebble});
            if(j) {
                auto k=j*sides+i,b=j*sides+(i+1)%sides;
                m.indices.insert(m.indices.end(),{k-sides,k,b,b,b-sides,k-sides});
            }else if(i>1)m.indices.insert(m.indices.end(),{0,i-1,i});
        }
    }
    return m;
}
}
