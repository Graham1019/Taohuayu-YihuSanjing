// No OpenGL, fonts or assets. Check layout, projected framing and hit tests
// against independent viewport arithmetic, including non-integral pixel ratios.
#include "Renderer.hpp"
#include "West.hpp"
#include "../../../src/LakePanel.inl"
#include <iostream>
#include <stdexcept>

using namespace lakeUI;
namespace {
std::size_t buttons=0,frames=0,pixels=0;
void check(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
bool overlap(vec4 a,vec4 b){
    return a.x<b.x+b.z&&b.x<a.x+a.z&&a.y<b.y+b.w&&b.y<a.y+a.w;
}
void panel(const wl::World& world){
    Panel p(world,2,false,false,false);
    int total=0,selected=0;
    for(const auto& a:p.items){
        auto b=a.box,c=p.card;
        check(b.z>0&&b.w>0&&b.x>=c.x&&b.y>=c.y&&b.x+b.z<=c.x+c.z&&b.y+b.w<=c.y+c.w,"card bounds");
        auto corner=vec2(b.x,b.y);
        check(p.at(corner)==a.id&&p.at(corner+vec2(b.z,b.w)-.1f)==a.id,"button edge");
        check(p.at(corner+vec2(b.z,b.w)*.5f)==a.id,"button centre");
        for(const auto& q:p.items)if(&a!=&q){
            check(a.id!=q.id&&!overlap(b,q.box),"duplicate or overlapping cells");
        }
        if(a.id>=FirstPlate&&a.id<Dusk){++total;selected+=int(a.selected);}
        ++buttons;
    }
    int count=world.quyuanPage?int(wl::quyuanViews.size()):int(wl::plates.size());
    int index=world.quyuanPage?wl::quyuanIndex(world.current):wl::plateIndex(world.current);
    check(total==(p.studio?count:0),"missing viewpoint");
    check(selected==int(p.studio&&index>=0),"selection");
    check(p.at({-1,0})==Outside&&p.at({p.card.x+p.card.z,p.card.y})==Outside,"outside hit");
    if(!p.studio)return;
    float previous=-1;
    for(int i=0;i<=Panel::ticks;++i){
        float t=Panel::railLight(Dusk+i);
        check(t>previous&&t>=0&&t<=1,"light scale");
        check(p.at({Panel::railPosition(t),Panel::railY})==Dusk+i,"light inverse");
        previous=t;
    }
    check(Panel::railHit(-1)==Dusk&&Panel::railHit(3000)==Dusk+Panel::ticks,"drag clamp");
}
void viewport(const wl::World& world,int w,int h){
    int i=wl::plateIndex(world.current);
    const auto& p=wl::plates.at(i);
    float aspect=float(w)/h,ratio=float(p.width)/p.height;
    auto box=previewBox(world,w,h),gate=fitGate({0,0,w,h},ratio);
    check(box.x>=0&&box.y>=0&&box.x+box.z<=w&&box.y+box.w<=h&&box.z>=96&&box.w>=96,"preview bounds");
    vec2 space=canvas(w,h);
    float scale=w/space.x*panelScale(world,space);
    vec4 card=Panel(world,0,false,false,false).card;
    check(!overlap(card*scale,vec4(box)),"preview overlaps index");
    check(gate.x>=0&&gate.y>=0&&gate.x+gate.z<=w&&gate.y+gate.w<=h,"source bounds");
    check(std::abs(2*gate.x+gate.z-w)<=1&&std::abs(2*gate.y+gate.w-h)<=1,"lens shift");
    check(gate.z==w||gate.w==h,"not maximal");
    // Project the upper and right edge of the native photograph at z=-1.
    // The crop must agree to within half a source pixel.
    const float original=std::tan(radians(p.view.fov)*.5f);
    float unit=std::tan(radians(previewFov(p.view.fov,i,aspect))*.5f);
    check(std::abs(original*h/unit-gate.w)<.504f&&std::abs(original*ratio*h/unit-gate.z)<.504f,"gate FOV");
    grove::Frame f;
    f.width=w;f.height=h;f.gate=gate;f.printBox=box;
    for(double density:{1.,1.25,1.5,2.}){
        int lw=int(w/density),lh=int(h/density);
        auto fetch=[&](int x,int y){return mapped(f,(x+.5)*lw/w,(y+.5)*lh/h,lw,lh);};
        check(!fetch(box.x-1,box.y)&&!fetch(box.x,box.y-1)&&
              !fetch(box.x+box.z,box.y)&&!fetch(box.x,box.y+box.w),"click through mount");
        for(int j=0;j<=20;j++)for(int k=0;k<=24;k++){
            int x=(box.z-1)*k/24,y=(box.w-1)*j/20;
            auto px=fetch(box.x+x,box.y+y);
            int sx=gate.x+(2*x+1)*gate.z/(2*box.z);
            int sy=gate.y+(2*y+1)*gate.w/(2*box.w);
            check(px&&px.x==sx&&px.y==h-1-sy,"dpi hit");
            ++pixels;
        }
    }
    ++frames;
}
}
int main(){
    wl::World world;
    panel(world);
    world.panel=true;
    for(int i=0;i<10;++i){world.site=i;panel(world);}
    world.studio=true;
    panel(world);
    check(previewBox(world,1600,900).z==0,"preview before selection");
    const ivec2 sizes[]={{640,360},{1280,720},{1600,900},{1920,1080},{2560,1440},{5120,1440},
                         {1024,768},{1537,1023},{1000,1000},{763,1151},{390,844},{1440,2560}};
    for(const auto& p:wl::plates){
        world.current=p.view.id;world.site=p.site;
        panel(world);
        for(auto s:sizes)viewport(world,s.x,s.y);
        for(bool* state:{&world.guided,&world.chart,&world.frameLines,&world.panel,&world.studio}){
            *state=!*state;
            check(previewBox(world,1600,900).z==0,"orphaned preview");
            *state=!*state;
        }
    }
    world.quyuanPage=true;
    panel(world);
    for(const auto& v:wl::quyuanViews){
        world.current=v.id;
        panel(world);
        check(previewBox(world,1920,1080).z==0,"unwanted aspect crop on Quyuan detail");
    }
    std::cout<<buttons<<" buttons, "<<frames<<" gates, "<<pixels<<" mapped points\n";
}
