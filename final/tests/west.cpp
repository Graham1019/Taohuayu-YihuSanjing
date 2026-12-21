#include "West.hpp"
#include "WillowLane.hpp"
#include "Renderer.hpp"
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
void courtyard(const World& w){
    using namespace willowLane;
    const vec2 axis=normalize(endPoint-origin),left(-axis.y,axis.x);
    int cobbles=0,flagstones=0,faces=0;
    float area=0,worst=1,highest=0;
    for(const auto& b:w.model.batches){
        auto& v=b.mesh.vertices;
        if(v.empty()||v.front().kind!=Stone||(v.front().part!=61.f&&v.front().part!=62.f))continue;
        check(b.far>=85&&!b.casts,"near road must cover the approach");
        auto& ids=b.mesh.indices;
        check(ids.size()%9==0,"unfinished bevel");
        unsigned last=~0u;
        for(size_t j=0;j<ids.size();j+=9){
            if(ids[j]!=last){
                auto& a=v.at(ids[j]);last=ids[j];
                vec2 delta=xz(a.p)-origin;
                float x=dot(delta,axis),z=dot(delta,left);
                check(x>start-.001f&&x<end+.001f,"beyond end of dry lane");
                if(a.part==61.f){
                    check(std::abs(z)<edge,"stone in planting bed");++cobbles;
                }else{
                    check(clearance(z)<-.236f,"unregistered verge stone");++flagstones;
                }
                highest=std::max(highest,a.p.y-ground(xz(a.p)));
            }
            for(size_t t=j;t<j+9;t+=3){
                auto p=v.at(ids[t]).p,q=v.at(ids[t+1]).p,r=v.at(ids[t+2]).p;
                float a=.5f*cross(q-p,r-p).y;
                check(a>1.e-7f,"inverted or degenerate stone");
                if(v.at(ids[j]).part==61.f)area+=a;
                worst=std::min(worst,a);++faces;
            }
        }
    }
    float cover=area/(2.f*edge*(end-start));
    std::cout<<"Liulang stones="<<cobbles<<" verge="<<flagstones<<" faces="<<faces
             <<" min_xz_area="<<worst<<" road_cover="<<cover<<" max_rise="<<highest<<'\n';
    check(cobbles==2595&&flagstones>=105&&cover>.89f&&cover<1&&highest<.014f,"broken stone path");
}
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
void boatDepth(World& w,bool island){
    const auto& boats=w.model.groups.at(island?w.islandMooring:w.mooringGroup);
    const auto& fleet=boats.instances;
    check(fleet.size()==(island?9:10) && boats.levels.size()==3,"missing punts or LOD at Twin Peaks");
    float lowest=9,bed=9,margin=9,rope=0;
    const vec2 buoy=island?vec2(-538.40243f,-346.43125f):vec2(-474.5981f,-123.8056f);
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
                    if(v.p.x<(island?-4.055f:-3.58f))
                        line=std::min(line,distance(buoy,loc)+std::abs(p.y-.241f*a.posScale.w));
                    continue;
                }
                float heave=std::abs(p.x)*.0093f+std::abs(p.z)*(.014f+.003f*15.f);
                if(v.part==10)deck=std::min(deck,center.y+p.y-heave);
                if(v.part==6 && p.y<0.f)bed=std::min(bed,center.y+p.y-heave-ground(loc));
                profiles[i].push_back(loc);
            }
            check(deck<.2f&&profiles[i].size()>30,"empty deck or hull sample");
            lowest=std::min(lowest,deck);
            rope=std::max(rope,line);
            // Equal-size punts use the original line of centres. Different
            // rope runs shift the centres radially at the island. A common
            // separating line through the shared pin can still prove a gap.
            for(size_t j=0;j<i;++j){
                vec2 a=xz(center)-buoy,b=xz(vec3(fleet[j].posScale))-buoy;
                auto gap=[&](vec2 axis){
                    float lo=1e6f,hi=-1e6f;
                    for(auto p:profiles[i])lo=std::min(lo,dot(axis,p-buoy));
                    for(auto p:profiles[j])hi=std::max(hi,dot(axis,p-buoy));
                    return lo-hi;
                };
                float dist=gap(normalize(a-b));
                if(island)dist=std::max(dist,gap(normalize(normalize(a)-normalize(b))));
                margin=std::min(margin,dist);
            }
        }
    }
    std::cout<<"berth="<<(island?"island":"open")<<" punt_gap_m="<<margin<<" minimum_freeboard_m="<<lowest
             <<" keel_clearance_m="<<bed<<" buoy_attachment_m="<<rope<<'\n';
    check(margin>.05f&&lowest>.02f&&bed>.15f&&bed<9.f&&rope<.099f,"grounded, wet, overlapping or unmoored punt");
}
void quietWater(World& w){
    boatDepth(w,false);
    boatDepth(w,true);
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
            check(std::abs(dot(a.cover+a.light,vec4(1))-2)<2e-5f&&std::abs(length(a.sun(s.weights))-1)<1e-5f,"bad light or weather blend");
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
        auto key=a.sun(s.weights);
        check(std::abs(length(key)-1)<.00001f&&key.y>.02f&&key.y<.99f,
              "invalid shadow basis on rapid day change");
    }
    a.set(0,0);for(int i=0;i<60*180;++i)a.step(dt,s.weights);
    check(a.cover==vec4(1,0,0,0)&&a.light==a.cover,"long tour left subnormal weights");
    // At dawn/sunset the two shafts must not sweep across the horizon
    // while they still contribute a visible disc or a reflected highlight.
    for(int source:{1,3,0})for(int dir:{0,1}){
        a.set(0,source,true);
        auto solar=normalize(xz(a.dayAxis(s.weights))),lunar=normalize(xz(a.moonAxis()));
        a.set(0,dir?2:source,true);
        a.set(0,dir?source:2);
        for(int i=0;i<650;++i){
            a.step(dt,s.weights);
            auto key=normalize(xz(a.sun(s.weights)));
            if(a.light.z<.294f)check(distance(key,solar)<.0001f,"sunset drift");
            if(a.light.z>.736f)check(distance(key,lunar)<.0001f,"moon drift");
        }
    }
    std::cout<<"weather=12 residual_snow="<<snow<<" retarget_steps=25000\n";
}
void tracks(World& w){
    const auto original=w.weather;
    auto path=[&](int rate,int weather,bool sprint){
        Controls c;c.width=1280;c.height=720;
        w.trail={};w.setView("duanqiao-walk",c,true);
        w.weather.set(weather,0,true);
        c.shift=sprint;c.forward=true;
        float dt=1.f/rate;
        for(int i=0;i<rate*4;++i)w.control(c,dt,dt);
        return w.trail;
    };
    auto standard=path(60,3,false);
    check(standard.stamps.size()==10&&standard.serial==10,"snow step count");
    float error=0;
    for(int rate:{30,90,144}){
        auto t=path(rate,3,false);
        check(t.stamps.size()==standard.stamps.size(),"cadence changed with frame rate");
        for(size_t i=0;i<t.stamps.size();++i){
            auto& s=t.stamps[i];
            check(s.side==((i&1)?-1:1)&&s.pressure>.9f,"feet failed to alternate");
            check(std::abs(w.surface(xz(s.p))-s.p.y)<.007f,"footprint left deck");
            error=std::max(error,distance(s.p,standard.stamps[i].p));
        }
    }
    check(error<.025f,"footprints drifted with frame rate");
    auto dry=path(60,0,false),rain=path(60,1,false),sprint=path(60,3,true);
    check(dry.serial==10&&dry.stamps.empty(),"dry ground or muted contact");
    check(rain.stamps.size()==10&&rain.stamps[0].pressure==0&&rain.stamps[0].moisture>.9f,"rain tread");
    check(sprint.serial==16&&sprint.stamps.size()==16,"sprint spacing");
    Controls c;
    w.setView("pinghu",c);c.forward=true;
    for(int i=0;i<120;++i)w.control(c,1.f/60,1./60);
    check(w.trail.serial==16,"false marks across a jump or flight");
    auto start=w.trail.stamps[0];
    w.trail.settle(w.weather,0);
    check(start.pressure==w.trail.stamps[0].pressure,"paused trail changed");
    for(int i=0;i<120;++i)w.trail.settle(w.weather,.01f);
    auto reduced=w.trail.stamps[0].pressure;
    check(reduced<start.pressure&&reduced>.66f,"snow did not refill gradually");
    w.weather.set(1,0);
    for(int i=0;i<1500;++i){
        w.weather.step(.01,vec4(0,1,0,0));
        w.trail.settle(w.weather,.01f);
    }
    check(w.trail.stamps.empty(),"rain did not wash out weight marks");
    w.weather=original;w.trail={};
    std::cout<<"steps=10 sprint=16 step_delta_m="<<error<<" residual_after_1.2="<<reduced<<'\n';
}
// The west verge is registered to the planted stems in metres. A sign
// flip in the azimuth leaves a similar silhouette but breaks the bark UV
// join. Keep the original phase and transform, including the western row.
void westStand(const World& w){
    struct Stock {
        const char* label;
        vec2 site;
        float family;
        bool hasBed=false;
    };
    const Stock stems[]{
        {"qy.arch",{-1696.761f,-903.77f},38,true},
        {"qy.ridge",{-1733.186f,-908.257f},38,true},
        {"qy.hollow",{-1728.5f,-907.5f},38,true},
        {"qy.brink",{-1726.23f,-909.f},38,true},
        {"qy.inner-crook",{-1724.25f,-899.75f},38},
        {"qy.inner-bent",{-1727.5f,-894.25f},38},
        {"qy.inlet-willow",{-1644.16174f,-855.81018f},36},
        {"qy.inner-spire",{-1713.38403f,-900.39148f},38},
        {"qy.outer-spire",{-1774.62024f,-910.5863f},38},
        {"qy.inner-shelter",{-1720.24f,-894.75f},33},
        {"qy.inner-laurel",{-1715.75f,-898.75f},33},
    };
    struct Plant {float height,yaw,scale,hue,phase;};
    constexpr Plant fit[]{
        {1.02502f,-.243f,1.341f,.439f,.321915f},
        {.601375f,2.916f,1.362f,.930f,.149682f},
        {.99488f,-1.461f,1.197f,.538f,.741096f},
        {1.004735f,-2.881f,1.214f,.519f,.249273f},
        {.96382159f,-2.823f,1.014f,.323f,.11783528f},
        {.65921938f,-.432f,1.044f,.394f,.49710017f},
        {.90174586f,-.245f,1.40074122f,.584f,.50857806f},
    };
    auto single=[&](const std::string& label,size_t levels)->const Group&{
        const Group* result=nullptr;
        for(auto& g:w.model.groups){
            if(g.levels.empty()||!g.levels.front().label||label!=g.levels.front().label)continue;
            check(!result&&g.instances.size()==1&&g.projected&&g.levels.size()==levels,
                  "invalid west stand group");
            float cursor=0;
            for(auto& b:g.levels){
                check(b.label&&label==b.label&&b.near==cursor&&b.far>cursor&&!b.mesh.indices.empty(),
                      "gap in Quyuan planting ranges");
                cursor=b.far;
            }
            result=&g;
        }
        check(result,"missing west stand group");
        return *result;
    };
    for(size_t k=0;k<std::size(stems);++k){
        const auto& s=stems[k];
        const auto& tree=single(s.label,5);
        const auto& t=tree.instances[0];
        check(tree.lodBlend>0&&t.info.w==s.family&&distance(xz(vec3(t.posScale)),s.site)<.003f,
              "lost projected crown or displaced tree");
        int copies=0;
        for(auto& g:w.model.groups)for(auto& plant:g.instances)
            if(plant.info.w==s.family&&distance(xz(vec3(plant.posScale)),s.site)<.003f)++copies;
        check(copies==1,"duplicate grove and singleton tree");
        if(k>=std::size(fit))continue;
        const auto& f=fit[k];
        quat yaw=angleAxis(f.yaw,vec3(0,1,0));
        check(distance(t.rotation,vec4(yaw.x,yaw.y,yaw.z,yaw.w))<.0001f&&
              std::abs(t.posScale.y-f.height)<.002f&&std::abs(t.posScale.w-f.scale)<.0001f&&
              distance(vec2(t.info),vec2(f.hue,f.phase))<.0001f,"changed west stem attachment");
        if(!s.hasBed)continue;
        const auto& bed=single(std::string(s.label)+"-soil",3);
        const auto& soil=bed.instances.front();
        check(soil.info.w==59.f&&distance(soil.posScale,vec4(s.site.x,0,s.site.y,1))<.003f&&
              soil.rotation==vec4(0,0,0,1),"root bed outside survey frame");
        for(auto& b:bed.levels){
            bool turf=false,wood=false;
            unsigned kerb=0;
            for(size_t i=0;i<b.mesh.vertices.size();++i){
                const auto& v=b.mesh.vertices[i];
                turf|=v.kind==56;
                wood|=v.kind==32&&v.part>=2&&v.part<3;
                // Studio only holds tangents up to the last mapped vertex.
                // The GPU upload pads trailing grass or grit records.
                if(v.kind==56||(v.kind==32&&v.part>=2&&v.part<3)){
                    const auto& t=b.mesh.studioTangents.at(i);
                    vec3 axis=vec3(t)/127.f;
                    check(std::abs(int(t.w))==127&&std::abs(dot(axis,v.n))<.014f&&
                          std::abs(dot(axis,axis)-1.f)<.017f,"invalid ground or root tangent");
                }
                if(v.kind==57&&v.part>=2){
                    int block=int(std::round((v.part-2.f)/.183f));
                    check(block>=0&&block<5,"unexpected stone id");
                    kerb|=1u<<block;
                }
            }
            check(turf&&wood==(k!=1)&&
                  kerb==(k==2?31u:0u),"incomplete root bed or paving return");
        }
    }
}

