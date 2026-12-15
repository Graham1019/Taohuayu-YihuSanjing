#include "Controls.hpp"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace grove {
using namespace glm;
void CameraPose::look(vec3 from,vec3 to,float degrees){
    vec3 delta=normalize(to-from);
    eye=from; yaw=std::atan2(delta.x,-delta.z);
    pitch=std::asin(clamp(delta.y,-.9998f,.9998f));fov=degrees;
}
vec3 CameraPose::forward()const{return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};}
vec3 CameraPose::right()const{return {std::cos(yaw),0,std::sin(yaw)};}
mat4 CameraPose::matrix(float aspect)const{
    // Keep sub-centimetre precision for the flower views and enough depth for aerial surveys.
    return perspective(radians(fov),aspect,eye.y>18?.16f:.018f,std::max(430.f,eye.y*4.6f))
           *lookAt(eye,eye+forward(),vec3(0,1,0));
}
void CameraPose::confine(const HeightField& f){
    float bound=.5f*f.config().size-1;
    eye.x=clamp(eye.x,-bound,bound);eye.z=clamp(eye.z,-bound,bound);
    eye.y=clamp(eye.y,f.heightAt(eye.x,eye.z).value()+.085f,350.f);
    pitch=clamp(pitch,-1.545f,1.545f);
    yaw=std::remainder(yaw,6.283185307f);
}
CameraPose viewFor(int id,const Garden& g,float time,vec3 hand){
    CameraPose c;
    auto& layout=g.layout;
    const auto& stone=layout.stone;
    vec3 origin(stone.posScale);
    quat facing=rotationOf(stone);
    auto local=[&](vec3 p){return origin+facing*p;};
    if(id==2) c.look({.32f,1.86f,7.27f},{2.5f,2.31f,.12f},45.f);
    else if(id==5)c.look(local({.04f,1.61f,4.72f}),local({0,1.48f,.24f}),44.f);
    else if(id==6)c.look(local({.86f,1.86f,1.24f}),local({-.044f,1.6f,.39f}),39.f);
    else if(id==7) {
        auto center=(layout.low+layout.high)*.5f;
        vec3 size=layout.high-layout.low;
        float scale=std::max({8.f,size.x*.68f,size.z*1.03f});
        c.look(center+vec3(.1f,.84f,.92f)*scale,center,48.f);
    } else if(id==0)c.look({.62f,.29f,4.16f},{2.12f,.08f,.43f},42);
    else if(id==3||id==4||id==8||id==9||id==10||id==11) {
        bool flower=id==3||id==8||id==10;
        const auto& a=flower?layout.flowers.at(g.macro):layout.leaves.at(g.leaf);
        vec3 p(a.posScale);
        p+=sway(p,a.misc.x,a.misc.y,time,hand);
        quat q=rotationOf(a);
        vec3 direction=id>=10?vec3(.08f,.14f,1):id==8?vec3(.27f,-1,-.12f):
                       id==9?vec3(-.12f,-1,.18f):vec3(.09f,1,.24f);
        vec3 target=p+q*(flower?vec3(0,.011f,0):vec3(.074f,.008f,0))*a.posScale.w;
        c.look(target+q*normalize(direction)*(id==8?.223f:flower?.255f:.282f)*a.posScale.w,target,38);
    } else c.look({.22f,1.91f,10.78f},{.07f,2.12f,.36f},43.f);
    c.confine(g.field);
    return c;
}
vec3 keyLight(int id,const Garden& g){
    if(id==1)return normalize(vec3(-.78f,.56f,.64f));
    if(id==2)return normalize(rotationOf(g.layout.flowers.at(g.macro))*vec3(.42f,-1.f,.23f));
    if(id==3)return normalize(rotationOf(g.layout.leaves.at(g.leaf))*vec3(.34f,-1.f,.23f));
    return normalize(vec3(-.78f,1.02f,.58f));
}
void Controls::clearPointer(){
    left=right=sampled=false;
    dx=dy=windX=windY=scroll=0;
}
void Controls::cancelAll(){
    clearPointer();
    forward=back=west=east=shift=lift=lower=false;
}
void Controls::button(bool wind,bool down,double px,double py) {
    if(!focused)return;
    if(wind){
        right=down;
        left=false; // Rotation needs a new left press after the wind has taken priority.
    }else if(!right)left=down;
    else return;
    if(wind&&down)dx=dy=0;
    x=px;y=py;sampled=true;
}
void Controls::motion(double px,double py){
    if(focused&&sampled&&right){
        windX+=px-x;windY+=py-y;
    }else if(focused&&sampled&&left){
        dx+=px-x;dy+=py-y;
    }
    x=px;y=py;sampled=true;
}
WindInput Controls::step(double dt,const HeightField& field,double gestureSeconds){
    if(!focused){cancelAll();return {};}
    double w=std::max(width,1),h=std::max(height,1);
    bool macro=camera.fov<=38.5f;
    if(!right&&(dx!=0||dy!=0)) {
        if(shift) {
            float scale=macro?.4f:5.f;
            camera.eye+=scale*(-float(dx/h)*camera.right()+float(dy/h)*normalize(cross(camera.right(),camera.forward())));
        }else{
            camera.yaw+=float(dx/w)*3.3f;
            camera.pitch-=float(dy/h)*2.2f;
        }
    }
    vec3 wish=camera.forward()*float(int(forward)-int(back))+camera.right()*float(int(east)-int(west))
             +vec3(0,int(lift)-int(lower),0);
    if(length(wish)>.001f)camera.eye+=normalize(wish)*float(dt)*(macro?.33f:3.4f);
    camera.eye+=camera.forward()*float(std::clamp(scroll,-5.,5.))*(macro?.024f:.44f);
    camera.confine(field);
    // Down, movement and release can all arrive in the same event pump.
    const double ratio=gestureSeconds>dt?dt/gestureSeconds:1.;
    WindInput input{!paused&&(right||windX!=0||windY!=0),windX*ratio,windY*ratio,width,height,camera.forward(),camera.right()};
    dx=dy=windX=windY=scroll=0;
    return input;
}
}
