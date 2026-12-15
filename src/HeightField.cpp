#include "HeightField.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace {
float fade(float t) { return t*t*t*(t*(t*6-15)+10); }
float mix(float a,float b,float t) { return a+(b-a)*t; }
std::uint32_t hash(int x,int z,std::uint32_t seed) {
    auto h = seed ^ (std::uint32_t(x)*0x9e3779b9u) ^ (std::uint32_t(z)*0x85ebca6bu);
    h ^= h>>16; h *= 0x7feb352du; h ^= h>>15; h *= 0x846ca68bu; return h^(h>>16);
}
float noise(float x,float z,std::uint32_t seed) {
    const int ix=int(std::floor(x)), iz=int(std::floor(z));
    const float u=x-ix,v=z-iz;
    const auto dot=[&](int dx,int dz) {
        constexpr float s=0.70710678118f;
        constexpr float gx[]={1,-1,0,0,s,-s,s,-s},gz[]={0,0,1,-1,s,s,-s,-s};
        const auto i=hash(ix+dx,iz+dz,seed)&7u;
        return gx[i]*(u-dx)+gz[i]*(v-dz);
    };
    return mix(mix(dot(0,0),dot(1,0),fade(u)),mix(dot(0,1),dot(1,1),fade(u)),fade(v));
}
}
HeightField::HeightField(TerrainConfig c):config_(c) {
    const float values[]={c.size,c.amplitude,c.frequency,c.persistence,c.innerRadius,c.outerRadius,c.uvWorldSize};
    for(float v:values) if(!std::isfinite(v)) throw std::invalid_argument("Nonfinite terrain parameter");
    if(c.size<1 || c.size>4096 || c.subdivisions<1 || c.subdivisions>1024 ||
       c.octaves<1 || c.octaves>8 || c.amplitude<0 || c.amplitude>100 ||
       c.frequency<=0 || c.frequency>0.1f || c.persistence<=0 || c.persistence>=1 ||
       c.innerRadius<=0 || c.outerRadius<=c.innerRadius || c.outerRadius>c.size/2 ||
       c.uvWorldSize<0.01f || c.uvWorldSize>c.size)
        throw std::invalid_argument("Terrain parameter outside supported range");
    heights_.reserve(std::size_t(c.subdivisions+1)*(c.subdivisions+1));
    for(unsigned z=0;z<=c.subdivisions;++z) for(unsigned x=0;x<=c.subdivisions;++x) {
        const float px=c.size*(float(x)/c.subdivisions-0.5f), pz=c.size*(float(z)/c.subdivisions-0.5f);
        if(c.heightFunction) { heights_.push_back(c.heightFunction(px,pz));continue; }
        float detail=0,a=c.amplitude,f=c.frequency;
        for(unsigned k=0;k<c.octaves;++k) { detail+=a*noise(px*f+17.3f,pz*f-8.1f,c.seed+k); a*=c.persistence; f*=2; }
        // Two elongated, gently bent ridges frame the central valley.
        const float bend=12*noise(px*0.008f+5,pz*0.008f,c.seed);
        const float ridgeA=(pz+65+bend)/30, ridgeB=(px-82+bend)/38;
        float hills=18*std::exp(-ridgeA*ridgeA)+12*std::exp(-ridgeB*ridgeB)+detail;
        if(c.valley) {
            // Two offset belts of folded rock, with a lower saddle above the footpath.
            float rough=0,amp=1.f,freq=.041f;
            for(int k=0;k<5;++k) {
                float fold=noise(px*freq,pz*freq,c.seed+53+k);
                rough+=amp*(.26f-std::abs(fold)); amp*=.52f;freq*=2.04f;
            }
            float offset=std::max(0.f,c.innerRadius-24.f);
            float front=(pz+52+offset+1.5f*bend)/18.f;
            float back=(pz+99+offset+2.6f*bend)/25.f;
            float folded=std::exp(-front*front)*(7.8f+.55f*detail+4.3f*rough);
            float crest=std::exp(-back*back)*(20.f+7.f*std::sin(px*.115f-1.28f)+6.6f*rough+1.1f*detail);
            float shoulders=std::exp(-std::pow((std::abs(px)-68.f-offset)/29.f,2.f))*(15.f+.8f*detail);
            hills=folded+crest+shoulders+.51f*detail+1.7f*rough;
        }
        const float flat=0.22f*noise(px*0.035f+3.2f,pz*0.035f+7.1f,c.seed);
        // Warped elliptical distance avoids an exact circular platform outline.
        const float radius=std::sqrt(px*px+1.12f*pz*pz)+2*noise(px*0.025f,pz*0.025f,c.seed);
        const float t=std::clamp((radius-c.innerRadius)/(c.outerRadius-c.innerRadius),0.0f,1.0f);
        heights_.push_back(mix(flat,hills,fade(t)));
    }
}
float HeightField::sample(unsigned x,unsigned z) const {
    if(x>config_.subdivisions || z>config_.subdivisions) throw std::out_of_range("HeightField sample");
    return heights_[std::size_t(z)*(config_.subdivisions+1)+x];
}
std::optional<float> HeightField::heightAt(float x,float z) const {
    const float half=config_.size/2;
    if(!std::isfinite(x)||!std::isfinite(z)||x < -half||x > half||z < -half||z > half) return std::nullopt;
    const float u=(x/ config_.size+0.5f)*config_.subdivisions,v=(z/config_.size+0.5f)*config_.subdivisions;
    const unsigned ix=std::min(unsigned(u),config_.subdivisions-1), iz=std::min(unsigned(v),config_.subdivisions-1);
    const float a=u-ix,b=v-iz,h00=sample(ix,iz),h11=sample(ix+1,iz+1);
    if(b>=a) return (1-b)*h00+(b-a)*sample(ix,iz+1)+a*h11;
    return (1-a)*h00+b*h11+(a-b)*sample(ix+1,iz);
}
