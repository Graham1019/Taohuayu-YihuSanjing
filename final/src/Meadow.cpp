#include "World.hpp"
#include <algorithm>
#include <cmath>

namespace grove {
namespace {
using namespace glm;
struct Brush {
    unsigned seed=7127;
    Mesh m;
    float rand(float a=0,float b=1){
        seed=seed*1664525u+1013904223u;
        return mix(a,b,float(seed>>8)/16777216.f);
    }
    unsigned vertex(vec3 p,vec3 n,vec3 c,float kind,float u=0){
        m.vertices.push_back({p,normalize(n),{u,0},c,kind});
        return unsigned(m.vertices.size()-1);
    }
    void face(unsigned a,unsigned b,unsigned c){m.indices.insert(m.indices.end(),{a,b,c});}
    void crown(vec3 p,float w,float h,vec3 tint,int sides,int mat){
        unsigned bottom=vertex(p,vec3(0,-1,0),tint*.57f,float(mat));
        for(int i=0;i<sides;++i) {
            float t=6.2831853f*i/sides;
            vec3 n(std::cos(t),0,-std::sin(t));
            float radial=w*rand(.76f,1.14f);
            float elevation=h*rand(.08f,.27f);
            vec3 d=n*radial+vec3(0,elevation,0);
            vertex(p+d,n+vec3(0,.55f,0),tint*rand(.66f,.98f),float(mat));
        }
        auto peak=vertex(p+vec3(.04f*w,h,.1f*w),vec3(0,1,.04f),tint*1.16f,float(mat));
        for(int i=0;i<sides;++i){
            auto x=bottom+1+i,y=bottom+1+(i+1)%sides;
            face(x,y,peak);face(bottom,y,x);
        }
    }
};
}
Mesh makePine(){
    Brush b;
    vec3 c(.11f,.26f,.217f);
    vec3 y(0,1,0);
    // Whorls of asymmetric, slightly drooping boughs roughen the distant silhouette.
    for(int j=0;j<7;++j){
        float h=.14f+.119f*j;
        float s=1.f-.118f*j;
        int sides=14-2*(j/3);
        auto base=b.vertex(h*y,y,c*.67f,Conifer);
        for(int i=0;i<sides;++i){
            float t=6.2831853f*i/sides+j*.62f;
            vec3 radial(cos(t),0,sin(t));
            float r=b.rand(.131f,.206f)*s*(i%2?.67f:1.f);
            vec3 p=radial*r+y*(h+b.rand(-.019f,.081f)*s);
            b.vertex(p,radial+.45f*y,c*b.rand(.69f,1.14f),Conifer);
        }
        auto top=b.vertex(y*(h+.2f+.066f*s),y,c*1.18f,Conifer);
        for(int i=0;i<sides;++i){
            auto a=base+1+i,z=base+1+(i+1)%sides;
            b.face(a,z,top);b.face(base,z,a);
        }
    }
    b.crown(vec3(0,-.13f,0),.041f,.58f,vec3(.14f,.12f,.085f),5,Conifer);
    return std::move(b.m);
}
Mesh makeHedge(){
    Brush b;
    for(int i=0;i<8;++i){
        float t=i*2.4f,r=i*.081f;
        vec3 c=vec3(.205f,.345f,.164f)*b.rand(.72f,1.18f);
        vec3 center=vec3(r*cos(t),.04f,r*sin(t));
        float w=b.rand(.31f,.56f);
        float h=b.rand(.44f,.87f)-.32f*r;
        auto k=unsigned(b.m.vertices.size());
        for(int a=0;a<5;++a){
            float theta=.05f+a*.757f;
            for(int j=0;j<10;++j){
                float angle=j*.62831853f+.39f*a;
                vec3 n(sin(theta)*cos(angle),cos(theta),-sin(theta)*sin(angle));
                vec3 p=center+n*vec3(w,h,w)*b.rand(.78f,1.15f);
                b.vertex(p,n,c*b.rand(.85f,1.23f)*(.88f+.34f*n.y),Understory);
                if(a){
                    unsigned l=k+(a-1)*10+j,m=k+(a-1)*10+(j+1)%10;
                    b.face(l,l+10,m+10);b.face(m+10,m,l);
                }
            }
        }
        for(int j=1;j<9;++j)b.face(k,k+j,k+j+1);
    }
    return std::move(b.m);
}
Mesh makeHerbs(){
    Brush b;
    vec3 y(0,1,0);
    for(int j=0;j<12;++j) {
        float a=j*2.39996f;
        vec3 n(std::cos(a),0,std::sin(a)),s=cross(n,y);
        vec3 green=vec3(.36f,.55f,.146f)*b.rand(.78f,1.19f);
        float w=b.rand(.008f,.017f),h=b.rand(.034f,.104f),r=b.rand(.046f,.115f);
        vec3 p=h*y+r*.56f*n;
        unsigned k=b.vertex(vec3(0),y,green*.31f,Grass);
        b.vertex(p-w*s,y-s*.58f,green,Grass,.5f);b.vertex(p+w*s,y+s*.58f,green,Grass,.5f);
        b.vertex(r*n+h*y*.84f,y+n*.28f,green*1.22f,Grass,1);
        b.face(k,k+1,k+2);b.face(k+1,k+3,k+2);
    }
    for(int j=0;j<3;++j) {
        float t=j*2.3999f;
        vec3 d(cos(t),0,sin(t)),s=cross(d,y);
        vec3 top=y*b.rand(.116f,.212f)+d*.052f;
        vec3 c(.41f,.53f,.16f);
        auto k=b.vertex(-.0011f*s,d,c,Grass);
        b.vertex(.0011f*s,d,c,Grass);b.vertex(top,d,c,Grass,1);b.face(k,k+1,k+2);
        vec3 n=normalize(y+d*.63f);
        for(int i=0;i<6;++i) {
            vec3 r=cos(i*1.0472f)*s+sin(i*1.0472f)*cross(n,s);
            vec3 side=cross(r,n);
            vec3 white(.97f,.92f,.76f);
            unsigned p=b.vertex(top,n,vec3(1,.68f,.19f),Herb,1);
            b.vertex(top+.012f*r-.004f*side+.002f*n,n,white,Herb,1);
            b.vertex(top+.012f*r+.004f*side+.002f*n,n,white,Herb,1);
            b.face(p,p+1,p+2);
        }
    }
    return std::move(b.m);
}
}
