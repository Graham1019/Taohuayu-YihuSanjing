#include "Detail.hpp"
#include "ShadowReceivers.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include <iostream>
int main(){
    wl::Lens l{{0,3,0},{0,0,-1},{1,0,0},{0,1,0},.07438f,.66625f,.11f,1600,false};
    auto select=[&](float z,float far,float feature,bool retain=false,float from=0){
        return wl::detailVisibility(l,{0,3,-z},{1,1,1},from,far,feature,retain).keep;
    };
    auto require=[](bool ok){if(!ok)throw std::runtime_error("West lens regression");};
    require(wl::projectionFactor(.472f,1080,false)==1.f);
    require(wl::projectionFactor(.236f,2160,false)==.25f);
    require(wl::projectionFactor(.236f,2160,true)>.25f);
    // Low resolution, wide-angle backlit stations. The lens sits just
    // outside the yellow spray and inside the camphor shoot volume.
    float small=wl::projectionFactor(.509525f,540,true);
    require(wl::coarseFraction(6.346f*small,10.8f,.164f)==1.f);
    float tip=wl::overhangRange(6.346f,2.494f,1.29f);
    require(wl::coarseFraction(tip*small,10.8f,.164f)==0.f);
    require(wl::overhangRange(6.011f,.559f,1.567f)==0.f);
    require(wl::overhangRange(31.f,27.f,1.567f)==31.f);
    require(wl::overhangRange(12.f,0.f,0.f)==12.f);
    require(std::abs(wl::overhangRange(6.346f*.695f,2.494f*.695f,1.29f*.695f)/.695f-tip)<1.e-5f);
    require(wl::coarseFraction(2,2,0)==1.f&&wl::coarseFraction(1.99f,2,0)==0.f);
    for(int msaa:{1,2,4,8,16}){
        float last=0;
        for(int i=0;i<=2048;i++){
            float k=wl::coarseFraction(11+float(i)/160,17.4f,.164f);
            require(k>=last&&k<=1);
            last=k;
            if(k==0)continue;
            auto far=wl::lodSamples(k,msaa),near=wl::lodSamples(-k,msaa);
            require(far.split==near.split&&far.fraction==-near.fraction);
            require((far.fixed&near.fixed)==0&&((far.fixed|near.fixed)&near.split)==0);
            require((far.fixed|near.fixed|near.split)==(1u<<msaa)-1);
            float count=far.fraction;
            for(unsigned mask=far.fixed;mask;mask>>=1)count+=float(mask&1u);
            require(std::abs(k-count/msaa)<1.e-5f);
        }
        require(last==1.f);
    }
    require(select(192,47,.024f)&&select(144,91,.062f)&&select(144,31,.024f));
    require(!select(192,47,0)&&!select(-202,47,.024f)&&select(.14f,47,.024f));
    require(!select(70,47,.024f,false,47));
    for(float z:{47.9f,48.f,48.1f,48.5f,49.f}){
        bool near=select(z,47,0,true),other=select(z,78,0,false,47);
        require(near!=other);
    }
    require(!select(79.f,78,.024f,true,47));
    require(!select(248,47,.024f)&&select(248,47,.024f,true));
    require(!wl::detailVisibility(l,{98,3,-120},{1,1,1},0,31,.024f,false).keep);
    l.height=480;require(!select(192,47,.024f));
    l.height=1600;l.tanY=0;require(!select(192,47,.024f)&&select(32,47,.024f));
    l.tanY=.5f;require(!select(192,47,.024f));
    float wide=wl::instanceBias(.472f,1080,false);
    float tele=wl::instanceBias(.081f,1600,false);
    require(wide==1.f&&wl::instanceCut(92,238,wide)==92);
    require(wl::instanceCut(92,238,tele)==238&&wl::instanceCut(92,0,tele)==92);
    require(wl::instanceBias(.214f,480,false)>wl::instanceBias(.214f,1080,false));
    require(wl::instanceBias(.18f,1080,true)>wl::instanceBias(.18f,1080,false));
    l.tanY=.07438f;
    float prior=0;int fading=0;
    for(int j=0;j<160;++j){
        float z=271.f-float(j);
        auto result=wl::detailVisibility(l,{0,3,-z},{1,1,1},0,47,.024f,prior>0);
        require(result.coverage>=prior);
        if(result.coverage>0&&result.coverage<1)++fading;
        prior=result.coverage;
    }
    require(fading>26&&prior==1.f);
    // Include grazing angles, sun behind the camera, reversed/NDC edges,
    // points only visible in water and casters hundreds of metres outside.
    for(float angle:{7.f,30.f,69.f,100.f})for(float pitch:{-1.13f,-.09f,.35f,1.1f}){
        auto eye=glm::vec3(-1503,5.618f,1233);
        auto front=glm::vec3(0,std::sin(pitch),-std::cos(pitch));
        auto up=glm::vec3(0,std::cos(pitch),std::sin(pitch));
        float hy=std::tan(glm::radians(angle*.5f));
        auto vp=glm::perspective(glm::radians(angle),1.777f,.1f,15000.f)*
                glm::lookAt(glm::vec3(0),front,up);
        for(int i=0;i<34;i++){
            glm::vec3 light=glm::normalize(glm::vec3(std::sin(2.2f*i),.001f+.97f*std::abs(std::sin(.23f*i)),std::cos(2.2f*i)));
            wl::ShadowReceivers r(eye,vp,light,.04f);
            for(float x:{-1.f,0.f,1.f})for(float y:{-1.f,0.f,1.f})
                for(float z:{.12f,14.f,622.f})for(float t:{0.f,27.f,719.f}){
                    auto hit=eye+(front+(up*y+glm::vec3(x*1.777f,0,0))*hy)*z;
                    require(r.possible(hit+light*t,0));
                    hit.y*=-1.f;
                    require(r.possible(hit+light*t,0));
                }
        }
    }
    std::cout<<"zoom, depth, culling, near plane, resolution, fade, hysteresis and bounded shore groups OK\n";
}
