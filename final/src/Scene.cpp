#include "Scene.hpp"
#include "World.hpp"
#include "Pavilion.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace grove {
namespace {
using namespace glm;
constexpr float tau=6.283185307f;
struct Dice {
    uint32_t s=0x17d50927u;
    float operator()(float a=0,float b=1) {
        s^=s<<13;s^=s>>17;s^=s<<5;return a+(b-a)*(float(s>>8)*(1.f/16777216.f));
    }
};
float square(float a){return a*a;}
float bump(vec2 p,vec2 c,vec2 r) {
    vec2 d=(p-c)/r;return std::exp(-dot(d,d));
}
float segment(vec2 v,vec2 a,vec2 b){
    vec2 d=b-a;
    return length(v-a-d*clamp(dot(d,v-a)/dot(d,d),0.f,1.f));
}
template<std::size_t N>
float line(vec2 p,const vec2 (&points)[N]){
    float l=90;
    for(std::size_t i=1;i<N;++i)l=std::min(l,segment(p,points[i-1],points[i]));
    return l;
}
constexpr vec2 cove[]{vec2(4.16f,5.17f),{7.04f,6.83f},{10.2f,6.26f},{12.4f,3.95f},{14.75f,2.71f},{16.02f,.05f},
                    {14.39f,-3.15f},{11.74f,-5.4f},{8.33f,-7.25f},{5.63f,-8.86f},{2.91f,-9.51f},{-.8f,-9.58f},{-4.22f,-8.15f},{-6.63f,-6.86f}};
float side(vec2 pt){return dot(pt-hall,across);}
float down(vec2 pt){return dot(pt-hall,outward);}
float staircase(vec2 p) {
    return 4.65f-(down(p)-2.15f)*(.17f/.35f);
}
float edge(vec2 p,bool carved) {
    float x=p.x,z=p.y;
    // Inset landing between a pair of low spurs. A second bay cuts under the outer peach.
    vec2 q=p+vec2(.42f*std::cos(.82f*z)+.63f*std::sin(.4f*x+.22f*z),
                 .47f*std::sin(.78f*x+.28f*z)+.6f*std::cos(.44f*x-.36f*z));
    float d=16.5f*(1-length(q/vec2(20.55f,13.04f)));
    d-=4.45f*bump(p,{-1.05f,11.5f},{5.26f,4.95f})+1.55f*bump(p,{-16.9f,5.22f},{2.83f,2.53f});
    d+=1.4f*bump(p,{8.2f,11.8f},{2.85f,2.7f})+1.65f*bump(p,{-11.25f,11.f},{2.12f,3.5f});
    d+=.12f*std::sin(x*1.8f+z*.76f)*std::sin(z*1.6f-.45f*x)+.084f*std::cos(z*3.9f+x*.83f);
    if(!carved)return d;
    // One broken inlet leaves room for the reflected crown and the white landing.
    d-=1.18f*bump(p,{1.6f,10.61f},{3.45f,2.16f})*smoothstep(7.27f,8.76f,z);
    d+=.92f*bump(p,{7.33f,13.49f},{1.81f,2.4f})+.84f*bump(p,{-10.84f,12.73f},{2.1f,2.02f});
    return d;
}
vec3 xyz(vec2 p,float h){return {p.x,h,p.y};}
vec2 horizontal(vec3 p){return {p.x,p.z};}
float cross2(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}
bool stairZone(vec2 p){return std::abs(side(p))<.85f&&down(p)>2.05f&&down(p)<9.15f;}
float hexDist(vec2 p){
    float u=std::abs(side(p)),v=std::abs(down(p));
    return std::max(v,.8660254f*u+.5f*v);
}
}
float pathWeight(vec2 p){
    static constexpr vec2 approach[]{vec2(-1.54f,9.94f),landing,{1.34f,5.83f},{4.16f,5.21f},{5.42f,4.51f},{5.86f,3.58f},{5.49f,3.02f},hall};
    static constexpr vec2 turn[]{vec2(.35f,6.65f),{-2.31f,5.4f},{-4.84f,3.15f},{-7.84f,3.91f},{-9.67f,2.12f},
                                 {-10.21f,.11f},{-13.32f,-.37f},{-14.32f,-2.64f},{-12.28f,-5.28f},{-9.06f,-6.66f},{-6.63f,-6.86f}};
    static constexpr vec2 bank[]{vec2(-13.5f,-.42f),{-15.f,1.04f},{-17.2f,1.52f},{-18.95f,.95f}};
    float d=std::min({line(p,approach),line(p,turn)*1.22f,line(p,bank)*1.45f,line(p,cove)*1.4f,
                       length((p-marker)*vec2(.71f,.81f)),length((p-landing)*vec2(.6f,.83f))});
    return 1-smoothstep(.42f,1.24f,d+.11f*std::sin(p.x*1.9f+p.y)+.054f*std::sin(p.y*3.36f));
}
static float islandHeightImpl(float x,float z,bool carved){
    vec2 p{x,z};
    float d=edge(p,carved);
    float rough=std::sin(x*.85f+z*.69f)+.63f*std::cos(z*1.28f-.57f*x)+.39f*std::cos(x*1.89f+z*2.41f)
                +.14f*std::sin(x*4.74f-z*3.24f);
    float open=pathWeight(p);
    float bench=1-smoothstep(0.f,3.1f,x+7.45f);
    float bank=(.68f+.15f*std::sin(.52f*x+.4f*z)+.13f*rough)*(1.f-.54f*open);
    bank+=.93f*bump(p,{7,2},{5.62f,4.53f})+1.28f*bump(p,{10.4f,-1.62f},{3.9f,3.82f})+.82f*bump(p,{-9.4f,6.6f},{3.8f,2.27f});
    bank=mix(bank,.61f+.035f*std::sin(.51f*x)*std::cos(.62f*z),bench*(1.f-smoothstep(3.4f,6.4f,z)));
    bank+=(.4f+.21f*rough)*bump(p,{-7.4f,-1.12f},{2.52f,3.51f});
    float ridge=length((p-vec2(-.8f,-4.18f))/vec2(7.86f,6.53f))+.032f*rough;
    float h=mix(bank,4.27f+.1f*rough,1.f-smoothstep(.41f,1.1f,ridge));
    h=mix(h,4.25f,1.f-smoothstep(2.51f,3.28f,distance(p,hall)));
    h=mix(h,4.18f,1.f-smoothstep(1.35f,2.28f,distance(p,elder)));
    h=mix(h,.78f,1.f-smoothstep(1.05f,2.59f,distance(p,marker)));
    // A continuous earth backing lies below the separate, level stone treads.
    float u=std::abs(side(p)),v=down(p);
    float ramp=staircase(p)-.28f;
    ramp=mix(ramp,1.25f,smoothstep(8.44f,9.13f,v));
    float mask=(1.f-smoothstep(1.07f,2.36f,u))*smoothstep(1.6f,2.26f,v)*(1.f-smoothstep(9.55f,11.6f,v));
    h=mix(h,ramp,mask);
    h=mix(h,.33f+.43f*smoothstep(1.3f,5.83f,x),open*.82f*smoothstep(3.81f,5.25f,z)*(1.f-smoothstep(6.23f,10.f,x)));
    h=mix(h,.623f+.017f*std::sin(.93f*x+.47f*z),1.f-smoothstep(.63f,2.12f,std::min(distance(p,vec2(-8.85f,-4.84f)),distance(p,vec2(-6.35f,-9.15f)))));
    // A trail cut across the northern face of the ridge. Grade the same
    // heightfield that supplies both the visible mesh and walking support.
    if(carved&&z< -5.f&&x> -8.4f&&x<5.f){
        float weight=(1.f-smoothstep(.63f,1.41f,line(p,cove)))*
            smoothstep(-8.4f,-6.52f,x)*(1.f-smoothstep(2.71f,5.f,x));
        float grade=.607f+1.53f*std::exp(-square((x+2.63f)/3.06f))+.027f*rough;
        h=mix(h,grade,weight);
    }
    if(carved&&z>8.f&&z<19.f){
        float cut=smoothstep(8.3f,10.92f,z)*(1.f-smoothstep(4.f,8.9f,std::abs(x)));
        h-=.08f*cut;
    }
    float waterbed=.235f*d+.027f*rough-.17f*std::max(-d-1.7f,0.f);
    if(carved)waterbed-=1.84f*smoothstep(.11f,1.83f,-d)*smoothstep(7.9f,11.35f,z)*(1.f-smoothstep(7.6f,15.2f,std::abs(x)));
    h=mix(std::max(-9.2f,waterbed),h,smoothstep(.14f,2.28f,d));
    // Separate low outcroppings on the far side of the opening camera's inlet.
    if(z>18.f){
        float q=length((p-vec2(1,31.8f))/vec2(21.6f,6.68f));
        float fore=1.38f-2.46f*smoothstep(.52f,1.23f,q)+.18f*rough-.66f*std::sin(.38f*x+z*.37f)+.31f*std::cos(x*.82f);
        h=std::max(h,fore-1.06f*bump(p,{.21f,25.68f},{6.8f,4.51f})-.91f*bump(p,{-12.31f,29.3f},{1.37f,5.f})-8.f*smoothstep(1.13f,1.89f,q));
        float farLip=31.1f+.93f*std::cos(x*.57f)+.53f*std::sin(x*.97f)+.28f*rough-.0072f*x*x;
        h=mix(h,-3.6f,smoothstep(farLip-.47f,std::min(33.99f,farLip+2.41f),z));
    }
    return h;
}

