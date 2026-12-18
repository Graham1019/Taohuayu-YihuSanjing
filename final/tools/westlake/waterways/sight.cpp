// Offline LOS check. No GL context or shader. Read probes from stdin and
// evaluate against the actual model, including foliage as an opaque envelope.
#include "West.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace glm;
namespace {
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
    if(t<=.11||t>=r.distance)return;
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
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    wl::World w;w.build(argv[1]);
    // Test the runtime trajectory and orientation, independently of the Python
    // parameterisation. Global t never comes from the CPU wall clock.
    const auto& skiffs=w.model.groups.at(w.scullGroup);
    std::ofstream states("states.tsv");
    states<<std::setprecision(10);
    for(unsigned sec=0;sec<=600;sec++){
        w.animate(float(sec));
        for(unsigned i=1;i<skiffs.instances.size();i++){
            const auto& ins=skiffs.instances[i];
            vec4 q=ins.rotation,p=ins.posScale;
            vec3 f=quat(q.w,q.x,q.y,q.z)*vec3(1,0,0);
            states<<sec<<" "<<i-1<<" "<<p.x<<" "<<p.z<<" "<<f.x<<" "<<f.z<<" "<<ins.info.x<<" "<<p.y<<"\n";
        }
    }
    w.animate(0);
    std::ofstream local("hull.f32",std::ios::binary);
    for(auto group:{w.scullGroup,w.shadeGroup})for(auto& level:w.model.groups.at(group).levels)for(auto& v:level.mesh.vertices){
        const float row[]={v.p.x,v.p.y,v.p.z,v.part};
        local.write(reinterpret_cast<const char*>(row),sizeof row);
    }
    std::ifstream points("points.f32",std::ios::binary);
    std::ofstream samples("samples.f32",std::ios::binary);
    vec2 point;
    while(points.read(reinterpret_cast<char*>(&point),sizeof point)){
        const float row[]={wl::ground(point),wl::bankDistance(point)};
        samples.write(reinterpret_cast<const char*>(row),sizeof row);
    }
    // Replay the default outgoing passenger trip at 60 Hz. Every 100 ms
    // record unobstructed-frustum candidates before material/haze tests.
    grove::Controls input;
    input.camera.eye=w.cruise.dock[0];
    auto trip=w.cruise;
    trip.board(input,false);
    std::ofstream encounter("encounters.tsv");
    encounter<<std::setprecision(10);
    for(int frame=0;frame<=60*360;frame++){
        if(frame%6==0){
            float sec=float(frame)/60.f;
            w.animate(sec);
            auto& c=input.camera;
            vec3 f=c.forward(),r=c.right(),u=cross(r,f);
            float tangent=tan(radians(c.fov)*.5f);
            float bias=clamp(tangent/.472f,.35f,1.247f);
            for(unsigned i=1;i<skiffs.instances.size();i++){
                auto& ship=skiffs.instances[i];
                vec3 delta=vec3(ship.posScale)-c.eye;
                float d=length(delta);
                delta.y+=.8f;
                float z=dot(f,delta);
                if(z<1.f)continue;
                float x=.5f+.5f*dot(r,delta)/(z*tangent*16.f/9.f);
                float y=.5f-.5f*dot(u,delta)/(z*tangent);
                if(x<0||x>1||y<0||y>1)continue;
                if(d-skiffs.radius>=skiffs.levels.back().far/bias)continue;
                encounter<<sec<<" "<<i-1<<" "<<trip.distance<<" "<<d<<" "<<x<<" "<<y<<"\n";
            }
            if(!trip.automatic&&trip.docked())break;
        }
        trip.pilot(input,1.f/60.f);
    }
    w.animate(0);
    std::ofstream crown("liveviews.tsv");
    crown<<std::setprecision(10);
    for(auto& v:w.model.views){
        crown<<v.id<<" "<<v.eye.x<<" "<<v.eye.y<<" "<<v.eye.z
            <<" "<<v.target.x<<" "<<v.target.y<<" "<<v.target.z<<" "<<v.fov<<"\n";
    }
    std::ofstream cruise("livecruise.tsv");
    cruise<<std::setprecision(10);
    auto cr=w.cruise;
    for(unsigned i=0;i<=unsigned(std::ceil(20.f*cr.metres.back()));i++){
        cr.distance=std::min(float(i)*.05f,cr.metres.back());cr.sample();
        cruise<<cr.distance<<" "<<cr.position.x<<" "<<cr.position.y<<"\n";
    }
    std::vector<Static> meshes;
    for(const auto& batch:w.model.batches){
        vec3 lo(1.e7f),hi(-1.e7f);
        for(const auto& v:batch.mesh.vertices){
            lo=min(lo,v.p);hi=max(hi,v.p);
        }
        vec3 half=(hi-lo)*.5f+vec3(.24f);
        meshes.push_back({(lo+hi)*.5f,half,length(half),&batch});
    }
    std::ofstream obstacles("obstacles.tsv");
    obstacles<<std::setprecision(10);
    for(const auto& wall:w.model.walls)if(wall.top>-.5f&&wall.bottom<2.7f)
        obstacles<<"W "<<wall.a.x<<" "<<wall.a.y<<" "<<wall.b.x<<" "<<wall.b.y<<" "<<wall.radius<<"\n";
    for(const auto& deck:w.model.decks)
        obstacles<<"D "<<deck.center.x<<" "<<deck.center.y<<" "<<deck.u.x<<" "<<deck.u.y<<" "<<deck.halfSize.x<<" "<<deck.halfSize.y<<"\n";
    std::ofstream obst("instances.f32",std::ios::binary);
    for(const auto& g:w.model.groups){
        if(&g==&w.model.groups.at(w.heronGroup))continue; // air routes are checked separately
        for(const auto& ins:g.instances){
            if(&g==&w.model.groups.at(w.shadeGroup)||(&g==&skiffs && &ins!=&skiffs.instances.front()))continue;
            auto q=ins.rotation;
            auto p=ins.posScale;
            vec3 a=vec3(p)+quat(q.w,q.x,q.y,q.z)*(p.w*g.center);
            float r=p.w*g.radius+.38f;
            if(a.y-r>2.7f||a.y+r<-.5f||std::abs(a.x)>1350+r||std::abs(a.z)>1400+r)continue;
            const float row[]={a.x,a.z,r};
            obst.write(reinterpret_cast<const char*>(row),sizeof row);
        }
    }
    std::ofstream out("rays.tsv");
    out<<std::setprecision(9);
    std::string id,cam;double sec,x,z,dx,dz;
    while(std::cin>>id>>cam>>sec>>x>>z>>dx>>dz){
        w.animate(float(sec));
        dvec3 origin=w.views.at(cam).eye;
        double vf=std::tan(radians(double(w.views.at(cam).fov))*.5);
        double lensBias=std::clamp(vf/.472,.35,1.247);
        for(const auto& a:std::array<dvec2,5>{{{-3.,.4},{0.,.42},{3.,.4},{-.9,1.05},{-1.2,1.5}}}){
            dvec3 target{x+dx*a.x,a.y,z+dz*a.x};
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
                    if(&g==&w.model.groups.at(w.shadeGroup)||(&g==&skiffs && &ins!=&skiffs.instances.front()))continue;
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
            out<<id<<" "<<cam<<" "<<sec<<" "<<a.x<<" "<<a.y<<" "<<r.hit<<" "<<r.distance<<" "<<distance(origin,target)<<"\n";
        }
    }
}