void quyuanStudies(World& w){
    westStand(w);
    // This tree comes from the jittered woodland grid, not a fixed placement.
    // Its shadow crosses the inlet when viewed from the eastern quay.
    int inletCasters=0;
    for(const auto& rule:w.model.crownRanges){
        if(!rule.label||std::string(rule.label)!="qy.inlet-shadow")continue;
        const auto& tree=w.model.groups.at(rule.group).instances.at(rule.instance);
        check(tree.info.w==33.f&&distance(xz(vec3(tree.posScale)),vec2(-1802.08459f,-849.74011f))<.012f&&
              std::abs(tree.posScale.w-1.167982f)<.0001f,"changed inlet tree seed or root");
        ++inletCasters;
    }
    check(inletCasters==1,"missing or duplicate inlet shadow caster");
    // Five B6 trees used to be consecutive instances of the same grove.
    // The two pairs of edited branches must not re-seed their neighbours.
    constexpr vec2 roots[]={{-1662.63f,-888.72f},{-1669.579f,-888.981f},{-1659.671f,-888.613f},
                            {-1656.466f,-895.433f},{-1673.13f,-890.57f}};
    int seen[5]{};
    for(const auto& cell:w.groves)for(const auto& owner:cell.second){
        const auto& g=w.model.groups.at(owner.group);
        const auto& t=g.instances.at(owner.index);
        for(unsigned k=0;k<std::size(roots);++k){
            if(distance(roots[k],xz(vec3(t.posScale)))>.005f)continue;
            check(t.info.w==34.f && g.driftKey(owner.group,owner.index)==6028236u+29173u*k,
                  "changed autumn random sequence");
            check(!w.shoots.at(owner.group).empty(),"missing shedding tips");
            ++seen[k];
        }
    }
    for(int n:seen)check(n==1,"duplicate or missing Quyuan emitter");
    // B6 group 34, instance 1 is the green fork behind the low bough.
    // Only its screen transition changes. Both sides of the split keep
    // the original windfall seeds and identical branch-tip reservoirs.
    constexpr unsigned pathGroup=34;
    const auto& parent=w.model.groups.at(pathGroup);
    check(parent.driftKeys.size()==parent.instances.size() && parent.instances.size()>1,
          "missing walkway grove seeds");
    for(unsigned k=0;k<parent.instances.size();++k){
        unsigned original=k==0?0:k+1;
        check(parent.driftKey(pathGroup,k)==55817u*pathGroup+29173u*original,
              "renumbered walkway neighbour");
    }
    int fork=0;
    for(const auto& cell:w.groves)for(const auto& owner:cell.second){
        const auto& g=w.model.groups.at(owner.group);
        const auto& t=g.instances.at(owner.index);
        if(distance(vec2(-1661.6857f,-892.13025f),xz(vec3(t.posScale)))>.005f)continue;
        check(t.info.w==35.f && g.driftKey(owner.group,owner.index)==1926951u &&
              g.instances.size()==1 && g.lodBlend>0.f,"missing walkway crown transition");
        check(!w.shoots.at(pathGroup).empty() && w.shoots.at(owner.group)==w.shoots.at(pathGroup),
              "changed walkway shedding points");
        ++fork;
    }
    check(fork==1,"duplicate or missing walkway crown");
    // The four roadside toes used to be outside the circular trunk.
    // Test a point over an exposed rib and a clear point on the footpath.
    struct Landing {vec2 trunk,rib,path;};
    constexpr Landing landing[]{
        {{-1655.48f,-892.718f},{.305f,-.625f},{-1.20f,.40f}},
        {{-1657.32f,-898.72f},{.64f,.19f},{-.84f,.01f}},
        {{-1657.643f,-907.021f},{.56f,.34f},{-.69f,.47f}},
        {{-1661.23f,-911.77f},{.50f,.38f},{-.79f,.26f}}
    };
    bool saved=w.visitors;
    w.visitors=false;
    for(auto& tree:landing){
        vec2 rib=tree.trunk+tree.rib, path=tree.trunk+tree.path;
        check(!w.clear(rib,w.surface(rib)),"unprotected root");
        check(pathDistance(path)<0.f&&w.clear(path,w.surface(path)),"blocked bank path");
    }
    for(vec2 rib:{vec2(-1696.761f,-903.77f)+vec2(-.59f,-.16f),
                  vec2(-1733.186f,-908.257f)+vec2(-.60f,-.13f),
                  vec2(-1728.5f,-907.5f)+vec2(-.52f,-.21f),
                  vec2(-1726.23f,-909.f)+vec2(.14f,-.55f)})
        check(!w.clear(rib,w.surface(rib)),"exposed west root");
    for(int i=-19;i<=19;++i){
        vec2 path=vec2(-1728.5f,-907.5f)+vec2(-1.13f,.065f*i);
        check(pathDistance(path)<0.f&&w.clear(path,w.surface(path)),"blocked path by tree bed");
    }
    w.visitors=saved;
    int privets=0;
    for(const auto& g:w.model.groups){
        if(g.levels.empty()||!g.levels.front().label||
           std::string(g.levels.front().label).find("qy.privet")!=0)continue;
        check(g.projected&&g.lodBlend>0.f&&g.levels.size()==5&&g.instances.size()==1,
              "lost shrub transition");
        check(g.instances.front().info.z==-6.f&&g.instances.front().info.w==39.f,
              "detached shrub wind");
        for(auto& lod:g.levels){
            const auto& v=lod.mesh.vertices;
            check(std::any_of(v.begin(),v.end(),[](const auto& t){return t.kind==32.f;})&&
                  std::any_of(v.begin(),v.end(),[](const auto& t){
                      return t.kind==43.f&&t.part>=7.f&&t.part<8.f;
                  }),"missing leaf or branch");
        }
        ++privets;
    }
    check(privets==5,"missing or duplicate understory");
    Controls c;
    auto sky=w.weather;
    for(const auto& view:quyuanViews){
        w.setView(view.id,c);
        check(w.site==1 && !w.cruise.aboard && c.mode==Controls::Mode::Flight,"invalid Quyuan study state");
        check(c.camera.eye==view.eye && c.camera.fov==view.fov && plateIndex(view.id)==-1,"changed study lens");
        check(w.weather.sky==sky.sky && w.weather.hour==sky.hour && w.weather.cover==sky.cover &&
              w.weather.light==sky.light && w.weather.visibility==sky.visibility,"travel changed mood");
    }
}
void promenade(World& w){
    Controls walk;
    walk.mode=Controls::Mode::Walk;
    check(w.visitors&&w.coachGroup==w.observerBase+World::observerKinds+2&&
          w.windowGroup==w.coachGroup+1&&w.visitorEnd==w.windowGroup+1,"missing promenade prototypes");
    float error=0;int people=0,bikes=0,soles=0;
    for(auto j=w.observerBase;j<w.coachGroup;++j){
        const auto& model=w.model.groups[j];
        bool cycling=j>=w.observerBase+World::observerKinds;
        check(model.levels.size()==2,"missing visitor LOD");
        for(const auto& instance:model.instances){
            cycling?++bikes:++people;
            vec3 base=instance.posScale;vec2 p=xz(base);
            const float h=w.surface(p);
            walk.camera.eye=at(p,h+1.57f);walk.approach=h;
            check(std::abs(h-base.y)<.0082f,"visitor outside deck");
            check(!w.clear(p,h),"visible visitor did not obstruct walking");
            check(w.visitorsShown(false,walk)&&w.clear(p,h),"ghost pedestrian collision or blocked position");
            check(!w.visitorsShown(true,walk)&&!w.visitors,"visitor appeared on top of a walker");
            walk.camera.eye=at(anchor("yudai"),6.045f);walk.approach=4.475f;
            check(w.visitorsShown(true,walk)&&w.visitors,"clear bridge not restored");
            vec4 q=instance.rotation;
            quat rotation(q.w,q.x,q.y,q.z);
            vec3 normal=rotation*vec3(0,1,0);
            vec2 slope=-xz(normal)/normal.y;
            auto twist=normalize(quat(q.w,0,q.y,0));
            for(auto& level:model.levels){
                int toes=0;
                for(auto& v:level.mesh.vertices){
                    if(v.p.y>.001f)continue;
                    vec3 relative=(twist*v.p)*instance.posScale.w;
                    float expected=base.y+relative.y+dot(xz(relative),slope);
                    float deck=w.surface(xz(relative)+p,h+.24f);
                    error=std::max(error,std::abs(expected-deck));
                    ++toes;
                }
                soles+=toes;
                check(toes>=2,"shoe or tyre lost ground contact");
            }
        }
    }
    const Group& coach=w.model.groups.at(w.coachGroup);
    const Group& panes=w.model.groups.at(w.windowGroup);
    auto bus=coach.instances.at(0),glass=panes.instances.at(0);
    check(glass.posScale==bus.posScale&&glass.rotation==bus.rotation,"window envelope detached");
    auto frame=quat(bus.rotation.w,bus.rotation.x,bus.rotation.y,bus.rotation.z);
    auto p=[&](vec3 v){return vec3(bus.posScale)+frame*v;};
    for(auto& lod:coach.levels){
        unsigned mask=0;
        for(auto& v:lod.mesh.vertices){
            check(std::isfinite(length(v.p))&&std::isfinite(length(v.n)),"invalid coach mesh");
            if(v.p.y>.0002f)continue;
            auto nearGround=p(v.p);
            error=std::max(error,std::abs(w.surface(xz(nearGround))-nearGround.y));
            mask|=1u<<((v.p.x<0?2:0)+(v.p.z<0?1:0));
        }
        check(mask==15,"missing coach wheel contact");
    }
    for(auto& v:panes.levels.front().mesh.vertices)
        check(v.kind==Glazing&&dot(v.p,v.n)>1.f,"inverted window");
    for(int i=-4;i<=4;++i){
        auto edge=xz(p({float(i),.72f,-1.16f}));
        auto lane=xz(p({float(i),.72f,-2.28f}));
        check(!w.clear(edge,w.surface(edge))&&w.clear(lane,w.surface(lane)),"lost lane at coach");
    }
    auto mid=xz(p({0,0,0}));
    walk.approach=w.surface(mid);walk.camera.eye=at(mid,walk.approach+1.57f);
    check(w.visitorsShown(false,walk)&&w.clear(mid,walk.approach),"ghost coach collision");
    check(!w.visitorsShown(true,walk),"coach appeared over a walker");
    walk.camera.eye=at(anchor("yudai"),6.045f);walk.approach=4.475f;
    check(w.visitorsShown(true,walk),"coach could not be restored");
    std::cout<<"visitors="<<people<<" cycles="<<bikes<<" ground_samples="<<soles<<" worst_deck_delta_m="<<error<<'\n';
    // The dressed pavers themselves are up to 8 mm above the floor.
    check(people>=24&&bikes==2&&error<.012f,"visitor foot or stand detached");
}
void almanac(){
    // Independent reference vectors, from the solar geometry worksheet.
    const vec3 expected[]={
        {-.16190182f,.89880776f,.40734802f},{-.14314684f,.98116075f,.12974036f},
        {-.19934754f,.58967201f,.78265413f},{-.12147823f,.63458693f,.76324470f}};
    float worst=0,closest=10;
    Weather w;
    for(int d=0;d<4;++d){
        vec4 season(0);season[d]=1;
        w.set(0,0,true);
        worst=std::max(worst,distance(expected[d],w.dayAxis(season)));
        check(distance(w.sun(season),expected[d])<.000004f,"wrong seasonal noon geometry");
        for(int j=0;j<=60;j++){
            auto s=mix(season,vec4(d==3,d==0,d==1,d==2),float(j)/60);
            for(int h=0;h<4;h++){
                w.set(0,h,true);
                auto base=w.sun(s);
                if(h==1||h==3){
                    check((h==1?base.x<0:base.x>0),"highlights switched sides");
                    check(abs(base.y-sin(h==1?.121f:.137f))<.000004f,"wrong horizon elevation");
                }
                for(int k=0;k<4;k++)for(int q=0;q<=90;q++){
                    vec4 a(0),b(0);a[h]=1;b[k]=1;
                    w.light=mix(a,b,float(q)/90.f);
                    auto key=w.sun(s);
                    closest=std::min(closest,length(xz(key)));
                    check(abs(length(key)-1)<.00001f&&key.y>.02f&&length(xz(key))>.016f,
                          "seasonal interpolant singular for shadows");
                }
            }
        }
    }
    std::cout<<"noon_direction_error="<<worst<<" min_horizontal_component="<<closest<<'\n';
}
void evening(World& w){
    Weather a;
    RidgeShadow ridge;
    check(!ridge.advance(w.relief,a.sun(vec4(0,0,1,0))),"midday needs a skyline");
    a.set(0,1,true);
    auto initial=a.light;
    a.evening(.153f);
    check(a.light==initial,"changing the hour was instantaneous");
    for(int i=0;i<960;++i)a.step(1./60,vec4(0,0,1,0));
    auto locked=a.target();
    check(distance(a.light,locked)<.00002f,"selected sunset did not hold");
    a.set(2,-1);
    for(int i=0;i<960;++i)a.step(1./60,vec4(0,0,1,0));
    check(distance(a.light,locked)<.00002f&&a.cover.z>.99f,"weather moved the sun");
    float worst=0;int tests=0;
    for(int j=0;j<=16;j++){
        a.evening(j*.012f,true);
        ridge.advance(w.relief,a.sun(vec4(0,0,1,0)));
        check(!ridge.advance(w.relief,a.sun(vec4(0,0,1,0))),"unnecessary horizon update");
        // Compare the prefix sweep to an exhaustive ray at texel centres.
        for(auto name:{"yudai","sudi","jingci","xiling","leifeng","quyuan","south","north","baochu","pinghu"}){
            const vec2 size{ridge.width,ridge.rows};
            ivec2 texel=ivec2(ridge.uv(anchor(name))*size);
            check(all(greaterThanEqual(texel,ivec2(0)))&&all(lessThan(texel,ivec2(size))),"observer off relief atlas");
            vec2 d=ridge.bearing;
            vec2 q=(vec2(texel)+.5f-size*.5f)*ridge.pitch;
            vec2 start=ridge.centre+vec2(d.y,-d.x)*q.x-d*q.y;
            float reference=-1e5f;
            for(int k=ridge.gap;k<=texel.y;++k){
                float range=k*ridge.pitch;
                reference=std::max(reference,w.relief.at(start+d*range)-ridge.grade*range);
            }
            vec2 baked=ridge.field[texel.y*ridge.width+texel.x];
            worst=std::max(worst,std::abs(baked.x-reference));++tests;
            check(baked.y>=4,"invalid angular penumbra");
        }
    }
    a.set(-1,3);
    check(a.twilight<0&&a.target().w>.99f,"four times no longer independent of sunset control");
    std::cout<<"skyline_queries="<<tests<<" max_height_algorithm_delta_m="<<worst<<'\n';
    check(worst<.012f,"ridgeline envelope differs from exhaustive march");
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
    courtyard(*w);pendulum(*w);quietWater(*w);survey(*w);boats(*w);variations(*w);life(*w);promenade(*w);almanac();evening(*w);tracks(*w);
    quyuanStudies(*w);
    std::cout<<"West Lake checks passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
