// Measure a straight reach beneath a real stone arch. Clip every solid
// triangle in the bridge's horizontal frame, then evaluate extrema of
// its (linear) height over the clipped polygon. A long barrel or branch
// can intersect the reach without having a single vertex inside it.
#pragma once
#include "West.hpp"
#include "geo/Geo.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <tuple>
#include <glm/gtc/quaternion.hpp>

namespace channel {
struct Reach {
    using Point=glm::vec3;
    using Polygon=std::array<Point,8>;
    const wl::Span& arch;
    float beam,radius;
    float bed=-1e4f,soffit=1e4f;
    unsigned count=0;
    int pinch=0,low=0;
    // p.x runs along the bridge, p.z through the opening.
    Point local(Point p)const{
        auto d=wl::xz(p)-arch.center;
        return {dot(arch.axis,d),p.y,arch.axis.x*d.y-arch.axis.y*d.x};
    }
    static int clip(const Polygon& vertices,int n,Polygon& output,int axis,float k,float edge){
        int m=0;
        if(n==0)return 0;
        auto a=vertices[n-1];
        float da=k*a[axis]-edge;
        for(int j=0;j<n;++j){
            auto b=vertices[j];
            float db=k*b[axis]-edge;
            if((da>0)!=(db>0)){
                float t=da/(da-db);
                output[m++]=a+t*(b-a);
            }
            if(db<=0)output[m++]=b;
            a=b;da=db;
        }
        return m;
    }
    void triangle(Point a,Point b,Point c,int code){
        if(std::min({a.x,b.x,c.x})>beam||std::max({a.x,b.x,c.x})< -beam||
           std::min({a.z,b.z,c.z})>radius||std::max({a.z,b.z,c.z})< -radius)return;
        Polygon p{{a,b,c}},q;
        int n=clip(p,3,q,0,1,beam);
        n=clip(q,n,p,0,-1,beam);
        n=clip(p,n,q,2,1,radius);
        n=clip(q,n,p,2,-1,radius);
        if(!n)return;
        ++count;
        float bottom=p[0].y,top=bottom;
        for(int j=1;j<n;++j){
            bottom=std::min(bottom,p[j].y);
            top=std::max(top,p[j].y);
        }
        if(top<0){if(top>bed){bed=top;low=code;}}
        else if(bottom<soffit){soffit=bottom;pinch=code;}
    }
    void mesh(const wl::Mesh& m,int code,const wl::Instance* placement=nullptr){
        const glm::quat r=placement?glm::quat(placement->rotation.w,glm::vec3(placement->rotation)):
                                 glm::quat(1,0,0,0);
        auto v=[&](size_t i){
            auto p=m.vertices[m.indices[i]].p;
            if(placement)p=glm::vec3(placement->posScale)+r*p*placement->posScale.w;
            return local(p);
        };
        for(size_t i=0;i+2<m.indices.size();i+=3){
            int k=int(m.vertices[m.indices[i]].kind);
            // Waterborne litter, animals and animated boats are not
            // terrain or architectural obstructions. Include the roots
            // and branches down to the last authored LOD, at rest.
            if(k==wl::Drifter||k==wl::Fish||k==wl::Bird||k==wl::Hull||k==49)continue;
            triangle(v(i),v(i+1),v(i+2),code);
        }
    }
    void measure(const wl::Model& m){
        for(size_t i=0;i<m.batches.size();++i)mesh(m.batches[i].mesh,int(i)+1);
        for(size_t i=0;i<m.groups.size();++i){
            auto& g=m.groups[i];
            for(auto& plant:g.instances){
                float reach=(g.radius+length(g.center))*plant.posScale.w;
                auto p=local(Point(plant.posScale));
                if(std::abs(p.x)>beam+reach||std::abs(p.z)>radius+reach)continue;
                for(auto& b:g.levels)mesh(b.mesh,-int(i)-1,&plant);
            }
        }
    }
};

// This is a virtual cross section of each fixed bridge, not a suggested
// ferry route. Boats and banks in the running world keep their own paths.
inline bool check(const wl::Model& model){
    bool good=true;
    constexpr const char* names[]={"Yingbo","Suolan","Wangshan","Yadi",
                                   "Dongpu","Kuahong","Jindai","Duanqiao"};
    static_assert(sizeof(names)/sizeof(*names)==std::tuple_size<decltype(wl::spans)>::value);
    for(size_t i=0;i<wl::spans.size();++i){
        Reach r{wl::spans[i],1.42f,20.f};
        r.measure(model);
        std::printf("channel %s clipped=%u bed_m=%.6f soffit_m=%.6f low_id=%d high_id=%d\n",
                    names[i],r.count,r.bed,r.soffit,r.low,r.pinch);
        // Both waterline crossings and a missing bed or arch are
        // failures. The lowest foliage counts at its undeformed height.
        good=good&&r.bed> -10.f&&r.bed<-.30f&&r.soffit>2.f&&r.soffit<5.f;
    }
    return good;
}
} // namespace channel

