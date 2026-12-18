#pragma once
#include <array>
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
} // namespace wl
