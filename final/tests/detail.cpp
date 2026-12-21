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
    // A close camera can push a member of an ordinary tree batch through
    // all four hand-tuned boundaries without changing its neighbours.
    constexpr std::array<float,4> bands{8.f,21.f,46.f,126.f};
    for(unsigned k=0;k<bands.size();++k){
        auto before=wl::crownLevel(bands[k]*.89f,bands,.10f);
        auto on=wl::crownLevel(bands[k],bands,.10f);
        auto after=wl::crownLevel(bands[k]*1.11f,bands,.10f);
        require(before.level==k&&before.coarse==0);
        require(on.level==k&&std::abs(on.coarse-.5f)<1.e-5f);
        require(after.level==k+1&&after.coarse==0);
        require(wl::crownLevel(bands[k],bands,0).level==k+1);
    }
    // Independent light-map origins are permitted, parallel light rays
    // and a valid close-map depth interval are necessary for omission.
    {
        auto centre=glm::vec3(-1655,7,-892);
        auto light=[](glm::vec3 d){
            return glm::ortho(-42.f,42.f,-42.f,42.f,1.f,393.f)*
                   glm::lookAt(glm::normalize(d)*196.f,glm::vec3(0),glm::vec3(0,1,0));
        };
        auto mat=light({-.2f,.59f,.78f});
        auto inv=glm::inverse(mat);
        auto point=[&](float x,float y,float z){return centre+glm::vec3(inv*glm::vec4(x,y,z,1));};
        wl::InnerShadow inner(centre,mat,centre);
        require(inner.covers(centre,8));
        require(inner.covers(point(-.46f,.43f,0.f),8));
        require(!inner.covers(point(.7f,.0f,0.f),2));
        require(!inner.covers(point(0,-.81f,0),0));
        require(!inner.covers(point(.2f,.2f,.95f),6));
        require(!wl::InnerShadow().covers(centre,0));
        require(!wl::InnerShadow(centre,light({.8f,.11f,-.5f}),centre).enabled);
        require(!wl::InnerShadow(centre,light({.8f,-.71f,-.5f}),centre).enabled);
        require(!wl::InnerShadow(point(0,0,.85f),mat,centre).enabled);
        auto high=centre+glm::vec3(0,158,0);
        require(!wl::InnerShadow(high,mat,high).enabled);
        for(float x:{-.81f,.81f})for(float y:{-.81f,.81f})require(point(x,y,1).y< -32.f);
    }
    // Rays through the full receiver ellipsoid, grazing both spherical
    // tree bounds and rectangular caster boxes. Exercise grazing sun,
    // steep sun and light from behind the camera.
    {
        const glm::vec3 extent(15.5f,20.7f,22.5f),half(2.41f,7.33f,4.02f);
        for(auto sun:{glm::vec3(-.2f,.59f,.78f),glm::vec3(-.9f,.011f,.31f),
                      glm::vec3(.14f,.96f,-.22f),glm::vec3(0.f,1.f,0.f)}){
            sun=glm::normalize(sun);
            wl::CanopyFootprint patch(extent,sun);
            for(int j=-6;j<=6;++j)for(int i=0;i<48;++i){
                float y=j/6.f,rad=std::sqrt(std::max(0.f,1.f-y*y)),turn=i*.1309f;
                glm::vec3 n(rad*std::cos(turn),y,rad*std::sin(turn));
                for(float depth:{0.f,.1f,5.f,63.f,380.f}){
                    glm::vec3 caster=extent*n+depth*sun;
                    require(patch.reaches(caster,0,glm::vec3(0)));
                    require(patch.reaches(caster+11.f*n,11.f,glm::vec3(0)));
                    require(patch.reaches(caster+half*glm::sign(n),0,half));
                }
            }
            require(!patch.reaches(-sun*52.f,0,half));
        }
        // The terrace bounds are close to the receiving trees. Keep
        // them for a low afternoon sun, omit them for the noon sun.
        glm::vec3 offset(-34.61f,-8.65f,7.12f),roof(12.89f,5.59f,6.97f);
        require(wl::CanopyFootprint(extent,{-.92f,.18f,.19f}).reaches(offset,0,roof));
        require(!wl::CanopyFootprint(extent,{-.20f,.59f,.78f}).reaches(offset,0,roof));
    }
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
