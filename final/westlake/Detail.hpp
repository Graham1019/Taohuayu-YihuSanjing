#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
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
// For a single instance of uniform scale s a local length l projects to
// l * (1080 / .944) / d pixels, where d = centre range * this factor / s.
// Range avoids swapping a model when the viewer only turns their head.
// A separate metre cap still limits submissions on very long lenses.
inline float projectionFactor(float tanY,int height,bool economical){
    return height>0&&tanY>0 ? tanY/.472f*(1080.f/height)*(economical?1.36f:1.f) : 1.f;
}
// The eye can pass through a spray far from the tree centre. Use twice
// the distance to its authored volume so the foreground boost falls away
// as the viewer clears the branch. Calibrated at back2 and green-spring.
inline float overhangRange(float centre,float tip,float radius){
    return radius>0 ? std::min(centre,2.f*std::max(0.f,tip-radius)) : centre;
}
// The same scalar is used by all passes, including the light cameras.
// Zero width leaves the existing hysteresis policy entirely untouched.
inline float coarseFraction(float d,float boundary,float width){
    float offset=boundary*width;
    if(offset<=0)return d<boundary?0.f:1.f;
    return glm::smoothstep(boundary-offset,boundary+offset,d);
}
struct CrownLevel {
    unsigned level;
    float coarse;
};
// The same instance can sit in any ring of a shared batch. Only an
// overlap needs two separate draws. All other trees stay instanced.
inline CrownLevel crownLevel(float d,const std::array<float,4>& limits,float width){
    for(unsigned i=0;i<limits.size();++i){
        float next=coarseFraction(d,limits[i],width);
        if(next<1.f)return {i,next};
    }
    return {4,0.f};
}
struct LodSamples {
    unsigned fixed,split;
    float fraction;
};
// Positive is the coarse crown, negative its complement. Share at most
// one fractional sample per pixel. glSampleMaski is core in OpenGL 3.2.
inline LodSamples lodSamples(float exchange,int samples){
    int n=std::clamp(samples,1,16);
    float count=std::clamp(std::abs(exchange),0.f,1.f)*n;
    int j=static_cast<int>(count);
    unsigned prefix=(1u<<j)-1,all=(1u<<n)-1;
    float partial=count-float(j);
    unsigned split=partial>0?1u<<j:0;
    return {exchange>0?prefix:all&~(prefix|split),split,exchange>0?partial:-partial};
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
