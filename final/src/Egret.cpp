#include "Egret.hpp"
#include "Wind.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace grove {
namespace {
using V=glm::vec3;
constexpr float pi=3.14159265f,tau=2*pi;
constexpr V nose{1,0,0},up{0,1,0},across{0,0,1};
constexpr V white{.624f,.66f,.697f},cool{.444f,.512f,.593f},leg{.178f,.196f,.175f};

struct Ring { V p;float height,width; };
struct Bird {
    Mesh mesh;
    unsigned vertex(V p,V n,glm::vec2 uv,V color,float feather=0) {
        unsigned i=unsigned(mesh.vertices.size());
        mesh.vertices.push_back({p,n,uv,color,float(Egret),feather});
        return i;
    }
    void triangle(unsigned a,unsigned b,unsigned c) {
        auto& v=mesh.vertices;
        V n=glm::cross(v[b].p-v[a].p,v[c].p-v[a].p);
        if(glm::dot(n,v[a].n+v[b].n+v[c].n)<0)std::swap(b,c);
        mesh.indices.push_back(a);mesh.indices.push_back(b);mesh.indices.push_back(c);
    }
    void quad(unsigned a,unsigned b,unsigned c,unsigned d){
        triangle(a,b,c);triangle(a,c,d);
    }
    // Loft elliptic cross sections along the spine. Normals follow both
    // the direction of travel and the local taper of the form.
    template<int S,int N>
    void form(const Ring (&rings)[N],V ref,V color) {
        unsigned first=unsigned(mesh.vertices.size());
        V ends[2];
        for(int i=0;i<N;++i) {
            auto s=rings[i];
            V d=glm::normalize(rings[std::min(N-1,i+1)].p-rings[std::max(i-1,0)].p);
            if(!i||i==N-1)ends[i?1:0]=i?d:-d;
            // Keep the chord parallel to its reference as the wrist folds.
            V y=glm::normalize(glm::cross(ref,d)),z=ref;
            for(int j=0;j<S;++j) {
                float a=tau*j/S;
                V p=s.p+y*(std::cos(a)*s.height)+z*(std::sin(a)*s.width);
                vertex(p,p-s.p,{float(i)/(N-1),float(j)/S},color);
            }
        }
        auto& v=mesh.vertices;
        for(int i=0;i<N;++i)for(int j=0;j<S;++j){
            unsigned m=first+i*S,k=m+j,next=m+(j+1)%S;
            V along=v[i<N-1?k+S:k].p-v[i?k-S:k].p;
            V around=v[next].p-v[m+(j+S-1)%S].p;
            V n=glm::normalize(glm::cross(around,along));
            if(glm::dot(n,v[k].n)<0)n=-n;
            v[k].n=n;
            v[k].color*=.922f+.078f*n.y;
        }
        for(int i=1;i<N;++i)for(int j=0;j<S;++j){
            unsigned m=first+i*S,k=m+j,next=m+(j+1)%S;
            quad(k-S,k,next,next-S);
        }
        for(int end=0;end<2;++end){
            unsigned start=first+end*(N-1)*S;
            unsigned cap=vertex(rings[end*(N-1)].p,ends[end],{0,0},color*.884f);
            for(int j=0;j<S;++j)vertex(v[start+j].p,ends[end],{0,0},color*.884f);
            for(int j=0;j<S;++j)triangle(cap,cap+j+1,cap+(j+1)%S+1);
        }
    }
    // Each primary is an individually cupped three-point section. The
    // central ridge and the slightly unequal vanes break up the silhouette.
    void feather(V root,V shaft,V normal,float width,float bow,V color) {
        constexpr float l[]={0,.42f,.8f,.951f,1.f};
        constexpr float w[]={.35f,1.f,.841f,.488f,.058f};
        V direction=glm::normalize(shaft);
        float handedness=root.z<0?-1.f:1.f;
        V x=glm::normalize(glm::cross(normal,direction))*handedness;
        V y=glm::cross(direction,x)*handedness;
        for(int i=0;i<5;++i) {
            float t=l[i],r=width*w[i];
            V p=root+shaft*t+y*(bow*t*t);
            V n=glm::normalize(y-direction*(2*t*bow/glm::length(shaft)));
            V c=glm::mix(color*.733f,color,glm::smoothstep(.03f,.648f,t));
            auto v=vertex(p-x*r-y*(r*.163f),glm::normalize(n-x*.174f),{t,0},c*.958f,1);
            vertex(p,n,{t,.5f},c,1);
            vertex(p+x*(.82f*r)-y*(r*.198f),glm::normalize(n+x*.23f),{t,1},c*.834f,1);
            if(i){
                quad(v-3,v-2,v+1,v);
                quad(v-2,v-1,v+2,v+1);
            }
        }
    }
    // Body, neck and head are one continuous skin. A section through the
    // shoulders gradually narrows into the tucked S and opens into the cheek.
    template<int N>
    void plumage(const Ring (&guide)[N]){
        Ring sections[2*N-1];
        for(int i=0;i<N;++i){
            sections[2*i]=guide[i];
            if(!i)continue;
            const auto &a=guide[std::max(0,i-2)],&b=guide[i-1],&c=guide[i],&d=guide[std::min(N-1,i+1)];
            // Midpoint on the Catmull-Rom segment between b and c.
            sections[2*i-1]={(9.f*(b.p+c.p)-a.p-d.p)/16.f,
                              (9.f*(b.height+c.height)-a.height-d.height)/16.f,
                              (9.f*(b.width+c.width)-a.width-d.width)/16.f};
        }
        form<12>(sections,across,white);
    }
    void body(){
        plumage({{{-.285f,.024f,0},.014f,.031f},{{-.224f,.017f,0},.048f,.063f},
                 {{-.111f,.005f,0},.078f,.091f},{{.027f,.004f,0},.099f,.101f},
                 {{.109f,.003f,0},.097f,.091f},{{.163f,-.002f,0},.084f,.078f},
                 {{.214f,-.003f,0},.062f,.056f},{{.257f,.005f,0},.042f,.042f},
                 {{.282f,.032f,0},.031f,.034f},{{.278f,.067f,0},.028f,.029f},
                 {{.248f,.094f,0},.026f,.027f},{{.216f,.119f,0},.023f,.024f},
                 {{.207f,.148f,0},.022f,.023f},{{.222f,.175f,0},.024f,.025f},
                 {{.251f,.187f,0},.031f,.028f},{{.289f,.193f,0},.044f,.038f},
                 {{.322f,.192f,0},.038f,.034f},{{.349f,.188f,0},.022f,.022f},
                 {{.36f,.187f,0},.009f,.008f}});
        // The lower mandible is slightly darker and meets the upper at the tip.
        form<6>({{{.323f,.19f,0},.017f,.026f},{{.367f,.193f,0},.014f,.016f},
                 {{.476f,.19f,0},.004f,.0031f},{{.496f,.189f,0},.0008f,.0007f}},
                 across,{.763f,.429f,.102f});
        form<5>({{{.332f,.172f,0},.009f,.018f},{{.379f,.177f,0},.007f,.014f},
                 {{.487f,.188f,0},.0011f,.0012f}},across,{.486f,.224f,.084f});
        for(float s:{-1.f,1.f}){
            V z=across*s;
            V eye{.312f,.201f,.033f*s};
            form<8>({{eye-z*.005f,.012f,.0095f},{eye+z*.004f,.008f,.0078f}},up,{.661f,.437f,.119f});
            form<8>({{eye+z*.003f,.0067f,.0067f},{eye+z*.006f,.0059f,.0059f}},up,{.018f,.029f,.042f});
            feather({.282f,.225f,.013f*s},{-.165f,-.014f,.021f*s},up,.011f,-.017f,white);
            // Extended tarsi and trailing toes are paired along the centre line.
            form<5>({{{-.126f,-.031f,.034f*s},.015f,.012f},{{-.29f,-.052f,.027f*s},.009f,.008f},
                     {{-.395f,-.048f,.021f*s},.007f,.007f},{{-.418f,-.047f,.02f*s},.009f,.008f},
                     {{-.632f,-.061f,.017f*s},.005f,.004f}},across,leg);
            V toe{-.629f,-.061f,.017f*s};
            for(int j=-1;j<=1;++j) {
                V tip=toe+V{-.079f+.016f*std::abs(j),-.013f+.005f*j,.012f*s*j};
                form<4>({{toe,.0035f,.0035f},{tip,.0013f,.0013f}},across,leg);
            }
        }
        for(int i=-2;i<=2;++i)
            feather({-.166f,.023f,.024f*i},{-.214f+.011f*std::abs(i),.018f,.021f*i},
                    up,.036f,-.019f,glm::mix(cool,white,.75f-.13f*std::abs(i)));
    }
    void wing(float side,float beat,float span){
        // Humerus, forearm, and hand articulate separately. On recovery
        // the raised elbow leads a flexed wrist. The tips lag the downstroke.
        float fold=1.f-span;
        auto sweep=[=](float angle){return V(0,std::sin(angle),side*std::cos(angle));};
        V upper=sweep(.192f+.628f*beat+.19f*fold);
        V lower=sweep(.019f+.903f*beat-.186f*fold);
        V hand=sweep(.021f+.945f*beat-.943f*fold);
        V normal=glm::normalize(glm::cross(-side*nose,hand));
        V shoulder{.018f,.047f,.027f*side};
        V elbow=shoulder+upper*.195f-nose*(.019f+.058f*fold);
        V wrist=elbow+lower*(.235f-.026f*fold)+nose*(.061f+.04f*fold);
        V palm=wrist+hand*.143f-nose*(.014f+.082f*fold);
        form<10>({{shoulder,.047f,.131f},{glm::mix(shoulder,elbow,.51f),.041f,.132f},
                  {elbow,.035f,.129f},{glm::mix(elbow,wrist,.38f),.031f,.128f},
                  {glm::mix(elbow,wrist,.79f),.028f,.118f},{wrist,.026f,.108f},
                  {palm,.017f,.082f},{palm+hand*.096f,.009f,.047f},
                  {palm+hand*.151f-nose*.014f,.006f,.017f}},-side*nose,white);
        for(int j=0;j<10;++j) {
            float u=(j+.31f)/10;
            V bone=u<.45f?upper:lower;
            V root=u<.45f?glm::mix(shoulder,elbow,u/.45f):glm::mix(elbow,wrist,(u-.45f)/.55f);
            V n=glm::normalize(glm::cross(-side*nose,bone));
            V shaft=-nose*(.201f+.041f*std::sin(u*pi))+bone*(.042f+.05f*u);
            V c=glm::mix(cool,white,.834f+.107f*std::sin(j*4.12f));
            feather(root+n*.004f,shaft,n,.038f,-.036f+.018f*beat,c);
            // Short, staggered coverts overlap the broad secondaries.
            feather(root+n*(.026f-.009f*u)+bone*.013f,shaft*.729f,n,.036f,
                    -.015f+.008f*beat,glm::mix(c,white,.54f));
        }
        for(int j=0;j<9;++j){
            float u=j/8.f;
            V root=wrist+hand*(.02f+.081f*u)+nose*(.108f*u-.047f);
            float reach=.14f+.209f*std::sin(u*1.824f)-.102f*std::pow(u,5.f);
            V shaft=hand*(reach*(1.f-.167f*fold))-nose*(.151f*(1-u)+.045f+.045f*std::sin(pi*u)+.091f*fold);
            float bow=-.037f+.023f*beat+.025f*u;
            V c=glm::mix(cool,white,.811f-.245f*u+.079f*std::sin(j*7.81f));
            feather(root+normal*(.004f+.007f*u),shaft,normal,.044f-.018f*u,bow,c);
        }
    }
};

// An ellipse closes over open water. On the northern reach the egrets
// climb above the silhouette of the tree, then settle back towards the lake.
V flight(float time,int bird,glm::vec4 season) {
    float a=tau/60.f*(time-6.91f-.893f*bird);
    float x=-(61.f+bird)*std::sin(a);
    float z=7.f-(37.f-2.35f*bird)*std::cos(a);
    float rise=std::exp(-x*x/396.f)*glm::smoothstep(0.f,20.f,-z);
    float y=4.21f+5.04f*rise+.44f*std::sin(4.f*a+.76f*bird)
                   +.49f*season.w-.27f*season.y-.25f*bird;
    return {x,y,z};
}
}

