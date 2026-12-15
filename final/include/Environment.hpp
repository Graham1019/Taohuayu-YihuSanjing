#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
namespace grove {
// All radiances are linear Rec.709. The four weights always sum to one.
// Snapshot once per frame; reflection, depth, colour, and audio share the result.
struct Daylight {
    glm::vec3 sun, beam, zenith, horizon, scatter, lake, absorption, skyFill, groundFill;
    float exposure, breeze, haze;
};
inline Daylight daylight(glm::vec4 weights){
    constexpr Daylight spring{
        {.79f,1.06f,-.58f},{2.89f,2.55f,2.27f},{.052f,.191f,.445f},{.60f,.739f,.932f},{.97f,.893f,.787f},
        {.009f,.038f,.084f},{.96f,.47f,.325f},{.244f,.316f,.436f},{.097f,.107f,.116f},1.03f,1.f,.0018f};
    constexpr Daylight summer{
        {.48f,1.25f,-.4f},{2.04f,2.08f,1.85f},{.045f,.332f,.456f},{.51f,.84f,.80f},{.93f,.986f,.87f},
        {.012f,.189f,.152f},{.89f,.37f,.49f},{.246f,.38f,.41f},{.106f,.14f,.098f},1.005f,1.15f,.00166f};
    constexpr Daylight autumn{
        {1.02f,.60f,-.39f},{2.49f,1.54f,.82f},{.204f,.213f,.35f},{.824f,.571f,.58f},{1.f,.63f,.435f},
        {.084f,.055f,.080f},{.69f,.5f,.37f},{.327f,.279f,.343f},{.135f,.101f,.095f},1.04f,.84f,.00239f};
    constexpr Daylight winter{
        {.92f,.79f,-.82f},{1.42f,1.54f,1.76f},{.129f,.239f,.47f},{.637f,.763f,.92f},{.913f,.976f,1.13f},
        {.017f,.048f,.082f},{.92f,.62f,.47f},{.247f,.317f,.49f},{.172f,.19f,.24f},.94f,.62f,.00338f};
    auto blend=[&](auto m){return spring.*m*weights.x+summer.*m*weights.y+autumn.*m*weights.z+winter.*m*weights.w;};
    return {glm::normalize(blend(&Daylight::sun)),blend(&Daylight::beam),blend(&Daylight::zenith),
        blend(&Daylight::horizon),blend(&Daylight::scatter),blend(&Daylight::lake),blend(&Daylight::absorption),
        blend(&Daylight::skyFill),blend(&Daylight::groundFill),blend(&Daylight::exposure),blend(&Daylight::breeze),blend(&Daylight::haze)};
}
struct Seasons {
    glm::vec4 weights{1,0,0,0},before=weights;
    int destination=0;
    float transition=1;
    static glm::vec4 one(int n){glm::vec4 result(0);result[n]=1;return result;}
    void set(int n,bool snap=false){
        if(n==destination&&!snap)return;
        destination=n;before=weights;
        transition=snap?1.f:0.f;
        if(snap)weights=one(n);
    }
    void advance(double dt){
        if(transition>=1.f)return;
        transition=std::min(1.f,transition+float(dt)/3.24f);
        weights=glm::mix(before,one(destination),glm::smoothstep(0.f,1.f,transition));
    }
};
}
