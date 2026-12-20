#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <glm/glm.hpp>

namespace wl {
// Conservative receiver test for directional shadow maps. If x is in the
// visible cone, a caster lies at x + t*light for t >= 0. For every inward
// plane n, n.x >= 0. Keep n when n.light >= 0 and eliminate t for pairs of
// opposite sign. Omitting near/far clips can only enlarge the resulting set.
// This is also valid for a reflecting camera with a negative determinant.
struct ReceiverCone {
    glm::vec3 origin{};
    std::array<glm::vec3,8> planes{}; // at most 4 positive + 2*2 pairs
    int count=0;
    ReceiverCone()=default;
    ReceiverCone(glm::vec3 p,const glm::mat4& clip,glm::vec3 light):origin(p){
        auto q=glm::transpose(clip);
        glm::vec3 side[4];float strength[4];
        for(int i=0;i<4;++i){
            auto n=glm::normalize(glm::vec3(q[3]+q[i/2]*(i%2?-1.f:1.f)));
            side[i]=n;
            strength[i]=glm::dot(n,light);
            if(strength[i]>=0)planes[count++]=n;
        }
        for(int i=0;i<4;++i)if(strength[i]>0)
            for(int j=0;j<4;++j)if(strength[j]<0){
                auto limit=strength[i]*side[j]-strength[j]*side[i];
                if(glm::dot(limit,limit)>1.e-9f)planes[count++]=glm::normalize(limit);
            }
    }
    bool possible(glm::vec3 p,float extent)const{
        auto v=p-origin;
        for(int i=0;i<count;++i)if(glm::dot(v,planes[i]) < -extent)return false;
        return true;
    }
};
struct ShadowReceivers {
    ReceiverCone direct,reflected;
    float margin=0;
    ShadowReceivers()=default;
    ShadowReceivers(glm::vec3 eye,const glm::mat4& clip,glm::vec3 light,float guard):
        direct(eye,clip,light),margin(guard){
        auto image=clip;image[1]*=-1.f;eye.y*=-1.f;
        reflected=ReceiverCone(eye,image,light);
    }
    bool possible(glm::vec3 p,float radius)const{
        return direct.possible(p,radius+margin)||reflected.possible(p,radius+margin);
    }
};
// Two parallel directional shadow maps. The outer map is never sampled
// inside the inner 80% of the close projection, unless a receiver is
// outside its depth range (see sunprint.glsl and westAir.frag).
struct InnerShadow {
    glm::mat4 clip{1};
    glm::vec3 origin{},scale{};
    bool enabled=false;
    InnerShadow()=default;
    InnerShadow(glm::vec3 eye,glm::mat4 nearLight,glm::vec3 centre):
        clip(nearLight),origin(centre){
        auto world=glm::inverse(clip);
        // A receiver in front of the volume faces the light before any
        // enclosed caster. Past the back plane the light ray must descend
        // below all scene geometry, even at the highest interior corner.
        if(world[2].y>=0)return;
        float rear=centre.y+world[3].y+world[2].y+
                   .81f*(std::abs(world[0].y)+std::abs(world[1].y));
        if(rear> -32.f)return;
        auto rows=glm::transpose(clip);
        for(int k=0;k<3;++k)scale[k]=glm::length(glm::vec3(rows[k]));
        // Volume scattering integrates up to 72 metres from the eye.
        float z=(clip*glm::vec4(eye-centre,1)).z;
        enabled=std::abs(z)+74.f*scale.z<1.f;
    }
    bool covers(glm::vec3 p,float radius)const{
        if(!enabled)return false;
        // Four metres enclose motion, the remote depth filter (2304
        // texels over at most 1130 metres) and independent texel snaps.
        glm::vec3 bound=glm::abs(glm::vec3(clip*glm::vec4(p-origin,1)))+(radius+4.f)*scale;
        return bound.x<.80f&&bound.y<.80f&&bound.z<.98f;
    }
};

// A local depth texture is sampled only in two ellipsoids. In scaled
// coordinates each receiver lies in a unit ball. Casters project toward
// the sun into the ball swept along a half-line. Test a supporting plane
// rather than expanding every rectangular building to a sphere.
struct CanopyFootprint {
    glm::vec3 inverseExtent,axis;
    CanopyFootprint(glm::vec3 extent,glm::vec3 sun):
        inverseExtent(1.f/extent),axis(glm::normalize(sun*inverseExtent)){}
    bool reaches(glm::vec3 offset,float radius,glm::vec3 halfBox)const{
        glm::vec3 v=offset*inverseExtent;
        glm::vec3 n=v-axis*std::max(glm::dot(v,axis),0.f);
        glm::vec3 plane=n*inverseExtent;
        // The support in direction n is length(n) for the unit ball.
        // Reserve four world metres for foliage motion and depth taps.
        float reach=glm::length(n)+glm::dot(glm::abs(plane),halfBox)
                   +glm::length(plane)*(radius+4.f);
        return glm::dot(n,n)<=reach;
    }
};
} // namespace wl
