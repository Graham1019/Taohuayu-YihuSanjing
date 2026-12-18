#pragma once
#include "geo/Geo.hpp"
#include <algorithm>
#include <cmath>
namespace wl {
// Coarse copy of the same triangulated ground used by the player and boats.
// Pixel centres are world metres. No optical depths from a particular eye.
struct Relief {
    static constexpr int nx=632,nz=516;
    static constexpr float step=30;
    std::vector<float> height;
    void sample(){
        height.resize(nx*nz);
        for(int j=0;j<nz;++j)for(int i=0;i<nx;++i)
            height[j*nx+i]=ground({i*step-10785,j*step-7545});
    }
    float at(vec2 p)const{
        vec2 q=glm::clamp((p+vec2(10785,7545))*(1.f/step),vec2(0),vec2(nx-1.01f,nz-1.01f));
        int i=int(q.x),j=int(q.y);
        float x=q.x-i,y=q.y-j;
        auto h=height.data()+i+nx*j;
        return (h[0]+x*(h[1]-h[0]))*(1-y)+(h[nx]+x*(h[nx+1]-h[nx]))*y;
    }
};
// March the silhouette down sun along parallel scanlines. For a fixed
// column, H(s)=max_{t<=s-d}(terrain(t)-(s-t)*tan(altitude)). Thus one
// maximum and one subtraction propagate the entire upstream horizon.
// The gap d leaves the nearest slopes to the high-resolution cascades.
struct RidgeShadow {
    static constexpr int width=512,rows=576,gap=5;
    static constexpr float pitch=24;
    static constexpr vec2 centre{-900,0};
    std::vector<float> along;
    std::vector<vec2> field;
    vec2 bearing{0};
    float grade=-1;
    vec4 basis{0};
    vec2 uv(vec2 p)const{
        vec2 r=(p-centre)/pitch;
        return vec2(.5f)+vec2(glm::dot(r,vec2(bearing.y,-bearing.x))/width,
                              -glm::dot(r,bearing)/rows);
    }
    bool advance(const Relief& land,vec3 sun){
        vec2 light{sun.x,sun.z};
        float length=glm::length(light);
        if(land.height.empty()||length<.001f||sun.y>=.36f||sun.y<.004f){
            basis.w=0;
            return false;
        }
        // Quantise at < 0.1 m lateral drift per 3 km. Comparing to the
        // quantised direction makes a replay independent of its history.
        vec2 d=glm::normalize(glm::round((light/length)*32768.f));
        float slope=std::round(sun.y/length*65536.f)/65536.f;
        basis={d.x,d.y,1.f/pitch,1.f-glm::smoothstep(.26f,.36f,sun.y)};
        if(bearing==d&&grade==slope)return false;
        if(bearing!=d){
            bearing=d;
            vec2 dx=vec2(d.y,-d.x)*pitch,dy=-d*pitch;
            vec2 corner=centre-.5f*(float(width-1)*dx+float(rows-1)*dy);
            along.resize(width*rows);
            for(int j=0;j<rows;++j){
                vec2 row=corner+float(j)*dy;
                for(int i=0;i<width;++i)along[j*width+i]=land.at(row+float(i)*dx);
            }
        }
        grade=slope;
        field.resize(width*rows);
        std::fill_n(field.data(),gap*width,vec2(-1200,4));
        const float drop=pitch*grade;
        // g is the penumbra half width. Retain the distance to the casting
        // crest instead of blurring both a nearby bank and a far peak alike.
        constexpr float disc=.0051f;
        for(int i=gap*width;i<width*rows;++i){
            vec2 carry=field[i-width]+vec2(-drop,pitch*disc);
            float local=along[i-gap*width]-gap*drop;
            field[i]=local>carry.x?vec2(local,4.1f+gap*pitch*disc):carry;
        }
        return true;
    }
};
}
