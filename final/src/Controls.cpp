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
    float bound=f.config().heightFunction?117.f:.5f*f.config().size-1;
    eye.x=clamp(eye.x,-bound,bound);eye.z=clamp(eye.z,-bound,bound);
    eye.y=clamp(eye.y,std::max(f.config().heightFunction?.105f:-100.f,f.heightAt(eye.x,eye.z).value_or(-10.f)+.085f),350.f);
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
    if(g.island&&id==1)c.look({.05f,28.2f,69.f},{0,2.08f,0},23.27f);
    else if(g.island&&id==0)c.look({-2.1f,.53f,13.42f},{.04f,1.52f,-2.24f},55);
    else if(g.island&&id==2)c.look({-13.56f,2.52f,5.07f},{-14.26f,2.75f,2.f},56.f);
    else if(g.island&&id==7)c.look({-19.45f,18.94f,-32.76f},{.3f,2.48f,-.61f},42);
    else if(g.island&&id==12)c.look({5.93f,2.83f,3.62f},{0,5.26f,-4.3f},59);
    else if(g.island&&id==13)c.look({-.37f,6.19f,-4.79f},{5.94f,3.4f,3.62f},69);
    else if(g.island&&id==14)c.look({9.27f,7.27f,.4f},{-.97f,6.32f,-4.3f},50);
    else if(g.island&&id==15)c.look({-6.74f,4.39f,-7.46f},{-2.67f,6.39f,-3.51f},68);
    else if(g.island&&id==16)c.look({-3.77f,5.96f,-.46f},{-3.47f,6.83f,-4.51f},65);
    else if(g.island&&id==17)c.look({-21.76f,.41f,8.02f},{-17.12f,.42f,5.36f},51);
    else if(g.island&&id==18)c.look({-17.67f,2.38f,1.32f},{-11.4f,2.f,-2.45f},58);
    else if(g.island&&id==19)c.look({-.61f,2.01f,7.36f},{.91f,3.58f,-3.61f},58);
    else if(g.island&&id==20)c.look({.01f,43,.74f},{0,.0f,0},38);
    else if(g.island&&id==21)c.look({.91f,7.39f,-.79f},{.336f,7.571f,-1.512f},50);
    else if(g.island&&id==22)c.look({0,6.1f,-4.3f},{.14f,8.85f,-4.20f},88);
    else if(g.island&&id==23)c.look({-.38f,5.58f,-4.68f},{-1,5.14f,-5.17f},47);
    else if(g.island&&id==24)c.look({1.35f,2.18f,21.61f},{-.44f,3.18f,1.91f},46);
    else if(g.island&&id==25)c.look({-.19f,1.35f,17.67f},{2.71f,.56f,2.21f},46);
    else if(g.island&&id==26)c.look({20.96f,.74f,5.16f},{21.3f,.33f,4.1f},45);
    else if(g.island&&id==27)c.look({21.81f,.74f,3.15f},{22.09f,.36f,3.31f},52);
    else if(id==2) c.look({.32f,1.86f,7.27f},{2.5f,2.31f,.12f},45.f);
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
namespace {
// The playable meadow ends before the steep ridge and distant conifers.
// These body proxies apply to walking only. Picking uses the rendered mesh.
constexpr float walkingEye=1.57f, bodyRadius=.205f;
float meadowRadius(const Garden& g){return g.field.config().innerRadius-1.6f;}
vec2 xz(vec3 p){return {p.x,p.z};}
vec2 trunkAxis(const Garden& g,const Tree& tr){
    // Botany emits the trunk first. Its cap centre precedes the first
    // reset of the longitudinal bark coordinate, even on the coarse sweep.
    const auto& v=g.shapes[tr.model].wood[2].vertices;
    auto cap=std::adjacent_find(v.begin(),v.end(),[](const Vertex& a,const Vertex& b){return a.uv.x>b.uv.x;});
    return cap==v.end()?vec2(0):xz(rotationOf(tr.pose)*(cap->p*tr.pose.posScale.w));
}
vec2 groveClearance(vec2 p,const Garden& g){
    float belt=meadowRadius(g);
    if(dot(p,p)>belt*belt)p*=belt/length(p);
    auto& stone=g.layout.stone;
    const vec2 base=xz(stone.posScale);
    const quat q=rotationOf(stone);
    const float scale=stone.posScale.w;
    vec2 d=p-base;
    if(dot(d,d)<4.f*scale*scale){
        // Bounds of spring.stone in its own frame, expanded by a round body.
        vec2 local=xz(conjugate(q)*vec3(d.x,0,d.y));
        const vec2 low=vec2(-.82f,-.49f)*scale, high=vec2(.83f,.41f)*scale;
        vec2 nearest=clamp(local,low,high);
        vec2 gap=local-nearest;
        float sq=dot(gap,gap);
        if(sq<bodyRadius*bodyRadius){
            if(sq>1.e-10f)local=nearest+gap*(bodyRadius/std::sqrt(sq));
            else{
                // G may have been pressed while flying inside the rock.
                vec2 margin=min(high-local,local-low);
                int k=margin.x<margin.y?0:1;
                local[k]=high[k]-local[k]<local[k]-low[k]?high[k]+bodyRadius:low[k]-bodyRadius;
            }
            p=base+xz(q*vec3(local.x,0,local.y));
        }
    }
    for(const auto& tr:g.layout.trees){
        const vec2 root=xz(tr.pose.posScale);
        float s=tr.pose.posScale.w;
        vec2 offset=p-root;
        if(dot(offset,offset)>4.f*s*s)continue;
        // A disk at the roots alone would miss the leaning end.
        // All six near trunk meshes fit within .50 m of this chord.
        vec2 axis=trunkAxis(g,tr);
        vec2 nearest=root+axis*clamp(dot(offset,axis)/std::max(dot(axis,axis),1.e-8f),0.f,1.f);
        vec2 gap=p-nearest;
        float sq=dot(gap,gap), radius=.5f*s+bodyRadius;
        if(sq<radius*radius){
            vec2 side=dot(axis,axis)>1.e-8f?normalize(vec2(-axis.y,axis.x)):vec2(0,1);
            vec2 out=sq>1.e-10f?gap/std::sqrt(sq):side;
            p=nearest+radius*out;
        }
    }
    return p;
}
vec2 groveWalk(vec2 p,vec2 delta,const Garden& g){
    if(dot(delta,delta)==0)return p;
    // Small steps prevent high wheel deltas tunnelling through trunks.
    // Projecting only the penetration preserves tangential movement.
    int n=std::max(1,int(std::ceil(length(delta)/.075f)));
    vec2 step=delta/float(n);
    for(int i=0;i<n;++i)p=groveClearance(p+step,g);
    return p;
}
}
CameraPose groveEntrance(const Garden& g,float aspect){
    // The stone frames the first bend on the left. Step back in portrait
    // windows to keep the whole inscription and the beginning of the path.
    CameraPose c;
    float portrait=1.f-smoothstep(.50f,1.29f,aspect);
    float x=mix(.04f,-1.17f,portrait), z=mix(10.15f,11.8f,portrait);
    c.look({x,g.field.heightAt(x,z).value()+walkingEye,z},
           {mix(.14f,-.25f,portrait),1.70f,.26f},mix(51.f,67.f,portrait));
    if(aspect<.55f){
        // Retain horizontal room on narrow screens. At the FOV limit
        // bring the inscription closer to the middle instead.
        c.fov=std::min(92.f,degrees(2.f*std::atan(.36f/std::max(aspect,.01f))));
        const auto& stone=g.layout.stone;
        vec3 p=vec3(stone.posScale)+rotationOf(stone)*vec3(0,1.57f,.4f)*stone.posScale.w;
        c.yaw=std::min(c.yaw,std::atan2(p.x-x,z-p.z)+std::max(0.f,aspect-.155f));
    }
    return c;
}
void Controls::arriveGrove(const Garden& g){
    cancelAll();mode=Mode::Walk;closeUp=false;approach=walkingEye;
    vec2 p=xz(camera.eye);
    float belt=meadowRadius(g);
    if(dot(p,p)>belt*belt||camera.eye.y>g.field.heightAt(p.x,p.y).value()+3.8f){
        camera=groveEntrance(g,float(width)/std::max(height,1));
        return;
    }
    p=groveClearance(p,g);
    camera.eye={p.x,g.field.heightAt(p.x,p.y).value()+walkingEye,p.y};
    camera.fov=57.f;
}
vec3 keyLight(int id,const Garden& g){
    if(g.island&&id==0)return normalize(vec3(.79f,1.06f,-.58f));
    if(id==1)return normalize(rotationOf(g.layout.stone)*vec3(-.89f,.38f,.42f));
    if(g.island&&id==2)return normalize(vec3(-.41f,.224f,-.894f));
    if(g.island&&id==3)return normalize(vec3(.47f,.156f,.78f));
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
void Controls::setOrbit(){
    orbitTarget={0,2.08f,0};
    orbitRadius=length(camera.eye-orbitTarget);orbitPitch=camera.pitch;clearance=-20;mode=Mode::Orbit;
}
void Controls::stepOn(const Scene& scene){
    cancelAll();mode=Mode::Walk;
    vec3 seat{landing.x,scene.walkHeight(landing)+1.57f,landing.y};
    camera.look(seat,{2.15f,2.08f,4.65f},62);
    approach=1.57f;
}
void Controls::arrive(const Scene& scene,bool stair){
    vec2 p(camera.eye.x,camera.eye.z);
    if(stair||!scene.passable(p)||std::abs(p.y)>18||camera.eye.y>scene.walkHeight(p)+3.8f){
        if(!stair){ stepOn(scene);return; }
        p=hall+outward*9.78f;
        if(!scene.passable(p)){stepOn(scene);return;}
        camera.look({p.x,scene.walkHeight(p)+1.57f,p.y},{0,5.94f,-4.3f},63);
    }else{
        camera.eye.y=scene.walkHeight(p)+1.57f;
        camera.fov=62;
    }
    cancelAll();mode=Mode::Walk;approach=1.57f;
}
void Controls::stand(){
    mode=Mode::Walk;
    if(approach<.5f)approach=1.16f;
}
void Controls::rest(const Scene& scene){
    cancelAll();mode=Mode::Rest;approach=1.57f;
    vec2 q=hall-outward*.44f;
    camera.look({q.x,scene.walkHeight(q)+approach,q.y},{10.f,3.38f,7.83f},65);
}
WindInput Controls::step(double dt,const HeightField& field,double gestureSeconds,const Scene* scene,const Garden* valley){
    if(!focused){cancelAll();return {};}
    double w=std::max(width,1),h=std::max(height,1);
    bool macro=closeUp&&mode==Mode::Flight;
    bool moving=forward||back||east||west||lift||lower;
    if(!scene&&(!valley||mode!=Mode::Walk))mode=Mode::Flight;
    if(mode==Mode::Rest&&(moving||scroll!=0))stand();
    if(!right&&(dx!=0||dy!=0)) {
        if(shift&&mode!=Mode::Walk&&mode!=Mode::Rest){
            float scale=mode==Mode::Orbit?orbitRadius*.34f:macro?.4f:5.f;
            vec3 drag=scale*(-float(dx/h)*camera.right()+float(dy/h)*normalize(cross(camera.right(),camera.forward())));
            if(mode==Mode::Orbit)orbitTarget+=drag;
            else camera.eye+=drag;
        }else{
            camera.yaw+=float(dx/w)*(mode==Mode::Orbit?4.54f:3.3f);
            if(mode==Mode::Orbit)orbitPitch-=float(dy/h)*1.33f;
            else camera.pitch-=float(dy/h)*2.2f;
        }
    }
    camera.pitch=clamp(camera.pitch,-1.545f,1.545f);
    if(mode==Mode::Orbit&&moving)mode=Mode::Flight;
    float sw=float(std::clamp(scroll,-5.,5.));
    float front=float(int(forward)-int(back)),side=float(int(east)-int(west));
    if(mode==Mode::Orbit){
        orbitRadius=clamp(orbitRadius*std::exp(-.072f*sw),8.5f,102.f);
        orbitTarget=clamp(orbitTarget,vec3(-21.f,.8f,-15.f),vec3(21.f,9.f,15.f));
        orbitPitch=clamp(orbitPitch,-1.45f,asin(clamp((orbitTarget.y-.32f)/orbitRadius,-.5f,.93f)));
        camera.pitch=orbitPitch;
        camera.eye=orbitTarget-camera.forward()*orbitRadius;
        camera.fov=mix(44.f,23.27f,smoothstep(12.f,68.f,orbitRadius));
        float floor=scene->orbitFloor({camera.eye.x,camera.eye.z});
        clearance=std::max(floor,mix(clearance,floor,1.f-std::exp(-10.f*float(dt))));
        camera.eye.y=std::max(camera.eye.y,clearance);
    }else if(mode==Mode::Walk||mode==Mode::Rest){
        vec3 direction{std::sin(camera.yaw),0,-std::cos(camera.yaw)};
        vec3 wish=direction*front+camera.right()*side;
        if(length(wish)>.1f)wish=normalize(wish);
        vec3 step=wish*float(dt)*(shift?3.46f:1.76f)+direction*sw*.24f;
        vec2 p=scene?scene->walk(xz(camera.eye),xz(step)):groveWalk(xz(camera.eye),xz(step),*valley);
        camera.eye.x=p.x;camera.eye.z=p.y;
        if(approach<.5f)approach=1.57f;
        approach=mix(approach,mode==Mode::Rest?1.16f:1.57f,1.f-std::exp(-4.5f*float(dt)));
        float target=(scene?scene->walkHeight(p):field.heightAt(p.x,p.y).value())+approach;
        camera.eye.y=mix(camera.eye.y,target,1.f-std::exp(-19.f*float(dt)));
        camera.eye.y=clamp(camera.eye.y,target-.115f,target+.12f);
    }else{
        vec3 wish=camera.forward()*front+camera.right()*side+vec3(0,int(lift)-int(lower),0);
        float speed=macro?.33f:scene?mix(3.12f,14.f,smoothstep(8.f,39.f,length(camera.eye))):3.4f;
        if(length(wish)>.001f)camera.eye+=normalize(wish)*float(dt)*(speed*(shift?2.1f:1.f));
        camera.eye+=camera.forward()*sw*(macro?.024f:scene?clamp(.054f*length(camera.eye),.35f,3.f):.44f);
    }
    camera.confine(field);
    if(mode==Mode::Orbit)camera.look(camera.eye,orbitTarget,camera.fov);
    // Down, movement and release can all arrive in the same event pump.
    const double ratio=gestureSeconds>dt?dt/gestureSeconds:1.;
    WindInput input{!paused&&(right||windX!=0||windY!=0),windX*ratio,windY*ratio,width,height,camera.forward(),camera.right()};
    dx=dy=windX=windY=scroll=0;
    return input;
}
}