std::array<Inst,2> egrets(float seconds,V hand,glm::vec4 season) {
    std::array<Inst,2> poses;
    for(int i=0;i<2;++i){
        float t=std::remainder(seconds,60.f);
        V p=flight(t,i,season);
        V wind=worldWind(p,seconds,hand);
        wind/=std::max(1.f,glm::length(wind)*.22f);
        // The flight path is continuous through the loop. A crosswind
        // turns the bill slightly into the air while the pair holds course.
        V before=flight(t-.2f,i,season),after=flight(t+.2f,i,season);
        V velocity=(after-before)*2.5f;
        V heading=glm::normalize(velocity-.21f*wind);
        V side=glm::normalize(glm::cross(heading,up));
        V vertical=glm::cross(side,heading);
        V acceleration=(before+after-2.f*p)*25.f;
        float bank=std::atan(glm::dot(acceleration,side)/9.81f)+.028f*std::sin(seconds*1.37f+i);
        glm::quat q=glm::quat_cast(glm::mat3(heading,vertical,side))*glm::angleAxis(bank,nose);
        float rhythm=.5f+.34f*std::sin(1.39f*seconds+.78f*i)+.16f*std::cos(.93f*seconds+2.14f*i);
        float effort=glm::smoothstep(.177f,.504f,rhythm-.049f*glm::dot(heading,wind));
        float phase=(14.038f+.393f*i)*seconds+1.732f*i+.61f*std::sin(1.73f*seconds+i);
        float beat=glm::mix(.104f+.054f*std::sin(tau*t/3+i),std::sin(phase),effort);
        float span=1.f-effort*(.35f+.33f*std::cos(phase)+.071f*std::sin(phase));
        p+=.077f*wind-up*(.022f*beat);
        poses[i]=instance(p,1.146f-.089f*i,glm::normalize(q));
        poses[i].misc={beat,span,0,0};
    }
    return poses;
}
Mesh makeEgret(float beat,float span){
    Bird b;
    b.mesh.vertices.reserve(2180);b.mesh.indices.reserve(8750);
    beat=glm::clamp(beat,-1.f,1.f);
    span=glm::clamp(span,0.f,1.f);
    b.body();
    b.wing(1,beat,span);b.wing(-1,beat,span);
    return std::move(b.mesh);
}
} // namespace grove
