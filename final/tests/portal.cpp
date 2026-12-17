#include "Portal.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace grove;
using Phase=Passage::Phase;
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}

void cursor(){
    for(int j:{0,1,282,720,721})for(int i:{0,56,1279,1280,1281}){
        double x=(i+.5)/2.,y=(j+.5)/2.;
        fitCursor(x,y,361,1281,721,1,1);
        auto px=mapCursor(x,y,641,361,1281,721);
        if(i==1281||j==0)require(!px,"cursor hit viewport padding");
        else require(px&&px.x==i&&px.y==721-j,"negative pixel coordinates after Retina rounding");
    }
    auto retina=[](double x,double y){return mapCursor(x,y,960,540,1920,1080);};
    auto top=retina(0,0),bottom=retina(std::nextafter(960.,0.),std::nextafter(540.,0.));
    require(top&&top.x==0&&top.y==1079&&bottom&&bottom.x==1919&&bottom.y==0,"framebuffer corners");
    auto at=retina(100.5,50.25);
    require(at.x==201&&at.y==979,"subpixel Retina coordinates");
    at=mapCursor(8.4,7.8,800,600,1000,900);
    require(at.x==10&&at.y==888,"fractional independent DPI scales");
    require(!retina(960,0)&&!retina(0,540)&&!retina(-.01,0)&&!retina(0,-.01),"outside clamped onto object");
    require(!retina(std::numeric_limits<double>::quiet_NaN(),0)&&
            !retina(0,std::numeric_limits<double>::infinity()),"non-finite cursor");
    require(!mapCursor(0,0,0,10,10,10)&&!mapCursor(0,0,10,-1,10,10)&&
            !mapCursor(0,0,10,10,0,10)&&!mapCursor(0,0,10,10,10,0),"minimized surface");

    // The transition starts at the centre of the selected GL texel. Exercise
    // odd, nonuniform and portrait surfaces, including their last row.
    auto roundTrip=[](int w,int h,int fw,int fh){
        for(int y=0;y<fh;++y)for(int x=0;x<fw;++x){
            auto uv=Pixel{x,y}.uv(fw,fh);
            require(std::abs(double(uv.x)*fw-x-.5)<.001&&std::abs(double(uv.y)*fh-y-.5)<.001,
                    "origin shifted off pixel centre");
            auto hit=mapCursor(double(uv.x)*w,(1.-double(uv.y))*h,w,h,fw,fh);
            require(hit.x==x&&hit.y==y,"cursor / origin round trip");
        }
    };
    roundTrip(1,1,1,1);
    roundTrip(641,359,801,539);
    roundTrip(360,640,720,1280);
}

void presses(){
    ShortPress p;
    constexpr std::uint64_t epoch=(std::uint64_t{1}<<32)+9;
    auto begin=[&](Pick target){p.begin(target,epoch,0,10,20);};
    require(!p.pending()&&!p.eligible(epoch,0,10,20),"release without press");
    // A rejected stone click cannot fall through to the lake, even at an edge.
    for(auto down:{Pick::None,Pick::Sky,Pick::Lake,Pick::Stone,Pick::Teapot,Pick::Book})
        for(auto up:{Pick::None,Pick::Sky,Pick::Lake,Pick::Stone,Pick::Teapot,Pick::Book}){
            begin(down);
            auto result=p.finish(up,epoch,.12,10.25,20.5);
            require((result==Pick::Stone)==(down==Pick::Stone&&up==down),"stone ownership");
            require((result==Pick::Book)==(down==Pick::Book&&up==down),"book ownership");
            require((result==Pick::Teapot)==(down==Pick::Teapot&&up==down),"teapot ownership");
            require((result==Pick::Lake)==(down==Pick::Lake&&up==down),"lake ownership");
            require(!p.pending()&&p.finish(up,epoch,.13,10,20)==Pick::None,"release consumed twice");
        }
    for(auto target:{Pick::Stone,Pick::Lake,Pick::Teapot,Pick::Book}){
        begin(target);
        require(p.within(6,20)&&p.within(14,20)&&p.finish(target,epoch,.28,14,20)==target,
                "logical radius and time limits must be inclusive");
        begin(target);
        require(p.within(12,22)&&!p.within(13,23)&&!p.within(10,20)&&
                p.finish(target,epoch,.12,10,20)==Pick::None,"drag returned to press point");
        begin(target);
        require(p.finish(target,epoch,.12,10,24.01)==Pick::None,"release moved without motion event");
        begin(target);
        require(p.finish(target,epoch,.28001,10,20)==Pick::None,"long press");
        begin(target);
        require(p.finish(target,epoch,-.01,10,20)==Pick::None,"backwards clock");
        begin(target);
        require(p.finish(target,9,.12,10,20)==Pick::None,"stale scene epoch");
        begin(target);p.cancel();
        require(p.finish(target,epoch,.12,10,20)==Pick::None,"cancelled press revived");
    }
}

