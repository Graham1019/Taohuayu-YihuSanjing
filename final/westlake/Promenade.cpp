#include "Model.hpp"
#include "geo/Geo.hpp"
#include <array>
#include <cmath>
#include <map>
#include <utility>

namespace wl {
using namespace glm;
namespace {
constexpr vec3 up{0,1,0};
constexpr float tau=6.283185307f;
#include "SmallMesh.inl"

struct Fixture {vec2 base,along;float height;};
constexpr Fixture locations[]={
#include "geo/ShoreLamps.inl"
};
struct Pair {Tool main,close;};
}

void shoreLamps(Model& model){
    // Lamps of the same group share one static batch and one detail batch.
    // Split long stretches spatially rather than preparing one lake-wide box.
    std::map<std::pair<int,int>,Pair> cells;
    const vec3 brass(.746f,.481f,.157f),iron(.201f,.236f,.216f),
        cap(.186f,.162f,.143f),stone(.479f,.458f,.397f);
    for(auto [p,t,height]:locations){
        float y=ground(p);
        vec3 foot{p.x,y,p.y},centre=foot+up*height;
        vec3 u{t.x,0,t.y},v{-t.y,0,t.x};
        auto& [b,d]=cells[{int(std::floor(p.x/271)),int(std::floor(p.y/271))}];
        model.pathLights.emplace_back(centre,height);
        model.walls.push_back({p,p,.148f,y-.32f,centre.y+.457f});
        // Bed into the slope, taper to the shaft, then open out under the globe.
        d.kind=Stone;d.box(foot+up*.016f,.173f*u,.137f*up,-v*.173f,stone);
        d.box(foot+up*.156f,.181f*u,.026f*up,-v*.181f,stone*1.174f);
        b.kind=Bronze;
        b.rod(foot-up*.131f,foot+up*.243f,.129f,.124f,iron,8);
        b.rod(foot+up*.243f,centre-up*.342f,.087f,.047f,iron,8);
        b.rod(centre-up*.342f,centre-up*.261f,.046f,.229f,cap,8);
        b.rod(centre-up*.261f,centre-up*.217f,.202f,.189f,iron,8);
        b.kind=Lantern;
        float warmth=.083f*std::sin(p.x*.136f+p.y*.211f);
        b.rod(centre-up*.217f,centre+up*.194f,.174f,.211f,
              {1.f,.826f+warmth,.529f+1.273f*warmth},8);
        b.kind=Bronze;
        b.rod(centre+up*.194f,centre+up*.233f,.284f,.277f,iron,8);
        b.rod(centre+up*.233f,centre+up*.397f,.277f,.036f,cap,8);
        d.kind=Bronze;
        d.rod(foot+up*.24f,foot+up*.569f,.111f,.087f,cap,8);
        for(float h:{.214f,.287f,.506f,.572f}){
            float r=h<.28f?.129f:h<.5f?.117f:.096f;
            d.rod(foot+h*up,foot+(h+.015f)*up,r,r,brass,12);
        }
        d.rod(centre+.397f*up,centre+.451f*up,.038f,.016f,brass,8);
        d.rod(centre-.241f*up,centre-.229f*up,.211f,.211f,brass,8);
        for(int j=0;j<8;++j){
            auto side=vec3(cos(j*tau/8.f),0.f,sin(j*tau/8.f));
            d.rod(centre-.221f*up+.174f*side,centre+.197f*up+.211f*side,.009f,.009f,iron,5);
            d.rod(centre+.231f*up+.276f*side,centre+.397f*up+.035f*side,.008f,.003f,iron,5);
        }
        // Small pierced diamond on the face towards the lake and its path.
        for(float side:{-1.f,1.f}){
            auto face=centre+v*side*.201f;
            vec3 vertical=.091f*up+v*side*.008f;
            d.rod(centre-up*.222f+v*side*.181f,face-vertical,.004f,.004f,iron,5);
            d.rod(face+vertical,centre+up*.21f+v*side*.221f,.004f,.004f,iron,5);
            for(float s:{-1.f,1.f}){
                d.rod(face-vertical,face+.043f*s*u,.004f,.004f,iron,5);
                d.rod(face+.043f*s*u,face+vertical,.004f,.004f,iron,5);
            }
        }
    }
    for(auto& kv:cells){
        model.add(std::move(kv.second.main.m),0,2080);
        model.add(std::move(kv.second.close.m),0,79);
    }
}
}
