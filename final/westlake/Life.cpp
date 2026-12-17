#include "West.hpp"
#include "Pavilion.hpp"
#include "Egret.hpp"
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

// Working hull, tea furniture, fish and orioles. Local +X is forward.
// Shape and colour are carried all the way into the reflection and depth passes.
namespace wl {
using namespace glm;
namespace {
constexpr vec3 up{0,1,0};
constexpr float tau=6.283185307f;
vec2 radial(float a){return vec2(std::cos(a),std::sin(a));}
vec2 perpendicular(vec2 d){return {-d.y,d.x};}
float directionAngle(vec2 d){return std::atan2(d.y,d.x);}
vec4 faceAlong(vec2 v){float a=-directionAngle(v)*.5f;return {0,std::sin(a),0,std::cos(a)};}
float sq(vec2 d){return dot(d,d);}
vec2 unit(vec2 d){return d*inversesqrt(max(sq(d),.0000001f));}

struct Tool {
    Mesh m;
    Kind kind=Timber;
    float part=0;
    unsigned vertex(vec3 p,vec3 n,vec3 c,vec2 uv={}){
        m.vertices.push_back({p,n,uv,c,float(kind),part});
        return unsigned(m.vertices.size()-1);
    }
    void quad(unsigned a,unsigned b,unsigned c,unsigned d){
        m.indices.insert(m.indices.end(),{a,b,c,c,d,a});
    }
    void face(vec3 a,vec3 b,vec3 c,vec3 d,vec3 color){
        vec3 n=cross(b-a,d-a);
        n=dot(n,n)>.000000000001f?normalize(n):up;
        auto i=vertex(a,n,color,{0,0});
        vertex(b,n,color,{1,0});vertex(c,n,color,{1,1});vertex(d,n,color,{0,1});
        quad(i,i+1,i+2,i+3);
    }
    void box(vec3 p,vec3 x,vec3 y,vec3 z,vec3 c){
        for(float s:{-1.f,1.f}){
            vec3 a=p+x*s,b=p+y*s,d=p+z*s;
            face(a-y-z*s,a+y-z*s,a+y+z*s,a-y+z*s,c);
            face(b-z-x*s,b+z-x*s,b+z+x*s,b-z+x*s,c);
            face(d-x-y*s,d+x-y*s,d+x+y*s,d-x+y*s,c);
        }
    }
    void plank(vec3 a,vec3 b,float halfHeight,float halfWidth,vec3 c){
        vec3 x=normalize(b-a),z=normalize(cross(x,up));
        box((a+b)*.5f,(b-a)*.5f,halfHeight*cross(z,x),halfWidth*z,c);
    }
    void rod(vec3 a,vec3 b,float r,float s,vec3 c,int divisions=12){
        vec3 x=normalize(b-a),y=normalize(cross(x,abs(x.y)>.92f?vec3(1,0,0):up)),z=cross(x,y);
        unsigned root=vertex(a,-x,c),tip=vertex(b,x,c);
        for(int i=0;i<=divisions;++i){
            float u=float(i)/divisions;
            vec3 n=cos(u*tau)*y+sin(u*tau)*z;
            auto j=vertex(a+r*n,n,c,{u,0});vertex(b+s*n,n,c,{u,1});
            if(i){quad(j-2,j-1,j+1,j);m.indices.insert(m.indices.end(),{root,j,j-2,tip,j-1,j+1});}
        }
    }
    void egg(vec3 p,vec3 size,vec3 color,int N=12,int M=7){
        for(int i=0;i<=M;++i){
            float v=float(i)/M,a=tau*(.5f*v-.25f);
            for(int j=0;j<=N;++j){
                float u=float(j)/N;
                vec3 r(cos(a)*cos(u*tau),sin(a),cos(a)*sin(u*tau));
                auto k=vertex(p+size*r,normalize(r/size),color,{u,v});
                if(i&&j)quad(k-N-2,k-1,k,k-N-1);
            }
        }
    }
};
Group object(Mesh mesh,vec3 center,float radius,float far,bool casts=true){
    Group g;
    g.center=center;g.radius=radius;
    g.levels.push_back({std::move(mesh),0,far,casts});
    return g;
}

Mesh koi(){
    Tool t;
    t.kind=Fish;
    constexpr vec3 ivory(.99f,.949f,.812f),ink(.065f,.037f,.046f),red(.943f,.233f,.031f);
    // Axial rings, narrower at the caudal peduncle, spine arched just behind the head.
    float profile[][4]={{.487f,-.019f,.004f,.012f},{.466f,-.012f,.043f,.048f},
        {.398f,.001f,.081f,.081f},{.317f,.006f,.105f,.102f},{.255f,.005f,.113f,.102f},
        {.155f,.004f,.123f,.098f},{.03f,.0f,.115f,.084f},{-.112f,.0f,.094f,.064f},
        {-.211f,.002f,.066f,.048f},{-.278f,.003f,.038f,.027f},{-.34f,.004f,.034f,.022f},{-.36f,.003f,.016f,.005f}};
    constexpr int N=16;
    for(int i=0;i<12;++i){
        auto v=profile[i];
        for(int j=0;j<=N;j++){
            float a=tau*j/N;
            auto k=t.vertex({v[0],v[1]+v[2]*cos(a),v[3]*sin(a)},
                normalize(vec3(i<3?.28f:-.16f,cos(a)*.81f,sin(a))),
                ivory*(.8f+.2f*cos(a)),{v[0],float(j)/N});
            if(i&&j)t.quad(k-N-2,k-N-1,k,k-1);
        }
    }
    t.part=1;
    for(float s:{-1.f,1.f}){
        // Bilobed tail, pectoral and ventral fins, dorsal sail.
        t.face({-.29f,.004f,.007f*s},{-.486f,.094f*s,.008f*s},{-.54f,.157f*s,.012f*s},{-.317f,.039f*s,.003f*s},red);
        t.face({-.29f,.004f,.007f*s},{-.446f,.001f,0},{-.487f,.095f*s,.008f*s},{-.34f,.027f*s,0},ivory*.93f);
        t.face({.285f,-.025f,.087f*s},{.12f,-.068f,.192f*s},{.07f,-.084f,.16f*s},{.184f,-.054f,.056f*s},red);
        t.face({.029f,-.041f,.056f*s},{-.088f,-.108f,.115f*s},{-.13f,-.11f,.091f*s},{-.031f,-.077f,.054f*s},ivory);
        t.part=2;
        t.egg({.37f,.025f,.082f*s},{.021f,.02f,.014f},ivory,10,6);
        t.egg({.373f,.031f,.089f*s},{.014f,.016f,.011f},ink,9,6);
        t.rod({.466f,-.026f,.027f*s},{.413f,-.061f,.07f*s},.004f,.001f,ivory,5);
        t.part=1;
    }
    t.face({.176f,.11f,0},{.097f,.165f,.006f},{-.14f,.118f,.003f},{-.2f,.049f,0},red*.93f);
    t.part=2;
    t.egg({.475f,-.022f,0},{.02f,.009f,.026f},vec3(.944f,.487f,.267f));
    return std::move(t.m);
}
Mesh oriole(){
    Tool b;
    b.kind=Bird;
    vec3 body(.99f,.715f,.067f),ink(.112f,.091f,.074f);
    b.egg({0,0,0},{.103f,.042f,.042f},body);
    b.egg({.068f,.027f,0},{.046f,.04f,.041f},body*1.046f);
    b.rod({.096f,.029f,0},{.144f,.027f,0},.013f,.001f,vec3(.726f,.317f,.184f),8);
    for(float k:{-1.f,1.f}){
        b.egg({.068f,.032f,.035f*k},{.028f,.008f,.006f},ink,9,6);
        b.egg({.075f,.035f,.041f*k},{.003f,.003f,.003f},vec3(.92f),7,4);
        b.plank({-.055f,0,0},{-.165f,-.013f,.03f*k},.004f,.023f,ink);
        b.plank({.032f,.017f,.027f*k},{-.026f,.027f,.137f*k},.007f,.045f,body);
        b.part=1;
        for(int i=0;i<7;i++){
            float f=i/6.f;
            b.plank({.022f-.077f*f,.027f,.086f*k},{-.037f-.102f*f,.038f,(.206f-.06f*f)*k},
                .002f,.012f,i==1||i==4?body:ink);
        }
        b.part=0;
    }
    return std::move(b.m);
}

Mesh ferry(){
    Tool b;
    b.kind=Hull;
    const vec3 cedar(.55f,.269f,.118f),amber(.752f,.442f,.18f),dark(.226f,.119f,.085f);
    auto profile=[](float t,float s,float h){
        float w=.814f-.079f*t-.26f*t*t-.359f*t*t*t*t;
        float gunwale=.548f+.113f*t*t+.141f*t*t*t*t+.024f*t;
        return vec3(2.966f*t+h*(.18f*t+.052f),mix(-.286f+.185f*t*t,gunwale,h),w*(.597f+.403f*h)*s);
    };
    constexpr int N=30;
    for(float s:{-1.f,1.f}){
        for(int i=0;i<N;++i){
            float a=2.f*i/N-1,beta=2.f*(i+1)/N-1;
            for(int j=0;j<7;j++){
                float u=j/7.f,v=(j+1)/7.f;
                vec3 c=(j<3?dark:j==6?amber:cedar)*(.96f+.065f*cos(34.f*j));
                b.face(profile(a,s,u),profile(beta,s,u),profile(beta,s,v),profile(a,s,v),c);
                b.plank(profile(a,s,u),profile(beta,s,u),.008f,.012f,c*.71f);
            }
            b.plank(profile(a,s,1),profile(beta,s,1),.023f,.044f,dark);
            b.plank(profile(a,s,1)+up*.026f,profile(beta,s,1)+up*.026f,.01f,.039f,amber);
            if(i%3==0)b.rod(profile(a,s*.831f,.06f),profile(a,s*.866f,1),.027f,.03f,amber,8);
        }
        b.rod(profile(s,1,0),profile(s,1,1.08f),.058f,.061f,cedar);
        b.face(profile(s,1,0),profile(s,-1,0),profile(s,-1,1),profile(s,1,1),cedar);
    }
    for(int i=-15;i<=15;i++){
        float x=i*.193f,h=.132f+.094f*pow(abs(i/15.f),4.f);
        vec3 p=profile(x/3.f,1,.54f);
        b.box({x,h,0},{.095f,0,0},up*.022f,{0,0,p.z+.006f},amber*(.8f+.058f*sin(31.f*i)));
    }
    for(float x:{-1.94f,-.57f,.83f,2.05f}){
        float w=profile(x/3.f,1,.85f).z;
        b.box({x,.412f,0},{.188f,0,0},up*.033f,{0,0,w},cedar);
        if(x<-.7f||x>1.7f)continue;
        b.part=1; // hand printed indigo upholstery
        b.box({x,.475f,0},{.192f,0,0},up*.038f,{0,0,.574f},vec3(.118f,.337f,.336f));
        if(x<0)b.box({x-.199f,.661f,0},{.052f,0,0},up*.177f,{0,0,.574f},vec3(.118f,.337f,.336f));
        b.part=0;
    }
    for(float s:{-1.f,1.f})for(float x:{-1.47f,1.65f}){
        vec3 p=profile(x/3.f,s,1);
        b.rod(p,p+up*.075f,.042f,.039f,dark,8);
        b.rod(p+up*.075f,p+up*.09f,.067f,.067f,amber,10);
    }
    // Sculling oar, sliced in sections to let the same pivot drive shaft and blade.
    const vec3 fulcrum(-1.89f,.648f,.665f);
    b.rod(fulcrum-up*.183f,fulcrum+up*.061f,.03f,.035f,dark);
    b.part=2;
    auto shaft=[&](float t){return fulcrum+t*vec3(-.79f,-.705f,1.58f);};
    b.rod(shaft(-.494f),shaft(.793f),.029f,.033f,amber);
    b.plank(shaft(.684f),shaft(1.184f),.021f,.105f,cedar);
    b.plank(shaft(.716f),shaft(1.165f),.03f,.026f,amber);
    return std::move(b.m);
}

#include "Scull.inl"
#include "LakeTraffic.inl"
#include "Tabby.inl"
Mesh punt(){
    Tool b; b.kind=Hull;
    constexpr vec3 inside(.317f,.228f,.191f),rim(.135f,.103f,.09f);
    auto hull=[](float f,float s){
        return vec3(2.88f*f,.307f+.137f*(f*f*f*f),s*(.567f-.474f*f*f));
    };
    // Slender workboats. No canopy or upholstery.
    for(int k=0;k<20;++k){
        float t=.1f*k-1.f;
        auto low=[](vec3 p){return p*vec3(.946f,0,.71f)-up*.123f;};
        b.face(low(hull(t,-1)),low(hull(t,1)),low(hull(t+.1f,1)),low(hull(t+.1f,-1)),inside*.81f);
        for(float s:{-1.f,1.f}){
            auto a=hull(t,s),c=hull(t+.1f,s);
            b.face(low(a),low(c),c,a,inside);
            b.plank(a,c,.025f,.021f,rim);
            b.plank(mix(low(a),a,.746f),mix(low(c),c,.746f),.008f,.02f,rim);
        }
        if(k>0&&k%4==0)b.plank(hull(t,1.f)-up*.105f,hull(t,-1.f)-up*.105f,.022f,.115f,inside);
    }
    for(float s:{-1.f,1.f})b.rod(hull(s,0),vec3(s*2.675f,-.126f,0),.098f,.113f,rim,6);
    return std::move(b.m);
}
void teaPlace(Model& m,vec3& tea){
    const vec3 o(-334.782f,1.15f,-1031.932f);
    const vec3 front=normalize(vec3(1,0,1)),right=cross(front,up);
    Tool table;
    constexpr vec3 walnut(.301f,.145f,.085f),light(.541f,.334f,.237f),brass(.879f,.634f,.31f);
    constexpr float h=.742f;
    auto atTable=[&](float u,float y,float v){return o+right*u+up*y+front*v;};
    auto box=[&](float u,float y,float v,float w,float height,float d,vec3 c,Kind k=Wood){
        table.kind=k;table.box(atTable(u,y,v),right*w*.5f,up*height*.5f,-front*d*.5f,c);
    };
    auto stand=[&](float u,float y,float v,float w,float d){
        box(u,y-.024f,v,w,.048f,d,light);
        box(u,y-.066f,v,w-.026f,.06f,d-.021f,walnut);
        box(u,y-.052f,v,w-.009f,.006f,d-.007f,brass,Bronze);
        for(float a:{-1.f,1.f}){
            float x=u+a*(w*.5f-.073f);
            box(x,.142f,v,.042f,.037f,d-.108f,walnut);
            box(x,y-.108f,v,.057f,.066f,d-.094f,walnut);
            box(u,y-.126f,v+(d*.5f-.076f)*a,w-.129f,.076f,.042f,walnut);
            box(u,y-.161f,v+(d*.5f-.076f)*a,w-.117f,.014f,.044f,light);
            for(float s:{-1.f,1.f}){
                float z=v+s*(d*.5f-.077f);
                box(x,.5f*y-.03f,z,.063f,y-.06f,.063f,walnut);
                box(x,.032f,z,.069f,.064f,.069f,brass,Bronze);
                box(x,y-.128f,z,.071f,.032f,.071f,light);
            }
        }
    };
    // The taper, copper collar and inset rim hold a living maple.
    auto urn=atTable(1.221f,0,.517f);
    auto coil=[&](float u,float v,float from,float to,float r0,float r1,Kind kind,vec3 color){
        table.kind=kind;
        table.rod(atTable(u,from,v),atTable(u,to,v),r0,r1,color,44);
    };
    vec3 body(.175f,.324f,.337f);
    auto layer=[&](float a,float b,float r,float s,vec3 c,Kind k){
        coil(1.221f,.517f,a,b,r,s,k,c);
    };
    layer(.001f,.057f,.168f,.15f,brass,Bronze);
    layer(.057f,.392f,.15f,.229f,body,Ceramic);
    layer(.392f,.51f,.229f,.233f,body*.87f,Ceramic);
    layer(.51f,.558f,.233f,.245f,body,Ceramic);
    layer(.558f,.576f,.249f,.249f,brass,Gold);
    layer(.576f,.586f,.245f,.242f,body,Ceramic);
    layer(.586f,.587f,.222f,.222f,walnut,Earth);
    m.walls.push_back({xz(urn),xz(urn),.249f,urn.y,urn.y+1.82f});
    stand(0,h,0,1.364f,.752f);
    stand(0,.372f,-.811f,.967f,.411f);
    box(0,h+.0009f,.026f,1.361f,.0018f,.343f,vec3(.364f,.477f,.434f),Timber);
    for(float i:{-1.f,1.f})box(0,h+.002f,.026f+i*.148f,1.36f,.0012f,.0035f,brass,Gold);
    // Mark only the physical folio. The label and seal retain their own
    // plaque addresses, and the table, the tray and brush stay inert.
    const auto binding=table.m.vertices.size();
    box(.411f,h+.022f,.027f,.219f,.039f,.298f,vec3(.923f,.846f,.687f),Wall);
    box(.411f,h+.043f,.027f,.225f,.006f,.305f,vec3(.167f,.254f,.277f));
    table.kind=Inscription;table.part=33;
    auto page=[&](float x,float z,float width,float depth,vec3 c){
        auto corner=[&](float u,float v){return atTable(x+u*width,h+.0474f,z+v*depth);};
        table.face(corner(-.5f,-.5f),corner(.5f,-.5f),corner(.5f,.5f),corner(-.5f,.5f),c);
    };
    page(.468f,.047f,.042f,.193f,vec3(.891f,.833f,.692f));
    table.part=34;
    page(.47f,-.075f,.029f,.031f,vec3(.807f,.206f,.116f));
    table.part=0;
    for(int k=0;k<8;++k)box(.515f,h+.0476f,-.11f+.039f*k,.018f,.002f,.002f,brass,Gold);
    // Double-thread stitched binding and a second rule on the cover.
    table.kind=Timber;
    for(float a:{-.0009f,.0009f}){
        table.rod(atTable(.515f+a,h+.0474f,-.111f),atTable(.515f+a,h+.0474f,.163f),.0008f,.0008f,brass);
        table.rod(atTable(.501f+a,h+.0462f,-.124f),atTable(.501f+a,h+.0462f,.179f),.0009f,.0009f,vec3(.084f,.126f,.146f));
    }
    for(int j=0;j<8;++j){
        float z=-.11f+.039f*j;
        table.rod(atTable(.5236f,h+.0476f,z),atTable(.5236f,h+.001f,z),.0012f,.0012f,brass);
    }
    for(auto k=binding;k<table.m.vertices.size();++k){
        auto& v=table.m.vertices[k];
        if(v.kind!=Inscription)v.part=201.f;
    }
    // A brush and a small porcelain rest.
    table.kind=Ceramic;
    table.egg(atTable(-.414f,h+.018f,.039f),{.071f,.022f,.028f},vec3(.361f,.612f,.527f));
    table.kind=Wood;
    table.rod(atTable(-.446f,h+.011f,-.138f),atTable(-.398f,h+.061f,.129f),.006f,.008f,light);
    table.rod(atTable(-.398f,h+.061f,.129f),atTable(-.391f,h+.067f,.164f),.012f,.001f,vec3(.171f,.097f,.051f));
    table.rod(atTable(-.425f,h+.032f,-.028f),atTable(-.424f,h+.033f,-.022f),.0073f,.0073f,walnut);
    table.rod(atTable(-.4f,h+.06f,.117f),atTable(-.399f,h+.061f,.129f),.0083f,.0083f,vec3(.17f,.114f,.065f));
    // Bronze travel lantern with two paper hoops, ribs, handle and vents.
    constexpr float x=-.542f,z=.216f;
    vec3 patina(.288f,.254f,.19f);
    auto lamp=[&](float a,float b,float r,float s,vec3 c,Kind k){
        coil(x,z,h+a,h+b,r,s,k,c);
    };
    lamp(0,.016f,.089f,.094f,patina,Bronze);
    lamp(.016f,.023f,.094f,.086f,brass,Gold);
    lamp(.023f,.048f,.086f,.072f,patina,Bronze);
    lamp(.048f,.227f,.069f,.069f,vec3(1.f,.896f,.737f),Lantern);
    lamp(.226f,.244f,.094f,.088f,patina,Bronze);
    lamp(.244f,.273f,.088f,.044f,patina*.87f,Bronze);
    lamp(.274f,.29f,.038f,.038f,brass,Bronze);
    lamp(.29f,.299f,.051f,.03f,patina,Bronze);
    lamp(.299f,.309f,.019f,.009f,brass,Gold);
    auto rim=[&](float ang,float y,float radius=.071f){
        return atTable(x+cos(ang)*radius,h+y,z+sin(ang)*radius);
    };
    table.kind=Bronze;
    for(int i=0;i<28;i++){
        float a=tau*i/28,b=tau*(i+1)/28;
        if(i%7==0)table.rod(rim(a,.045f,.074f),rim(a,.23f,.074f),.0056f,.0056f,patina);
        for(float y:{.054f,.071f,.205f,.22f})
            table.rod(rim(a,y),rim(b,y),.0018f,.0018f,brass*.68f,6);
        auto loop=[&](float angle){return atTable(x+cos(angle)*.096f,h+.236f+.148f*sin(angle),z);};
        table.rod(loop(a*.5f),loop(b*.5f),.0036f,.0036f,patina,8);
    }
    m.add(std::move(table.m),0,183);
    Mesh pot,tray=grove::makeTeaTray(pot);
    auto change=[&](vec3 v){return dot(v,vec3(.8f,0,-.6f))*right+up*v.y-dot(v,vec3(.6f,0,.8f))*front;};
    auto map=[&](vec3 p){return atTable(0,h+.002f,.025f)+change(p-grove::teaCenter());};
    for(auto ptr:{&pot,&tray})for(auto& v:ptr->vertices){
        v.p=map(v.p);v.n=change(v.n);
        if(ptr==&tray&&v.kind==grove::Tile&&v.color.r>v.color.g)v.part=3;
        v.kind=ptr==&pot?Pot:(v.kind==grove::Tile?Ceramic:Wood);
    }
    m.add(std::move(tray),0,80);
    m.add(std::move(pot),0,80);
    tea=map(grove::potCenter());
    for(auto b:{vec3(.412f,.279f,0),vec3(.311f,.146f,-.811f)}){
        vec3 p=atTable(0,0,b.z);
        m.walls.push_back({xz(p-right*b.x),xz(p+right*b.x),b.y,o.y,o.y+h});
    }
    // The landscape beyond the tray stays visible over the rim; Y inspects the body.
    m.views.push_back({"tea",atTable(.027f,1.124f,-.731f),atTable(-.024f,.966f,.126f),55});
    m.views.push_back({"teacup",tea+.173f*up-.486f*front-.052f*right,tea-.044f*right,35});
    m.views.push_back({"map",{-564,5070,212},{-564,0,148},61});
}
void pier(Model& model,vec3& dock,vec2 boat,vec2 axis){
    Tool p;
    const vec3 oak(.422f,.284f,.184f),trim(.273f,.166f,.103f);
    vec2 start=boat+axis*3.65f;
    vec2 end=boat+axis*9.4f;
    float length=5.75f;
    const float y0=.65f;
    // Keep a small reveal on the landward plank. Check the deck edges as
    // well as the centre because this shore is oblique to its approach.
    float y1=ground(end)+.09f;
    for(int i=1;i<=25;++i)for(float v:{-1.15f,-.55f,0.f,.55f,1.15f}){
        float t=i/25.f;
        float y=ground(mix(start,end,t)+v*perpendicular(axis));
        y1=std::max(y1,y0+(y+.043f-y0)/t);
    }
    y1=clamp(y1,.84f,1.42f);
    const vec3 along=at(axis,0),across=cross(up,along);
    auto on=[&](float u){return at(start+axis*u,mix(y0,y1,u/length));};
    vec3 rise=up*((y1-y0)/length);
    for(int j=0;j<32;++j)p.box(on(length*(j+.5f)/32)-up*.053f,(along+rise)*(length/64-.002f),
        up*.053f,-across*1.15f,oak*(.985f+.076f*cos(j*86.f)));
    for(float k:{-1.f,1.f}){
        vec3 offset=across*k;
        p.plank(on(0)+offset-up*.152f,on(length)+offset-up*.152f,.092f,.077f,trim);
        for(int i=0;i<3;++i){
            vec3 c=on(.25f+2.44f*i)+offset;
            p.rod(c-up*1.6f,c+up*.264f,.109f,.1f,trim);
            p.rod(c+up*.264f,c+up*.278f,.104f,.104f,oak);
            for(int j=0;j<4;++j)p.rod(c+up*(.124f+j*.023f),c+up*(.143f+j*.023f),.117f,.117f,vec3(.773f,.658f,.463f));
            model.walls.push_back({xz(c),xz(c),.124f,-2,2});
        }
    }
    model.decks.push_back({(start+end)*.5f,axis,{length*.5f,1.15f},(y0+y1)*.5f,(y1-y0)/length});
    model.add(std::move(p.m),0,440);
    dock=on(.8f)+up*1.57f;
}
}
void Cruise::build(Model& m){
    // A continuous navigable line past all three stone lamps. Chord lengths
    // are cached so speed is independent of the irregular control spacing.
    const std::vector<vec2> knots={{-502,538},{-502,543},{-506,564},{-516,583},
        {-503,602},{-480,606},{-485,625},{-514,655},{-542,663},{-593,651},
        {-760,631},{-849,640},{-884,644},{-891,644}};
    for(unsigned i=1;i+2<knots.size();++i){
        vec2 a=knots[i],b=knots[i+1],u=(b-knots[i-1])*.5f,v=(knots[i+2]-a)*.5f;
        int n=int(glm::distance(a,b)*5)+1;
        for(int j=i==1?0:1;j<=n;++j){
            float t=float(j)/n;
            vec2 p=mix(a,b,t*t*(3-2*t))+t*(1-t)*((1-t)*u-t*v);
            metres.push_back(samples.empty()?0:metres.back()+glm::distance(samples.back(),p));
            samples.push_back(p);
        }
    }
    pier(m,dock[0],samples.front(),{0,-1});
    pier(m,dock[1],samples.back(),{-1,0});
    sample();
    m.views.push_back({"boat",at(position,1.34f),at(position+10.f*heading,.835f),61});
    m.views.push_back({"landing",dock[0],at(samples.front(),.45f),55});
    m.views.push_back({"landing-su",dock[1],at(samples.back(),.45f),55});
}
void Cruise::sample(){
    distance=clamp(distance,0.f,metres.back());
    auto read=[&](float d){
        d=clamp(d,0.f,metres.back());
        size_t j=std::min(samples.size()-1,size_t(std::upper_bound(metres.begin(),metres.end(),d)-metres.begin()));
        return mix(samples[j-1],samples[j],(d-metres[j-1])/(metres[j]-metres[j-1]));
    };
    position=read(distance);
    heading=normalize(read(distance+2.6f)-read(distance-2.6f));
}
void Cruise::board(Controls& c,bool resume){
    c.cancelAll();c.mode=Controls::Mode::Flight;
    aboard=true;
    if(!resume){
        float a=glm::distance(xz(c.camera.eye),xz(dock[0])),b=glm::distance(xz(c.camera.eye),xz(dock[1]));
        if(std::min(a,b)<10)distance=a<b?0.f:metres.back();
        facing=direction=distance>metres.back()-.5f?-1.f:1.f;
        previousDrive=yawOffset=0;turn=facing<0?tau*.5f:0.f;
        speed=0;automatic=true;sample();
        c.camera.pitch=-.089f;c.camera.fov=61;
    }
    pilot(c,0);
}
void Cruise::toggle(){
    automatic=!automatic;
    if(!automatic)speed=0;
    else if(distance>=metres.back()-.25f)direction=-1;
    else if(distance<=.25f)direction=1;
}
void Cruise::pilot(Controls& c,float dt){
    const float drive=float(c.forward)-float(c.back);
    if(dt>0){
        // Turn around for the return trip. Holding W must not send the
        // passenger sailing back as soon as the bow touches the landing.
        if((automatic||(docked()&&drive>0&&previousDrive<=0))&&direction!=facing){
            facing=direction;yawOffset=0;
        }
        previousDrive=drive;
        if(drive!=0){automatic=false;direction=drive*facing;}
        turn=mix(turn,facing<0?tau*.5f:0.f,1.f-exp(-dt*3.25f));
    }
    if(c.east||c.west)yawOffset+=dt*1.18f*(int(c.east)-int(c.west));
    float run=automatic?direction:drive*facing;
    float ahead=run>0?metres.back()-distance:distance;
    float desired=run*std::min(c.shift?5.85f:3.71f,.54f+sqrt(3.55f*ahead));
    speed=mix(speed,desired,1.f-exp(-dt*2.78f));
    distance+=speed*dt;
    if((distance<=0&&speed<0)||(distance>=metres.back()&&speed>0)){
        speed=0;automatic=false;direction=distance<=0?1.f:-1.f;
    }
    sample();
    paddle+=abs(speed)*dt*1.211f;
    elapsed+=dt;
    c.camera.eye=at(position-heading*(.516f*cos(turn)),1.35f+.013f*sin(elapsed*2.33f));
    c.camera.yaw=atan(heading.x,-heading.y)+turn+yawOffset;
}
void World::disembark(Controls& c){
    bool nearer=cruise.distance<cruise.metres.back()*.5f;
    int i=nearer?0:1;
    auto p=cruise.dock[i];
    setView(i?"landing-su":"landing",c,true);
    cruise.speed=0;
    c.camera.yaw+=tau*.5f;c.camera.pitch=-.072f;
    if(c.mode!=Controls::Mode::Walk)land(c,xz(p));
}

CameraPose World::followBird(float time,float elapsed)const{
    // Take a parallel course just outside the flock. Smooth altitude follows
    // the orbit rather than the individual beats of the leading bird.
    auto f=orbit(wing==0?0:wing==1?2:4,0,time);
    float open=.5f-.5f*cos(elapsed*.238f);
    float yaw=.15f+1.46f*open;
    vec2 offset=(cos(yaw)*perpendicular(f.dir)-sin(yaw)*f.dir)*(3.58f+2.45f*open);
    auto aim=f.point+f.dir*(.203f+.517f*open);
    CameraPose lens;
    lens.look(at(f.point+offset,f.height+.23f+.78f*open),at(aim,f.height+.083f),
              19.7f+14.5f*open);
    return lens;
}
void World::assemble(){
    teaPlace(model,tea);
    scullGroup=unsigned(model.groups.size());
    mooredBoat(model);
    model.groups.back().levels.back().far=1190;
    byTheWindow(*this);
    bell=at(anchor("bell"),12.98f);
    shoal={-877.7f,1356.8f};
    std::mt19937 gen(seed);
    auto rand=[&](){return std::generate_canonical<float,24>(gen);};
    fishGroup=unsigned(model.groups.size());
    model.groups.push_back(object(koi(),{},.64f,72,false));
    for(int j=0;j<52;j++){
        vec2 p;
        for(int k=0;k<256;k++){
            p=shoal+radial(rand()*tau)*(j<36?1.38f:4.77f)*sqrt(rand());
            if(ground(p)<-.53f)break;
            if(k==255)throw std::runtime_error("Hua Gang shoal has no water");
        }
        float h=rand();
        fish.push_back({p,.241f*radial(rand()*tau),.264f+.35f*rand(),.127f+.316f*h*h,rand()*tau});
    }
    // Relax the sampled school before it can appear in a saved view.
    stepFish(0,0);
    boatGroup=unsigned(model.groups.size());
    model.groups.push_back(object(ferry(),{},3.75f,720));
    birdGroup=unsigned(model.groups.size());
    model.groups.push_back(object(oriole(),{},.31f,97));
    // Half fan of tied craft at Twin Peaks, aligned to the optical station,
    // not to the surveyed mountains or either shore.
    auto v=views.at("shuangfeng");
    vec2 line=normalize(xz(v.target-v.eye)),pivot=xz(v.eye)+line*15.858f;
    Group flotilla=object(punt(),{},3.16f,435);
    for(int j=-4;j<=4;j++){
        vec2 heading=radial(directionAngle(-line)+j*.511f+.049f*sin(j*6.79f+.44f));
        vec2 center=pivot+heading*(3.67f+.11f*sin(j*4.67f));
        if(ground(center)<-.49f)flotilla.instances.push_back({vec4(at(center,0),1),faceAlong(heading),{0,0,float(j),0}});
    }
    model.groups.push_back(std::move(flotilla));
    aviary(*this);
    model.views.push_back({"canal",at(cruise.position+vec2(4.4f,12.f),1.85f),at(cruise.position,.99f),26});
    model.views.push_back({"lake",{-252,409,-1360},{-233,0,11},55});
    model.views.push_back({"liulang-bird",{529.2f,2.56f,369.2f},{522.1f,4.12f,366.3f},37});
}
namespace {
float swimDepth(const Animal& f,size_t index,float t){
    float rise=(index%7==1?.063f:.042f)*sin(f.phase+t*1.263f);
    return clamp(f.depth+rise,f.length*.15f,min(.472f,-ground(f.p)-.086f));
}
// Tapered bounds at the tail root, flank, shoulder and head. Each bound
// follows the axial wave in westShape.glsl. The thin fins stay flexible.
struct Body {
    vec2 point[4];
    float depth;
    Body()=default;
    explicit Body(const Animal& f,unsigned i,float t){
        depth=swimDepth(f,i,t);
        vec2 forward=unit(f.v)*f.length;
        const float span[]={-.178f,.013f,.199f,.375f};
        float phase=t*(5.3f+4.2f*f.phase*.16f)+f.phase*3.012f;
        float sweep=.149f+.093f*min(length(f.v),1.f);
        for(int k=0;k<4;++k){
            float a=span[k],b=max(.35f-a,0.f);
            point[k]=forward*a+perpendicular(forward)*(b*b*sweep*sin(phase+3.8f*a));
        }
    }
};
void separate(std::vector<Animal>& school,float t,int rounds,vec2 shoal){
    std::array<Body,52> shape;
    for(unsigned i=0;i<school.size();++i)shape.at(i)=Body(school[i],i,t);
    constexpr float widths[]={.108f,.146f,.154f,.121f};
    for(int pass=0;pass<rounds;++pass){
        bool disturbed=false;
        for(unsigned i=1;i<school.size();++i){
            auto& a=school[i];
            for(unsigned j=0;j<i;++j){
                auto& b=school[j];
                vec2 from=a.p-b.p;
                float reach=(a.length+b.length)*.53f+.004f;
                if(sq(from)>reach*reach)continue;
                float dz=shape[i].depth-shape[j].depth;
                if(abs(dz)>.155f*(a.length+b.length)+.007f)continue;
                float worst=.00006f;
                vec2 correction(0);
                for(int s=0;s<4;++s)for(int e=0;e<4;++e){
                    vec2 d=from+(shape[i].point[s]-shape[j].point[e]);
                    float gap=a.length*widths[s]+b.length*widths[e]+.006f;
                    float rr=gap*gap-dz*dz;
                    float dd=sq(d);
                    if(rr<=dd)continue;
                    float r=sqrt(dd),penetration=sqrt(rr)-r;
                    if(penetration>worst){
                        worst=penetration;
                        correction=(r>.00001f?d/r:unit(perpendicular(a.v)))*(penetration+.0003f);
                    }
                }
                if(sq(correction)<1e-9f)continue;
                float weight=b.length/(a.length+b.length);
                auto valid=[&](vec2 q){return sq(q-shoal)<25.4f&&ground(q)<-.476f;};
                vec2 u=a.p+weight*correction,v=b.p-(1-weight)*correction;
                if(!valid(u)){u=a.p;v=b.p-correction;}
                if(!valid(v)){v=b.p;u=a.p+correction;}
                if(valid(u))a.p=u;
                if(valid(v))b.p=v;
                disturbed=true;
            }
        }
        if(!disturbed)break;
    }
}
}
void World::stepFish(float dt,float time){
    scare=max(0.f,scare-dt);
    std::array<vec2,52> next{};
    for(unsigned i=0;i<fish.size();++i){
        auto& f=fish[i];
        vec2 avoid(0),avg(0),center(0);
        int n=0;
        for(auto& other:fish){
            if(&other==&f)continue;
            vec2 d=f.p-other.p;
            float a=sq(d)+9.f*pow(f.depth-other.depth,2.f);
            if(a>1.5f)continue;
            avg+=other.v;center+=other.p;n++;
            float need=.363f*(f.length+other.length);
            if(a<need*need)avoid+=d*(inversesqrt(.0002f+a)-1.f/need);
        }
        vec2 aim=shoal+(i<36?.31f:3.8f)*radial(time*.19f+f.phase);
        vec2 d=aim-f.p;
        vec2 turn=perpendicular(unit(d))*(i%8==0?-.26f:.283f);
        float hard=smoothstep(.68f,1.96f,length(d));
        vec2 a=2.7f*avoid+.42f*radial(f.phase+time*1.44f);
        a+=unit(d)*(.271f+1.26f*hard)+turn;
        if(n)a+=.56f*(avg/float(n)-f.v)+.29f*(center/float(n)-f.p);
        float pulse=smoothstep(0.f,1.6f,scare)*(1-smoothstep(.27f,3.4f,distance(disturbance,f.p)));
        a+=4.53f*pulse*unit(f.p-disturbance);
        float speed=(.222f+.114f*sin(f.phase+time*.73f)+.104f*hard+.762f*pulse)*(1-.39f*weather.cover.w);
        vec2 dir=unit(f.v);
        float omega=dot(a,perpendicular(dir))/max(.18f,length(f.v));
        float turnRate=2.76f+pulse*1.94f;
        float angle=clamp(omega,-turnRate,turnRate)*dt;
        next[i]=(dir*cos(angle)+perpendicular(dir)*sin(angle))*mix(length(f.v),speed,1-exp(-dt*3.46f));
    }
    for(unsigned i=0;i<fish.size();++i){
        auto& f=fish[i];
        vec2 q=f.p+dt*next[i];
        if(ground(q)<-.476f&&distance(q,shoal)<5.04f){f.p=q;f.v=next[i];}
        else f.v=.34f*unit(shoal-f.p);
    }
    separate(fish,time,dt>0?5:24,shoal);
    // Emit on the upward stroke. Lock the centre to the lake, even if the
    // fish turns round immediately afterwards. Replay saves these contacts.
    if(dt<=0)return;
    for(auto& mark:finMarks)mark.z+=dt;
    finMarks.erase(remove_if(finMarks.begin(),finMarks.end(),[](vec4 q){return q.z>2.4f;}),finMarks.end());
    for(unsigned i=0;i<fish.size();++i){
        const auto& f=fish[i];
        float start=f.phase-.635f*tau;
        if(floor((start+time*1.263f)/tau)==floor((start+(time-dt)*1.263f)/tau))continue;
        float submersion=swimDepth(f,i,time)-.12f*f.length;
        float weight=1-smoothstep(.05f,.139f,submersion);
        if(weight<=0||finMarks.size()>=10)continue;
        auto nose=f.p+unit(f.v)*(.18f*f.length);
        finMarks.emplace_back(nose,0,weight*clamp(.4f+.84f*length(f.v),.4f,1.f));
    }
}
void World::animate(float t){
    poseTime=t;
    traffic(*this,t);
    model.groups.at(catGroup).instances.front().info.x=catAge;
    auto& fishBatch=model.groups.at(fishGroup).instances;
    fishBatch.clear();
    for(unsigned i=0;i<fish.size();++i){
        const auto& f=fish[i];
        float depth=swimDepth(f,i,t);
        fishBatch.push_back({vec4(at(f.p,-depth),f.length),faceAlong(f.v),{f.phase,length(f.v),float(i%9),depth}});
    }
    auto& boat=model.groups.at(boatGroup).instances;
    float speed=cruise.aboard?cruise.speed:0;
    boat={{vec4(at(cruise.position,.013f*sin(t*2.33f)),1),faceAlong(cruise.heading),{speed,cruise.paddle,0,1}}};
    boatWake=vec4(cruise.position,cruise.heading);
    auto& chorus=model.groups.at(birdGroup).instances;
    chorus.clear();
    for(int i=0;i<8;++i){
        float a=t*(.638f+.026f*i)+i*5.43f;
        vec2 d=radial(a),p=vec2(522.1f,366.3f)+d*(3.57f+.36f*i)+vec2(0,i*1.56f);
        auto pos=at(p,4.04f+.44f*i+.86f*sin(a*3.23f));
        if(i==0)bird=pos;
        chorus.push_back({vec4(pos,1),faceAlong(perpendicular(d)),{i*1.14f,.875f+.051f*i,0,0}});
    }
}
}
