#include "Pavilion.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>

namespace {
using namespace grove;
using glm::vec2;
using glm::vec3;
constexpr vec2 centre{0.f,-4.3f},out{.6f,.8f},across{.8f,-.6f};

void require(bool ok,const char* what) {
    if(!ok)throw std::runtime_error(what);
}
float cross2(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}
vec2 xz(vec3 v){return {v.x,v.z};}

// Query the generated mesh independently of the walk proxy. Ignore wall
// triangles, caps of buried supports and the separate seasonal snow cover.
float height(const Mesh& m,vec2 p,float limit) {
    float found=-1.e4f;
    for(std::size_t k=0;k<m.indices.size();k+=3){
        const auto& v=m.vertices[m.indices[k]];
        if(int(v.kind)==SnowCap)continue;
        auto a=v.p,b=m.vertices[m.indices[k+1]].p,c=m.vertices[m.indices[k+2]].p;
        if(std::min({a.y,b.y,c.y})>limit || std::max({a.y,b.y,c.y})<found)continue;
        vec2 u=xz(b-a),w=xz(c-a),q=p-xz(a);
        float det=cross2(u,w);
        if(det>=-1.e-9f)continue;
        float x=cross2(q,w)/det,z=cross2(u,q)/det;
        if(x<-.0001f||z<-.0001f||x+z>1.0001f)continue;
        float y=a.y+(b.y-a.y)*x+(c.y-a.y)*z;
        if(y<=limit)found=std::max(found,y);
    }
    return found;
}
}

int main()try{
    const auto m=grove::makePavilion();
    require(!m.indices.empty()&&m.indices.size()%3==0,"empty or truncated pavilion");
    std::size_t snow=0,bell=0,tea=0;
    float maxY=-1,maxDepth=0;
    for(auto& v:m.vertices){
        require(std::isfinite(v.p.x+v.p.y+v.p.z+v.uv.x+v.uv.y+v.part+v.color.x+v.color.y+v.color.z),
                "non-finite position or material");
        require(std::abs(glm::length(v.n)-1)<.0001f,"invalid normal");
        require(v.kind>=Masonry&&v.kind<=SnowCap,"material ID outside pavilion range");
        require(std::min({v.color.r,v.color.g,v.color.b})>=0&&
                std::max({v.color.r,v.color.g,v.color.b})<=1,"albedo outside sRGB range");
        if(int(v.kind)==Tile&&v.part>0){
            require(v.p.y>=5.135f&&v.p.y<5.28f&&glm::distance(xz(v.p),centre)<1.58f,
                    "porcelain must sit under the roof on the rear bench");
            ++tea;
        }
        if(int(v.kind)==Tile&&v.p.y<7.f)require(v.part>0,"unsheltered porcelain");
        if(int(v.kind)==grove::SnowCap){
            require(v.p.y>7.4f&&v.part>=0&&v.part<.2f,"snow misplaced or displaced too far");
            maxDepth=std::max(maxDepth,v.part);++snow;
        }
        if(int(v.kind)==grove::Gold&&v.part>=0) {
            require(glm::distance(v.p,grove::pavilionBell())<.31f,"chime or source misplaced");
            ++bell;
        }
        maxY=std::max(maxY,v.p.y);
    }
    require(tea>0,"missing tea tray");
    require(maxY>9.35f&&maxY<9.85f&&snow>0&&maxDepth>.07f&&bell>0,"lost upper detail");
    for(std::size_t k=0;k<m.indices.size();k+=3){
        const auto& a=m.vertices.at(m.indices[k]);
        const auto& b=m.vertices.at(m.indices[k+1]);
        const auto& c=m.vertices.at(m.indices[k+2]);
        require(a.kind==b.kind&&a.kind==c.kind,"interpolated material ID");
        auto n=glm::cross(b.p-a.p,c.p-a.p);
        require(glm::length(n)>1.e-9f&&glm::dot(n,a.n+b.n+c.n)>0,"degenerate or inverted triangle");
    }
    float error=0;
    for(int i=0;i<20;++i)for(float side:{-.85f,0.f,.85f}){
        float axis=2.15f+.35f*(i+.5f);
        vec2 p=centre+out*axis+across*side;
        float expected=4.65f-.17f*i;
        error=std::max(error,std::abs(height(m,p,expected+2.f)-expected));
    }
    require(error<.001f,"stair support plane mismatch or blocked headroom");
    for(int i=0;i<6;++i){
        float a=1.04719755f*i;
        vec2 dir=out*std::cos(a)+across*std::sin(a);
        // Each roof bay must cover the occupied space, with a walkable
        // layer below it. This also checks the hidden rear and side bays.
        require(height(m,centre+dir*1.85f,20.f)>7.4f,"roof hole");
        vec2 corner=out*std::cos(a+.523598776f)+across*std::sin(a+.523598776f);
        float valley=height(m,centre+dir*2.435f,20.f);
        float hip=height(m,centre+corner*2.88f,20.f);
        require(valley>7.4f&&hip>valley+.42f,"broken or flattened swept eave");
        float drum=height(m,centre+corner*1.68f,4.86f);
        require(std::abs(drum-4.84f)<.005f,"missing stone post base");
        float ground=height(m,centre+dir*.846f,6.65f);
        require(ground>4.63f&&ground<4.66f,"deck support or headroom");
    }
    const auto blocks=grove::pavilionBlocks();
    require(blocks.size()>=6,"missing collision bodies");
    for(auto b:blocks){
        const auto d=vec2(b)-centre;
        require(b.z>0.f&&b.z<.4f,"invalid obstacle size");
        if(glm::dot(d,out)>=0)
            require(std::abs(glm::dot(d,across))>b.z+.205f,"blocked entrance centre line");
    }
    std::cout<<"pavilion vertices="<<m.vertices.size()<<" triangles="<<m.indices.size()/3
             <<" peak_m="<<maxY<<" roof_snow_max_m="<<maxDepth<<" obstacles="<<blocks.size()
             <<" samples=60 max_tread_error_m="<<error<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
