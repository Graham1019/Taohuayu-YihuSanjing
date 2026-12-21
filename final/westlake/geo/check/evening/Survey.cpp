// Offline shoreline survey. Build only the CPU world, no GL initialization.
#include "West.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace glm;
using namespace wl;
// Resolve the production hook before the archive, so that its own posts
// and light sources never veto the reference sites during a rebuild.
namespace wl { void shoreLamps(Model&) {} }
namespace {
std::ofstream out(const char* path){
    std::ofstream f(path);
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<std::setprecision(10);
    return f;
}
void dump(const World& w){
    auto pathsFile=out("paths.tsv"),roots=out("roots.tsv"),views=out("views.tsv");
    auto barriers=out("walls.tsv"),decks=out("decks.tsv"),lamps=out("lights.tsv");
    size_t n=0;
    for(auto& p:paths())
        pathsFile<<n++<<" "<<p.a.x<<" "<<p.a.y<<" "<<p.b.x<<" "<<p.b.y<<" "<<p.width<<" "<<p.route<<"\n";
    for(auto& p:w.model.roots)
        roots<<p.x<<" "<<p.y<<" "<<p.z<<" "<<p.w<<"\n";
    for(auto& v:w.model.views)
        views<<v.id<<" "<<v.eye.x<<" "<<v.eye.y<<" "<<v.eye.z<<" "<<v.target.x<<" "<<v.target.y<<" "<<v.target.z<<" "<<v.fov<<"\n";
    for(auto& b:w.model.walls)
        barriers<<b.a.x<<" "<<b.a.y<<" "<<b.b.x<<" "<<b.b.y<<" "<<b.radius<<" "<<b.bottom<<" "<<b.top<<"\n";
    for(auto& b:w.model.decks)
        decks<<b.center.x<<" "<<b.center.y<<" "<<b.u.x<<" "<<b.u.y<<" "<<b.halfSize.x<<" "<<b.halfSize.y<<"\n";
    for(auto& batch:w.model.batches)
        for(auto& v:batch.mesh.vertices)if(v.kind==Lantern)
            lamps<<v.p.x<<" "<<v.p.y<<" "<<v.p.z<<"\n";
}
void candidates(const World& w){
    auto output=out("verges.tsv");
    for(size_t idx=0;idx<paths().size();++idx){
        const auto& edge=paths()[idx];
        if(edge.route!=3||edge.width>7.f)continue;
        float length=distance(edge.b,edge.a);
        if(length<1.f)continue;
        int n=int(std::ceil(length/.85f));
        for(int j=0;j<n;j++){
            float u=(j+.5f)/n;
            vec2 center=mix(edge.a,edge.b,u);
            if(!((center.x>310 && center.x<1260 && center.y<1000 && center.y>-2200) ||
                 (center.x>-1420 && center.x<320 && center.y<-1210 && center.y>-2210)))continue;
            if(bankDistance(center)<.7f||bankDistance(center)>18.f)continue;
            for(float side:{-1.f,1.f}){
                vec2 along=normalize(edge.b-edge.a)*side;
                vec2 lake(-along.y,along.x);
                vec2 p=center+lake*(edge.width*.5f+.71f);
                float y=ground(p), bank=bankDistance(p), path=pathDistance(p);
                if(y<.66f||y>5.f||path<.58f||bank<1.03f||bank>12.f)continue;
                if(!w.clear(p,y)||!w.clear(center,ground(center))||w.surface(p)>y+.012f||w.shelter(at(p,y+.3f)))continue;
                float feet=y;
                if(distance(w.walk(p,center-p,feet),center)>.04f)continue;
                float rise=0;
                for(float x:{-.38f,0.f,.38f})for(float z:{-.38f,0.f,.38f}){
                    auto q=p+along*x+lake*z;
                    rise=std::max(rise,std::abs(ground(q)-y));
                }
                if(rise>.125f)continue;
                unsigned mask=0;
                float front=100;
                for(int r=-2;r<=2;r++){
                    float a=r*.32f;
                    vec2 ray=lake*std::cos(a)+along*std::sin(a);
                    float wet=100;
                    bool open=true;
                    for(float d=.5f;d<=75;d+=(d<18?.5f:1.5f)){
                        float bed=ground(p+ray*d);
                        if(bed<-.12f)wet=std::min(wet,d);
                        if((bed>.04f&&wet<d)||(d>=17.f&&wet>17.f)||bed>y+.42f){open=false;break;}
                    }
                    if(open&&wet<17.f){mask|=1u<<(r+2);front=std::min(front,wet);}
                }
                if(!mask)continue;
                output<<idx<<" "<<j<<" "<<p.x<<" "<<p.y<<" "<<along.x<<" "<<along.y<<" "<<y<<" "<<bank<<" "<<path<<" "<<rise<<" "<<mask<<" "<<front<<"\n";
            }
        }
    }
}
struct Ray {
    dvec3 eye,unit;
    double distance;
    int hit = -1;
};
Ray ray(dvec3 a, dvec3 b) {
    return {a,normalize(b-a),distance(a,b)-.01};
}
bool nearRay(const Ray& r,dvec3 p,double radius){
    dvec3 v=p-r.eye;
    dvec3 a=v-std::clamp(dot(v,r.unit),0.,r.distance)*r.unit;
    return dot(a,a)<=radius*radius;
}
void triangle(Ray& r, dvec3 a, dvec3 b, dvec3 c, int material){
    dvec3 ab=b-a, ac=c-a, d=r.eye-a;
    dvec3 h=cross(r.unit,ac);
    double den=dot(ab,h);
    if(std::abs(den)<1.e-10)return;
    double u=dot(d,h)/den;
    if(u<0||u>1)return;
    dvec3 j=cross(d,ab);
    double v=dot(r.unit,j)/den;
    if(v<0||u+v>1)return;
    double t=dot(ac,j)/den;
    if(t<=.007||t>=r.distance)return;
    r.distance=t;r.hit=material;
}
void trace(Ray& r, const wl::Mesh& mesh){
    const auto& idx=mesh.indices;
    for(size_t i=0;i+2<idx.size();i+=3){
        auto& a=mesh.vertices[idx[i]];
        auto& b=mesh.vertices[idx[i+1]];
        auto& c=mesh.vertices[idx[i+2]];
        triangle(r,a.p,b.p,c.p,int(a.kind));
    }
}
struct Static {
    dvec3 center, half;
    double radius;
    const wl::Batch* batch;
};

void audit(const World& w){
    std::vector<Static> meshes;
    for(const auto& batch:w.model.batches){
        vec3 lo(1.e7f),hi(-1.e7f);
        for(const auto& v:batch.mesh.vertices){
            lo=min(lo,v.p);hi=max(hi,v.p);
        }
        vec3 half=(hi-lo)*.5f+vec3(.24f);
        meshes.push_back({(lo+hi)*.5f,half,length(half),&batch});
    }

    auto visible=[&](dvec3 origin,dvec3 target,double fov=52.){
        double lensBias=std::clamp(std::tan(radians(fov)*.5)/.472,.35,1.247);
        Ray r=ray(origin,target);
        for(const auto& m:meshes){
            if(!nearRay(r,m.center,m.radius))continue;
            auto db=max(abs(origin-m.center)-m.half,dvec3(0));
            double dist=length(dvec2(db.x,db.z));
            if(dist<m.batch->near||dist>=m.batch->far)continue;
            trace(r,m.batch->mesh);
        }
        for(auto& g:w.model.groups){
            if(g.levels.empty())continue;
            for(auto& ins:g.instances){
                dvec3 p=ins.posScale;
                double s=ins.posScale.w;
                dquat q(ins.rotation.w,ins.rotation.x,ins.rotation.y,ins.rotation.z);
                if(s<1.e-6||!nearRay(r,p+q*(s*dvec3(g.center)),g.radius*s+.38))continue;
                double d=std::max(.0,distance(origin,p)-s*g.radius);
                if(g.levels.size()>1)d*=lensBias;
                for(const auto& l:g.levels)if(d>=l.near&&d<l.far){
                    Ray local{conjugate(q)*(r.eye-p)/s,conjugate(q)*r.unit,r.distance/s};
                    trace(local,l.mesh);
                    if(local.hit>=0){r.distance=local.distance*s;r.hit=local.hit;}
                    break;
                }
            }
        }
        return r.hit<0;
    };
    std::ifstream file("targets.tsv");
    if(!file)throw std::runtime_error("Expected targets.tsv");
    auto output=out("rays.tsv");
    std::string name;
    int idx;
    vec2 p,along;
    float h;
    while(file>>name>>idx>>p.x>>p.y>>along.x>>along.y>>h){
        const float y=ground(p);
        const vec2 lake(-along.y,along.x);
        const dvec3 source=at(p,y+h);
        float step=pathDistance(p);
        if(!w.clear(p,y)||std::abs(y-w.surface(p))>.012f||step<.58f||bankDistance(p)<1.f)
            throw std::runtime_error("Rounded position is invalid");
        // Trace the pole itself using five short vertical rays. Low turf is
        // allowed below the plinth. Treat leaf cards as opaque.
        unsigned pole=0;
        for(auto q:{p,p+.14f*lake,p-.14f*lake,p+.14f*along,p-.14f*along}){
            if(visible(at(q,y+.24f),at(q,y+h+.42f)))++pole;
        }
        unsigned lakeMask=0;
        float depth=100.f;
        for(int j=-2;j<=2;++j){
            auto q=p+54.f*(std::cos(j*.32f)*lake+std::sin(j*.32f)*along);
            depth=std::min(depth,-ground(q));
            if(visible(at(q,1.48f),source))lakeMask|=1u<<(2+j);
        }
        unsigned reflected=0;
        // Unobstructed line down to a calm-water specular point. The
        // submerged part of a reflected camera ray is not tested.
        vec2 mirror=p+lake*(54.f*float(source.y)/(1.48f+float(source.y)));
        if(ground(mirror)<-.32f&&visible(at(mirror,.02f),source))reflected=1;
        unsigned distant=0;
        for(int j=0;j<3;j++){
            // Independent broad-water observers. These bearings are not
            // proposed new camera bookmarks.
            auto eye=(name[0]=='N'&&name[1]<'4')?
                std::array<vec3,3>{{{-691,1.6f,-1266},{-376,1.6f,-1411},{-146,1.6f,-1647}}}[j]:
                std::array<vec3,3>{{{-21,1.6f,-1070},{-193,1.6f,-405},{221,1.6f,-754}}}[j];
            if(ground(xz(eye))<-.35f&&visible(eye,source))distant|=1u<<j;
        }
        output<<name<<" "<<idx<<" "<<y<<" "<<bankDistance(p)<<" "<<step<<" "<<pole<<" "
              <<lakeMask<<" "<<reflected<<" "<<depth<<" "<<distant<<"\n";
    }
}

}
int main(int argc,char** argv)try{
    if(argc!=3)throw std::runtime_error("Usage: survey_probe assetdir sample|audit");
    World w;w.build(argv[1]);
    if(std::string(argv[2])=="audit")audit(w);else{dump(w);candidates(w);}
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