float islandHeight(float x,float z){return islandHeightImpl(x,z,true);}

// Project upward faces to the lake plane. Each bucket stores triangle references
// in metres, not a top-only raster: a petal under an eave can land on the deck.
struct Scene::Grid {
    struct Tri {vec2 a,du,dv;float y,dy,dz;};
    static constexpr int sideN=272;
    static constexpr float scale=4.f;
    std::vector<Tri> faces;
    std::vector<std::vector<uint32_t>> bins;
    // A Lipschitz upper envelope for the orbiting camera. Unlike a few
    // height probes moving with the eye, the envelope is continuous at eaves.
    static constexpr int n=545;
    std::vector<float> lift;
    void bakeLift(const Scene& scene){
        lift.resize(n*n);
        for(int y=0;y<n;++y)for(int x=0;x<n;++x){
            lift[y*n+x]=std::max(.32f,scene.surface(float(x-272)/8.f,float(y-272)/8.f)+.54f);
        }
        auto ramp=[&](int start,int stride){
            for(int i=1;i<n;++i){
                int q=start+stride*i;
                lift[q]=std::max(lift[q],lift[q-stride]-.176f);
            }
            for(int i=n-2;i>=0;--i){
                int q=start+stride*i;
                lift[q]=std::max(lift[q],lift[q+stride]-.176f);
            }
        };
        for(int i=0;i<n;++i)ramp(i*n,1);
        for(int i=0;i<n;++i)ramp(i,n);
    }
    float floorAt(vec2 p)const{
        vec2 uv=p*8.f+272.f;
        int x=int(std::floor(uv.x)),y=int(std::floor(uv.y));
        if(x<0||x>=n-1||y<0||y>=n-1||lift.empty())return .32f;
        int i=y*n+x;
        return mix(mix(lift[i],lift[i+1],uv.x-x),mix(lift[i+n],lift[i+n+1],uv.x-x),uv.y-y);
    }
    Grid():bins(sideN*sideN){}
    static int key(float u){return clamp(int((u+34.f)*scale),0,sideN-1);}
    void insert(const Mesh& m,const Inst* pose=nullptr) {
        for(std::size_t k=0;k<m.indices.size();k+=3){
            auto& v=m.vertices[m.indices[k]];
            if(int(v.kind)==SnowCap)continue;
            vec3 p=v.p,q=m.vertices[m.indices[k+1]].p,r=m.vertices[m.indices[k+2]].p;
            if(pose){
                auto transform=[&](vec3 v){return vec3(pose->posScale)+rotationOf(*pose)*(v*pose->posScale.w);};
                p=transform(p);q=transform(q);r=transform(r);
            }
            vec2 a=horizontal(p),b=horizontal(q),c=horizontal(r),ab=b-a,ac=c-a;
            float det=cross2(ab,ac);
            if(det>=-1.e-9f)continue;
            auto id=static_cast<uint32_t>(faces.size());
            faces.push_back({a,vec2(ac.y,-ac.x)/det,vec2(-ab.y,ab.x)/det,p.y,q.y-p.y,r.y-p.y});
            vec2 lo=min(min(a,b),c),hi=max(max(a,b),c);
            for(int j=key(lo.y);j<=key(hi.y);++j)for(int i=key(lo.x);i<=key(hi.x);++i)
                bins[j*sideN+i].push_back(id);
        }
    }
    float at(vec2 p,float h,float ceiling) const {
        if(std::abs(p.x)>34||std::abs(p.y)>34)return h;
        for(auto id:bins[key(p.y)*sideN+key(p.x)]){
            auto& t=faces[id]; vec2 d=p-t.a;
            float u=dot(d,t.du),v=dot(d,t.dv);
            if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
            float y=t.y+t.dy*u+t.dz*v;
            if(y<=ceiling)h=std::max(h,y);
        }
        return h;
    }
};
Scene::Scene(const HeightField& f):field(f),grid(std::make_unique<Grid>()){}
Scene::~Scene()=default;
float Scene::surface(float x,float z,float ceiling) const{
    float h=field.heightAt(x,z).value_or(-15.f);
    return grid->at({x,z},h,ceiling);
}
float Scene::orbitFloor(vec2 p)const{return grid->floorAt(p);}
float Scene::walkHeight(vec2 p)const {
    float h=field.heightAt(p.x,p.y).value_or(-15);
    if(hexDist(p)<2.15f)return deck;
    if(stairZone(p))return clamp(staircase(p)+.085f,1.25f,deck);
    return grid->at(p,h,h+.18f);
}
bool Scene::passable(vec2 p)const {
    for(auto o:obstacles)if(square(p.x-o.x)+square(p.y-o.y)<square(.205f+o.z))return false;
    float h=walkHeight(p);
    if(h<.028f)return false;
    if(hexDist(p)<2.15f||stairZone(p))return true;
    if(hexDist(p)<2.34f||(std::abs(side(p))<1.20f&&down(p)>2.05f&&down(p)<9.1f))return false;
    for(vec2 d:{vec2(0),vec2(.18f,0),vec2(-.18f,0),vec2(0,.18f),vec2(0,-.18f)}){
        vec2 u=p+d;
        float top=surface(u.x,u.y,hexDist(u)<3.55f?h+1.82f:1.e5f);
        if(top>h+.221f||top<h-.29f)return false;
    }
    return true;
}
vec2 Scene::walk(vec2 p,vec2 delta)const {
    // Substeps smaller than the camera body. Slide along an obstruction on
    // diagonal contact, but never turn a slope collision into a vertical jump.
    int n=std::max(1,int(std::ceil(length(delta)/.045f)));
    vec2 step=delta/float(n);
    for(int i=0;i<n;++i){
        float h=walkHeight(p);
        auto accept=[&](vec2 next){return passable(next)&&std::abs(walkHeight(next)-h)<.245f;};
        if(accept(p+step))p+=step;
        else if(accept(p+vec2(step.x,0)))p.x+=step.x;
        else if(accept(p+vec2(0,step.y)))p.y+=step.y;
        else break;
    }
    return p;
}
vec3 Scene::closestWater(vec3 eye) const {
    vec2 p=horizontal(eye);
    if(surface(p.x,p.y)<0)return xyz(p,0);
    float least=1.e8f;vec2 best{};
    for(auto v:shore){float d=dot(p-v,p-v);if(d<least){least=d;best=v;}}
    return xyz(best,0);
}
bool Scene::lineOfSight(vec3 a,vec3 b) const{
    int n=std::max(2,int(std::ceil(length(b-a)/.029f)));
    for(int i=1;i<n;++i){
        vec3 p=mix(a,b,float(i)/n);
        if(field.heightAt(p.x,p.z).value_or(-15.f)>=p.y-.002f)return false;
        if(surface(p.x,p.z,p.y+.06f)>p.y-.006f)return false;
        for(auto o:obstacles)if(square(p.x-o.x)+square(p.z-o.y)<square(o.z)&&p.y<walkHeight({o.x,o.y})+2.35f)return false;
    }
    return true;
}

