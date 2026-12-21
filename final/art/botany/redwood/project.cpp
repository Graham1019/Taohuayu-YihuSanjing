// Project two-sided, metre-scale Blender shoots using a deterministic,
// orthographic z-buffer. Positive local Y grows away from the attachment.
// The output is bottom row first, four linear, premultiplied 8-bit channels.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
constexpr int cell = 512, aa = 5, n = aa * cell;
struct Vertex {float x,y,z,light,leaf,warm;};
struct Sample {float z,light,leaf,warm,nx,ny,cover;};
struct Triangle {std::uint32_t x,y,z;};
using Ink = std::array<std::uint8_t,4>;
static_assert(sizeof(Vertex)==24 && sizeof(Triangle)==12 && sizeof(Ink)==4);

void paint(std::vector<Sample>& canvas, Vertex a, Vertex b, Vertex c, float width, float height) {
    int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
    int x1=std::min(n-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
    int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
    int y1=std::min(n-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
    float ux=b.x-a.x, uy=b.y-a.y, vx=c.x-a.x, vy=c.y-a.y;
    float det=ux*vy-uy*vx;
    if(std::abs(det)<1.e-8f)return;
    float scale=1.f/det;
    // Transform the screen-space depth gradient back into the source
    // shoot's orthonormal, metric axes, with +Z towards the projector.
    float nx=((c.z-a.z)*uy-(b.z-a.z)*vy)*scale*n/width;
    float ny=((b.z-a.z)*vx-(c.z-a.z)*ux)*scale*n/height;
    const float inv=1.f/std::sqrt(nx*nx+ny*ny+1.f);
    nx*=inv;ny*=inv;
    // Both windings remain visible. A light gradient along the leaf is
    // authored on the vertices, independently from seasonal illumination.
    for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i) {
        float x=i+.5f-a.x, y=j+.5f-a.y;
        float s=(x*vy-y*vx)*scale, t=(y*ux-x*uy)*scale, r=1.f-s-t;
        if(s<0 || t<0 || r<0)continue;
        float z=r*a.z+s*b.z+t*c.z;
        auto& sample=canvas[j*n+i];
        // Count only surfaces separated by a real gap. Two sides of a
        // single pole or the shared edge of two leaf triangles count once.
        if(sample.z<-99.f||std::abs(z-sample.z)>.0008f)sample.cover+=1.f;
        if(z>sample.z)sample={z, r*a.light+s*b.light+t*c.light,
                              r*a.leaf+s*b.leaf+t*c.leaf, r*a.warm+s*b.warm+t*c.warm,
                              nx,ny,sample.cover};
    }
}

void plate(std::istream& file, std::ostream& out, std::ostream* surface) {
    std::uint32_t count=0, length=0;
    file.read(reinterpret_cast<char*>(&count),4);
    file.read(reinterpret_cast<char*>(&length),4);
    if(count<10 || length<10 || count>1000000 || length>2000000)throw std::runtime_error("Plate size");
    std::vector<Vertex> points(count);
    file.read(reinterpret_cast<char*>(points.data()),count*sizeof(Vertex));
    std::vector<Triangle> faces(length);
    file.read(reinterpret_cast<char*>(faces.data()),length*sizeof(Triangle));
    if(!file)throw std::runtime_error("Incomplete plate");
    float across=0.f,along=0.f;
    for(auto p:points) {
        across=std::max(across,std::abs(p.x));
        along=std::max(along,p.y);
    }
    // The anchor remains at .5, .022 even for an eccentric crown.
    float width=across/.472f, height=along/.941f;
    if(!(width>.013f && height>.05f))throw std::runtime_error("Check units");
    std::cout<<std::setprecision(8)<<width<<" "<<height<<"\n";
    for(auto& p:points) {
        p.x=(.5f+p.x/width)*n;
        p.y=(.022f+p.y/height)*n;
        if(!(p.y>=.0201f*n && p.y<.98f*n))throw std::runtime_error("Check attachment");
    }
    std::vector<Sample> canvas(n*n,{-100.f,0,0,0,0,0,0});
    for(auto f:faces)paint(canvas,points.at(f.x),points.at(f.y),points.at(f.z),width,height);
    for(int y=0;y<cell;++y)for(int x=0;x<cell;++x) {
        float sums[4]={};
        for(int j=y*aa;j<(y+1)*aa;++j)for(int i=x*aa;i<(x+1)*aa;++i) {
            auto s=canvas[j*n+i];
            if(s.z<-99)continue;
            sums[0]+=s.light;sums[1]+=s.leaf;sums[2]+=s.warm;sums[3]+=1.f;
        }
        Ink data;
        for(int k=0;k<4;++k)data[k]=std::uint8_t(std::lround(std::clamp(sums[k]/(aa*aa),0.f,1.f)*255));
        out.write(reinterpret_cast<const char*>(data.data()),4);
    }
    if(!surface)return;
    // Geometric orientation is filtered over 10×10 original samples.
    // Store branch density separately from alpha. It controls diffuse
    // attenuation through overlapping needles without baking a sun angle.
    constexpr int block=aa*2;
    for(int y=0;y<n;y+=block)for(int x=0;x<n;x+=block){
        float m[4]={};
        for(int j=y;j<y+block;j++)for(int i=x;i<x+block;i++){
            const auto& s=canvas[j*n+i];
            if(s.z<-99.f)continue;
            m[0]+=.5f+.5f*s.nx;m[1]+=.5f+.5f*s.ny;
            m[2]+=1.f-1.f/std::max(1.f,s.cover);m[3]+=1;
        }
        Ink data;
        for(int k=0;k<4;k++)data[k]=std::uint8_t(std::lround(m[k]*(255.f/(block*block))));
        surface->write(reinterpret_cast<const char*>(data.data()),4);
    }
}
}
int main(int argc, char** argv) {
    if(argc!=3&&argc!=4)return 2;
    std::ifstream file(argv[1],std::ios::binary);
    std::ofstream out(argv[2],std::ios::binary);
    char magic[4];
    if(!file.read(magic,4) || std::string(magic,4)!="QYP1")return 3;
    std::ofstream surface;
    if(argc==4)surface.open(argv[3],std::ios::binary);
    for(int slot=0;slot<16;++slot)plate(file,out,argc==4?&surface:nullptr);
    return out&&(argc!=4||surface)?0:1;
}
