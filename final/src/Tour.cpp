#include "Experiment.hpp"
#include <algorithm>
#include <cmath>

namespace grove {
namespace {
using namespace glm;
void pilot(Controls& c,double dt,float sx,float sy){
    bool held=std::abs(sx)+std::abs(sy)>0.f;
    if(c.right!=held)c.button(true,held,c.width*.5,c.height*.5);
    if(held)c.motion(c.x+dt*sx*c.width,c.y-dt*sy*c.height);
}
void trailView(CameraPose& c,float t){
    const float z=8.35f-18.f*(.5f-.5f*std::cos(t*.32f));
    c.look({pathX(z)*.82f,1.65f+.18f*std::sin(t),z},{pathX(z-4)*.72f,2.f,z-4},53);
}
}
void circuit(CameraPose& camera,float fraction) {
    float a=-6.283185307f*fraction;
    float height=26.5f+1.7f*std::cos(a)+2.05f*std::sin(a);
    camera.look({.05f+69.f*std::sin(a),height,69.f*std::cos(a)},{0,2.08f,0},23.27f);
}
void ascent(Controls& c,const Scene& scene,float t){
    // The camera follows the real walk solver including every tread, clearance
    // test and obstruction. G and manual travel use the same safety envelope.
    if(c.mode!=Controls::Mode::Walk)c.stepOn(scene);
    auto& cam=c.camera;
    auto fade=[&](float a,float b){return smoothstep(a,b,t);};
    constexpr vec2 q0=landing,q1{1.34f,5.83f},q2{4.16f,5.21f},q3{5.42f,4.51f},q4{5.86f,3.58f};
    auto point=[&](float v){
        if(v<=2.38f)return mix(q0,q1,v/2.38f);
        if(v<=5.27f)return mix(q1,q2,(v-2.38f)/2.89f);
        if(v<=6.71f)return mix(q2,q3,(v-5.27f)/1.44f);
        if(v<=7.74f)return mix(q3,q4,(v-6.71f)/1.03f);
        return mix(q4,hall,clamp((v-7.74f)/9.82f,0.f,1.f));
    };
    const float arc=clamp(1.32f*(t-.5f)-1.32f*max(0.f,t-6.31f)+1.15f*max(0.f,t-7.44f),0.f,17.56f);
    vec2 wanted=point(t<23.f?arc:17.56f-clamp((t-23.f)*1.32f,0.f,16.94f));
    vec2 pos(cam.eye.x,cam.eye.z);
    vec2 p=scene.walk(pos,wanted-pos);
    cam.eye.x=p.x;cam.eye.z=p.y;
    float turn=fade(16.6f,22.91f);
    cam.yaw=.57f+.62f*fade(.5f,3.5f)-1.8335f*fade(3.58f,7.46f)+3.141593f*turn
            +1.49f*fade(30.18f,32.56f)+.41f*fade(32.4f,35.1f);
    cam.pitch=.025f+.204f*fade(.7f,5.89f)+.185f*fade(6.f,9.f)-.193f*fade(11.6f,15.f)
              +.496f*fade(15.1f,17.1f)-1.038f*fade(17.12f,21.8f)-.053f*fade(22.8f,25.f)
              +.409f*fade(28.87f,32.61f);
    cam.fov=62.f+9.f*fade(13.f,16.f)-9.f*fade(21.f,24.f);
}
void exercise(const std::string& scenario,double t,double dt,Controls& c,Clock& clock,Garden& garden,Display& ui,unsigned& change){
    if(scenario=="live")return;
    ui.clean=true;
    if(garden.island){
        if(scenario=="circuit"){
            c.mode=Controls::Mode::Flight;
            circuit(c.camera,float(t/36.));return;
        }
        if(scenario=="ascent"){
            ascent(c,*garden.island,float(t));return;
        }
    }
    if(scenario=="wide"||scenario=="scale") c.camera=viewFor(7,garden,0,{});
    if(scenario=="scale"){
        unsigned n=t<2?24:t<5?64:t<8?128:t<11?256:t<14?512:t<17?1024:t<20?2048:24;
        if(n!=garden.layout.trees.size())change=n;
    }
    if(scenario=="mixed"||scenario=="bloom"){
        if(t>=2.)clock.start();
    }
    if(scenario=="walk"||scenario=="mixed")trailView(c.camera,float(t));
    if(scenario=="wind"||scenario=="cycles"||scenario=="mixed"){
        if(scenario!="mixed")c.camera=viewFor(2,garden,0,{});
        float turn=std::sin(float(t)*2.48f);
        pilot(c,dt,turn>=0?1.15f:-1.15f,.38f*std::sin(float(t)*1.41f));
    }
}

void Tour::move(double t,double dt,Controls& c,Clock& clock,Garden& g,Wind& wind,Display& ui,Frame& f,unsigned& change){
    if(prev<0){
        firstCount=unsigned(g.layout.trees.size());clock={};
        wind.reset(g.layout.flowers);c.cancelAll();
    }
    auto crossed=[&](double time){return t>=time&&prev<time;};
    auto shot=[&](int id){c.camera=viewFor(id,g,float(clock.time),wind.userWind());};
    auto localTime=[&](double start,double end){return glm::smoothstep(0.f,1.f,float((t-start)/(end-start)));};
    auto card=[&](std::u32string a,std::u32string b){ui.title=std::move(a);ui.caption=std::move(b);};
    ui.help=false;ui.statistics=false;ui.lighting=0;ui.initialHint=false;
    f.pigment=true;f.transmission=true;
    float sx=0,sy=0;
    if(t<7){
        shot(1);
        c.camera.eye.z+=.9f-1.23f*localTime(0,7);
        card(U"桃花源    /    春入山谷",U"实时程序导览    ·    相机与输入按路线回放");
    }else if(t<20){
        clock.start();shot(1);
        c.camera.eye.z-=.33f+1.15f*localTime(7,20);
        card(U"B    /    沿小径陆续开花",U"从第一棵树开始，每个枝组和花蕾各有自己的花期");
    }else if(t<27){
        shot(2);c.camera.eye.z-=1.12f*localTime(20,27);
        card(U"枝上春色",U"六种自然树形    ·    花梗与叶柄沿真实枝条生长");
    }else if(t<36){
        if(crossed(27)){clock.replay();wind.reset(g.layout.flowers);}
        shot(3);
        card(U"R    /    从花蕾到五瓣",U"观察同一朵花的张角、弧度和逐渐显露的花蕊");
    }else if(t<41){
        shot(8);card(U"翻过花枝",U"观察花瓣背面、花萼、花梗和枝条的连接");
    }else if(t<45){
        shot(4);card(U"叶片    /    正面",U"叶长方向的主脉、侧脉与自然下垂的叶尖");
    }else if(t<49){
        shot(9);card(U"叶片    /    背面",U"同一叶片的背面颜色和高光响应发生改变");
    }else if(t<57){
        shot(3);ui.lighting=2;f.transmission=t>=52.5;
        card(f.transmission?U"T    /    开启透光":U"T    /    关闭透光",U"同一朵花逆光对照    ·    背景不会穿透花瓣");
    }else if(t<65){
        const auto& stone=g.layout.stone;
        auto local=[&](vec3 p){return vec3(stone.posScale)+rotationOf(stone)*p;};
        float v=localTime(57,65);
        c.camera.look(local({-2.48f+3.f*v,1.92f-.32f*v,4.84f}),local({0,1.52f,.18f}),42);
        card(U"林外立石    /    桃花源",U"不规则石肩、灰色矿脉与手绘竖排行楷");
    }else if(t<76){
        shot(6);ui.lighting=1;f.pigment=t<70.5;
        card(f.pigment?U"沿笔画入石":U"P    /    关闭朱砂和石纹",U"九十度刀口    ·    槽深由笔画宽度决定，最深 28 毫米");
    }else if(t<83){
        shot(2);
        if(t<81.3)sx=.16f;
        card(U"右键慢拖    /    轻风",U"屏幕向右滑动    ·    右下角显示交互风的方向与速度");
    }else if(t<92){
        shot(2);
        if(t<86.3)sx=1.04f;
        else if(t<89.6)sx=-1.14f;
        else sy=.87f;
        card(U"右键快拖    /    风向改变",U"先向右，再向左，最后向前    ·    枝叶和落瓣共享风场");
    }else if(t<101){
        if(crossed(92)){clock.bloom=g.layout.lastBloom+1;wind.reset(g.layout.flowers);source={};}
        shot(3);
        if(!source.id&&t>93.)sx=.81f;
        card(source.id?U"跟随离枝的花瓣":U"从一朵真花开始",U"按花朵和瓣号记录脱落    ·    翻滚时迎风面积随之改变");
    }else if(t<110){
        shot(0);sx=t<104.5?-.78f:0;
        card(U"风歇花落",U"松开后风速平滑下降，接地花瓣短暂滑行后停留");
    }else if(t<124){
        if(crossed(110)){shot(1);c.cancelAll();}
        c.forward=t<112.1;c.east=t>=112.1&&t<112.43;c.west=t>=112.43&&t<112.78;
        c.back=t>=121&&t<122.7;
        if(t>=113&&t<118){
            if(!c.left)c.button(false,true,c.width*.5,c.height*.5);
            c.motion(c.x+dt*c.width*(t<115.5?.087:-.087),c.y+dt*c.height*(t<115.5?-.025:.025));
        }else if(c.left)c.button(false,false,c.x,c.y);
        if(t>=118&&t<121)c.scroll+=dt*(t<119.5?2.7:-2.7);
        card(U"沿小径行走",U"W A S D 移动    ·    左键环顾    ·    滚轮推进与拉远");
    }else if(t<135){
        if(crossed(124))change=128;
        shot(7);ui.statistics=true;
        card(U"百树全景    /    128 棵",U"实时显示视锥内树数、绘制次数与录制时的帧时间");
    }else{
        if(crossed(135))change=firstCount;
        shot(1);c.camera.eye.z-=.86f*(1-localTime(135,143));
        if(t<140.5)card(U"桃花源    /    再入春林",U"F1 操作说明    ·    数字键切换镜头    ·    Esc 退出");
        else card(U"",U"");
    }
    pilot(c,dt,sx,sy);
    prev=t;
}
const Inst* Tour::follow(CameraPose& camera,const Garden& garden,const Wind& wind,float sim) {
    if(!source.id){
        for(const auto& e:wind.frameReleases())if(e.flower==garden.macro){
            source=e;origin=camera;break;
        }
    }
    if(!source.id)return nullptr;
    const auto* particle=wind.track(source.id);
    if(!particle)return nullptr;
    captured=true;
    vec3 centre=vec3(particle->posScale)+rotationOf(*particle)*(vec3(.03f,.003f,0)*particle->posScale.w);
    float pull=smoothstep(.18f,2.75f,wind.groundedAge(source.id));
    float blend=smoothstep(0.f,.36f,sim-source.time);
    vec3 start=vec3(source.pose.posScale)+rotationOf(source.pose)*(vec3(.03f,.003f,0)*source.pose.posScale.w);
    // Spherical orbit avoids clipping through the petal during the hand-off.
    float clearance=centre.y-garden.field.heightAt(centre.x,centre.z).value_or(0);
    float landing=1-smoothstep(.04f,.65f,clearance);
    vec3 a=origin.eye-start,b=mix(vec3(.13f,.12f,.22f),vec3(.041f,.272f,.076f),landing);
    vec3 offset=normalize(mix(normalize(a),normalize(b),blend))*mix(length(a),length(b),blend);
    vec3 focus=centre+mix(origin.forward()*length(a)+a,vec3(0),blend);
    camera.look(centre+offset*(1+1.52f*pull),focus,mix(origin.fov,37.f,blend));
    camera.confine(garden.field);
    return particle;
}
}
