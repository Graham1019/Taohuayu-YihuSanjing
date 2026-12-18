#pragma once
#include "West.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <array>
#include <limits>
#include <tuple>
namespace check {
using namespace wl;
using P=glm::dvec3;
using V=glm::dvec2;
using U=uint32_t;
using Tri=std::array<P,3>;
constexpr double eps=1e-9;
inline double sq(P a){return dot(a,a);}
inline double sq(V a){return dot(a,a);}
inline V flat(P p){return {p.x,p.z};}
struct Box {
    P a{1e9},b{-1e9};
    void grow(P p){a=min(p,a);b=max(p,b);}
    void pad(double d){a-=P(d);b+=P(d);}
    double distance2(P p)const{return sq(max(max(p-b,a-p),P(0)));}
    bool overlap(const Box& s)const{return all(lessThanEqual(a,s.b))&&all(greaterThanEqual(b,s.a));}
};
inline Box box(Tri t){return {min(t[0],min(t[1],t[2])),max(t[0],max(t[1],t[2]))};}
inline double lerp01(double v){return std::clamp(v,0.,1.);}
// Closest points on closed segments. The parallel and point cases don't
// require normalization, so tiny eyebrow slats can use the same routine.
template<class T> inline double segment2(T a,T b,T c,T d){
    T u=b-a,v=d-c,w=a-c;
    double A=sq(u),B=dot(u,v),C=sq(v),D=dot(u,w),E=dot(v,w);
    if(A<=1.e-22)return sq(w-v*(C>1.e-22?lerp01(E/C):0.));
    double denom=A*C-B*B;
    double s=denom>1.e-14*A*C?lerp01((B*E-C*D)/denom):0.;
    double t=C>1.e-22?lerp01((E+s*B)/C):0.;
    s=lerp01((t*B-D)/A);
    return sq(w+s*u-t*v);
}
inline double pointTriangle2(P q,Tri t){
    P a=t[0],b=t[1],c=t[2],ab=b-a,ac=c-a,n=cross(ab,ac),d=q-a;
    double N=sq(n);
    if(N>1.e-28){
        double v=dot(cross(d,ac),n),w=dot(cross(ab,d),n);
        if(v>=0&&w>=0&&v+w<=N){double z=dot(n,d);return z*z/N;}
    }
    return std::min({segment2(q,q,a,b),segment2(q,q,b,c),segment2(q,q,c,a)});
}
struct Poly {
    P p[16];int n=0;
    void push(P q){p[n++]=q;}
    // Half-space with inward pointing normal. Coordinates remain camera relative.
    void cut(P normal,double k){
        if(!n)return;
        Poly v;
        P q=p[n-1];double u=dot(q,normal)+k;
        for(int i=0;i<n;i++){
            P r=p[i];double z=dot(r,normal)+k;
            if((u<0)!=(z<0))v.push(q+(r-q)*(u/(u-z)));
            if(z>=0)v.push(r);
            q=r;u=z;
        }
        *this=v;
    }
};
struct Camera {
    P eye,r,u,f;
    double near,w,h,diag;
    std::array<P,4> corners;
    explicit Camera(CameraPose c,double aspect){
        eye=c.eye;f=normalize(P(c.forward()));r=normalize(P(c.right()));u=normalize(cross(r,f));
        near=nearClip(c.eye.y);
        h=near*tan(glm::radians(double(c.fov))*.5);w=h*aspect;
        diag=sqrt(near*near+w*w+h*h);
        corners={P(-w,-h,near),P(w,-h,near),P(w,h,near),P(-w,h,near)};
    }
    P local(P p)const{p-=eye;return {dot(p,r),dot(p,u),dot(p,f)};}
    P world(P p)const{return eye+r*p.x+u*p.y+f*p.z;}
    // Clip to the actual view pyramid. Objects between the eye and the near
    // rectangle are reported independently of exact plane intersections.
    bool cone(Tri t,P& witness)const{
        Poly v;for(auto p:t)v.push(p);
        v.cut({0,0,-1},near);v.cut({0,0,1},0);
        v.cut({1,0,w/near},0);v.cut({-1,0,w/near},0);
        v.cut({0,1,h/near},0);v.cut({0,-1,h/near},0);
        if(!v.n)return false;
        witness=world(v.p[0]);return true;
    }
    // Minimum Euclidean clearance, with a positive upper bound. In the
    // non-intersecting case a closest feature pair is a vertex/face or edge/edge.
    double planeDistance2(Tri t,double upper,P& witness)const{
        double best=upper;
        double lo=std::min({t[0].z,t[1].z,t[2].z})-near;
        double hi=std::max({t[0].z,t[1].z,t[2].z})-near;
        if((lo>0&&lo*lo>best)||(hi<0&&hi*hi>best))return upper;
        if(lo<=eps&&hi>=-eps){
            Poly v;for(auto p:t)v.push(p);
            v.cut({1,0,0},w);v.cut({-1,0,0},w);v.cut({0,1,0},h);v.cut({0,-1,0},h);
            if(v.n){
                P a=v.p[0],b=a;
                for(int j=1;j<v.n;j++){
                    if(v.p[j].z<a.z)a=v.p[j];
                    if(v.p[j].z>b.z)b=v.p[j];
                }
                if(a.z<=near+eps&&b.z>=near-eps){
                    witness=world(b.z-a.z<eps?a:a+(b-a)*lerp01((near-a.z)/(b.z-a.z)));
                    return 0;
                }
            }
        }
        for(auto p:t)best=std::min(best,sq(p-clamp(p,corners[0],corners[2])));
        for(int j=0;j<4;++j){
            P q=corners[j],e=corners[(j+1)%4];
            best=std::min(best,pointTriangle2(q,t));
            for(int i=0;i<3;i++)best=std::min(best,segment2(q,e,t[i],t[(i+1)%3]));
        }
        return best;
    }
    double lowPoint()const{return eye.y+f.y*near-std::abs(u.y)*h-std::abs(r.y)*w;}
};
struct Barrier {
    V a,b;
    double r,lo,hi;
    unsigned id;
    explicit Barrier(const WallSegment& v,unsigned i):a(v.a),b(v.b),r(v.radius),lo(v.bottom),hi(v.top),id(i){}
    double eyeGap(P p)const{
        V o=flat(p);
        double horiz=sqrt(segment2(o,o,a,b))-r,vert=std::max(lo-p.y,p.y-hi);
        return std::max(horiz,vert)<=0?std::max(horiz,vert):std::hypot(std::max(horiz,0.),std::max(vert,0.));
    }
    bool contains(const Camera& c)const{
        // Intersect the finite near rectangle with the capsule height slab.
        Poly v;for(P p:c.corners)v.push(c.world(p));
        v.cut(P(0,-1,0),hi);v.cut(P(0,1,0),-lo);
        if(!v.n)return false;
        double mn=1e20,mx=-1e20,signedArea=0;
        for(int i=0;i<v.n;i++){
            V p=flat(v.p[i]),q=flat(v.p[(i+1)%v.n]);
            if(segment2(p,q,a,b)<=r*r)return true;
            double side=(q.x-p.x)*(a.y-p.y)-(q.y-p.y)*(a.x-p.x);
            mn=std::min(mn,side);mx=std::max(mx,side);signedArea+=side;
        }
        return std::abs(signedArea)>1.e-13&&(mn>=0||mx<=0);
    }
};
}