void journey(Passage& p,Place from,double dt,Pick by=Pick::Stone){
    const bool inbound=from==Place::Islet;
    const auto to=inbound?(by==Pick::Stone?Place::Grove:Place::WestLake):Place::Islet;
    const auto serial=p.serial+1;
    glm::vec2 origin(.25f,.625f);
    require(p.accepted(from,origin,by)&&p.object==by&&p.phase==Phase::Closing&&p.time==0,"request not started");
    int commits=0;
    bool revealed=false;
    for(int frame=0;p.busy()&&frame<1000;++frame){
        const auto phase=p.phase;
        const auto time=p.time;
        require(!p.accepted(from,{0,0})&&!p.accepted(to,{1,1}),"reentrant passage");
        require(!p.advance(0)&&!p.advance(-1)&&p.phase==phase&&p.time==time,"paused clock advanced");
        require(p.serial==serial&&p.destination==to&&p.origin==origin,"request overwritten");
        require(p.visual()==glm::vec4(float(time),inbound?1.f:-1.f,origin),"incorrect shader parameters");
        p.presented();
        require(p.phase==phase,"unrelated presentation changed phase");
        bool commit=p.advance(dt);
        if(p.busy())require(p.time>=time&&p.time<=time+.100001,"unbounded time debt after resume");
        if(commit){
            ++commits;
            require(phase==Phase::Covered&&time>=Passage::cover&&p.phase==Phase::Landing&&
                    p.time==Passage::transfer,"commit outside full cover");
            // The new world can take several frames to supply its first image.
            origin={.73f,.36f};p.origin=origin;
            for(int i=0;i<8;++i)
                require(!p.accepted(to,{0,0})&&!p.advance(2.)&&p.phase==Phase::Landing&&
                        p.time==Passage::transfer,"landing revealed before first valid presentation");
            p.presented();
            require(p.phase==Phase::Opening&&p.time<Passage::reveal,"no covered destination frame");
        }else if(phase==Phase::Closing){
            require(p.phase==(p.time<Passage::cover?Phase::Closing:Phase::Covered),"skipped covered frame");
        }else if(phase==Phase::Covered){
            require(p.phase==Phase::Covered&&p.time<Passage::transfer,"late or silent commit");
        }else{
            require(phase==Phase::Opening&&commits==1,"opening without exactly one commit");
            revealed|=time>=Passage::reveal;
            require(p.busy()==(time+std::min(.1,dt)<Passage::duration),"incorrect closing time");
        }
    }
    require(!p.busy()&&p.time==0&&p.visual().x<0&&commits==1&&revealed,"incomplete passage");
    require(!p.advance(8.)&&!p.busy()&&p.serial==serial,"queued request or second commit");
}

void passages(){
    Passage p;
    require(!p.accepted(Place::Stress,{.5f,.5f})&&!p.busy()&&p.serial==0,"stress portal enabled");
    for(auto stop:{Phase::Closing,Phase::Covered,Phase::Landing,Phase::Opening}){
        require(p.accepted(Place::Islet,{.2f,.4f}),"retry rejected");
        for(int n=0;n<32&&p.phase!=stop;++n)
            if(p.advance(.1)&&stop==Phase::Opening)p.presented();
        require(p.phase==stop,"unreachable cancellation phase");
        p.cancel();p.presented();
        require(!p.busy()&&p.time==0&&p.visual().x<0&&!p.advance(.1),"stale presentation after cancel");
    }
    for(auto from:{Place::Islet,Place::Grove,Place::WestLake,Place::Stress})
        for(auto by:{Pick::None,Pick::Lake,Pick::Sky,Pick::Stone,Pick::Teapot,Pick::Book}){
            bool valid=(by==Pick::Stone&&(from==Place::Islet||from==Place::Grove))||
                       (by==Pick::Teapot&&(from==Place::Islet||from==Place::WestLake));
            require(p.accepted(from,{.5f,.5f},by)==valid,"unexpected object route");
            p.cancel();
        }
    for(int i=0;i<20;++i){
        journey(p,Place::Islet,i%2?1./91:1./63,Pick::Teapot);
        journey(p,Place::WestLake,i%2?1./24:8.,Pick::Teapot);
        journey(p,Place::Islet,i%2?1./144:1./60);
        journey(p,Place::Grove,i%2?1./30:3.5);
    }
}
}

int main()try{
    cursor();presses();passages();
    std::cout<<"Portal cursor, click arbitration, cancellation and 20 stone + 20 teapot round trips passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
