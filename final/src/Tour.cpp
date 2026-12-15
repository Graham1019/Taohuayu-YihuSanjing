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
// One uninterrupted, eye-height lap in either the current season or a
// requested test season. Use arc length rather than a speed per waypoint.
void shoreWalk(Controls& c,const Scene& scene,float seconds){
    if(c.mode!=Controls::Mode::Walk)c.stepOn(scene);
    auto& eye=c.camera.eye;
    static constexpr vec2 way[]{
        landing,{1.34f,5.83f},{4.16f,5.17f},{7.04f,6.83f},{10.2f,6.26f},
        {12.4f,3.95f},{14.75f,2.71f},{16.02f,.05f},{14.39f,-3.15f},
        {11.74f,-5.4f},{8.33f,-7.25f},{5.63f,-8.86f},{2.91f,-9.51f},
        {-.8f,-9.58f},{-4.22f,-8.15f},{-6.63f,-6.86f},{-9.06f,-6.66f},
        {-12.28f,-5.28f},{-14.32f,-2.64f},{-13.32f,-.37f},{-10.21f,.11f},
        {-9.67f,2.12f},{-7.84f,3.91f},{-4.84f,3.15f},{-2.31f,5.4f},landing};
    static const auto arc=[]{
        std::array<float,std::size(way)> a{};
        for(unsigned i=1;i<a.size();++i)a[i]=a[i-1]+length(way[i]-way[i-1]);
        return a;
    }();
    auto onPath=[](float s){
        if(s<=0)return way[0];
        for(unsigned i=1;i<arc.size();++i)
            if(arc[i]>=s)return mix(way[i-1],way[i],(s-arc[i-1])/(arc[i]-arc[i-1]));
        return landing;
    };
    float t=clamp(seconds-.9f,0.f,57.f);
    auto ease=[](float a){return a<2.f?a*a*.25f:a-1.f;};
    float s=arc.back()*(t<28.5f?ease(t):55.f-ease(57.f-t))/55.f;
    vec2 p{eye.x,eye.z},goal=onPath(s);
    auto next=scene.walk(p,goal-p);
    eye.x=next.x;eye.z=next.y;
    vec2 ahead=onPath(s+2.9f),behind=onPath(s-1.36f);
    vec2 forward=normalize(ahead-behind);
    auto window=[&](float a,float b){return smoothstep(a,a+2.f,seconds)*(1.f-smoothstep(b-2.f,b,seconds));};
    float look=std::atan2(forward.x,-forward.y)+.38f*window(8,15)-.33f*window(19,27)
               +.43f*window(31,38)-.49f*window(43,49);
    float grade=scene.walkHeight(ahead)-scene.walkHeight(behind);
    // Finish looking along the opening tangent. Reach the same heading
    // before handing the camera back even if the last frame is a little early.
    float settle=smoothstep(55.64f,59.72f,seconds);
    vec2 first=onPath(2.9f)-landing;
    float initialPitch=.14f*(scene.walkHeight(landing+first)-scene.walkHeight(landing))-.055f;
    c.camera.yaw=mix(look,std::atan2(first.x,-first.y),settle);
    c.camera.pitch=mix(.14f*grade-.055f+.205f*window(18,28)+.141f*window(44,52),initialPitch,settle);
    c.camera.fov=66.f;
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
    // A short acceleration, constant-rate pan and soft stop avoid a
    // simultaneous peak in yaw and pitch under the eaves.
    float pan=clamp(t-15.83f,0.f,7.f);
    float turn=(pan<1.f?.5f*pan*pan:pan>6.f?6.f-.5f*(7.f-pan)*(7.f-pan):pan-.5f)/6.f;
    cam.yaw=.57f+.62f*fade(.5f,3.5f)-1.8335f*fade(3.58f,7.46f)+3.141593f*turn
            +1.49f*fade(30.18f,32.56f)+.41f*fade(32.4f,35.1f);
    cam.pitch=.025f+.204f*fade(.7f,5.89f)+.185f*fade(6.f,9.f)-.193f*fade(11.6f,15.f)
              +.937f*fade(14.36f,17.03f)-1.479f*fade(17.16f,22.62f)-.053f*fade(22.8f,25.f)
              +.409f*fade(28.87f,32.61f);
    cam.fov=62.f+9.f*fade(13.f,16.f)-9.f*fade(21.f,24.f);
}
void exercise(const std::string& scenario,double t,double dt,Controls& c,Clock& clock,Garden& garden,Display& ui,int& change){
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
        if(scenario=="water"){
            c.mode=Controls::Mode::Flight;
            c.camera.look({-1.7f+3.4f*std::sin(float(t)*.36f),.58f+.23f*std::sin(float(t)*.59f),17.35f},
                          {-2.f,1.53f,1.3f},54.f);
            return;
        }
        if(scenario=="wind"||scenario=="cycles"||scenario=="mixed"){
            c.mode=Controls::Mode::Flight;
            c.camera=viewFor(2,garden,0,{});
            if(scenario=="mixed"&&t>1.)clock.start();
            float v=float(t);
            pilot(c,dt,1.21f*std::cos(v*1.33f),.58f*std::sin(v*1.33f));
            return;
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

// F4 is a set of camera and gesture cues, evaluated in real time. It never
// edits a particle pose. Move, click or scroll to continue from the same pose.
void Tour::move(const std::string& script,double t,double dt,Controls& c,Clock& clock,Garden& g,
                Wind& wind,Display& ui,Frame& f,Seasons& seasons){
    bool proof=script=="proof";
    if(script=="shore"){
        // F9 respects the visitor's environment and existing missing petals.
        // Ordinary movement cancels the guide at this exact camera pose.
        following=dip=false;focus=aperture=0;ui.title.clear();ui.caption.clear();
        shoreWalk(c,*g.island,float(t));prev=t;
        return;
    }
    if(prev<0){
        clock={};wind.reset(g.layout.flowers);c.cancelAll();seasons.set(0,true);
        if(proof)clock.bloom=g.layout.lastBloom+1;
    }
    auto crossed=[&](double at){return t>=at&&prev<at;};
    auto s=[&](float a,float b){return smoothstep(a,b,float(t));};
    auto caption=[&](const char32_t* title,const char32_t* info=U""){
        ui.title=title;ui.caption=info;
    };
    auto shot=[&](int id){
        c.mode=Controls::Mode::Flight;c.camera=viewFor(id,g,float(clock.time),wind.userWind());
    };
    auto lens=[&](float distance,float amount=1.f){focus=distance;aperture=amount;};
    auto& camera=c.camera;
    auto entrance=[&](float turn){
        c.mode=Controls::Mode::Flight;
        vec3 centre{0,2.08f,0};
        camera.look({.05f+69.f*std::sin(turn),28.2f,69.f*std::cos(turn)},centre,23.27f);
        lens(length(camera.eye-centre));
    };
    dip=false;following=false;focus=aperture=0;
    f.pigment=f.transmission=true;
    ui.lighting=0;ui.caption.clear();ui.title.clear();
    float sx=0,sy=0;
    if(script=="journey"||(proof&&t>=141&&t<156)||(!proof&&t>=65&&t<80)){
        double first=script=="journey"?0.:proof?141.:65.;
        following=true;
        if(crossed(first))petal.start(c,clock,g,wind);
        petal.drive(dt,c,clock,g,wind);
        if(proof){
            if(!petal.source.id)caption(U"枝头  /  锁定一瓣",U"跟拍实物    ·    右拖离枝，随后松手");
            else if(wind.floatingAge(petal.source.id)<0&&wind.groundedAge(petal.source.id)<0)caption(U"空中  /  姿态影响阻力",U"风、重力和气流共同改变轨迹");
            else if(wind.floatingAge(petal.source.id)>=0)caption(U"水上  /  涟漪与漂移",U"触水后转为漂浮，再次右拖吹向岸边");
            else caption(U"岸边  /  等风停",U"以岸石和水面高度判断接触");
        }
        prev=t;return;
    }
    if(proof){
        if(t<36){
            c.mode=Controls::Mode::Flight;
            circuit(camera,float(t/36.));lens(length(camera.eye-vec3(0,2.08f,0)));
            if(t<7)caption(U"桃花源  ·  一屿四时",U"实机操作回放    /    程序按时间驱动镜头与输入");
            else if(t<16)caption(U"环岛  /  桃林一侧",U"同一座岛    ·    真实反射随视点改变");
            else if(t<25)caption(U"环岛  /  亭后",U"回望飞檐、古树与隔水的前岸");
            else caption(U"环岛  /  回到正面",U"连续一周    ·    未切换场景");
        }else if(t<73){
            ascent(c,*g.island,float(t-36));
            if(t<43)caption(U"G  /  从前岸出发",U"沿真实可走路径转向石阶");
            else if(t<51)caption(U"上阶  /  二十级",U"视点随踏面抬升    ·    两侧岩石与柱脚挡路");
            else if(t<59)caption(U"亭中  /  抬头，回望",U"梁架、井心和湖面在同一空间里");
            else caption(U"出亭  /  原路下阶",U"沿途运行与自由步行相同的碰撞和支撑查询");
        }else if(t<80){
            if(crossed(73))c.rest(*g.island);
            camera.yaw=2.14f+.82f*s(73,80);
            camera.pitch=-.136f-.21f*s(73,79);
            caption(U"I 进亭    F 坐观",U"人停下后，风、云和水仍在流动");
        }else if(t<93){
            if(crossed(80)){clock.bloom=-1;wind.reset(g.layout.flowers);}
            if(t>=81)clock.start();
            shot(18);
            caption(t<81?U"春初  /  花蕾":U"B  /  从一树到一林",U"花期按树、枝组与花位错开    ·    重复按 B 不打断");
        }else if(t<98){
            if(crossed(93)){
                clock.bloom=-1;wind.reset(g.layout.flowers);
                auto b=g.layout.flowers[g.macro].bloom;
                clock.bloom=std::max(0.f,b.x-.9f);
            }
            shot(3);
            caption(U"3  /  同一朵桃花",U"从花蕾到花心显露    ·    此处从该花开放前开始");
        }else if(t<101.5){
            shot(8);caption(U"8  /  花背",U"反面的颜色、高光和法线与正面不同");
        }else if(t<107.5){
            shot(3);ui.lighting=2;f.transmission=t>=104.5;
            caption(t<104.5?U"逆光  /  透光关":U"逆光  /  透光开",U"T 切换薄片透光    ·    保留不透明深度");
        }else if(t<115){
            bool back=t>=111.25;
            shot(back?9:4);ui.lighting=3;
            caption(back?U"9  /  叶背":U"4  /  叶面",U"同片叶的主脉、侧脉、翻卷和双面响应");
        }else if(t<121.5){
            shot(5);camera.eye+=camera.right()*(s(115,121.5f)-.5f)*.38f;
            caption(U"5  /  林外题石",U"桃、花、源自上而下    ·    正面保留天然石纹");
        }else if(t<128){
            shot(6);ui.lighting=1;f.pigment=t<124.2;
            caption(f.pigment?U"6  /  刻槽侧光":U"P  /  去掉朱砂和石纹",U"槽宽决定刀深    ·    最深 28 毫米");
        }else if(t<141){
            shot(2);
            if(t<131.5)sx=.16f;
            else if(t<134.7)sx=1.07f;
            else if(t<137.9)sx=-1.13f;
            else if(t<139.6)sy=.93f;
            caption(t<131.5?U"右键  /  慢拖":t<134.7?U"右键  /  加速":t<139.6?U"右键  /  换向":U"松手  /  风歇",
                    U"右下方显示手势风    ·    花瓣从对应花位脱落");
        }else if(t<162){
            shot(17);dip=crossed(157.32)||crossed(159.64);
            caption(U"短点近水  /  两次",U"从画面反投影    ·    被岩石或叶片挡住时不触发");
        }else if(t<181){
            entrance(0);
            if(crossed(162))seasons.set(1);
            if(crossed(166.7))seasons.set(2);
            if(crossed(171.4))seasons.set(3);
            if(crossed(176.1))seasons.set(0);
            caption(U"候四时  /  同机位",U"夏荫、秋叶、冬雪、春花    ·    岸线与建筑位置不变");
        }else{
            if(crossed(181))c.stepOn(*g.island);
            c.forward=t<183.;c.east=t>=183.&&t<183.44;
            if(t>=183.45&&t<186.28){
                if(!c.left)c.button(false,true,c.width*.5,c.height*.5);
                c.motion(c.x+dt*c.width*(t<184.7?.123:-.214),c.y-19.*dt);
            }else if(c.left)c.button(false,false,c.x,c.y);
            if(t>=186.3)c.scroll+=dt*(t<187.1?3.15:-3.15);
            caption(U"自由镜头  /  键鼠输入回放",U"W D 前进与侧移    ·    左拖转向    ·    滚轮推拉");
        }
    }else if(t<13){
        entrance(.051f*s(1,13));
        if(t>=2.1)clock.start();
        if(t<5.8)caption(U"桃花源   ·   一屿四时");
    }else if(t<22){
        float a=s(13,22);c.mode=Controls::Mode::Flight;
        camera.look({2.32f-4.16f*a,1.27f+.72f*a,21.82f-5.31f*a},{-.66f,2.71f,-.31f},46);
        if(t<17)caption(U"云在水中");
    }else if(t<45){
        ascent(c,*g.island,float(t-22));
        if(t>37.4&&t<41.7)caption(U"拾级入风");
    }else if(t<50){
        shot(23);camera.eye+=camera.right()*(s(45,50)-.5f)*.11f;lens(.91f,.58f);
    }else if(t<56){
        shot(21);camera.pitch+=.11f*(s(50,56)-.41f);lens(.96f,.72f);
        sx=.26f*std::sin(3.141593f*float((t-50)/6));
    }else if(t<61){
        shot(16);camera.pitch+=.37f*(s(56,61)-.23f);
    }else if(t<65){
        shot(17);camera.eye+=camera.right()*(s(61,65)-.5f)*.36f;
        caption(U"一瓣入湖");
    }else if(t<86){
        if(crossed(80))seasons.set(1);
        entrance(-.09f+.075f*s(80,86));
        if(t>81.7)caption(U"荷风来迟");
    }else if(t<93){
        shot(26);camera.eye+=camera.right()*(s(86,93)-.44f)*.17f;lens(1.15f,.76f);
    }else if(t<100.5){
        if(crossed(93))seasons.set(2);
        entrance(.072f*s(93,100.5));
        if(t>95.5&&t<99.5)caption(U"一湖暮色");
    }else if(t<109){
        if(crossed(100.5))seasons.set(3);
        entrance(.072f-.057f*s(100.5,109));
        if(t>103.2&&t<107.9)caption(U"雪停在檐上");
    }else{
        if(crossed(109))seasons.set(0);
        entrance(.015f*(1.f-s(109,117)));
        if(t>111.6&&t<116.2)caption(U"又是春天");
    }
    pilot(c,dt,sx,sy);
    prev=t;
}
}
