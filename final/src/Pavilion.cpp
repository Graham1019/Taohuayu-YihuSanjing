#include "Pavilion.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

namespace grove {
namespace {
using glm::vec2;
using glm::vec3;
// Local coordinates are in metres. The staircase points to the near-right bank.
constexpr float pi=3.14159265f, tan30=.577350269f, cos30=.866025404f;
constexpr float bay=pi/3.f, deckEdge=2.15f, radius=1.68f, beam=radius*cos30;
constexpr vec3 up{0,1,0}, right{.8f,0,-.6f}, front{.6f,0,.8f}, centre{0.f,4.65f,-4.3f};
constexpr vec3 granite{.733f,.707f,.641f}, red{.554f,.224f,.148f}, dark{.337f,.163f,.109f},
              slate{.229f,.256f,.286f}, brass{.755f,.568f,.314f}, verdigris{.196f,.359f,.33f};
vec3 tangent(float a){return right*std::cos(a)-front*std::sin(a);}
vec3 out(float a){return right*std::sin(a)+front*std::cos(a);}
vec3 radial(float a,float r,float y){return centre+out(a)*r+up*y;}

// A six-sector, swept hip roof. At either edge (u = +/-1) the position exactly
// matches the adjoining sector. The bell, sheathing, tiles and rafters share it.
vec3 roof(float a,float u,float t) {
    float u2=u*u;
    float r=2.465f*t*(1+.06f*u2*u2*t*t);
    float y=2.81f+1.66f*std::pow(std::max(0.f,1.f-t),2.25f)
        +t*t*(.33f*u2+.29f*u2*u2);
    return centre+r*(out(a)+tan30*u*tangent(a))+up*y;
}
vec3 roofNormal(float a,float u,float t) {
    vec3 du=roof(a,u+.001f,t)-roof(a,u-.001f,t);
    vec3 dt=roof(a,u,t+.001f)-roof(a,u,t-.001f);
    return glm::normalize(glm::cross(dt,du));
}
struct Build {
    Mesh m;
    unsigned vert(vec3 p,vec3 n,vec2 uv,vec3 c,Material k,float part=-1.f) {
        auto i=unsigned(m.vertices.size());
        m.vertices.push_back({p,n,uv,c,float(k),part});
        return i;
    }
    void tri(unsigned i,unsigned j,unsigned k) {
        auto& v=m.vertices;
        if(glm::dot(glm::cross(v[j].p-v[i].p,v[k].p-v[i].p),v[i].n+v[j].n+v[k].n)<0)std::swap(j,k);
        m.indices.insert(m.indices.end(),{i,j,k});
    }
    void quad(unsigned i,unsigned j,unsigned k,unsigned l) {
        tri(i,j,k);tri(i,k,l);
    }
    void face(vec3 a,vec3 b,vec3 c,vec3 d,vec3 n,vec3 tint,Material mat) {
        vec3 u=glm::normalize(b-a),v=glm::normalize(glm::cross(n,u));
        unsigned i=unsigned(m.vertices.size());
        for(vec3 p:{a,b,c,d})vert(p,n,{glm::dot(p-a,u),glm::dot(p-a,v)},tint,mat);
        quad(i,i+1,i+2,i+3);
    }
    void timber(vec3 p,vec3 x,vec3 y,vec3 z,vec3 c,Material k) {
        for(float s:{-1.f,1.f}){
            vec3 d=p+s*z;
            face(d-x-y,d+x-y,d+x+y,d-x+y,s*glm::normalize(z),c,k);
            d=p+s*y;
            face(d-x-z,d+x-z,d+x+z,d-x+z,s*glm::normalize(y),c,k);
            d=p+s*x;
            face(d-z-y,d+z-y,d+z+y,d-z+y,s*glm::normalize(x),c*.92f,k);
        }
    }
    void box(vec3 p,float a,vec3 size,vec3 c,Material k) {
        timber(p,tangent(a)*(.5f*size.x),up*(.5f*size.y),out(a)*(.5f*size.z),c,k);
    }
    void strut(vec3 p,vec3 q,vec3 toward,float h,float w,vec3 c,Material k=Joinery){
        vec3 x=.5f*(q-p),y=glm::normalize(glm::cross(toward,x)),z=glm::normalize(glm::cross(x,y));
        timber(.5f*(p+q),x,y*(.5f*h),z*(.5f*w),c,k);
    }
    // Turn a piecewise-linear profile (height,radius). Separate rings preserve arrises.
    void turn(vec3 root,int sides,float a,vec3 c,Material k,std::initializer_list<vec2> rings,
              bool soften=false,bool closeEnds=true,unsigned refinements=0) {
        auto b=rings.begin(),last=rings.end()-1;
        // For the separate lake macro lens only. Corner cutting in
        // (height, radius) keeps the profile inside the fitted contour,
        // without changing any of the accepted island geometry.
        std::vector<vec2> rounded;
        for(unsigned pass=0;pass<refinements;++pass){
            std::vector<vec2> next;
            next.reserve(2*size_t(last-b+1));
            next.push_back(*b);
            for(auto i=b;i!=last;++i){
                next.push_back(glm::mix(i[0],i[1],.218f));
                next.push_back(glm::mix(i[0],i[1],.782f));
            }
            next.push_back(*last);
            rounded=std::move(next);
            b=rounded.data();last=b+rounded.size()-1;
        }
        for(auto s=b;s!=last;++s) {
            vec2 from=s[0],to=s[1];
            vec2 d=glm::normalize(to-from);
            auto blend=[&](vec2 neighbour){
                vec2 x=glm::normalize(neighbour);
                return glm::dot(d,x)>.736f?glm::normalize(d+x):d;
            };
            vec2 slope[]={soften&&s>b?blend(from-s[-1]):d,
                          soften&&s+1<last?blend(s[2]-to):d};
            for(int i=0;i<=sides;++i){
                float theta=i*(2.f*pi/sides);
                vec3 dir=out(theta+a);
                unsigned p=unsigned(m.vertices.size());
                for(int j=0;j<2;++j){
                    vec2 q=s[j];
                    vec3 n=dir*slope[j].x-up*slope[j].y;
                    vert(root+q.x*up+q.y*dir,n,{q.x,theta*q.y},c,k);
                }
                if(i)quad(p-2,p,p+1,p-1);
            }
        }
        if(!closeEnds)return;
        for(int i:{0,1}){
            vec2 q=i?*last:*b;
            vec3 n=i?up:-up,r=root+up*q.x;
            unsigned p=vert(r,n,{0,0},c,k);
            for(int j=0;j<sides;++j) {
                float theta=j*(2.f*pi/sides)+a;
                vert(r+out(theta)*q.y,n,q.y*vec2(std::sin(theta),std::cos(theta)),c,k);
            }
            for(int j=0;j<sides;++j)tri(p,p+1+j,p+1+(j+1)%sides);
        }
    }
    // reference is the approximate direction of the first sample on each hoop.
    template<class Path,class Width>
    void sweep(int spans,int sides,Path path,Width width,vec3 reference,vec3 c,Material k,float bore=0.f) {
        unsigned start=unsigned(m.vertices.size());
        float arc=0;
        vec3 axis[2],end[2];
        for(int j=0;j<=spans;++j) {
            float t=float(j)/spans;
            vec3 p=path(t),d=glm::normalize(path(std::min(1.f,t+.001f))-path(std::max(0.f,t-.001f)));
            if(j)arc+=glm::distance(p,path(float(j-1)/spans));
            if(!j||j==spans){axis[j?1:0]=j?d:-d;end[j?1:0]=p;}
            vec3 x=glm::normalize(glm::cross(reference,d)),y=glm::cross(d,x);
            float r=width(t);
            for(int i=0;i<sides;++i) {
                float a=i*(2*pi/sides);
                vec3 n=y*std::cos(a)+x*std::sin(a);
                vert(p+r*n,n,{arc,a*r},c,k);
            }
            if(j)for(int i=0;i<sides;++i) {
                unsigned b=unsigned(m.vertices.size())-sides+i;
                unsigned other=i?b-1:b+sides-1;
                quad(other-sides,b-sides,b,other);
            }
        }
        for(int j=0;j<2;++j) {
            if(j&&bore>0.f) {
                // Recess the spout mouth to expose its rim and inner wall.
                vec3 back=-.015f*axis[j];
                unsigned a=vert(end[j]+back,axis[j],{0,0},c*.137f,k);
                for(int i=0;i<sides;++i){
                    vec3 p=m.vertices[start+spans*sides+i].p;
                    vec3 q=m.vertices[start+spans*sides+(i+1)%sides].p;
                    vec3 x=glm::mix(end[j],p,bore),y=glm::mix(end[j],q,bore);
                    auto inside=glm::normalize(end[j]-.5f*(x+y));
                    face(p,q,y,x,axis[j],c*1.14f,k);
                    face(x,y,y+back,x+back,inside,c*.522f,k);
                    unsigned v=vert(x+back,axis[j],{0,0},c*.137f,k);
                    vert(y+back,axis[j],{0,0},c*.137f,k);
                    tri(a,v,v+1);
                }
                continue;
            }
            unsigned a=vert(end[j],axis[j],{0,0},c*.87f,k);
            for(int i=0;i<sides;++i){
                vec3 p=m.vertices[start+unsigned(j*spans*sides+i)].p;
                vert(p,axis[j],{glm::distance(p,end[j]),0},c,k);
            }
            for(int i=0;i<sides;++i)tri(a,a+1+i,a+1+(i+1)%sides);
        }
    }
    void pin(vec3 a,vec3 b,float r,vec3 reference,vec3 c,Material k=Gold,int n=8){
        sweep(1,n,[=](float t){return glm::mix(a,b,t);},[=](float){return r;},reference,c,k);
    }
    // Bake contact darkening around each drum and bench foot into the
    // outer pavement. Refinement stays on the upper face of these flags.
    static float floorLight(vec3 p){
        float light=1.f;
        for(int i=0;i<6;++i){
            float a=bay*i;
            float d=glm::distance(p,radial(a+.5f*bay,radius,0));
            light*=.52f+.48f*glm::smoothstep(.153f,.384f,d);
            if(i>=2&&i<=4) {
                auto t=p-radial(a,beam-.14f,0);
                float side=std::abs(glm::dot(t,tangent(a)));
                float axial=glm::dot(t,out(a));
                float foot=glm::length(vec2(side-.533f,axial*.712f));
                light*=.602f+.398f*glm::smoothstep(.067f,.271f,foot);
                light*=.877f+.123f*glm::smoothstep(.148f,.42f,std::abs(axial));
            }
        }
        return light;
    }
    void pavement(vec3 mid,vec3 a,vec3 b,vec3 color,unsigned start){
        constexpr int rows=6;
        for(int i=1;i<=rows;++i){
            unsigned current=unsigned(m.vertices.size());
            for(int j=0;j<=i;++j){
                float t=float(i)/rows;
                vec3 p=glm::mix(mid,glm::mix(a,b,float(j)/i),t);
                unsigned v=vert(p,up,{p.x,p.z},color*((1.f-t*.03f)*floorLight(p)),Slab);
                if(j)tri(start+j-1,v,v-1);
                if(j&&j<i)tri(start+j-1,v,start+j);
            }
            start=current;
        }
    }
    // Convex flags with broken arrises, slightly recessed bedding and darkened footing.
    template<std::size_t N>
    void flag(std::array<vec3,N> v,float h,float bevel,vec3 c,Material mat,bool contact=false) {
        vec3 centrePoint{0.f};
        for(auto p:v)centrePoint+=p;
        centrePoint/=float(N);
        auto top=v;
        for(std::size_t i=0;i<N;++i){
            vec3 left=glm::normalize(v[(i+N-1)%N]-v[i]),rightSide=glm::normalize(v[(i+1)%N]-v[i]);
            top[i]+=bevel*(left+rightSide)/glm::length(glm::cross(left,rightSide));
        }
        unsigned mid=vert(centrePoint,up,{centrePoint.x,centrePoint.z},c*(contact?floorLight(centrePoint):1.f),mat);
        unsigned low=vert(centrePoint-up*h,-up,{0,0},c*.61f,mat);
        for(std::size_t i=0;i<N;++i){
            auto j=(i+1)%N;
            vec3 n=glm::normalize(glm::cross(up,v[j]-v[i]));
            if(glm::dot(v[i]-centrePoint,n)<0)n=-n;
            vec3 lower=v[i]-up*h,lower2=v[j]-up*h;
            vec3 upper=v[i]-up*bevel,upper2=v[j]-up*bevel;
            auto first=m.vertices.size();
            face(lower,lower2,upper2,upper,n,c*.81f,mat);
            m.vertices[m.vertices.size()-4].color*=.66f;
            m.vertices[m.vertices.size()-3].color*=.66f;
            face(upper,upper2,top[j],top[i],glm::normalize(n+up),c*1.04f,mat);
            if(contact){
                for(auto h0=first;h0<m.vertices.size();++h0){
                    auto& q=m.vertices[h0];
                    q.color*=.906f*floorLight(q.p);
                }
                pavement(centrePoint,top[i],top[j],c,mid);
            }
            else {
                auto a=vert(top[i],up,{top[i].x,top[i].z},c*.97f,mat);
                auto b=vert(top[j],up,{top[j].x,top[j].z},c*.97f,mat);
                tri(mid,a,b);
            }
            auto a=vert(lower,-up,{0,0},c*.61f,mat);
            auto b=vert(lower2,-up,{0,0},c*.61f,mat);
            tri(low,a,b);
        }
    }
    void hex(float apothem,float y,float h,float bevel,vec3 c,Material mat){
        std::array<vec3,6> v;
        for(int i=0;i<6;++i)v[i]=radial(bay*(i+.5f),apothem/cos30,y);
        flag(v,h,bevel,c,mat);
    }
    void masonry() {
        hex(deckEdge-.042f,-.2f,1.01f,.024f,granite*.73f,Masonry);
        hex(deckEdge-.015f,-.206f,.074f,.013f,granite*.82f,Masonry);
        hex(deckEdge,-.012f,.21f,.022f,granite*.75f,Slab);
        // Dressed hexagonal flags and six-part perimeter curb. Narrow joints
        // are backed by the continuous slab, including at the topmost tread.
        hex(.516f,0,.024f,.004f,granite*.86f,Slab);
        for(int i=0;i<6;++i){
            float a=bay*i;
            auto joint=[a](float r,float s){return radial(a,r,0.f)+tangent(a)*(s*(tan30*r-.002f));};
            for(int ring=0;ring<3;++ring) {
                constexpr float radii[]={.518f,1.04f,1.794f,deckEdge-.005f};
                float inner=radii[ring]+.002f,outer=radii[ring+1]-.002f;
                for(int j=0;j<=ring;++j){
                    float l=-1.f+2.f*j/(ring+1)+.001f,r=-1.f+2.f*(j+1)/(ring+1)-.001f;
                    float tone=(ring==2?1.f:.945f)+.041f*std::cos(2.1f*i+4.5f*ring+9.5f*j);
                    flag<4>({joint(inner,l),joint(inner,r),joint(outer,r),joint(outer,l)},
                            .036f,.003f,granite*tone,Slab,ring>0);
                }
            }
        }
        steps();
    }
    // Each flag is swept across the stair. Its top stays level underfoot
    // while the independent noses lose material along the walking line.
    void tread(int level,float left,float rightEdge,float seed) {
        vec3 p=radial(0,deckEdge+level*.35f,-level*.17f);
        auto seam=[](int i,float x){
            if(!i||i==20)return 0.f;
            return .03f*std::sin(i*2.45f)+.016f*std::sin(i*.9f-1.1f)+.031f*x*std::cos(1.2f*i);
        };
        const int n=int((rightEdge-left)*9)+3;
        const vec3 c=granite*(.888f+.059f*std::sin(seed*5.19f))+
                     vec3(.019f,.009f,-.018f)*std::cos(seed*3.23f);
        constexpr int slices=8;
        struct Cut { vec3 p[slices],c[slices]; } previous{};
        unsigned last[slices]{};
        for(int j=0;j<=n;++j) {
            float t=float(j)/n,x=glm::mix(left,rightEdge,t);
            float chip=.5f+.24f*std::cos(seed*21.4f+j*8.63f)
                         +.26f*std::cos(x*17.35f+seed*6.42f);
            float streak=.5f+.5f*std::sin(7.13f*x-level*.887f);
            float end=j==0||j==n?1.f:0.f;
            float worn=(1.f-glm::smoothstep(.05f,.94f,std::abs(x)))*(.64f+.36f*streak);
            float back=seam(level,x)-(level?.043f:0.f);
            float nose=.35f+seam(level+1,x)+.015f*streak-.017f*chip-.025f*end;
            float bevel=.013f+.019f*chip*chip+.014f*worn;
            float penetration=.019f*worn+.011f*chip+.018f*end;
            float moisture=glm::smoothstep(.38f,.99f,std::abs(x)+.24f*streak-.145f*chip);
            vec3 moss{.322f,.373f,.212f};
            vec3 stone=glm::mix(c,moss,moisture*(.39f+.213f*streak))*(1-.17f*end);
            vec3 foot=glm::mix(stone,moss,.053f+moisture*.344f);
            auto pt=[&](float depth,float y){return p+right*x+front*depth+up*y;};
            Cut current{{
                pt(back,-.267f),pt(back,-.005f*end),
                pt(.122f,-.004f*end),pt(nose-bevel-.024f,-.004f*end),
                pt(nose-bevel,-penetration),pt(nose,-penetration-bevel*.78f),
                pt(nose-.009f*chip,-.157f),pt(nose-.019f,-.267f)},
                {foot*.58f,foot*.76f,stone,stone*1.02f,
                 stone,stone*.957f,foot*.795f,foot*.56f}};
            if(j){
                for(int k=0;k<slices;++k) {
                    int l=(k+1)%slices;
                    vec3 a=previous.p[k],b=current.p[k],d=previous.p[l],e=current.p[l];
                    vec3 normal=glm::normalize(glm::cross(d-a+e-b,b-a+e-d));
                    auto pair=[&](const Cut& row){
                        unsigned u=unsigned(m.vertices.size());
                        for(int h:{k,l}){
                            auto q=row.p[h];
                            vert(q,normal,{glm::dot(q-p,right),glm::dot(q-p,front-up)},row.c[h],Masonry);
                        }
                        return u;
                    };
                    if(j==1)last[k]=pair(previous);
                    else {
                        // Share normals along this stone only. Keep the
                        // break in slope where the lip meets the riser.
                        auto& v=m.vertices;
                        unsigned edge=last[k];
                        v[edge].n=v[edge+1].n=glm::normalize(v[edge].n+normal);
                    }
                    unsigned u=pair(current);
                    quad(last[k],u,u+1,last[k]+1);
                    last[k]=u;
                }
            }
            if(!j||j==n) {
                vec3 normal=j?right:-right;
                auto u=vert(pt(.15f,-.123f),normal,{.15f,-.123f},foot*.81f,Masonry);
                for(int h=0;h<slices;++h){
                    auto d=current.p[h]-p;
                    vert(current.p[h],normal,{glm::dot(d,front),d.y},current.c[h]*.82f,Masonry);
                }
                for(int h=0;h<slices;++h)tri(u,u+1+h,u+1+(h+1)%slices);
            }
            previous=current;
        }
    }
    void incline(std::size_t first,float z,float slope) {
        // Apply the inverse transpose of the slope shear to each normal.
        for(auto i=first;i<m.vertices.size();++i) {
            auto& v=m.vertices[i];
            v.p.y-=(z-deckEdge)*(.17f/.35f)+(glm::dot(v.p-centre,front)-z)*slope;
            v.n=glm::normalize(v.n+front*(v.n.y*slope));
        }
    }
    void steps() {
        auto start=m.vertices.size();
        box(radial(0,deckEdge+3.5f,-.472f),0,{1.894f,.814f,7.f},granite*.497f,Masonry);
        incline(start,deckEdge+3.5f,.17f/.35f);
        for(int i=0;i<20;++i){
            float s=std::sin(i*171.f),b=std::cos(i*21.2f),c=std::sin(i*71.9f);
            float left=-1.051f+.062f*s,last=1.069f+.071f*b;
            int pieces=s<-.43f?1:b<.35f?2:3;
            for(int j=0;j<pieces;++j){
                float next=last;
                if(j+1<pieces) {
                    next=pieces==2?(c<0?-.358f:.346f)+.182f*s:
                         (j==0?-.483f:.436f)+.124f*c;
                }
                float gap=.004f+.002f*c;
                tread(i,left,next-gap,i*2.04f+j*1.22f);
                left=next+gap;
            }
        }
    }
    // One buried retaining wall and a row of uneven, settled cheek stones.
    void cheek(float hand) {
        constexpr float pitch=.17f/.35f;
        auto wall=m.vertices.size();
        box(radial(0,deckEdge+3.5f,-.523f)+right*(hand*1.022f),0,
            {.213f,.943f,7.f},vec3(.296f,.319f,.201f),Masonry);
        incline(wall,deckEdge+3.5f,pitch);
        for(int j=0;j<12;++j){
            float n=std::cos(j*17.5f+hand),mood=std::sin(j*9.7f+hand*3);
            auto edge=[&](int i) {
                return deckEdge+7.f*i/12+(i>0&&i<12?.091f*std::cos(i*47.2f+hand*3):0.f);
            };
            float from=edge(j)+.004f,to=edge(j+1)-.004f;
            float x=.999f+.066f*n,w=.296f+.083f*mood;
            float height=.126f+.082f*mood+.045f*n;
            auto pt=[&](float across,float down){
                return radial(0,down,height)+hand*right*(x+across);
            };
            auto start=m.vertices.size();
            flag<8>({pt(.051f,from),pt(w-.066f,from),pt(w,from+.079f),
                     pt(w+.029f*n,to-.103f),pt(w-.057f,to),
                     pt(.047f,to),pt(-.033f*n,to-.068f),pt(0,from+.071f)},.714f,.027f,
                    glm::mix(granite,vec3(.276f,.319f,.197f),.584f+.192f*n),Masonry);
            incline(start,.5f*(from+to),pitch+.115f*n);
        }
    }
    void post(float a) {
        vec3 p=radial(a,radius,0);
        // Stone drum, contrasting collar, slightly tapering cinnabar shaft.
        turn(p,16,a,granite*.92f,Masonry,{{-.012f,.188f},{.053f,.188f},{.073f,.171f},
            {.082f,.15f},{.113f,.172f},{.152f,.167f},{.173f,.149f},{.19f,.151f}});
        auto shaft=m.vertices.size();
        turn(p,20,a,red,Timber,{{.18f,.118f},{.368f,.124f},{1.77f,.116f},{2.59f,.111f}});
        for(auto i=shaft;i<m.vertices.size();++i){
            auto& v=m.vertices[i];
            float y=v.p.y-p.y;
            float axial=glm::smoothstep(.18f,.351f,y)*(1-glm::smoothstep(1.98f,2.58f,y));
            float light=.93f+.07f*glm::dot(v.n,out(a));
            v.color*=light*(.707f+.293f*axial);
        }
        for(float y:{.193f,2.31f}){
            float r=y<1?.128f:.119f;
            turn(p+up*y,20,a,dark*.82f,Joinery,{{0,r},{.015f,r+.003f},{.09f,r+.003f},{.097f,r}});
            for(float offset:{.016f,.073f})
                turn(p+up*(y+offset),20,a,brass*.8f,Gold,{{0,r+.005f},{.009f,r+.005f}});
        }
        // Stacked, crossed brackets under the corner rafters. Each buttress
        // seats on the post below and steps out toward the exposed eave.
        vec3 darkRed=red*.86f;
        box(p+up*2.54f,a,{.274f,.128f,.278f},darkRed,Joinery);
        box(p+up*2.64f,a,{.16f,.117f,.668f},red,Timber);
        for(float k:{-.215f,.215f}){
            vec3 t=p+k*out(a);
            box(t+up*2.733f,a,{.202f,.104f,.17f},verdigris,Joinery);
            box(t+up*2.785f,a,{.572f,.094f,.126f},red,Timber);
            for(float s:{-.22f,.22f})
                box(t+up*2.846f+s*tangent(a),a,{.12f,.067f,.156f},darkRed,Joinery);
        }
        box(p+up*2.89f,a,{.156f,.11f,.97f},red,Timber);
        box(p+up*2.971f,a,{.185f,.105f,.36f},dark,Joinery);
        for(float r:{-.36f,.36f}) {
            vec3 q=p+r*out(a);
            box(q+up*2.957f,a,{.141f,.07f,.14f},brass*.756f,Gold);
        }
    }
    // Miter each rail at the bay bisector. This keeps adjacent seats from
    // fighting for the same depth samples when viewed from the pavilion.
    void rail(float angle,float y,float offset,float width,float height,float bevel,vec3 c,
              Material material,bool seat=false) {
        const float w=width*.5f,h=height*.5f,b=bevel;
        vec2 profile[]={{b-w,h},{w-b,h},{w,h-b},{w,b-h},{w-b,-h},{b-w,-h},{-w,b-h},{-w,h-b}};
        vec3 x=tangent(angle),z=out(angle),root=radial(angle,beam+offset,y);
        auto extent=[&](float depth){return (beam+offset+depth)*tan30-.0012f;};
        auto point=[&](vec2 local,float t){return root+z*local.x+up*local.y+x*(extent(local.x)*t);};
        for(int j=0;j<8;++j) {
            vec2 a=profile[j],d=profile[(j+1)%8]-a;
            vec3 normal=glm::normalize(up*d.x-z*d.y);
            int across=seat&&j==0?5:1,along=seat&&j==0?22:7;
            for(int i=0;i<=across;++i){
                vec2 v=a+d*(float(i)/across);
                for(int k=0;k<=along;++k){
                    float t=2.f*k/along-1.f;
                    float u=t*extent(v.x),l=v.x+offset;
                    float end=glm::length(vec2(.5f*radius-std::abs(u),l));
                    float ao=.715f+.285f*glm::smoothstep(.069f,.309f,end);
                    if(seat){
                        // The tray occupies a small patch of the rear bench.
                        if(angle==bay*3) {
                            float e=std::max(std::abs(u-.26f)-.215f,std::abs(l+.154f)-.123f);
                            ao*=.582f+.418f*glm::smoothstep(-.02f,.046f,e);
                        }
                        ao*=1-.23f*glm::smoothstep(-.069f,.02f,l);
                    }
                    float wear=j==1||j==7?1.157f:j>=3&&j<=5?.838f:1.f;
                    auto id=vert(point(v,t),normal,{u,v.x+v.y},c*(ao*wear),material);
                    if(i&&k)quad(id-along-2,id-along-1,id,id-1);
                }
            }
        }
        for(float side:{-1.f,1.f}) {
            vec3 n=glm::normalize(x*side-tan30*z);
            auto id=vert(point({0,0},side),n,{0,0},c*.803f,material);
            for(auto v:profile)vert(point(v,side),n,v,c*.831f,material);
            for(int i=0;i<8;++i)tri(id,id+1+i,id+1+(i+1)%8);
        }
    }
    void lintel(float a) {
        vec3 x=tangent(a),z=out(a);
        auto at=[=](float u,float y,float l=0){return radial(a,beam+l,y)+u*x;};
        rail(a,2.49f,0,.164f,.214f,.008f,red,Timber);
        rail(a,2.395f,0,.19f,.049f,.004f,dark,Joinery);
        rail(a,2.625f,0,.185f,.069f,.005f,dark,Joinery);
        // A double strip of muted blue lacquer and brass pins, visible inside.
        for(float s:{-1.f,1.f}){
            box(at(0,2.50f,s*.083f),a,{1.464f,.093f,.012f},verdigris*.87f,Joinery);
            for(float offset:{-.048f,.048f})
                box(at(0,2.50f+offset,s*.086f),a,{1.472f,.009f,.013f},brass*.9f,Gold);
            for(float u:{-.57f,0.f,.57f}) {
                vec3 mid=at(u,2.50f,s*.087f);
                pin(mid,mid+s*z*.012f,.034f,up,brass,Gold);
            }
        }
        for(float s:{-1.f,1.f}){
            // Paired angled braces leave an unobstructed sightline through the centre.
            vec3 p=at(s*.78f,1.998f),q=at(s*.39f,2.432f);
            strut(p,q,z,.106f,.123f,red*.79f);
            strut(at(s*.615f,2.22f),at(s*.615f,2.405f),z,.066f,.076f,red);
            for(float side:{-1.f,1.f}){
                vec3 shift=z*(.061f*side);
                strut(p+shift,q+shift,z,.017f,.007f,brass*.81f,Gold);
            }
        }
        box(at(0,2.704f),a,{.237f,.126f,.376f},red,Timber);
        box(at(0,2.793f),a,{.61f,.114f,.128f},dark,Joinery);
        box(at(0,2.838f),a,{1.64f,.066f,.167f},red,Timber);
        // A mid-bay purlin bridges from the lintel to the ascending roof.
        for(float s:{-.49f,0.f,.49f}){
            float h=roof(a,s/.84f,.58f).y-centre.y-.177f;
            box(at(s,.5f*(2.804f+h)),a,{.106f,h-2.785f,.106f},red,Timber);
        }
    }
    void bench(float a) {
        vec3 x=tangent(a),z=out(a);
        auto at=[=](float u,float y,float l=0){return radial(a,beam+l,y)+u*x;};
        for(float s:{-1.f,1.f}){
            // Two broad boards form the seat. The rear board nestles into the posts.
            rail(a,.427f,-.148f+s*.103f,.2f,.074f,.006f,red*.958f,Joinery,true);
            box(at(s*.533f,.194f,-.14f),a,{.125f,.401f,.234f},dark,Joinery);
            box(at(s*.533f,.359f,-.14f),a,{.153f,.077f,.396f},red*.83f,Joinery);
            auto foot=at(s*.533f,.114f,-.14f);
            vec3 dx=.081f*x,dz=.135f*z;
            flag<4>({foot-dx-dz,foot-dx+dz,foot+dx+dz,foot+dx-dz},.127f,.009f,
                    granite*.88f,Masonry);
        }
        box(at(0,.30f,-.162f),a,{1.321f,.084f,.079f},red,Joinery);
        rail(a,.86f,.024f,.106f,.081f,.008f,red,Timber);
        rail(a,.506f,.005f,.069f,.067f,.005f,red*.91f,Timber);
        for(int j=-2;j<=2;++j){
            float u=.28f*j;
            for(float s:{-1.f,1.f}){
                vec3 end=at(u+s*.14f,.675f,.012f);
                strut(at(u,.51f),end,z,.031f,.047f,red*.85f);
                strut(end,at(u,.837f,.024f),z,.031f,.047f,red*.85f);
            }
        }
    }
    void frame(float a,int index) {
        post(a+.5f*bay);
        lintel(a);
        if(index>=2&&index<=4)bench(a);
    }
    // The inner slope is timber all the way to the finial. The upper skin
    // makes a solid eave with it. Rolled courses overlap the flat roof cover.
    void skin(float a,bool inside) {
        constexpr int cols=24,rows=17;
        constexpr float shell=.149f;
        auto start=unsigned(m.vertices.size());
        for(int j=0;j<=rows;++j){
            float t=.024f+.976f*j/rows;
            for(int i=0;i<=cols;++i){
                float u=float(i*2-cols)/cols;
                vec3 n=roofNormal(a,u,t);
                vec3 pigment=inside?dark*(.804f+.483f*t+.08f*std::sin(j*.44f)):slate;
                auto p=vert(roof(a,u,t)-(inside?shell:0.f)*up,inside?-n:n,{t*3,u*t*1.45f},pigment,inside?Joinery:Tile);
                if(j&&i)quad(p-cols-2,p-cols-1,p,p-1);
            }
        }
        if(inside)return;
        for(int i=0;i<cols;++i){
            vec3 x=m.vertices[start+rows*(cols+1)+i].p,y=m.vertices[start+rows*(cols+1)+i+1].p;
            vec3 n=glm::normalize(glm::cross(y-x,up));
            face(x,y,y-.093f*up,x-.093f*up,n,slate,Tile);
            face(x-.093f*up,y-.093f*up,y-shell*up,x-shell*up,n,red*.9f,Timber);
        }
    }
    void courses(float a) {
        // The channels narrow toward the apex. Tops lap over the preceding
        // course by 13 mm, with a separate lip at the drip edge.
        constexpr int lanes=14,rows=11;
        for(int j=0;j<rows;++j) {
            float t0=.074f+.926f*j/rows,t1=.074f+.926f*(j+1)/rows;
            auto previous=0u;
            for(int i=0;i<=lanes*2;++i) {
                float u=float(i-lanes)/lanes;
                float variation=.079f*std::sin(float(i*25+j*63)+a)+.157f;
                vec3 c=slate*(.947f+variation);
                auto p=unsigned(m.vertices.size());
                for(float t:{t0,t1}){
                    vec3 n=roofNormal(a,u,t);
                    float h=(t==t0?.001f:.014f)+((i&1)?0.f:t*.012f);
                    vert(roof(a,u,t)+up*h,n,{t*3,u*t*1.45f},c*(t==t0?.848f:1.f),Tile);
                }
                if(i){
                    quad(previous,p,p+1,previous+1);
                    vec3 v=m.vertices[previous+1].p,w=m.vertices[p+1].p;
                    face(v,w,w-up*.024f,v-up*.024f,glm::normalize(glm::cross(w-v,up)),slate*.77f,Tile);
                }
                previous=p;
            }
        }
        for(int i=1;i<lanes;++i){
            float u=float(i*2-lanes)/lanes;
            auto path=[=](float t){return roof(a,u,.052f+.951f*t)+up*.011f;};
            auto width=[](float t){return .0045f+.041f*t;};
            vec3 c=slate*(1.30f+.07f*std::sin(i*31.f+a));
            sweep(15,8,path,width,up,c,Tile);
            // A turned round rain cap at each tile end.
            vec3 p=path(1.f)-up*.004f;
            vec3 axis=glm::normalize(out(a)+tangent(a)*(.54f*u));
            pin(p-axis*.037f,p+axis*.027f,.057f,up,c*.89f,Tile,10);
            pin(p+axis*.024f,p+axis*.035f,.033f,up,c*1.15f,Tile);
        }
    }
    void rafter(float a) {
        // Hip timber and secondary rafters are visible when looking up.
        for(int j=-5;j<=5;++j){
            float u=j/6.f;
            auto path=[=](float t){return roof(a,u,.126f+.857f*t)-up*.149f;};
            sweep(10,6,path,[](float t){return .014f+.04f*t;},up,red*(.81f+.085f*std::sin(15.f*j)),Timber);
            auto d=glm::normalize(out(a)+tangent(a)*(.52f*u));
            pin(path(1)-d*.012f,path(1)+d*.019f,.046f,up,verdigris,Joinery);
        }
        auto corner=[=](float t){return roof(a,1.f,.052f+.953f*t);};
        auto hip=[=](float t){return corner(t)-.164f*up;};
        auto crown=[=](float t){return corner(t)+(.051f+.146f*std::pow(t,18.f))*up;};
        auto side=[=](float t){return corner(t)+.014f*up;};
        sweep(18,8,hip,[](float t){return .061f+.061f*t;},up,red,Timber);
        sweep(22,10,crown,[](float t){return .06f+.038f*t;},up,slate*1.38f,Tile);
        sweep(18,8,side,[](float t){return .068f+.069f*t;},up,slate,Tile);
        // Swept fascia bands connect the radial rafters without straightening the lip.
        auto border=[=](float t){return roof(a,2*t-1,1);};
        auto lower=[=](float t){return border(t)-up*.149f;};
        sweep(24,6,lower,[](float){return .043f;},up,dark,Joinery);
        sweep(24,6,[=](float t){return border(t)-up*.106f;},[](float){return .01f;},up,brass*.76f,Gold);
    }
    // Cover is independently extruded. A vertex's part stores vertical
    // displacement in metres so all render passes can settle it onto the tiles.
    void snow(float a) {
        constexpr int cols=28,rows=14;
        constexpr vec3 white{.92f,.958f,.993f};
        unsigned first=unsigned(m.vertices.size());
        for(int j=0;j<=rows;++j){
            float t=.064f+.935f*j/rows;
            for(int i=0;i<=cols;++i) {
                float u=float(i*2-cols)/cols;
                float cap=.098f+.01f*t*std::cos(i*1.37f+j*.77f);
                if(i%2)cap-=.026f*t;
                if(i==0||i==cols)cap=.109f+.063f*t;
                if(j==rows)cap-=.019f;
                vec3 n=roofNormal(a,u,t);
                auto p=vert(roof(a,u,t)+up*cap,n,{t*3,u*t},white,SnowCap,cap);
                if(j&&i)quad(p-cols-2,p-cols-1,p,p-1);
            }
        }
        // The last centimetres of snow overhang the tile below as a soft edge.
        for(int i=0;i<cols;++i){
            auto id=first+rows*(cols+1)+i;
            vec3 x=m.vertices[id].p,y=m.vertices[id+1].p;
            vec3 n=glm::normalize(glm::cross(y-x,up));
            float u=float(i*2-cols)/cols,v=float((i+1)*2-cols)/cols;
            float h=.009f+.005f*std::sin(i*64.f+a),h2=.009f+.005f*std::sin((i+1)*64.f+a);
            float hx=m.vertices[id].part,hy=m.vertices[id+1].part;
            auto l=vert(x,n,{0,0},white,SnowCap,hx);
            auto r=vert(y,n,{0,0},white,SnowCap,hy);
            auto p=vert(roof(a,u,.999f)+up*h,n,{0,0},white*.84f,SnowCap,h);
            auto q=vert(roof(a,v,.999f)+up*h2,n,{0,0},white*.84f,SnowCap,h2);
            quad(l,r,q,p);
        }
    }
    // The three ridge members meet a single curved end, tapering to a low
    // ceramic crest. Cross sections are elliptical rather than sawn-off tubes.
    void hipTip(float a) {
        vec3 p=roof(a,1.f,1.f),x=tangent(a+bay*.5f),z=out(a+bay*.5f);
        struct Profile {float y, r, width, depth;};
        constexpr Profile shape[]={
            {-.287f,-.025f,.066f,.077f},{-.261f,-.031f,.112f,.127f},
            {-.193f,-.024f,.131f,.145f},{-.102f,-.031f,.141f,.166f},
            {-.034f,-.043f,.143f,.174f},{.088f,-.043f,.13f,.17f},
            {.176f,-.021f,.112f,.154f},{.247f,.034f,.081f,.102f},
            {.328f,.091f,.054f,.058f},{.394f,.139f,.024f,.028f},
            {.419f,.158f,.009f,.013f}
        };
        constexpr int loops=sizeof(shape)/sizeof(Profile),sides=12;
        auto point=[&](int j,int i){
            auto d=shape[j];
            return p+up*d.y+z*(d.r+d.depth*std::cos(i*2*pi/sides))+x*(d.width*std::sin(i*2*pi/sides));
        };
        unsigned start=unsigned(m.vertices.size());
        for(int j=0;j<loops;++j)for(int i=0;i<sides;++i) {
            vec3 du=point(j,i+1)-point(j,i-1);
            vec3 dv=point(std::min(loops-1,j+1),i)-point(std::max(j-1,0),i);
            vec3 n=glm::normalize(glm::cross(du,dv));
            auto k=vert(point(j,i),n,{shape[j].y,i*.056f},slate*(j<=2?.96f:1.3f),Tile);
            if(j&&i)quad(k-sides-1,k-sides,k,k-1);
            if(j&&i==sides-1)quad(k-sides,k-2*sides+1,k-sides+1,k);
        }
        for(int j:{0,loops-1}) {
            vec3 n=j?up:-up;
            unsigned mid=vert(p+up*shape[j].y+z*shape[j].r,n,{0,0},slate,Tile);
            for(int i=0;i<sides;++i)vert(m.vertices[start+j*sides+i].p,n,{0,0},slate,Tile);
            for(int i=0;i<sides;++i)tri(mid,mid+1+i,mid+1+(i+1)%sides);
        }
        vec3 peg=p+z*.124f-.066f*up;
        pin(peg,peg+z*.017f,.059f,up,slate*1.63f,Tile,12);
        pin(peg+z*.015f,peg+z*.025f,.034f,up,brass*.73f,Gold,10);
    }
    void panel(float a) {
        skin(a,false);skin(a,true);
        courses(a);rafter(a);hipTip(a);snow(a);
    }
    void chime(){
        // A single bell hangs from the forward hip. On the shader side its
        // distance below the suspension point controls the lateral excursion.
        vec3 p=pavilionBell();
        auto first=m.vertices.size();
        turn(p,7,0,dark,Gold,{{.072f,.004f},{.277f,.004f}});
        turn(p,12,0,brass,Gold,{{.065f,.009f},{.082f,.017f},{.095f,.01f}},true);
        turn(p,20,0,brass*.935f,Gold,{{.043f,.016f},{.021f,.032f},{-.02f,.041f},{-.066f,.071f},
            {-.068f,.08f},{-.057f,.081f},{-.054f,.073f},{-.039f,.061f},{-.022f,.053f},
            {.019f,.049f},{.033f,.045f},{.043f,.034f},{.049f,.017f},{.067f,.016f}},true);
        for(float h:{-.02f,.018f}){
            float r=h<0?.053f:.049f;
            turn(p+up*h,20,0,brass*1.13f,Gold,{{-.003f,r-.002f},{-.002f,r+.002f},
                                                {.002f,r+.003f},{.004f,r-.002f}},false,false);
        }
        turn(p,10,0,dark,Gold,{{-.132f,.003f},{.047f,.003f}});
        turn(p,14,0,brass,Gold,{{-.095f,.011f},{-.082f,.019f},{-.064f,.012f}});
        // A folded bronze leaf below the clapper catches the breeze.
        vec3 x=tangent(-.51f),z=out(-.51f);
        auto leaf=[&](float t,float u) {
            float w=.0019f+.031f*std::sin(pi*t)*(.66f+.58f*t);
            float curl=.021f*t*t-.007f*t;
            return p-up*(.12f+.166f*t)+x*(w*u-.013f*t*t)+z*(curl-w*.36f*std::abs(u));
        };
        for(float side:{-1.f,1.f})for(float edge:{-1.f,1.f}){
            vec3 shift=.00097f*z*side;
            for(int i=0;i<11;++i) {
                float t0=i/11.f,t1=(i+1)/11.f;
                vec3 a=leaf(t0,0),b=leaf(t1,0),c=leaf(t1,edge),d=leaf(t0,edge);
                auto n=glm::normalize(glm::cross(b-a,c-b))*side*edge;
                face(a+shift,b+shift,c+shift,d+shift,n,verdigris*(1.09f+edge*.135f),Gold);
                if(side>0)face(d-shift,d+shift,c+shift,c-shift,x*edge,brass*.83f,Gold);
            }
            if(edge>0)sweep(8,5,[&](float t){return leaf(t,0)+shift;},
                            [](float t){return .0017f-.00077f*t;},z,brass,Gold);
        }
        for(auto i=first;i<m.vertices.size();++i){
            auto& v=m.vertices[i];
            v.part=std::max(0.f,p.y+.212f-v.p.y);
        }
    }
    void caisson(){
        // Hexagonal painted coffers and a hanging central lotus below the crown.
        // The rafters enter the edge of the outer ring from all six slopes.
        turn(centre,6,.5f*bay,red*.78f,Joinery,{{3.384f,.79f},{3.416f,.862f},{3.453f,.894f},{3.48f,.854f}});
        turn(centre,6,.5f*bay,verdigris*1.078f,Joinery,{{3.365f,.685f},{3.39f,.714f}});
        turn(centre,6,.5f*bay,brass*.888f,Gold,{{3.367f,.734f},{3.39f,.758f}});
        turn(centre,12,.25f*bay,red,Joinery,{{3.322f,.41f},{3.35f,.442f},{3.37f,.476f}});
        for(int i=0;i<12;++i) {
            float a=i*.5f*bay;
            vec3 p=radial(a,.135f,3.292f),q=radial(a,.36f,3.313f);
            for(float s:{-1.f,1.f}){
                vec3 h=radial(a,.259f,3.297f)+tangent(a)*(.057f*s);
                strut(p,h,up,.022f,.062f,brass*1.055f,Gold);
                strut(h,q,up,.022f,.062f,brass*1.055f,Gold);
            }
        }
        turn(centre,16,0,brass,Gold,{{3.22f,.06f},{3.246f,.095f},{3.31f,.151f},{3.331f,.161f}});
    }
    void crown(){
        turn(centre,16,0,slate,Tile,{{4.132f,.127f},{4.392f,.156f},{4.51f,.206f},{4.558f,.205f},
                                     {4.592f,.126f},{4.639f,.115f}});
        turn(centre,16,0,brass*.76f,Gold,{{4.619f,.136f},{4.655f,.139f},{4.672f,.074f},{4.736f,.11f},
                                      {4.81f,.097f},{4.859f,.038f},{4.94f,.017f}});
    }
    // The cup feet and the base of the teapot only span a few shadow texels.
    // Sample their contact on the slats rather than using floating decals.
    void traySlat(vec3 p,float angle,int i) {
        float z=i*.019f;
        auto point=[&](float u,float y,float v){return p+tangent(angle)*u+up*y+out(angle)*v;};
        constexpr float w=.199f,edge=.0085f;
        vec3 c=red*(.791f+.057f*std::cos(4.f*i));
        for(float sign:{-1.f,1.f}){
            float l=z+edge*sign;
            face(point(-w,.018f,l),point(w,.018f,l),point(w,.022f,l),point(-w,.022f,l),
                 sign*out(angle),.713f*c,Joinery);
        }
        for(int j=0;j<=26;++j){
            float u=w*(j/13.f-1.f);
            auto k=unsigned(m.vertices.size());
            for(float v:{z-edge,z+edge}){
                float d=glm::length(vec2(u+.084f,v))-.031f;
                for(float s:{-1.f,1.f})
                    d=std::min(d,glm::length(vec2(u-.093f-.039f*s,v-.045f*s))-.015f);
                float ao=.481f+.519f*glm::smoothstep(-.006f,.043f,d);
                vert(point(u,.022f,v),up,{u,v},c*ao,Joinery);
            }
            if(j)quad(k-2,k-1,k+1,k);
        }
    }
    void tea(Mesh* vessel,bool closeView=false){
        // A narrow draining tray on the rear bench leaves the floor clear.
        float a=bay*3;
        vec3 x=tangent(a),z=out(a),p=radial(a,beam-.154f,.464f)+x*.26f;
        vec3 celadon{.628f,.816f,.754f},lip{.876f,.878f,.734f};
        box(p+up*.009f,a,{.433f,.018f,.245f},dark*.773f,Joinery);
        for(int i=-5;i<=5;++i)traySlat(p,a,i);
        auto glazed=m.vertices.size();
        for(float s:{-1.f,1.f}){
            box(p+s*.206f*x+.025f*up,a,{.019f,.028f,.242f},red*.881f,Joinery);
            box(p+s*.115f*z+.024f*up,a,{.409f,.025f,.014f},red*.846f,Joinery);
            vec3 c=p+x*(.093f+.039f*s)+z*(.045f*s);
            turn(c,closeView?48:20,0,celadon,Tile,{{.022f,.016f},{.026f,.018f},{.03f,.017f},{.037f,.024f},
                {.043f,.03f},{.056f,.036f},{.07f,.04f},{.075f,.043f},
                {.076f,.04f},{.056f,.033f},{.044f,.026f},{.036f,.016f}},true);
            turn(c,closeView?48:20,0,lip,Tile,{{.074f,.0427f},{.0755f,.0434f},{.0764f,.0397f}},false,false);
            turn(c,closeView?48:20,0,vec3(.543f,.277f,.098f),Tile,{{.04f,.021f},{.064f,.0362f}});
        }
        const auto start=m.vertices.size(),first=m.indices.size();
        vec3 pot=p-x*.084f;
        turn(pot,closeView?64:24,0,celadon*.95f,Tile,{{.022f,.036f},{.028f,.038f},{.031f,.036f},
            {.038f,.054f},{.047f,.065f},{.059f,.071f},{.072f,.073f},{.084f,.07f},
            {.096f,.063f},{.107f,.049f},{.112f,.041f},{.115f,.041f}},true,true,closeView?2:0);
        turn(pot,closeView?64:24,0,lip,Tile,{{.113f,.041f},{.114f,.042f},{.115f,.041f}},false,false);
        if(closeView){
            turn(pot,72,0,celadon,Tile,{{.115f,.044f},{.117f,.045f},{.122f,.041f},{.127f,.031f},
                {.13f,.013f},{.132f,.008f},{.135f,.0078f},{.138f,.0107f},{.142f,.0115f},
                {.145f,.0108f},{.148f,.0085f},{.150f,.004f},{.1503f,.0014f}},true,true,2);
        }else{
            turn(pot,24,0,celadon,Tile,{{.115f,.044f},{.117f,.045f},{.122f,.041f},{.127f,.031f},
                {.13f,.013f},{.133f,.008f},{.138f,.011f},{.144f,.011f},{.149f,.006f}},true);
        }
        auto spout=[&](float t){return pot+x*(.047f+.069f*t)+up*(.056f+t*(.032f+.039f*t));};
        sweep(closeView?22:9,closeView?28:12,spout,[](float t){return .02f-.017f*t+.006f*t*t;},z,celadon*.95f,Tile,.67f);
        auto loop=[&](float t){
            // Sink both handle plugs into the wall even at the highest
            // edge of the top ring. Keep the open centre of the grip.
            float insert=closeView?.0155f*glm::smoothstep(.194f,.5f,std::abs(t-.5f)):0.f;
            float lower=closeView?.0038f*glm::smoothstep(.61f,1.f,t):0.f;
            return pot-x*(.052f+.052f*std::sin(pi*t)-insert)+up*(.074f-.031f*std::cos(pi*t)-lower);
        };
        sweep(closeView?39:14,closeView?22:9,loop,[](float t){return .0081f+.0016f*std::cos(pi*2*t);},z,celadon*.95f,Tile);
        // Positive Tile detail identifies sheltered porcelain in the winter pass.
        for(auto i=glazed;i<m.vertices.size();++i){
            auto& v=m.vertices[i];
            if(v.kind!=Tile)continue;
            v.part=1.f;
            float nearTray=glm::smoothstep(.021f,.056f,v.p.y-p.y);
            v.color*=.751f+.249f*nearTray;
        }
        if(vessel){
            vessel->vertices.assign(m.vertices.begin()+start,m.vertices.end());
            vessel->indices.assign(m.indices.begin()+first,m.indices.end());
            for(auto& i:vessel->indices)i-=static_cast<unsigned>(start);
            m.vertices.resize(start);
            m.indices.resize(first);
        }
    }
};
}
vec3 teaCenter(){return radial(3*bay,beam-.154f,.464f)+tangent(3*bay)*.26f;}
vec3 potCenter(){return teaCenter()-tangent(3*bay)*.084f+up*.078f;}
Mesh makeTeaTray(Mesh& pot){Build b;b.tea(&pot,true);return std::move(b.m);}
Mesh makePavilion(Mesh* pot) {
    Build b;
    b.m.vertices.reserve(97000);b.m.indices.reserve(330000);
    b.masonry();b.cheek(-1);b.cheek(1);
    for(int i=0;i<6;++i){
        b.frame(i*bay,i);
        b.panel(i*bay);
    }
    b.caisson();b.crown();b.chime();b.tea(pot);
    return std::move(b.m);
}
std::vector<glm::vec3> pavilionBlocks() {
    std::vector<vec3> blocks;
    for(int i=0;i<6;++i){
        vec3 post=radial((i+.5f)*bay,radius,0);
        blocks.emplace_back(post.x,post.z,.19f);
        if(i>=2&&i<=4)for(int j=-4;j<=4;++j){
            vec3 seat=radial(i*bay,beam-.14f,0)+(.15f*j)*tangent(i*bay);
            blocks.emplace_back(seat.x,seat.z,.21f);
        }
    }
    return blocks;
}
glm::vec3 pavilionBell(){
    return roof(0,-1,.937f)-.435f*up;
}
} // namespace grove
