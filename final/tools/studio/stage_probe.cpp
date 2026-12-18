// Read the final imported fixtures through the production loader. Positions
// are extracted after the instance transform, not from an artist's mockup.
#include "Model.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <map>
// Vertical intersection limited to the actual tray under each foot.
// The optics and tray both have blue enamel. Material ID alone would
// also find the higher ring on the wash light.
float deckAt(const wl::Mesh& stock,float x,float z){
    float y=-1;
    for(size_t i=0;i<stock.indices.size();i+=3){
        auto& v=stock.vertices[stock.indices[i]];
        if(v.part!=472)continue;
        auto a=v.p,b=stock.vertices[stock.indices[i+1]].p-a,c=stock.vertices[stock.indices[i+2]].p-a;
        float det=b.x*c.z-b.z*c.x;
        if(std::abs(det)<1.e-8f)continue;
        float u=((x-a.x)*c.z-(z-a.z)*c.x)/det;
        float w=(b.x*(z-a.z)-b.z*(x-a.x))/det;
        if(u>=0&&w>=0&&u+w<=1)y=std::max(y,a.y+u*b.y+w*c.y);
    }
    return y;
}
int main(int argc,char** argv){
    using namespace wl;
    if(argc!=3)return 2;
    Model m;
    m.studioRoot=std::filesystem::path(argv[1])/"studio";
    assembleStageEquipment(m);
    if(m.groups.size()!=5)return 3;
    std::ofstream csv(argv[2]);
    csv<<"run,along,variant,layer,east,up,south,shell_low,front_east,front_up,front_south,edge_high,delta_mm\n";
    const vec2 base(-1449.63f,-748.97f);
    const vec2 u=glm::normalize(vec2(12.87f,27.65f));
    using Key=std::array<float,2>;
    struct Roof { float top=0,lip=0; vec3 front{}; };
    std::map<Key,Roof> seats;
    int nh=0,nwest=0,count=0;
    float gap=0,spread=0,inset=0;
    for(int i=4;i>=0;--i){
        auto& g=m.groups.at(i);
        if(g.levels.size()!=(i<3?4u:3u)||!g.shelter||g.instances.empty())return 4;
        for(auto& t:g.instances){
            vec3 off(t.posScale),q(t.rotation);float s=t.posScale.w;
            auto world=[&](vec3 p){return off+s*(p+2.f*glm::cross(q,glm::cross(q,p)+t.rotation.w*p));};
            Key key={off.x,off.z};
            bool west=s<.99f;
            const auto& stock=g.levels.front().mesh;
            if(i>=3){
                float lip=-1;
                for(auto& v:stock.vertices)if(v.part==471)lip=std::max(lip,v.p.z);
                float y=-1;
                // Include the turned upper edge of the five-millimetre fillet.
                for(auto& v:stock.vertices)if(v.part==471&&v.p.z>=lip-.0051f)y=std::max(y,v.p.y);
                float top=deckAt(stock,0,0);
                for(float x:{-.208f,.208f})for(float z:{-.176f,.176f})
                    if(std::abs(deckAt(stock,x,z)-top)>.0001f)return 10;
                if(std::abs(top-.106f)>.0001f||y<.098f||lip<.304f){
                    std::cerr<<"seat boundary "<<i<<" "<<top<<" "<<y<<" "<<lip<<"\n";
                    return 5;
                }
                Roof roof{off.y+top*s,y*s+off.y,world({0,y,lip})};
                if(!seats.emplace(key,roof).second)return 6;
                continue;
            }
            auto roof=seats.at(key);
            float low=1;
            for(auto& v:stock.vertices)low=std::min(low,v.p.y);
            low=off.y+s*low;gap=std::max(gap,low-roof.top);inset=std::max(inset,roof.top-low);
            int j=0;vec3 at;
            for(auto& b:g.levels){
                vec3 lo(1.e6f),hi(-1.e6f);
                for(auto& v:b.mesh.vertices){
                    if(glm::distance(v.p,g.center)>g.radius+.0001f)return 7;
                    if(v.kind!=Lantern||v.part!=232)continue;
                    lo=glm::min(lo,v.p);hi=glm::max(hi,v.p);
                }
                if(hi.x<lo.x)return 8;
                vec3 c=world((lo+hi)*.5f);
                if(!j)at=c;
                spread=std::max(spread,glm::distance(at,c));
                csv<<(west?"west":"north")<<','<<std::setprecision(10)<<glm::dot(vec2(off.x,off.z)-base,u)
                  <<','<<i<<','<<j++<<','<<c.x<<','<<c.y<<','<<c.z<<','<<low<<','
                  <<roof.front.x<<','<<roof.front.y<<','<<roof.front.z<<','<<roof.top<<','
                  <<1000.f*(low-roof.top)<<'\n';
                ++count;
            }
            nh++;nwest+=west;
        }
    }
    std::cout<<"heads "<<nh<<" west "<<nwest<<" trays "<<seats.size()
             <<" rows "<<count<<" max_inset_m "<<inset<<" max_separation_m "<<gap<<" max_lod_aperture_delta_m "<<spread<<"\n";
    return csv&&nh==96&&nh==int(seats.size())&&nwest==27&&gap<.0002f&&inset<.007f&&spread<.026f?0:9;
}
