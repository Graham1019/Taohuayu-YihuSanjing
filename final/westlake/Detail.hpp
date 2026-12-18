#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace wl {
// Only additive, nested detail layers are promoted. A replacement LOD with
// a non-zero near limit must never overlap a different mesh of the same skin.
struct Lens {
    glm::vec3 eye,forward,right,up;
    float tanY,aspect,nearClip;
    int height;
    bool budget;
};
// Scale the distance to a group by the projected size of its own local
// features. Match the 1080p reference lens, bounded to avoid submitting the
// entire shore at detail level zero. Only used on opt-in near-field groups.
inline float instanceBias(float tangent,int height,bool economical){
    if(height<=0||tangent<=0)return 1;
    float d=tangent/.472f*(1080.f/height);
    return std::clamp(d,.257f,1.247f)*(economical?1.36f:1.f);
}
inline float instanceCut(float ordinary,float reach,float bias){
    if(reach<=ordinary||bias>=1||bias<=0)return ordinary;
    return std::min(reach,ordinary/bias);
}
struct Visibility {
    bool keep;
    float depth,pixels,coverage;
};
inline Visibility detailVisibility(const Lens& lens,glm::vec3 center,glm::vec3 half,
                                   float from,float to,float feature,bool wasVisible){
    using namespace glm;
    vec3 toBox=center-lens.eye;
    vec3 outside=max(abs(toBox)-half,vec3(0));
    float dist=length(vec2(outside.x,outside.z));
    // Hysteresis is legal only for additive details. Adjacent replacement
    // intervals meet exactly once, also on a retreating camera.
    bool nested=from<=0 && feature>0;
    bool local=dist>=from && dist<to*(nested&&wasVisible?1.032f:1.f);
    // Nearest positive eye-space depth, not horizontal range. The support
    // function accounts for long, oblique eaves. The normal viewer is always
    // perspective. Shadow and precipitation cameras inherit this decision.
    float z=dot(toBox,lens.forward),rz=dot(half,abs(lens.forward));
    float front=std::max(z-rz,lens.nearClip);
    if(from>0 || feature<=0 || lens.height<=0 || !(lens.tanY>0) || z+rz<=lens.nearClip)
        return {local,front,0,local?1.f:0.f};
    // Do not promote every object on a plane perpendicular to the lens.
    // A padded aperture also admits nearby off-screen shadow casters.
    float extent=(z+rz)*lens.tanY;
    if(std::abs(dot(toBox,lens.right))>extent*lens.aspect*1.15f+dot(abs(lens.right),half)+2.f ||
       std::abs(dot(toBox,lens.up))>extent*1.15f+dot(abs(lens.up),half)+2.f)
        return {local,front,0,local?1.f:0.f};
    float pixels=feature*float(lens.height)/std::max(.00001f,2.f*lens.tanY*front);
    const float enter=lens.budget?1.48f:1.12f;
    bool keep=local || pixels>=enter*(wasVisible?.82f:1.f);
    // A short transition on small highlights. Primary silhouettes and real
    // openings are assigned to the permanent structural layer.
    float span=std::max(to*.081f,.01f);
    float opacity=std::max(smoothstep(enter,1.285f*enter,pixels),
                           1.f-smoothstep(to-span,to,dist));
    return {keep,front,pixels,keep?opacity:0.f};
}
} // namespace wl