namespace {
struct ShoreBuilder {
    Mesh& m;
    Dice dice;
    // Rounded fracture blocks. The sections are cut at different heights,
    // sheared along a vein, then worn back at the rims.
    void rock(vec3 base,vec3 radius,float yaw,float worn=.5f){
        bool close=radius.x>.29f;
        int n=close?16:9;
        int rows=close?8:5;
        float a=dice(.43f,.7f),b=dice(.37f,.68f);
        bool split=base.x>-14.f&&base.z>-.18f&&radius.x>.72f;
        if(split){a*=.83f;b*=.72f;}
        float sy=dice(-.28f,.22f),sx=dice(-.27f,.27f);
        vec2 drift{dice(-.3f,.3f),dice(-.28f,.26f)};
        vec2 axis(std::cos(yaw),std::sin(yaw));
        vec3 color=mix(vec3(.427f,.441f,.434f),vec3(.76f,.69f,.601f),dice());
        float phase=dice(-3,3),seed=dice();
        auto start=uint32_t(m.vertices.size());
        auto powSign=[](float v,float k){return std::copysign(std::pow(std::abs(v),k),v);};
        auto add=[&](vec3 pos,float y) {
            vec3 pt=base+pos*radius;
            vec2 xz{pos.x*radius.x,pos.z*radius.z};
            pt.x=base.x+axis.x*xz.x-axis.y*xz.y;pt.z=base.z+axis.y*xz.x+axis.x*xz.y;
            m.vertices.push_back({pt,{}, {pt.x,pt.z},color*(.77f+.23f*y)*dice(.946f,1.06f),Granite,seed});
        };
        for(int i=0;i<rows;++i){
            float v=tau*.5f*((i+.21f)/(rows-.58f)-.5f);
            float y=powSign(std::sin(v),b);
            float range=powSign(std::cos(v),b);
            for(int j=0;j<n;++j) {
                float t=tau*(j+dice(-.20f,.20f)+.21f*(i%2))/n;
                float erode=.12f*std::sin(3*t+phase)+.074f*std::cos(5*t+2*phase)+dice(-.075f,.072f);
                vec2 q=vec2(powSign(std::cos(t),a),powSign(std::sin(t),a))*(range*(1+erode));
                q+=drift*y;
                float h=y+.52f*(sx*q.x+sy*q.y)+dice(-.095f,.095f)*worn;
                if(split){
                    float wedge=q.x+.43f*q.y+.23f*y;
                    if(wedge>1.13f)q.x-=.88f*(wedge-1.13f);
                    h-=.12f*std::max(0.f,.5f-std::abs(q.x+.53f*q.y-y*.27f));
                    if(i+1==rows)h+=.08f*(q.x-.3f*q.y);
                }
                add({q.x,h,q.y},clamp(y,-.99f,1.f));
            }
        }
        auto face=[&](unsigned i,unsigned j,unsigned k){
            auto& v=m.vertices;
            vec3 nn=cross(v[j].p-v[i].p,v[k].p-v[i].p);
            if(dot(nn,v[i].p-base)<0){std::swap(j,k);nn=-nn;}
            m.indices.insert(m.indices.end(),{i,j,k});
            float len=length(nn);if(len>.0000001f)for(auto idx:{i,j,k})v[idx].n+=nn/std::sqrt(len);
        };
        add({-drift.x,-1,-drift.y},-1);
        add({drift.x,1,drift.y},1);
        for(int i=0;i<rows;++i)for(int j=0;j<n;++j) {
            auto l=start+i*n+j,r=start+i*n+(j+1)%n;
            if(i+1<rows){
                if((i+j)%2){face(l,r,l+n);face(l+n,r,r+n);}
                else{face(l,r,r+n);face(l,r+n,l+n);}
            }else face(l,r,start+n*rows+1);
            if(!i)face(l,r,start+n*rows);
        }
        for(auto k=start;k<m.vertices.size();++k){
            auto& v=m.vertices[k];
            if(length(v.n)<.00001f)v.n=normalize(v.p-base);
            else v.n=normalize(v.n);
        }
    }
};
}
void Scene::build(Garden& g,const Mesh* stele){
    for(auto* p:{&g.grass,&g.rocks,&g.litter,&g.pines,&g.hedges,&g.herbs})p->clear();
    pavilion=makePavilion(&pot);
    obstacles=pavilionBlocks();
    auto obstacle=[&](vec2 p,float radius){obstacles.emplace_back(p,radius);};
    obstacle(elder,.81f);obstacle(marker,.60f);
    for(float offset:{-.52f,.52f})obstacle(marker+offset*vec2(.92106f,-.38942f),.35f);
    for(auto& t:g.layout.trees)obstacle(horizontal(t.pose.posScale),.29f*t.pose.posScale.w);
    auto h=[&](vec2 p){return field.heightAt(p.x,p.y).value_or(-9.f);};
    Dice dice;
    auto put=[&](std::vector<Inst>& dest,vec2 p,float y,float size,float yaw){
        auto a=instance(xyz(p,y),size,angleAxis(yaw,vec3(0,1,0)));
        a.misc={y,dice(-3,3),dice(-1,1),0};a.bloom.z=dice();dest.push_back(a);
    };
    auto sapling=[&](int k,vec2 p,float size,float angle){
        put(plants[k],p,h(p)-.035f,size,angle);
        if(k==1)plants[k].back().misc.w=1.f;
        if(k&&p.y<20)obstacle(p,.245f*size);
    };
    sapling(0,elder,1.088f,0);
    sapling(1,{14.63f,4.37f},1.17f,-.47f);
    sapling(1,{17.47f,-2.73f},.73f,1.4f);
    sapling(2,{9.76f,-2.98f},.89f,-.57f);
    sapling(2,{4.58f,-7.32f},.78f,1.38f);
    sapling(1,{-.7f,-11.22f},.98f,2.6f);
    sapling(2,{-9.84f,6.67f},.68f,-.88f);
    sapling(2,{10.48f,26.45f},1.18f,1.71f);
    sapling(1,{-12.43f,26.34f},1.04f,-1.21f);
    // Distribute boulders on the underlying bed, then cut the inlet and
    // settle them onto the final mesh. A local change must not reshuffle the
    // stones at the far end of the island, including the graded north trail.
    TerrainConfig bedConfig=field.config();
    bedConfig.heightFunction=[](float x,float z){return ((z>6.5f&&z<20.5f)||(z< -4.5f&&x> -9.f&&x<5.6f))?islandHeightImpl(x,z,false):0.f;};
    HeightField bed(bedConfig);
    auto stratum=[&](vec2 p){return ((p.y>=7.f&&p.y<=20.f)||(p.y< -4.9f&&p.x> -8.7f&&p.x<5.3f))?
            bed.heightAt(p.x,p.y).value_or(-9.f):h(p);};
    ShoreBuilder stones{granite,Dice{627035u}};
    auto boulder=[&](float x,float z,float w,float y,float d,float angle,float protrude){
        vec2 q{x,z};
        // Keep the shoulder of the trail free, accounting for fracture
        // blocks wider than the thin path mask and their sheared rims.
        if(q.x>5.f&&q.y< -2.8f){
            float radius=std::max(w,d)*1.24f+.52f;
            for(int j=0;j<3;++j){
                vec2 delta{radius,0};
                for(unsigned i=1;i<std::size(cove);++i){
                    vec2 a=cove[i-1],b=cove[i],v=b-a;
                    vec2 offset=q-(a+v*clamp(dot(q-a,v)/dot(v,v),0.f,1.f));
                    if(dot(offset,offset)<dot(delta,delta))delta=offset;
                }
                float dist=length(delta);
                if(dist>=radius||dist<.0001f)break;
                q+=delta*((radius-dist)/dist);
            }
        }
        // Wider, partly buried shelves and pockets of grass at the near shore.
        float shore=smoothstep(7.8f,10.6f,z)*(1.f-smoothstep(15.f,17.5f,z));
        float low=shore*smoothstep(3.06f,5.2f,x)*(1.f-smoothstep(11.8f,14.8f,x));
        low=std::max(low,.87f*bump(q,{13.4f,8.66f},{3.f,1.72f}));
        stones.rock(xyz(q,h(q)+(protrude-low*.68f)*y),{w*(1.f+.21f*shore),y*(1.f-.23f*shore-.37f*low),d},angle);
    };
    // High terrace, then the flanks of the steps, then separate sunlit shelves.
    boulder(-2.64f,-1.85f,2.18f,1.48f,1.53f,-.34f,-.56f);
    boulder(-.46f,-1.14f,1.07f,.84f,1.14f,-.62f,-.46f);
    boulder(-1.06f,.36f,1.31f,1.18f,1.12f,.37f,-.30f);
    boulder(-4.25f,-2.12f,1.46f,1.74f,1.42f,-.09f,-.41f);
    boulder(-4.87f,-5.39f,1.2f,1.38f,1.02f,.39f,-.45f);
    boulder(2.39f,-5.66f,1.12f,1.16f,1.18f,.55f,-.22f);
    boulder(.87f,-7.24f,1.32f,1.35f,.97f,.36f,-.44f);
    boulder(4.27f,-2.63f,1.16f,1.26f,.93f,.61f,-.34f);
    boulder(5.84f,-.48f,1.25f,1.12f,1.04f,-.35f,-.46f);
    boulder(1.54f,2.12f,1.41f,.98f,1.15f,-.45f,-.16f);
    boulder(-5.91f,6.38f,2.52f,.91f,1.59f,.12f,.12f);
    boulder(-7.73f,5.79f,1.14f,.72f,1.23f,.44f,-.12f);
    boulder(-3.25f,6.79f,1.16f,.58f,.9f,.51f,-.27f);
    boulder(1.86f,8.07f,2.03f,.54f,1.32f,-.13f,-.19f);
    boulder(3.17f,8.65f,1.37f,.61f,1.31f,-.52f,.27f);
    boulder(12.27f,-1.41f,1.65f,1.41f,1.54f,.36f,-.31f);
    boulder(12.9f,7.32f,1.82f,.88f,1.42f,.41f,.15f);
    boulder(-17.4f,-4.5f,1.37f,1.69f,1.47f,-.21f,.13f);
    boulder(8.21f,-4.42f,1.64f,1.17f,1.52f,-.41f,-.21f);
    auto safe=[&](vec2 p,float r){
        if(pathWeight(p)>.29f||distance(p,marker)<1.37f+r||hexDist(p)<2.36f+r||(std::abs(side(p))<1.25f+r&&down(p)>0&&down(p)<10))return false;
        for(auto o:obstacles)if(distance(p,vec2(o))<o.z+r*.86f)return false;
        return true;
    };
    for(int i=0;i<212;++i){
        float a=dice(0,tau);
        vec2 c{std::cos(a)*20.7f,std::sin(a)*13.f};
        c*=dice(.88f,1.09f);
        if(i<65)c=vec2{dice(-17,17),dice(-11,9)};
        if(i>193)c=vec2{dice(-16,16),dice(25,28)};
        if(i<194&&((std::abs(c.x)<4.4f&&c.y>4)||distance(c,vec2(-16.64f,3.2f))<3.1f))continue;
        float r=dice(.24f,1.21f);
        if(i>=65&&i<194&&std::sin(a*9.f-.7f)+std::cos(a*4.f+.72f)<-.25f)continue;
        if(!safe(c,r)||stratum(c)<-.69f)continue;
        for(int j=0;j<5;++j){
            vec2 q=c+r*vec2{dice(-1.19f,1.19f),dice(-.98f,.98f)};
            float s=r*std::pow(.68f,float(j));
            if(!safe(q,s)||stratum(q)<-.38f)continue;
            float top=dice(.40f,1.32f)*s,depth=s*dice(.48f,.89f),yaw=dice(-.67f,.48f),raise=dice(-.43f,.37f);
            boulder(q.x,q.y,s,top,depth,yaw,raise);
        }
    }
    // Green curtains at two distances, rooted in a separate foreground bank.
    for(int j=0;j<11;++j){
        float x=-17.5f+3.43f*j+(.44f*std::sin(1.4f*j));
        float z=26.83f+.94f*std::sin(j*.76f);
        float size=.50f+.56f*smoothstep(1.f,13.f,std::abs(x))+.16f*std::sin(2.9f*j);
        if(h({x,z})>.16f)sapling(j%2?1:2,{x,z},size,1.837f*j);
    }
    for(int j=0;j<31;++j){
        float x=-16.44f+1.07f*j;
        float z=27.21f+1.83f*std::cos(j*2.4f+.4f);
        float scale=(.71f+.27f*std::cos(j*1.3f))*(.42f+.65f*smoothstep(0.f,10.f,std::abs(x)));
        if(h({x,z})>.14f)sapling(j%4==0?1:2,{x,z},scale,2.416f*j);
    }
    // Granite strata retaining the hillside beside the stair.
    for(float sign:{-1.f,1.f})for(int j=0;j<10;++j){
        float d=2.64f+.645f*j;
        float size=.26f+.22f*std::cos(j*1.923f+sign);
        vec2 p=hall+d*outward+sign*(1.38f+size*.44f)*across;
        float y=staircase(p);
        stones.rock(xyz(p,y-.45f),{size+.12f,.38f+size,.47f},.81f);
    }
    // More small, often submerged stone fragments. Nest them in patches.
    for(int i=0;i<246;++i){
        float a=dice(0,tau);
        vec2 c=vec2(std::cos(a)*20.7f,std::sin(a)*13.f)*dice(.85f,1.14f);
        if(stratum(c)>.53f||stratum(c)<-.91f||(c.y>7&&std::abs(c.x)<2))continue;
        float r=dice(.21f,.48f);
        for(int k=0;k<3;++k){
            vec2 p=c+vec2{dice(-.77f,.77f),dice(-.72f,.72f)};
            if(distance(p,vec2(-17.f,4))<2.25f||!safe(p,.12f))continue;
            float top=r*dice(.27f,.78f),yaw=dice(0,tau),raise=dice(-.17f,.61f);
            boulder(p.x,p.y,r,top,r*.75f,yaw,raise);r*=.65f;
        }
    }
    // Irregular exposed lips of the granite outcrops, backed by smaller fragments.
    for(vec3 c:{vec3(1.32f,8.32f,1.33f),vec3(-5.76f,7.06f,1.29f),vec3(8.7f,9.76f,1.41f),
            vec3(-12.45f,7.03f,1.26f),vec3(11.51f,-1.46f,1.18f),vec3(-2.21f,-.3f,1.22f),vec3(-2.99f,-.74f,1.46f)}){
        for(int j=0;j<13;++j){
            vec2 p=vec2(c)+vec2{dice(-1.1f,1.03f),dice(-.78f,1.36f)};
            float r=c.z*dice(.125f,.53f);
            if(pathWeight(p)>.34f)continue;
            float top=r*dice(.43f,.76f),raise=dice(-.29f,.49f);
            boulder(p.x,p.y,r,top,r*.82f,.52f,raise);
        }
    }
    for(int k=0;k<125;++k){
        float x=dice(-16,16),z=dice(24,32),r=dice(.38f,1.47f);
        if(h({x,z})>-.45f)boulder(x,z,r,r*.63f,r*.66f,dice(-1.41f,1.41f),.012f);
    }
    // Thin tabular slabs sit in the landing. The top just clears the waterline.
    stones.rock({-.91f,.041f,8.35f},{1.65f,.134f,.58f},-.12f,.66f);
    stones.rock({-.02f,-.052f,8.56f},{1.04f,.117f,.57f},-.37f,.55f);
    stones.rock({-1.99f,.025f,8.33f},{.77f,.161f,.72f},-.27f,.58f);
    stones.rock({-3.47f,.12f,8.38f},{1.11f,.48f,.72f},.38f,.21f);
    stones.rock({2.41f,.16f,8.31f},{1.74f,.48f,1.11f},-.21f,.49f);
    stones.rock({10.12f,.04f,10.82f},{1.53f,.35f,.7f},-.58f,.47f);
    grid->insert(granite);grid->insert(pavilion);grid->insert(pot);
    auto onPath=[&](vec2 p){return pathWeight(p)>.18f||hexDist(p)<2.36f||
        (std::abs(side(p))<1.16f&&down(p)>0&&down(p)<9.66f)||distance(p,marker)<1.33f;};
    auto avoidView=[&](vec2 p){
        return segment(p,marker+vec2(.16f,.35f),marker+vec2(2.f,4.73f))<.96f||
               segment(p,{-15.07f,3.04f},{-13.2f,5.23f})<1.07f;
    };
    auto plant=[&](int type,vec2 p,float size,float burial=.04f){
        if(h(p)<.04f||hexDist(p)<2.33f)return;
        float y=h(p);
        if(surface(p.x,p.y,y+4.f)>y+size*.71f)return;
        put(plants[type],p,y-burial*size,size,dice(0,tau));
    };
    // The low evergreen masses frame the steps but never cover the central tread.
    for(vec3 group:{vec3(-3.72f,-.69f,1.7f),vec3(-4.72f,-1.54f,1.8f),vec3(-2.27f,-.16f,1.87f),
                    vec3(-.47f,1.24f,1.28f),vec3(3.77f,-2.37f,1.95f),vec3(5.6f,-1.55f,2.01f),
                    vec3(6.43f,-1.68f,1.59f),vec3(7.21f,-.67f,1.43f),vec3(7.7f,2.76f,1.11f),
                    vec3(-14.1f,5.9f,1.39f),vec3(-17.26f,.23f,1.24f),vec3(-11.f,7.96f,.99f),
                    vec3(15.31f,2.05f,.94f),vec3(12.18f,5.73f,.99f),vec3(9.f,8.9f,1.12f)}){
        for(int j=0;j<5;++j){
            vec2 p=vec2(group)+vec2{dice(-1.03f,1.03f),dice(-.69f,.69f)};
            if(!onPath(p)&&!avoidView(p))plant(j%3==0?3:9,p,group.z*dice(.65f,1.125f),.075f);
        }
    }
    for(int j=0;j<242;++j) {
        vec2 p{dice(-20,20),dice(-13,12)};
        if(j<42)p={dice(-16,17),dice(25,29)};
        if(onPath(p)||avoidView(p)||(p.y>4&&std::abs(p.x)<5.4f))continue;
        float s=dice(.68f,1.37f);
        if(p.y>21)s*=1.76f;
        if(p.y<1&&p.x<-7&&p.x>-15)s*=.63f;
        plant(j%4==0?9:(j%2?3:4),p,s*.87f);
    }
    for(int j=0;j<72;++j){
        vec2 p{dice(-18,17),dice(24.5f,29.f)};
        plant(j%3?9:3,p,dice(1.22f,2.65f));
    }
    // Deep green cushions at the bases of outcrops and in gaps between rocks.
    for(int i=0;i<90;++i){
        float a=dice(0,tau);
        vec2 p=vec2(std::cos(a)*19.61f,std::sin(a)*12.03f)*dice(.84f,1.03f);
        if(avoidView(p)||onPath(p)||distance(p,{-17.02f,4})<3.7f||std::abs(p.x)<4.1f)continue;
        plant(9,p,dice(.77f,1.79f));
    }
    // Clusters rather than even noise. Root sample from the same surface as
    // walking. The cutting around the steps has its own damp fern strip.
    for(int j=0;j<185;++j) {
        vec2 p{dice(-20,20),dice(-12,12)};
        bool flank=j<44;
        if(flank){float v=dice(2.6f,9.13f),u=dice(1.14f,1.78f);p=hall+outward*v+across*((j%2?1:-1)*u);}
        for(int i=0;i<3;++i){
            vec2 q=p+vec2{dice(-.36f,.36f),dice(-.36f,.36f)};
            if(!flank&&onPath(q))continue;
            float y=h(q),sz=dice(.49f,1.06f);
            if(flank){
                if(std::abs(side(q))<.991f||hexDist(q)<2.29f)continue;
                float base=surface(q.x,q.y,staircase(q)+.68f);
                put(plants[5],q,base-.041f,sz,dice(0,tau));
                if(j%4==0)plant(3,q,sz*.87f,.08f);
            } else if(y>.035f&&surface(q.x,q.y,y+2.f)<y+.21f)plant(5,q,sz);
        }
    }
    for(int j=0;j<155;++j) {
        float a=dice(0,tau);
        vec2 p=vec2(std::cos(a)*20.45f,std::sin(a)*13.04f)*dice(.93f,1.13f);
        if(j<23)p={dice(-8,8),dice(9.6f,13.2f)};
        if(std::abs(h(p))>1.42f||distance(p,{-18.9f,7.1f})<3.f)continue;
        for(int i=0;i<6;++i) {
            vec2 q=p+vec2{dice(-1.05f,1.05f),dice(-1.13f,1.13f)};
            float y=surface(q.x,q.y);
            if(y<-.09f&&y>-1.5f&&i%3){
                float s=dice(.41f,.99f);
                put(plants[6],q,.002f,s,dice(0,tau));
                if(i==1&&dice()<.83f){float size=dice(.85f,1.36f);put(plants[7],q,0,size,dice(0,tau));}
            }else if(y>-.125f&&y<.226f&&j%3&&h(q)>-.16f&&!onPath(q)){
                {float size=dice(.41f,.93f);put(plants[8],q,y-.07f,size,dice(0,tau));}
            }
        }
    }
    // Twelve-blossom sprays catch the light in uneven groups. Separate seed
    // keeps polishing this border independent of the water plants and grasses.
    Dice flowers{0x7239e341};
    for(vec3 patch:{vec3(-8.1f,8.41f,2.6f),vec3(-9.81f,7.46f,1.1f),vec3(-4.32f,5.13f,1.32f),
        vec3(-2.18f,3.67f,1.86f),vec3(-4.27f,8.63f,2.f),vec3(-11.6f,9.3f,2.12f),
        vec3(2.93f,4.08f,1.18f),vec3(5.31f,8.12f,2.37f),vec3(9.2f,9.1f,2.04f),
        vec3(8.9f,11.5f,2.13f),vec3(12.8f,6.76f,2.2f),vec3(15.2f,6.1f,2.1f),
        vec3(14.8f,-3.44f,2.38f),vec3(3.07f,-9.83f,2.6f),vec3(-15.4f,-7.13f,1.86f)}){
        for(int j=0;j<16;++j){
            vec2 p=vec2(patch)+patch.z*vec2{flowers(-1,1),flowers(-.61f,.61f)};
            float y=h(p);
            if(y<.018f||onPath(p)||surface(p.x,p.y)>y+.063f||avoidView(p))continue;
            float size=flowers(.57f,1.16f);
            auto flower=instance(xyz(p,y-.034f),size,angleAxis(flowers(0,tau),vec3(0,1,0)));
            flower.bloom.z=flowers();
            plants[10].push_back(flower);
        }
    }
    for(int j=0;j<5010;++j){
        vec2 c{dice(-20.3f,20.3f),dice(-13.1f,12.52f)};
        if(j<302)c={dice(-19,19),dice(24,31)};
        float patch=clamp(.63f+.29f*std::sin(.61f*c.x+.71f*c.y)+.23f*std::cos(c.y*1.27f-.12f*c.x)+.14f*std::cos(c.x*2.16f-.32f*c.y),.22f,1.f);
        if(h(c)<-.37f)continue;
        for(int i=0;i<11;++i) {
            vec2 p=c+vec2{dice(-.67f,.67f),dice(-.67f,.67f)};
            float y=h(p);
            if(hexDist(p)<2.17f||y<.006f)continue;
            bool verge=down(p)>2.26f&&down(p)<9.3f&&std::abs(side(p))<1.4f;
            if(verge&&std::abs(side(p))<.95f)continue;
            float mask=verge?.33f:pathWeight(p);
            if(mask>dice(.49f,1.16f))continue;
            float top=surface(p.x,p.y,y+2.35f);
            float s=dice(.63f,2.26f)*(.54f+.72f*patch)*(1.f-.79f*mask);
            if(top>y+.056f){
                if(!verge&&dice()>.049f)continue;
                s*=.51f;y=top;
            }
            if(y>.025f&&s>.21f)put(g.grass,p,y-.019f*s,s,dice(0,tau));
            if(i<2&&patch>.53f&&mask<.25f&&s>.78f&&dice()<.4f){float size=dice(.68f,1.74f);put(g.herbs,p,y-.012f,size,dice(0,tau));}
        }
    }
    for(int j=0;j<1510;++j){
        vec2 p{dice(-13,16),dice(1.2f,11.8f)};
        if(onPath(p)||avoidView(p)||h(p)<.045f||hexDist(p)<2.51f)continue;
        if(surface(p.x,p.y)>h(p)+.1f)continue;
        float scale=dice(1.04f,2.46f);
        for(int i=0;i<6;++i){
            vec2 q=p+vec2{dice(-.43f,.38f),dice(-.28f,.43f)};
            {float size=dice(.78f,1.45f);put(g.grass,q,h(q)-.015f,scale*size,dice(0,tau));}
            if(i%3==0&&j%6==0){float size=dice(1.52f,2.22f);put(g.herbs,q,h(q)-.012f,size,dice(0,tau));}
        }
    }
    for(int j=0;j<3700;++j){
        vec2 p{dice(-20,20),dice(-13,13)};
        float y=h(p);
        if(y<-.58f||hexDist(p)<2.29f||stairZone(p))continue;
        float r=dice(.017f,.182f);
        if(pathWeight(p)>.4f)r*=.19f;
        put(g.rocks,p,y-.084f*r,r,dice(0,tau));
    }
    for(auto& t:g.layout.trees)for(int j=0;j<213;++j){
        vec2 p=horizontal(t.pose.posScale)+vec2{dice(-2.1f,2.1f),dice(-2.16f,2.16f)};
        float y=h(p);
        if(y<.05f||surface(p.x,p.y)>y+.012f)continue;
        {float size=dice(.63f,.93f);put(g.litter,p,y+.003f,size,dice(0,tau));}
        auto& v=g.litter.back();
        v.rotation=packed(quat(vec3(0,1,0),normalAt(field,p))*rotationOf(v));
    }
    // Low broken strata on the near side of the inlet. Place the two
    // water-edge saplings in soil pockets rather than on the submerged bed.
    // Keep this bank on its own random stream so it cannot move other plants.
    Mesh ledges;
    ShoreBuilder lip{ledges,Dice{0xb81283cu}};
    lip.rock({-12.81f,-.32f,26.19f},{2.49f,1.44f,1.62f},-.34f);
    lip.rock({-15.12f,-.09f,25.36f},{1.81f,1.37f,1.44f},.25f);
    lip.rock({-10.45f,.51f,25.03f},{1.75f,1.46f,1.74f},-.76f);
    lip.rock({-8.18f,.18f,25.13f},{1.47f,1.61f,1.65f},-.38f);
    lip.rock({-6.51f,-.29f,25.04f},{1.22f,1.33f,1.64f},.21f);
    lip.rock({-4.61f,-.47f,25.43f},{1.92f,1.59f,1.79f},.48f);
    lip.rock({-2.41f,-.74f,26.06f},{1.53f,1.67f,1.04f},-.21f);
    lip.rock({4.35f,-.21f,25.16f},{1.82f,1.21f,1.08f},.23f);
    lip.rock({7.12f,.04f,25.6f},{1.71f,1.43f,1.41f},.41f);
    lip.rock({10.57f,-.35f,26.47f},{2.51f,1.47f,1.92f},-.71f);
    lip.rock({13.83f,-.31f,25.73f},{2.09f,1.66f,1.36f},-.63f);
    lip.rock({16.24f,-.09f,24.74f},{2.04f,1.99f,1.52f},.61f);
    grid->insert(ledges);
    auto firstVertex=static_cast<uint32_t>(granite.vertices.size());
    for(auto idx:ledges.indices)granite.indices.push_back(firstVertex+idx);
    granite.vertices.insert(granite.vertices.end(),ledges.vertices.begin(),ledges.vertices.end());
    for(int j:{1,2})for(auto& t:plants[j]){
        auto p=horizontal(t.posScale);
        if(p.y<23.f||t.posScale.y>0)continue;
        t.misc.x=t.posScale.y=surface(p.x,p.y)-.084f;
    }
    Dice edge{0x038b923u};
    for(int i=0;i<160;++i){
        vec2 p{edge(-16.1f,16.1f),edge(24.1f,26.1f)};
        float y=surface(p.x,p.y);
        if(y<.28f||std::abs(p.x)<1.42f)continue;
        float size=edge(.67f,1.71f);
        auto a=instance(xyz(p,y-.096f*size),size,angleAxis(edge(0,tau),vec3(0,1,0)));
        a.bloom.z=edge();
        a.misc={a.posScale.y,edge(-3,3),edge(-1,1),0};
        if(i%4==1)plants[5].push_back(a);
        else if(i%4==0)plants[3].push_back(a);
        else g.grass.push_back(a);
    }
    // Use the very same shell that supplies visible shoulders and the cut face.
    // Walk blockers protect the vertical sides. Orbit and falling petals need
    // the actual upper envelope as well.
    if(stele)grid->insert(*stele,&g.layout.stone);
    grid->bakeLift(*this);
    // Dwarf grasses fill the low right-hand spit, with larger tussocks
    // at the parting line. Do not alter the placement stream of any trees.
    Dice turf{0xda9c6efu};
    for(int i=0;i<3400;i++){
        vec2 p{turf(5.4f,16.2f),turf(7.11f,13.28f)};
        float y=h(p);
        if(y<.006f||surface(p.x,p.y)>y+.031f||onPath(p))continue;
        float size=turf(.81f,2.64f);
        auto t=instance(xyz(p,y-.012f),size,angleAxis(turf(0,tau),vec3(0,1,0)));
        t.bloom.z=turf();
        g.grass.push_back(t);
    }
    plants[1].front().posScale.w=1.31f;
    // Fallen leaves gather in the lee of each tree, leaving the deck, paths
    // and submerged ground clear. Their centres use the same support as walking.
    auto litterPatch=[&](vec2 root,float radius,int n){
        for(int i=0;i<n;++i){
            float a=dice(0,tau),r=std::sqrt(dice())*radius;
            vec2 p=root+vec2(std::cos(a),std::sin(a))*r+vec2(-.67f,.13f);
            float y=h(p);
            if(y<.034f||surface(p.x,p.y)>y+.009f||hexDist(p)<2.3f||stairZone(p))continue;
            if(pathWeight(p)>.54f&&dice()<.56f)continue;
            vec3 normal=normalAt(field,p);
            if(normal.y<.69f)continue;
            float size=dice(.49f,1.12f);
            put(autumnFloor,p,y+.005f,size,dice(0,tau));
            auto& leaf=autumnFloor.back();
            leaf.rotation=packed(quat(vec3(0,1,0),normal)*rotationOf(leaf));
        }
    };
    for(auto& t:g.layout.trees)litterPatch(horizontal(t.pose.posScale),2.72f,228);
    for(int j=0;j<3;++j)for(auto& plant:plants[j])if(plant.posScale.z<19)
        litterPatch(horizontal(plant.posScale),(j?3.7f:5.5f)*plant.posScale.w,j?351:1460);
}
} // namespace grove
