#include <cstdio>
// Relative offsets and sizes from the first deployment, kept as a
// regression fixture after the affected building interiors were replaced.
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
using glm::vec2;
constexpr float pi=3.14159265358979323846f;
struct Frame {
    vec2 p,u,v;
    Frame(vec2 center,vec2 x):p(center),u(glm::normalize(x)),v(-u.y,u.x){}
    vec2 operator()(float a,float b)const{return p+u*a+v*b;}
    Frame move(float a,float b)const{return Frame((*this)(a,b),u);}
    Frame rotate(float r)const{return Frame(p,cosf(r)*u+sinf(r)*v);}
};
Frame readingRoom(){return Frame({-342.56f,-1039.71f},{1,-1});}
void survey(int id,Frame f,float width,float depth,int nx,int nz=2,bool passage=true){
    for(int k=0;k<4;k++){
        auto a=f.rotate(k*pi*.5f).move(0,(k%2?width:depth)*.5f);
        float w=(k%2)?depth:width;
        int n=k%2?nz:nx;
        for(int i=1;i<n;i++){
            if(passage&&k%2==0&&(i==n/2||i-1==n/2))continue;
            float dx=w/n;
            auto L=a.move(-.5f*w+(i-.5f)*dx,0).move(dx*.5f,0);
            auto R=a.move(-.5f*w+(i+.5f)*dx,0).move(-dx*.5f,0);
            float envelope=0;
            for(float x:{-.033f,.033f})for(float z:{-.0845f,.0845f})
                envelope=std::max(envelope,length(L(x,z)-R(x,z)));
            printf("%d,%f,%d,%d,%.8f,%.8f,%.8f,%.8f,%.9g,%.9g\n",id,width,k,i,L.p.x,L.p.y,R.p.x,R.p.y,length(L.p-R.p),envelope);
        }
    }
}
void hall(int id,Frame f,float w,float d){
    survey(id,f,w-1.4f,d-1.53f,std::max(3,2*int(w/8)+1));
}
int main(){
    printf("batch,width,wall,bay,xL,zL,xR,zR,centre_delta_m,max_corner_delta_m\n");
    survey(37,readingRoom().move(0,.5f),12.51f,7.19f,3);
    survey(37,readingRoom().move(0,.5f),13.015f,8.063f,3,2,false);
    hall(103,Frame({-1461.3f,-810.1f},{.079f,.997f}),25.11f,8.81f);
    hall(115,Frame({-873.16f,1341.24f},{.99f,-.14f}).rotate(.5f*pi),11.01f,9.25f);
    hall(267,Frame({-398.028f,451.81f},{-.471f,.882f}),19.886f,10.677f);
    hall(277,Frame({-371.69f,284.92f},normalize(vec2(.916f,.401f))),15.75f,13.281f);
}
