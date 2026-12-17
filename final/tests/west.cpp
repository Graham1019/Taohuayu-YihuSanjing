#include "West.hpp"
#include "../src/LakePanel.inl"
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
namespace {
using namespace glm;
using namespace wl;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void pendulum(World& w){
    const vec2 axis=normalize(templeEast);
    float face=20, lip=0;
    int tops=0,ends=0;
    for(auto& b:w.model.batches)for(const auto& v:b.mesh.vertices){
        vec2 d=xz(v.p-w.bell);
        float x=dot(d,axis),z=d.x*axis.y-d.y*axis.x;
        if(v.part==beamPart)face=std::min(face,x);
        if(v.part==ropePart)(v.p.y>13.5?tops:ends)++;
        if(v.kind==wl::Bronze&&x>.97f&&x<1.14f&&std::abs(z)<.018f&&std::abs(v.p.y-strikerHeight)<.0918f)
            lip=std::max(lip,x);
    }
    check(tops>0&&tops==ends&&face-lip>.035f,"unattached ropes or no rest gap");
    const auto impact=-strike(0).sinceContact;
    float clearance=100,at=0,draw=0,error=0;
    for(int i=0;i<=11000;++i){
        auto offset=strike(float(i)*.001f).offset;
        float gap=face+dot(axis,xz(offset))-lip;
        if(gap<clearance){at=i*.001f;clearance=gap;}
        float length=suspension-strikerHeight;
        error=std::max(error,std::abs(glm::length(offset-vec3(0,length,0))-length));
        draw=std::max(draw,dot(axis,xz(offset)));
        if(i>1800)check(gap>.005f,"unintended new strike");
    }
    std::cout<<"bell_contact_age="<<at<<" bell_gap_m="<<clearance<<" rope_error_m="<<error<<'\n';
    check(std::abs(at-impact)<.002f&&std::abs(clearance)<.0015f,"bell early, late or missed");
    check(error<.00001f&&draw>.35f&&draw<.5f,"rope stretched or log overtravel");
}
// The rocking in westShape.glsl changes only height. A 10 m/s
// restored gust plus a 4.55 m/s rain wind fit inside this 15 m/s
// bound, so the lowest deck test covers every phase and heading.
void quietWater(World& w){
    const auto& boats=w.model.groups.at(w.mooringGroup);
    const auto& fleet=boats.instances;
    check(fleet.size()==10 && boats.levels.size()==2,"missing punts or LOD at Twin Peaks");
    float lowest=9,bed=9,margin=9,rope=0;
    const vec2 buoy(-474.5981f,-123.8056f);
    for(const auto& level:boats.levels){
        std::vector<std::vector<vec2>> profiles(fleet.size());
        for(size_t i=0;i<fleet.size();++i){
            auto a=fleet[i];
            auto q=a.rotation;
            quat orientation(q.w,q.x,q.y,q.z);
            vec3 center(a.posScale);
            float line=9,deck=9;
            for(const auto& v:level.mesh.vertices){
                auto p=v.p*a.posScale.w;
                vec2 loc=xz(center+orientation*p);
                if(v.part==9){
                    if(p.x<-3.58f)
                        line=std::min(line,distance(buoy,loc)+std::abs(p.y-.241f));
                    continue;
                }
                float heave=std::abs(p.x)*.0093f+std::abs(p.z)*(.014f+.003f*15.f);
                if(v.part==10)deck=std::min(deck,center.y+p.y-heave);
                if(v.part==6 && p.y<0.f)bed=std::min(bed,center.y+p.y-heave-ground(loc));
                profiles[i].push_back(loc);
            }
            check(deck<.2f&&profiles[i].size()>30,"empty deck or hull sample");
            lowest=std::min(lowest,deck);
            if(&level==&boats.levels.front())rope=std::max(rope,line);
            // Try the line of centres as a separating axis. This is
            // conservative for the entire projected hull, including ends.
            for(size_t j=0;j<i;++j){
                vec2 axis=normalize(xz(center-vec3(fleet[j].posScale)));
                float lo=1e6f,hi=-1e6f;
                for(auto p:profiles[i])lo=std::min(lo,dot(axis,p));
                for(auto p:profiles[j])hi=std::max(hi,dot(axis,p));
                margin=std::min(margin,lo-hi);
            }
        }
    }
    std::cout<<"punt_gap_m="<<margin<<" minimum_freeboard_m="<<lowest
             <<" keel_clearance_m="<<bed<<" buoy_attachment_m="<<rope<<'\n';
    check(margin>.05f&&lowest>.02f&&bed>.15f&&bed<9.f&&rope<.099f,"grounded, wet, overlapping or unmoored punt");
}
void survey(World& w){
    vec2 prior=anchor("yingbo");
    for(int i=0;i<6;i++){
        auto p=spans[i].center;
        if(i)check(p.y<prior.y&&distance(prior,p)>160,"causeway order");
        prior=p;
        check(ground(p)<0&&w.surface(p)>.12f,"span must cross water above the basin");
        auto q=toWGS(p);
        check(distance(fromWGS(q.x,q.y),p)<.0005f,"local to geographic round trip");
    }
    check(distance(anchor("duan"),fromWGS(120.1470303,30.2609008))<.02f,"broken bridge centre");
    check(distance(anchor("leifeng"),fromWGS(120.1450147,30.2338862))<.02f,"pagoda centre");
    check(ground(anchor("north"))>210&&ground(anchor("south"))>170,"peaks above water");
    float worst=0;
    Controls c;c.width=1920;c.height=1080;
    for(int i=0;i<10;++i){
        w.setView(sites[i],c);
        auto a=c.camera;
        check(w.site==i&&w.district(xz(a.eye))==i,"optical station district");
        for(float x:{210.f,959.f,1716.f})for(float y:{110.f,545.f,960.f}){
            float depth=.985f;
            vec3 pos=unproject(a,1920,1080,x,y,depth);
            auto ndc=lens(a,16.f/9)*vec4(pos,1);
            auto pixel=(vec2(ndc)/ndc.w+1.f)*vec2(960,540)-.5f;
            worst=std::max(worst,distance(pixel,vec2(x,y)));
        }
        for(const auto& j:lakeUI::stops[i])if(j.id){
            w.setView(j.id,c);
            check(w.site==i&&lakeUI::nextStation(w).id!=w.current,"unreachable stop or cycling on same detail");
        }
        w.setView(std::string(sites[i])+"-walk",c,true);
        check(c.mode==Controls::Mode::Walk&&w.clear(xz(c.camera.eye),c.approach),"blocked trailhead");
        c.forward=false;c.paused=true;
        c.camera.eye.y=c.approach+1.664f;
        vec3 p=c.camera.eye;
        for(int j=0;j<30;j++)w.control(c,1.f/60,1./60);
        check(c.camera.eye==p,"paused camera drift during step");
        c.forward=true;
        for(int j=0;j<11;j++)w.control(c,1.f/60,1./60);
        check(distance(xz(c.camera.eye),xz(p))>.19f,"cannot reframe a paused walk");
        c.paused=false;
        for(int j=11;j<120;j++)w.control(c,1.f/60,1./60);
        check(distance(c.camera.eye,p)>1.6f,"first two seconds walk into an obstacle");
    }
    check(worst<1.2f,"pixel centres disagree with depth reconstruction");
    std::cout<<"stations=10 lens_max_px="<<worst<<'\n';
    w.panel=true;
    for(auto size:{vec2(1920,1080),vec2(880,720),vec2(1280,1600)}){
        auto canvas=lakeUI::canvas(int(size.x),int(size.y));
        lakeUI::Chart chart(canvas);
        for(int i=0;i<10;i++){
            auto& p=chart.pins[i];vec2 label=vec2(p.label)+vec2(78,21);
            for(auto q:{p.tip,label}){
                check(chart.at(q)==lakeUI::FirstSite+i,"map hit or overlap");
                check(all(greaterThan(q,vec2(0)))&&all(lessThan(q,canvas)),"map target off screen");
            }
        }
        lakeUI::Panel panel(w,0,false,false,false);
        for(const auto& i:panel.items){
            vec2 p=vec2(i.box)+vec2(i.box.z,i.box.w)*.5f;
            check(panel.at((p/canvas*size)/size*canvas)==i.id,"panel target alias");
            check(all(lessThan(p,canvas)),"inaccessible panel item");
        }
    }
    w.panel=false;
}
void boats(World& w){
    Controls c;auto& b=w.cruise;
    constexpr float dt=1.f/60;
    auto run=[&](int n){for(int i=0;i<n;++i)w.control(c,dt,dt);};
    float deepestEdge=-1e8f;int clearance=0;
    float tower[3]={1e6f,1e6f,1e6f};
    vec2 towers[]={anchor("west"),anchor("east"),anchor("third")};
    for(float d=0;d<=b.metres.back();d+=.10f){
        b.distance=d;b.sample();
        for(float x:{-3.f,-2.f,-1.f,0.f,1.f,2.f,3.f})for(float y:{-.6f,0.f,.6f}){
            vec2 p=b.position+x*b.heading+y*vec2(-b.heading.y,b.heading.x);
            deepestEdge=std::max(deepestEdge,ground(p));++clearance;
            for(int j=0;j<3;++j)tower[j]=std::min(tower[j],distance(p,towers[j]));
        }
    }
    check(deepestEdge<-.48f,"hull meets shore");
    for(float d:tower)check(d>4&&d<12,"route too close to a tower or missed it");
    std::cout<<"hull_samples="<<clearance<<" minimum_depth="<<-deepestEdge<<" tower_gap="<<tower[0]<<","<<tower[1]<<","<<tower[2]<<'\n';
    for(int end:{0,1}){
        auto id=end?"landing-su":"landing";
        c.paused=true;
        w.setView(id,c,true);
        b.board(c);w.animate(4);run(3);
        auto hull=vec3(w.model.groups[w.boatGroup].instances.at(0).posScale);
        check(distance(xz(c.camera.eye),xz(hull))<.6f&&distance(xz(hull),b.position)<.001f,"paused at wrong landing");
        float start=b.distance;
        c.paused=false;c.forward=true;run(180);
        check(std::abs(b.distance-start)>9&&dot(xz(c.camera.forward()),b.heading)*b.speed>3.25f,"manual W wrong way");
        c.forward=false;c.back=true;run(75);
        check(dot(xz(c.camera.forward()),b.heading)*b.speed<-3,"manual S wrong way");
        w.setView(id,c,true);b.board(c);run(120);
        b.toggle();auto stop=b.distance;run(90);check(stop==b.distance,"pause boat drift");
        b.toggle();run(9600);
        check(b.docked()&&std::abs(b.distance-start)>500,"automatic did not reach opposite bank");
        b.toggle();run(180);
        check(dot(xz(c.camera.forward()),b.heading)*b.speed>3.25f,"did not face return trip");
        w.disembark(c);
        check(c.mode==Controls::Mode::Walk&&!b.aboard&&distance(c.camera.eye,b.dock[1-end])<.18f,"landing error");
        vec3 landing=c.camera.eye;c.forward=true;run(135);
        check(distance(landing,c.camera.eye)>2.f,"walk-in from the landing");
        b.board(c);c.forward=true;run(10100);check(b.docked(),"held W bounced at landing");
        c.forward=false;run(2);c.forward=true;run(180);
        check(dot(xz(c.camera.forward()),b.heading)*b.speed>3.25f,"deliberate restart failed");
    }
}
void variations(World& w){
    Controls c;Seasons s;auto& a=w.weather;
    w.setView("tea",c);auto start=c.camera.eye;
    s.set(2,true);a.set(0,0,true);
    constexpr float dt=1.f/60;
    for(int j=0;j<12;j++){
        int sky=j/3,hour=j%3;
        auto before=a.cover,light=a.light;
        a.set(sky,hour);
        check(before==a.cover&&light==a.light,"target discontinuity");
        for(int k=0;k<450;k++){
            a.step(dt,s.weights);
            check(a.wet>=0&&a.wet<=1&&a.snow>=0&&a.snow<=1,"surface reservoir overflow");
            check(std::abs(dot(a.cover+a.light,vec4(1))-2)<2e-5f&&std::abs(length(a.sun())-1)<1e-5f,"bad light or weather blend");
        }
        check(a.cover[sky]>.998f&&a.light[hour]>.998f,"target not reached");
        check(s.destination==2&&s.weights.z==1&&c.camera.eye==start,"independent season or pose changed");
    }
    float snow=a.snow;check(snow>.86f,"no accumulation");
    a.set(0,0);a.step(dt,s.weights);check(a.snow>.97f*snow,"instant snow melt");
    for(int i=0;i<1200;++i)a.step(dt,s.weights);
    check(a.snow<snow*.75f&&a.wet>.05f,"thaw did not leave damp stone");
    for(int i=0;i<25000;++i){
        a.set((i/35)%4,(i/23)%4);auto before=a.fetch;a.step(dt,s.weights);
        check(a.fetch>before&&a.fetch-before<.09,"cloud motion discontinuity");
        auto key=a.sun();
        check(std::abs(length(key)-1)<.00001f&&key.y>.02f&&key.y<.99f,
              "invalid shadow basis on rapid day change");
    }
    a.set(0,0);for(int i=0;i<60*180;++i)a.step(dt,s.weights);
    check(a.cover==vec4(1,0,0,0)&&a.light==a.cover,"long tour left subnormal weights");
    // At dawn/sunset the two shafts must not sweep across the horizon
    // while they still contribute a visible disc or a reflected highlight.
    for(int source:{1,3,0})for(int dir:{0,1}){
        a.set(0,source,true);
        auto solar=normalize(xz(a.dayAxis())),lunar=normalize(xz(a.moonAxis()));
        a.set(0,dir?2:source,true);
        a.set(0,dir?source:2);
        for(int i=0;i<650;++i){
            a.step(dt,s.weights);
            auto key=normalize(xz(a.sun()));
            if(a.light.z<.294f)check(distance(key,solar)<.0001f,"sunset drift");
            if(a.light.z>.736f)check(distance(key,lunar)<.0001f,"moon drift");
        }
    }
    std::cout<<"weather=12 residual_snow="<<snow<<" retarget_steps=25000\n";
}
void life(World& w){
    Controls c;
    auto where=[&](const char* id){return w.views.at(id).eye;};
    check(w.shelter(where("pinghu-windows"))&&!w.shelter(where("santan")),"roof or open water misclassified");
    check(!w.greet(where("tea"))&&w.greet(where("pinghu-cat"))&&!w.greet(where("pinghu-cat")),"cat proximity or cooldown");
    auto origin=w.bell;
    check(!w.ring(where("pinghu"))&&w.ring(where("jingci-bell"))&&!w.ring(origin),"bell reach or cooldown");
    auto local=w.obstruction(origin,origin+vec3(.23f,0,.21f));
    auto beyond=w.obstruction(origin,origin+vec3(0,42,0));
    check(local<.05f&&beyond>.35f,"temple roof not in direct audio path");
    vec2 p=w.shoal;auto mean=[&](){float sum=0;for(auto f:w.fish)sum+=distance(f.p,p);return sum/w.fish.size();};
    float before=mean();for(int i=0;i<12;++i)w.water(p);
    check(w.rings.size()==8&&w.scare>0,"ripple budget");
    constexpr float dt=1.f/60;
    for(int j=1;j<=60;++j)w.update(c,dt,dt*j,vec4(0,0,1,0));
    float after=mean();check(after>before+.095f,"no koi escape response");
    for(int j=61;j<=600;++j)w.update(c,dt,dt*j,vec4(0,0,1,0));
    check(w.rings.empty()&&w.scare==0&&w.ring(origin),"ring decay or second bell");
    for(auto f:w.fish)check(ground(f.p)<-.44f&&distance(f.p,p)<5.1f,"koi on shore");
    std::cout<<"mean_koi_radius="<<before<<" -> "<<after<<" roof_occlusion="<<beyond<<'\n';
}
}
int main(int argc,char** argv)try{
    auto w=wl::create(argc>1?std::filesystem::u8path(argv[1]):"final/assets");
    pendulum(*w);quietWater(*w);survey(*w);boats(*w);variations(*w);life(*w);
    std::cout<<"West Lake checks passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
