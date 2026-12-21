// CPU diagnostic only. Rasterize the projected silhouette of a single
// registered specimen with a fixed base-level alpha test, two-sided, 2x2.
// Depth sorting is unnecessary for the union. No atmosphere or scene props.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
struct Vertex {float x,y,q,uq,vq;};
constexpr int aa=2;
static_assert(sizeof(Vertex)==20);

struct Image {
    int width,height,n;
    std::vector<std::uint8_t> alpha;
    std::vector<std::uint8_t> occupied;
    float sample(float u,float v) const {
        float x=(u-2.f)*n-.5f, y=v*n-.5f;
        int i=int(x), j=int(y);
        if(i<0 || i>=n-1 || j<0 || j>=n-1)return 0.f;
        float s=x-i,t=y-j;
        const auto* p=alpha.data()+j*n+i;
        return ((1-s)*p[0]+s*p[1])*(1-t)+((1-s)*p[n]+s*p[n+1])*t;
    }
    void stamp(Vertex a,Vertex b,Vertex c) {
        int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
        int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
        int x1=std::min(width-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
        int y1=std::min(height-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
        float ux=b.x-a.x, uy=b.y-a.y, vx=c.x-a.x, vy=c.y-a.y;
        float det=ux*vy-uy*vx;
        if(std::abs(det)<1.e-9f)return;
        bool leaf=a.uq>=0;
        for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i) {
            auto& mark=occupied[j*width+i];
            if(mark)continue;
            float x=i+.5f-a.x,y=j+.5f-a.y;
            float s=(x*vy-y*vx)/det,t=(y*ux-x*uy)/det,r=1.f-s-t;
            if(s<0 || t<0 || r<0)continue;
            if(leaf) {
                float q=r*a.q+s*b.q+t*c.q;
                float u=(r*a.uq+s*b.uq+t*c.uq)/q,v=(r*a.vq+s*b.vq+t*c.vq)/q;
                if(sample(u,v)<.479f*255)continue;
            }
            mark=1;
        }
    }
    void save() {
        std::vector<std::uint8_t> coverage;
        for(int j=0;j<height;j+=aa)for(int i=0;i<width;i+=aa) {
            int sum=0;
            for(int y=0;y<aa;++y)for(int x=0;x<aa;++x)
                sum+=occupied[(j+y)*width+i+x];
            coverage.push_back(std::uint8_t(std::lround(sum*255.f/(aa*aa))));
        }
        std::cout.write(reinterpret_cast<const char*>(coverage.data()),coverage.size());
    }
};
}
int main() {
    std::uint32_t header[4];
    if(!std::cin.read(reinterpret_cast<char*>(header),sizeof(header)))return 1;
    int w=int(header[0]), h=int(header[1]), n=int(header[2]), triangles=int(header[3]);
    if(w<1 || h<1 || w>8192 || h>8192 || n!=2048 || triangles<1 || triangles>1000000)return 2;
    Image image{w*aa,h*aa,n,std::vector<std::uint8_t>(n*n),std::vector<std::uint8_t>(w*h*aa*aa)};
    if(!std::cin.read(reinterpret_cast<char*>(image.alpha.data()),n*n))return 3;
    std::vector<Vertex> vertices(triangles*3);
    if(!std::cin.read(reinterpret_cast<char*>(vertices.data()),vertices.size()*sizeof(Vertex)))return 4;
    for(auto& p:vertices){p.x*=aa;p.y*=aa;}
    for(int i=0;i<triangles*3;i+=3)image.stamp(vertices[i],vertices[i+1],vertices[i+2]);
    image.save();
}
