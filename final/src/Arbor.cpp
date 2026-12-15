#include "Arbor.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace grove {
namespace {
using namespace glm;
constexpr float tau=6.28318530718f;
constexpr float turn=2.39996322973f;
constexpr vec3 up{0,1,0};
vec3 heading(float a){return vec3(std::cos(a),0,std::sin(a));}
vec3 unit(vec3 x,vec3 fallback=up){return dot(x,x)<1e-14f?fallback:normalize(x);}
vec3 transverse(vec3 d){return unit(cross(d,std::abs(d.y)>.95f?vec3(0,0,1):up));}
struct Point { vec3 p; float r; };
using Path = std::vector<Point>;
struct Orchard {
    int type=0;
    bool distant=false;
    Mesh mesh;
    unsigned seed=20261215;
    float draw(float a=0,float b=1) {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return a+(b-a)*(float(seed>>8)/16777216.f);
    }
    unsigned v(vec3 p,vec3 n,vec3 c,int mat,float u,float w,float part){
        mesh.vertices.push_back({p,unit(n),{u,w},clamp(c,vec3(0),vec3(1)),float(mat),part});
        return unsigned(mesh.vertices.size()-1);
    }
    void tri(unsigned a,unsigned b,unsigned c){
        const auto& v=mesh.vertices;
        vec3 n=cross(v[b].p-v[a].p,v[c].p-v[a].p);
        if(dot(n,v[a].n+v[b].n+v[c].n)<0)std::swap(b,c);
        mesh.indices.insert(mesh.indices.end(),{a,b,c});
    }
    void quad(unsigned a,unsigned b,unsigned c,unsigned d){tri(a,b,c);tri(c,d,a);}

    // Copy just the upward-facing strip of an exposed arm, lifting it in Y
    // by the per-vertex depth. At the edge the cap meets the original bark.
    void snow(unsigned start,unsigned first,int sides,const Path& path) {
        if(type>2 || path[0].r<.018f || path.back().p.y<.58f)return;
        unsigned end=unsigned(mesh.vertices.size()),last=unsigned(mesh.indices.size());
        std::vector<unsigned> index(end-start);
        std::vector<float> depth(end-start);
        for(unsigned i=start;i<end;++i) {
            const auto& b=mesh.vertices[i];
            unsigned row=(i-start)/unsigned(sides+1);
            float r=path[row].r;
            float edge=std::min(float(row),float(path.size()-1-row));
            vec3 axis=unit(path[std::min(row+1,unsigned(path.size()-1))].p-path[row?row-1:0].p);
            float slope=1-smoothstep(.61f,.86f,std::abs(axis.y));
            float weight=std::min(.076f,.79f*r)*smoothstep(.55f,.97f,b.n.y)
                *smoothstep(.8f,1.82f,b.p.y)*slope;
            float exposure=.89f+.11f*std::cos(4.f*b.p.x+b.p.z*2.f);
            depth[i-start]=weight*std::min(1.f,edge)*exposure;
        }
        auto copy=[&](unsigned i) {
            unsigned& at=index[i-start];
            if(!at){
                const auto b=mesh.vertices[i];
                float h=depth[i-start];
                at=v(b.p+h*up,b.n+2.f*h*up,vec3(.91f,.946f,.98f),SnowCap,b.uv.x,b.uv.y,h);
            }
            return at;
        };
        for(unsigned i=first;i<last;i+=3) {
            unsigned a=mesh.indices[i],b=mesh.indices[i+1],c=mesh.indices[i+2];
            if(depth[a-start]+depth[b-start]+depth[c-start]<.00025f)continue;
            unsigned x=copy(a),y=copy(b),z=copy(c);
            tri(x,y,z);
        }
    }
    // A shallow V running along the fern. The centre ridge visits every
    // leaflet base, so even a strong gust transforms the same point on stem
    // and leaflet. The first three intervals are bare below the leaflets.
    void foldedStem(const Path& path,vec3 color,float part) {
        vec3 side=unit(cross(path.back().p-path.front().p,up));
        float arc=0;
        unsigned old=0;
        for(unsigned i=0;i<path.size();++i){
            auto a=i?path[i-1]:path[i], q=path[i], b=i+1<path.size()?path[i+1]:q;
            arc+=distance(q.p,a.p);
            if(i==1||i==2)continue;
            vec3 n=unit(cross(side,b.p-a.p));
            unsigned edge=v(q.p-q.r*(side+.86f*n),n-.56f*side,color,Frond,arc,0,part);
            v(q.p,n,color,Frond,arc,q.r,part);
            v(q.p+q.r*(side-.86f*n),n+.56f*side,color,Frond,arc,2*q.r,part);
            if(i){
                quad(old,old+1,edge+1,edge);
                quad(old+1,old+2,edge+2,edge+1);
            }
            old=edge;
        }
    }
    // Parallel transport along a taper. The long ridges wander with the grain.
    void tube(const std::vector<Point>& path, int sides, vec3 color,
              int mat=OldWood, float part=-1) {
        // The last ring of a hairline shoot is smaller than 2.5 mm in
        // radius. Taper it to its own centre. All joints, including the two
        // wind samples on drooping shoots, keep their original positions.
        const bool pointed=distant&&mat==OldWood&&sides==3&&path.front().r<.01f&&path.back().r<.0025f;
        // On short shoots the base lies inside the parent branch. Two
        // opposing cones share one ring at the elbow. Willow branches keep
        // their basal ring to sample the larger sideways wind deformation.
        const bool spindle=pointed&&path.size()==3&&type!=1;
        unsigned first=unsigned(mesh.indices.size()),base=unsigned(mesh.vertices.size());
        vec3 axis=transverse(unit(path[1].p-path[0].p));
        float arc=0,phase=draw(0,tau);
        if(distant&&type==5&&mat==Frond){
            foldedStem(path,color,part);
            return;
        }
        unsigned old=0;
        for(unsigned i=0;i<path.size();++i){
            auto q=path[i];
            auto a=i?path[i-1]:q, b=i+1<path.size()?path[i+1]:q;
            float lengthHere=distance(a.p,b.p);
            vec3 t=unit(b.p-a.p);
            axis=unit(axis-dot(axis,t)*t,transverse(t));
            vec3 binormal=cross(t,axis);
            arc+=distance(q.p,a.p);
            unsigned start=unsigned(mesh.vertices.size());
            if(spindle&&i==0){
                old=v(q.p,-t,color,mat,arc,0,q.r);
                continue;
            }
            // Transfer the two omitted half-widths to the middle ring.
            if(spindle&&i==1)q.r+=.5f*(a.r+b.r);
            if(pointed&&i+1==path.size()){
                unsigned tip=v(q.p,t,color,mat,arc,0,q.r);
                for(int j=0;j<sides;++j)tri(old+j,old+j+1,tip);
                return; // Too thin for snow or a separate end grain.
            }
            float flute=smoothstep(.04f,.23f,q.r);
            for(int j=0;j<=sides;++j){
                float f=float(j)/sides,angle=j==sides?0:tau*f;
                vec3 w=std::cos(angle)*axis+std::sin(angle)*binormal;
                float s=angle+.25f*arc+.08f*std::sin(2.7f*arc+angle)+phase;
                float offset=flute*(.078f*std::sin(5*s)+.087f*std::cos(3*s)+.035f*std::sin(11*angle-arc));
                float ridge=.17f*flute*(1.5f*std::cos(5*s)-std::sin(3*s)+.68f*std::cos(11*angle-arc));
                vec3 n=w+(a.r-b.r)/std::max(lengthHere,.001f)*t-ridge*cross(t,w);
                float shade=1.f+offset+.054f*std::cos(3*angle+phase);
                v(q.p+q.r*(1+offset)*w,n,shade*color,mat,arc,f*tau*path[0].r,part<0?q.r:part);
                if(spindle&&i==1&&j)tri(old,start+j,start+j-1);
                else if(i&&j)quad(old+j-1,old+j,start+j,start+j-1);
            }
            old=start;
        }
        if(mat==OldWood)snow(base,first,sides,path);
        // Thin tips terminate within a leaf spray. A separate ring gives
        // the exposed end grain and seed receptacles an axial normal.
        if(path.back().r>.009f||mat==Lotus||mat==Reed) {
            vec3 n=unit(path.back().p-path[path.size()-2].p);
            auto cap=unsigned(mesh.vertices.size());
            for(int j=0;j<sides;++j) {
                auto b=mesh.vertices[old+j];
                v(b.p,n,b.color,mat,b.uv.x,b.uv.y,b.part);
            }
            for(int j=1;j<sides-1;++j)tri(cap,cap+j,cap+j+1);
        }
    }
    Path branch(std::initializer_list<Point> points,int sides=15,int samples=3) {
        std::vector<Point> path;
        auto q=points.begin();
        for(unsigned i=1;i<points.size();i++) {
            auto a=q[i-1],b=q[i],c=q[i>1?i-2:0],d=q[i+1<points.size()?i+1:i];
            for(int j=0;j<samples;++j) {
                float u=float(j)/samples;
                vec3 p=a.p+u*(b.p-a.p)*(3*u-2*u*u)
                      +.5f*(u*(1-u)*(1-u)*(b.p-c.p)-u*u*(1-u)*(d.p-a.p));
                path.push_back({p,mix(a.r,b.r,u)});
            }
        }
        path.push_back(q[points.size()-1]);
        tube(path,sides,vec3(.351f,.279f,.204f)*draw(.88f,1.10f));
        return path;
    }
    // Two asymmetric lips of a folded, recurved blade. Both ends have a
    // single pole. The first point is the exact leaf attachment on its twig.
    void blade(vec3 base,vec3 tip,float hw,vec3 face,vec3 c,int mat,float token,
               int ribs=3,float arc=.12f) {
        // Approximate the projected area of the original blade with one
        // broader middle section. Do not resample the shoot or skip leaves.
        if(distant){
            if(ribs==6) {
                // Long reed blades and broad basal leaves retain the bend.
                hw*=1.14f;
                ribs=2;
            }else{
                hw*=ribs==2?1.215f:1.285f;
                ribs=1;
            }
        }
        vec3 d=unit(tip-base);
        vec3 w=unit(cross(face,d),transverse(d));
        vec3 n=unit(cross(d,w));
        float curl=arc*distance(base,tip);
        float lean=.25f*(2*token-1.f);
        auto old=v(base,n-4.f*arc*d,.76f*c,mat,0,.5f,token);
        for(int i=1;i<=ribs;i++){
            float u=float(i)/(ribs+1);
            float mass=4*u*(1-u);
            vec3 mid=mix(base,tip,u)+mass*(curl*n+lean*hw*w);
            float width=hw*std::pow(mass,.71f)*(1+.24f*(.52f-u));
            vec3 normal=n-(4.f-8.f*u)*arc*d;
            float tone=.83f+.26f*u;
            auto p=v(mid-width*w+.19f*width*n,normal+.22f*w,tone*c,mat,u,0,token);
            v(mid+width*w*(.86f+.24f*token)+.21f*width*n,normal-.25f*w,1.05f*tone*c,mat,u,1,token);
            if(i==1)tri(old,p,p+1);else quad(old,p,p+1,old+1);
            old=p;
        }
        auto end=v(tip,n+4.f*arc*d,1.10f*c,mat,1,.5f,token);
        tri(old,end,old+1);
    }
    void spray(vec3 a,vec3 b,int leaves,float size,vec3 base,int mat=Crown,bool pendant=false) {
        vec3 d=unit(b-a),s=transverse(d),y=cross(d,s);
        vec3 mid=mix(a,b,.53f)+.12f*distance(a,b)*heading(draw(0,tau));
        bool willow=type==1;
        float arch=draw(.041f,.162f);
        float bladeSize=draw(.89f,1.07f);
        // Pendulous willow shoots can exceed a metre. Extra rings sample
        // their wind bend without moving any leaf off its original axis.
        Point root{a,.008f*size},elbow{mid,.0051f*size},tip{b,.0014f*size};
        auto between=[](Point a,Point b){return Point{.5f*(a.p+b.p),.5f*(a.r+b.r)};};
        Path path=pendant?Path{root,between(root,elbow),elbow,between(elbow,tip),tip}
                         :Path{root,elbow,tip};
        tube(path,3,vec3(.35f,.315f,.157f));
        float phase=draw(0,tau);
        for(int i=0;i<leaves;++i) {
            float u=(i+draw(.65f,.99f))/leaves;
            vec3 p=u<.53f?mix(a,mid,u/.53f):mix(mid,b,(u-.53f)/.47f);
            float t=phase+turn*i+draw(-.29f,.29f);
            vec3 dir=unit(.5f*d+s*std::cos(t)+y*std::sin(t)+up*draw(-.25f,.25f));
            if(pendant)dir=unit(dir-1.28f*up);
            if(willow&&!pendant)dir=unit(dir-.26f*up);
            if(mat==Shrub)dir=unit(dir+.31f*heading(t+phase)+up*(.62f*u-.21f));
            float l=draw(.117f,.192f)*size*bladeSize;
            if(type==1)l*=1.23f;
            if(type==2)l*=1.11f;
            vec3 face=up+.82f*heading(draw(0,tau));
            vec3 color=base*draw(.81f,1.1f)*mix(.83f,1.10f,u);
            float width=willow?draw(.097f,.159f):draw(.207f,.32f);
            if(mat==Shrub){
                width*=type==3?.76f:.91f;
                float young=smoothstep(.56f,1.f,u);
                color=mix(color,vec3(.61f,.667f,.23f),young*(type==3?.36f:.21f));
                l*=1.f-.19f*young;
            }
            blade(p,p+l*dir,l*width,face,color,mat,draw(),type==0||mat==Shrub?3:2,arch);
        }
    }
    void cluster(vec3 a,vec3 c,float radius,int sections=8,int sprays=7,bool pendant=false) {
        vec3 w=unit(c-a);
        float dx=draw(-.18f,.18f),dy=draw(-.24f,.18f),dz=draw(-.23f,.23f);
        vec3 mid=mix(a,c,.47f)+radius*vec3(dx,dy,dz);
        float r=std::min(.108f,.034f*distance(a,c)+.013f);
        if(type)r*=.57f;
        auto stem=branch({{a,r},{mid,.72f*r},{c,r*.27f}},type?6:8,3);
        float phase=draw(0,tau);
        vec3 color=mix(vec3(.28f,.46f,.125f),vec3(.60f,.72f,.29f),draw(.12f,.75f));
        for(int j=0;j<sections;++j) {
            float angle=j*turn+phase, scale=draw(.58f,1.13f);
            vec3 d=heading(angle);
            vec3 spread=(d*scale+up*draw(-.34f,.51f))*.72f*radius;
            if(j==0)spread=radius*(.54f*up+.17f*d);
            vec3 start=stem[4+j%3].p;
            vec3 end=c+spread, elbow=mix(start,end,.56f)+radius*draw(-.12f,.18f)*up;
            tube({{start,.023f*radius},{elbow,.014f*radius},{end,.006f*radius}},5,vec3(.355f,.271f,.156f));
            for(int k=0;k<sprays;++k) {
                float u=.14f+.86f*(k+draw(.35f,.94f))/sprays;
                vec3 p=u<.5f?mix(start,elbow,u*2):mix(elbow,end,(u-.5f)*2);
                vec3 flare=heading(angle+k*turn+draw(-.67f,.67f))+d*.23f+.18f*w;
                float reach=radius*draw(.32f,.64f);
                vec3 tip=p+reach*unit(flare+up*draw(-.64f,1.1f));
                if(pendant)tip=p+draw(.41f,1.36f)*unit(.31f*flare-up);
                float sun=type==0?smoothstep(3.5f,7.21f,tip.y):smoothstep(1.8f,4.87f,tip.y);
                float light=std::clamp(.91f+.14f*sun+.18f*(tip.y-c.y)/radius,.66f,1.18f);
                float fresh=draw(.01f,.26f)+sun*.145f;
                vec3 tint=mix(color,vec3(.715f,.76f,.25f),fresh)*light;
                if(type==1)tint=mix(tint,vec3(.27f,.51f,.21f),.27f);
                spray(p,tip,pendant?23:type==0?18:17,draw(.87f,1.14f),tint,Crown,pendant);
            }
        }
    }
    // An old branch scar. Interpolate the already emitted bark triangles
    // rather than placing a flat disc on the curved side of the trunk.
    void scar(const Path& path,unsigned base,int sides,int row,vec3 facing,vec2 span,float height){
        auto sample=[&](int ring,int j){
            return mesh.vertices[base+ring*(sides+1)+j];
        };
        float best=-1e9f;
        int column=0;
        for(int j=0;j<sides;j++){
            float score=dot(unit(sample(row,j).p-path[row].p),facing);
            if(score>best){best=score;column=j;}
        }
        struct Ridge {float r,h,slope; vec3 c;};
        const Ridge layers[]={
            {.18f,.08f,-.2f,{.14f,.095f,.068f}},
            {.33f,.26f,-.8f,{.201f,.126f,.086f}},
            {.43f,.66f,-.97f,{.31f,.247f,.167f}},
            {.59f,1.f,-.03f,{.395f,.311f,.197f}},
            {.76f,.66f,.67f,{.369f,.287f,.19f}},
            {.94f,.22f,.46f,{.311f,.254f,.178f}},
            {1.17f,-.34f,.23f,{.31f,.246f,.17f}}
        };
        vec3 dir=unit(path[row+1].p-path[row-1].p);
        auto knot=[&](float angle,const Ridge& ridge){
            float x=std::cos(angle),y=std::sin(angle);
            float scale=ridge.r*(1+.13f*std::sin(3*angle)-.08f*std::cos(5*angle));
            float f=float(column)+scale*span.x*(x+.26f*y),g=float(row)+scale*span.y*y;
            int i=int(std::floor(g)),j=int(std::floor(f));
            float rx=f-j,ry=g-i;
            j=(j+sides)%sides;
            Vertex a=sample(i,j),b=sample(i+1,j+1);
            Vertex c=rx>=ry?sample(i,j+1):sample(i+1,j);
            float wa=1-std::max(rx,ry), wb=std::min(rx,ry), wc=std::abs(rx-ry);
            vec3 normal=unit(a.n*wa+b.n*wb+c.n*wc);
            vec3 p=a.p*wa+b.p*wb+c.p*wc;
            vec2 tex=a.uv*wa+b.uv*wb+c.uv*wc;
            float h=height*ridge.h*(1+.12f*std::sin(4*angle+ridge.r*2.1f));
            vec3 radial=dir*y+unit(cross(dir,normal))*x;
            vec3 tint=ridge.c*(1+.085f*std::cos(angle*7+ridge.r));
            return v(p+h*normal,normal+ridge.slope*radial,tint,OldWood,tex.x,tex.y,path[row].r);
        };
        unsigned center=knot(0,{0,.067f,0,{.124f,.08f,.063f}});
        constexpr int count=24;
        for(auto& ridge:layers) {
            unsigned start=unsigned(mesh.vertices.size());
            for(int j=0;j<count;j++)knot(tau*j/count,ridge);
            for(int j=0;j<count;j++){
                unsigned p=start+j,q=start+(j+1)%count;
                if(start==center+1)tri(center,p,q);
                else quad(p-count,q-count,q,p);
            }
        }
    }
    void ancient(){
        // Three interlaced load paths: upward, inclined western arm, and rear fork.
        Path trunk=branch({{{0,-.54f,0},.66f},{{.02f,.15f,.05f},.554f},{{.33f,1.15f,-.02f},.442f},
                {{.08f,1.91f,-.04f},.389f},{{-.59f,2.61f,.06f},.387f},{{-1.15f,3.25f,-.12f},.313f},
                {{-1.61f,4.31f,-.37f},.223f},{{-1.44f,5.12f,-.58f},.157f},
                {{-1.66f,5.75f,-.46f},.127f},{{-1.37f,6.5f,-.22f},.071f}},36,6);
        scar(trunk,0,36,17,{.58f,0,1},{1.52f,1.76f},.052f);
        scar(trunk,0,36,13,{-.60f,0,-1},{1.28f,1.69f},.045f);
        scar(trunk,0,36,9,{1.f,0,-.074f},{1.13f,1.18f},.038f);
        branch({{{-.5f,-.37f,.12f},.38f},{{-.17f,.72f,.37f},.25f},{{-.18f,1.04f,.47f},.207f},
                {{-.86f,1.61f,.61f},.15f},{{-1.28f,2.38f,.59f},.13f},{{-2.05f,3.27f,.24f},.075f}},19,5);
        unsigned armStart=unsigned(mesh.vertices.size());
        Path arm=branch({{{-.48f,2.54f,.003f},.335f},{{-1.52f,3.05f,.06f},.295f},{{-2.26f,3.37f,.14f},.226f},
                {{-3.2f,3.64f,.34f},.178f},{{-4.38f,3.40f,.52f},.146f},{{-5.30f,3.52f,.59f},.081f},
                {{-6.14f,3.21f,.58f},.034f},{{-6.46f,3.27f,.53f},.009f}},23,4);
        scar(arm,armStart,23,10,{.2f,0,1.f},{1.5f,.72f},.042f);
        // Cantilever the eastern arm behind the pavilion rather than
        // sending it through the curved roof, even when the crown bends.
        branch({{{-.52f,2.66f,.03f},.21f},{{-.76f,3.16f,-.69f},.178f},
                {{-.31f,4.26f,-1.5f},.131f},{{.38f,4.8f,-2.18f},.092f},{{1.49f,5.25f,-2.76f},.045f}},18,4);
        branch({{{-1.2f,3.15f,-.09f},.201f},{{-1.98f,3.63f,.67f},.167f},
                {{-2.49f,4.23f,1.38f},.115f},{{-3.29f,4.29f,2.21f},.073f}},13);
        branch({{{-1.52f,4.09f,-.32f},.124f},{{-2.4f,4.52f,-.92f},.102f},
                {{-2.92f,4.75f,-1.61f},.06f}},14);
        // The edges of two fused boles wind up into the first fork.
        branch({{{-.23f,-.22f,.18f},.264f},{{.06f,.59f,.39f},.18f},
                {{.38f,1.19f,.33f},.113f},{{.32f,1.65f,.22f},.091f},
                {{-.14f,2.22f,.17f},.066f},{{-.57f,2.68f,.13f},.042f}},14,5);
        branch({{{.31f,-.12f,-.22f},.271f},{{.48f,.57f,-.31f},.13f},
                {{.26f,1.24f,-.36f},.117f},{{-.17f,1.86f,-.29f},.096f},
                {{-.49f,2.52f,-.21f},.064f},{{-.67f,2.88f,-.18f},.013f}},11,5);
        for(int j=0;j<12;++j){
            float t=turn*j;
            vec3 d=heading(t),w=cross(d,up);
            float span=draw(.87f,1.53f),n=draw(-.28f,.28f);
            branch({{.21f*d+up*draw(.57f,1.08f),draw(.123f,.215f)},
                    {.55f*d+.5f*n*w+up*draw(.17f,.41f),draw(.15f,.28f)},
                    {.79f*span*d+n*w+.04f*up,.123f},
                    {span*d+.78f*n*w-up*.11f,.074f},
                    {1.28f*span*d+n*w-up*.56f,.026f}},12,4);
        }
        struct Mass {vec3 root, center;float size;};
        const Mass shape[]={
            {{-5.3f,3.52f,.59f},{-6.61f,2.97f,1.47f},1.12f},
            {{-4.38f,3.40f,.52f},{-5.24f,3.56f,2.40f},1.12f},
            {{-3.20f,3.64f,.34f},{-3.06f,3.92f,-.04f},1.06f},
            {{-5.3f,3.52f,.59f},{-5.83f,3.71f,.62f},1.14f},
            {{-4.38f,3.40f,.52f},{-6.27f,3.33f,-.56f},1.23f},
            {{-4.38f,3.40f,.52f},{-4.41f,3.79f,1.56f},1.14f},
            {{-3.2f,3.64f,.34f},{-4.33f,4.01f,-.51f},1.31f},
            {{-3.2f,3.64f,.34f},{-3.34f,3.32f,-1.41f},1.15f},
            {{-3.29f,4.29f,2.21f},{-3.97f,4.54f,2.8f},1.18f},
            {{-2.49f,4.23f,1.38f},{-2.31f,4.85f,2.0f},1.35f},
            {{-1.61f,4.31f,-.37f},{-1.38f,4.71f,.94f},1.02f},
            {{-2.92f,4.75f,-1.61f},{-4.0f,4.62f,-2.42f},1.46f},
            {{-2.92f,4.75f,-1.61f},{-2.36f,5.08f,-3.09f},1.17f},
            {{-1.44f,5.12f,-.58f},{-3.34f,5.47f,-.55f},1.35f},
            {{-1.44f,5.12f,-.58f},{-2.8f,5.68f,.76f},1.19f},
            {{-1.44f,5.12f,-.58f},{-1.52f,5.66f,1.26f},1.09f},
            {{-1.66f,5.75f,-.46f},{-2.67f,6.57f,-.77f},1.23f},
            {{-1.37f,6.5f,-.22f},{-1.85f,7.17f,.06f},1.01f},
            {{-1.37f,6.5f,-.22f},{-.89f,6.79f,.48f},1.11f},
            {{-1.37f,6.5f,-.22f},{-.41f,6.69f,-.75f},1.05f},
            {{-1.66f,5.75f,-.46f},{-1.15f,6.23f,-1.82f},1.3f},
            {{-.31f,4.26f,-1.50f},{-.46f,4.65f,-2.56f},1.32f},
            {{.38f,4.8f,-2.18f},{.84f,5.87f,-2.45f},1.14f},
            {{1.49f,5.25f,-2.76f},{1.88f,5.25f,-3.04f},1.12f},
            {{-1.44f,5.12f,-.58f},{.21f,5.61f,.44f},1.11f},
            {{-1.66f,5.75f,-.46f},{-.82f,6.32f,-.86f},1.24f},
            {{.38f,4.8f,-2.18f},{1.52f,6.08f,-1.84f},1.15f},
            {{-1.37f,6.5f,-.22f},{.96f,6.45f,-.63f},1.12f},
        };
        for(auto& q:shape)cluster(q.root,q.center,q.size);
        cluster({-1.37f,6.5f,-.22f},{-1.28f,7.48f,-.28f},.92f,7,6);
        cluster({.38f,4.8f,-2.18f},{1.96f,5.23f,-3.26f},1.12f,7,6);
        cluster({-3.2f,3.64f,.34f},{-3.71f,3.31f,.84f},1.f,7,6);
        cluster({-4.38f,3.4f,.52f},{-4.88f,3.11f,.08f},.91f,7,6);
        cluster({.38f,4.8f,-2.18f},{.71f,4.58f,-2.65f},.82f,5,5);
        cluster({-1.66f,5.75f,-.46f},{-1.78f,5.47f,.03f},.92f,5,5);
        cluster({-3.2f,3.64f,.34f},{-3.83f,2.72f,.84f},.72f,4,4);
    }
    void sapling(bool willow) {
        // Offset several lateral leaders along the trunk. The second canopy
        // leans into the light, while the first trails long, weeping shoots.
        vec3 fork=willow?vec3(-.25f,1.27f,-.17f):vec3(.24f,.68f,.10f);
        vec3 leader=willow?vec3(.27f,2.54f,.04f):vec3(.46f,1.96f,-.12f);
        Path trunk=branch({{{0,-.32f,0},.214f},{{0,.26f,0},.156f},{fork,.128f},
                {mix(fork,leader,.58f)+.1f*up,.098f},{leader,.078f},
                {leader+.84f*up-.14f*heading(.6f),.037f}},12,5);
        for(int i=0;i<6;i++){
            vec3 d=heading(i*turn);
            branch({{up*.35f,.068f},{.24f*d+.07f*up,.049f},{.51f*d-.23f*up,.016f}},7,2);
        }
        for(int i=0;i<7;++i) {
            float angle=turn*i+draw(-.18f,.16f);
            vec3 d=heading(angle),w=cross(d,up);
            vec3 p=trunk[8+i*2].p;
            float span=draw(1.13f,1.92f)*(1-.65f*smoothstep(3.f,6.f,float(i)));
            vec3 q=leader+up*(.14f+i*.231f)+span*d;
            if(!willow)q+=vec3(-.32f,i%2?-.58f:-.14f,-.12f);
            vec3 e=mix(p,q,.47f)+w*draw(-.34f,.24f);
            e.y-=draw(.09f,.26f);
            vec3 f=mix(e,q,.61f)+.123f*w+.064f*up;
            Path arm=branch({{p,.079f-i*.006f},{e,.043f},{f,.026f},{q,.015f}},8,3);
            // Each branch carries distinct sun and shade sprays; willow
            // curtains hang from the exposed outermost forks only.
            vec3 a=arm[5].p;
            cluster(a,q+.35f*up,.97f,6,4);
            cluster(e,f-.45f*w+.285f*up,.89f,5,4);
            if(willow&&i<6)cluster(f,q+.34f*d-.04f*up,.81f,4,4,true);
            else cluster(f,q+.47f*w-d*.15f,.74f,5,4);
        }
        cluster(trunk[23].p,trunk.back().p+.51f*up,.88f,6,4);
    }
    void bush(bool high) {
        // Low arching masses, with shorter shoots descending to the ground.
        for(int i=0;i<8;i++){
            vec3 d=heading(i*turn), w=cross(d,up);
            float h=high?draw(.58f,1.01f):draw(.32f,.66f);
            vec3 base=.075f*d-.15f*up, p=h*.53f*up+.19f*d;
            vec3 tip=h*up+draw(.15f,.42f)*d;
            tube({{base,.016f},{p,.012f},{tip,.004f}},4,vec3(.34f,.28f,.16f));
            for(int j=0;j<4;j++) {
                float t=.26f+.74f*j/3;
                vec3 a=t<.5f?mix(base,p,t*2):mix(p,tip,t*2-1);
                float span=draw(.26f,.52f)*(1-.68f*t);
                float bias=draw(-.21f,.21f);
                vec3 b=a+span*d+bias*w+draw(.08f,.32f)*up;
                vec3 c=high?vec3(.305f,.455f,.171f):vec3(.239f,.383f,.176f);
                float size=high?.90f:.96f;
                spray(a,b,9,size,c*draw(.83f,1.19f)*(.87f+.21f*t),Shrub);
            }
        }
    }
    void azalea(){
        // Low fans, a higher off-centre shoulder, then two upright leaders.
        // Each shoot ends in an emerging, lighter green rosette.
        for(int i=0;i<13;i++){
            float a=turn*i+draw(-.15f,.15f);
            vec3 d=heading(a), s=cross(d,up);
            float tier=i<7?0.f:i<11?.5f:1.f;
            float radius=draw(.45f,.56f)*(1-.72f*tier);
            float height=draw(.19f,.34f)+.48f*tier+.083f*d.z;
            vec3 base=.067f*d-.12f*up;
            vec3 joint=.45f*radius*d+.64f*height*up+.07f*s;
            vec3 end=radius*d+up*height+vec3(-.123f,0,.064f)*tier;
            tube({{base,.022f},{joint,.015f},{end,.008f}},5,vec3(.33f,.259f,.129f));
            for(int j=0;j<(i<7?5:4);j++) {
                vec3 p=mix(joint,end,j==4?.32f:.34f+.22f*j);
                vec3 fan=heading(a+j*turn);
                float reach=draw(.11f,.197f);
                float rise=draw(.138f,.22f);
                vec3 tip=p+reach*fan+rise*up;
                if(j==4)tip=p+.124f*d-.194f*s+.019f*up;
                vec3 mid=mix(p,tip,.47f)+.042f*d;
                tube({{p,.008f},{mid,.005f},{tip,.002f}},3,vec3(.316f,.28f,.114f));
                float fresh=draw(.17f,.82f);
                vec3 mature=mix(vec3(.096f,.267f,.154f),vec3(.20f,.397f,.133f),fresh);
                for(int k=0;k<14;k++) {
                    float t=.11f+.89f*std::sqrt((k+.5f)/14.f);
                    float theta=k*turn+a;
                    vec3 q=t<.47f?mix(p,mid,t/.47f):mix(mid,tip,(t-.47f)/.53f);
                    vec3 radial=heading(theta+draw(-.25f,.25f));
                    float lift=-.74f+1.58f*t+draw(-.38f,.21f);
                    vec3 dir=unit(radial+.27f*fan+up*lift);
                    float size=draw(.132f,.189f)*(1-.30f*smoothstep(.76f,1.f,t));
                    float pale=smoothstep(.72f,1.f,t)*fresh;
                    vec3 color=mix(mature,vec3(.59f,.723f,.193f),pale);
                    color*=draw(.88f,1.10f)*(.72f+.28f*t+.078f*tier);
                    float width=size*draw(.216f,.275f),arc=draw(.078f,.187f);
                    blade(q,q+size*dir,width,up+radial*.29f,color,Shrub,draw(),3,arc);
                }
            }
        }
    }
    void understory() {
        for(int i=0;i<8;++i) {
            vec3 d=heading(turn*i), s=cross(d,up);
            vec3 base=.019f*d-.075f*up;
            float r=draw(.26f,.53f),h=draw(.25f,.58f);
            float slack=draw(.08f,.22f);
            vec3 knee=.12f*r*d+up*(h*.76f),m=.47f*r*d+up*h;
            vec3 tip=r*d+up*(h-slack);
            Path rachis;
            auto curve=[&](float t) {
                float u=1-t;
                return u*u*u*base+3.f*u*u*t*knee+3.f*u*t*t*m+t*t*t*tip;
            };
            float id=draw();
            for(int j=0;j<=12;++j) {
                float u=j/12.f;
                rachis.push_back({curve(u),mix(.005f,.001f,u)});
            }
            tube(rachis,3,vec3(.29f,.45f,.12f),Frond,id);
            for(int j=0;j<18;j++) {
                float t=j/18.f;
                vec3 a=rachis[3+j/2].p;
                vec3 b=a+d*.074f+s*(j%2?-1.f:1.f)*mix(.132f,.031f,t);
                b.y+=draw(.016f,.061f)-.048f*t;
                blade(a,b,mix(.017f,.009f,t),up,vec3(.35f,.552f,.17f)*draw(.77f,1.14f),Frond,id,2);
            }
            vec3 l=.25f*heading(turn*i+.86f)+draw(.17f,.43f)*up;
            float brightness=draw(.78f,1.12f);
            blade(base,l,.068f,up,vec3(.251f,.473f,.174f)*brightness,Frond,draw(),6,.17f);
        }
    }
    void waterLeaves(){
        // The mouth of a pad remains a real gap. Concentric rings roll up
        // toward the rim; UV stores radius and azimuth for the radial veins.
        constexpr int sides=42, rings=3;
        for(int i=0;i<4;i++){
            float t=i*turn+.31f;
            float r=draw(.12f,.206f),token=draw();
            vec3 p=heading(t)*(.126f+i*.086f)+up*draw(.0015f,.0035f);
            vec3 c=mix(vec3(.104f,.292f,.174f),vec3(.372f,.509f,.195f),draw());
            float gap=draw(.107f,.36f),lip=draw(.061f,.15f);
            // Duplicate the pole UV for each sector. A shared angle here
            // would bend the radial veins into rings near the centre.
            // The distant pad keeps every vertex of the wavy outline and
            // both lips. Three neighbouring rim segments share one inner
            // interval. Preserve the separate UV on each centre sector.
            const int stride=distant?3:1;
            const int sectors=sides/stride;
            unsigned center=unsigned(mesh.vertices.size());
            for(int j=0;j<sectors;j++)
                v(p,up,c*.87f,Pad,0,(j+.5f)/sectors,token);
            const int firstRing=distant?2:1;
            for(int ring=firstRing;ring<=rings;++ring) {
                float u=float(ring)/rings;
                const int step=ring==firstRing?stride:1;
                for(int j=0;j<=sides;j+=step) {
                    float f=float(j)/sides,a=t+f*(tau-gap);
                    vec3 d=heading(a);
                    float wave=.042f*std::sin(3*a)+.031f*std::sin(5*a)+.012f*std::sin(11*a);
                    float rib=.017f*std::cos(14*tau*f);
                    // The flat centre rides the surface. Curl builds near the
                    // rolled edge, with a little more height along each rib.
                    float rim=lip+.44f*wave+rib;
                    float slope=.126f*std::cos(3*a)+.155f*std::cos(5*a)+.132f*std::cos(11*a);
                    vec3 q=p+d*(r*u*(1+wave)) + up*r*rim*u*u*u;
                    vec3 norm=up-u*u*(3*rim*d+.44f*slope*cross(d,up));
                    auto idx=v(q,norm,c*(1.06f-.15f*u+rib),Pad,u,f,token);
                    if(!j)continue;
                    if(ring==firstRing)tri(center+j/step-1,idx,idx-1);
                    else if(distant) {
                        unsigned inner=center+sectors+(j-1)/3;
                        if(j%3==1)tri(inner,idx,idx-1);
                        if(j%3==2)quad(inner,inner+1,idx,idx-1);
                        if(j%3==0)tri(inner+1,idx,idx-1);
                    }
                    else quad(idx-sides-2,idx-sides-1,idx,idx-1);
                }
            }
        }
    }
    void petal(vec3 p,vec3 d,float reach,float height,float radius,float blush) {
        vec3 s=cross(d,up);
        float twist=draw(-.24f,.24f),lip=draw(.004f,.010f);
        float turnAtTip=draw(-.013f,.012f);
        auto frame=[&](float u,float x) {
            float mass=std::max(0.f,4*u*(1-u));
            float shape=std::pow(mass,.66f);
            float r=reach*(.93f*u+.07f*u*u);
            float y=height*(.35f*u+.65f*u*u)-.015f*mass;
            float half=radius*shape*(.79f+.41f*u);
            float crease=lip*(.18f+x*x)*shape+twist*x*half*(2*u-1);
            float roll=.0016f*mass*std::sin(5*x+8*u+twist*14);
            float lean=turnAtTip*u*u+.002f*mass;
            return p+d*(r-.58f*crease)+up*(y+crease+roll)+s*(x*half+lean);
        };
        auto add=[&](float u,float x) {
            vec3 q=frame(u,x);
            vec3 tangent=frame(std::min(u+.002f,1.f),x)-frame(std::max(0.f,u-.002f),x);
            vec3 side=frame(u,x+.004f)-frame(u,x-.004f);
            vec3 n=unit(cross(unit(side,s),tangent));
            float rim=.129f*std::abs(x)*smoothstep(.27f,.83f,u);
            float pigment=.635f*smoothstep(.44f,1.f,u)+rim+blush;
            vec3 c=mix(vec3(.96f,.925f,.837f),vec3(.929f,.281f,.484f),pigment);
            c=mix(vec3(.81f,.61f,.25f),c,smoothstep(0.f,.32f,u));
            return v(q,n,c,Lotus,u,(x+1)*.5f,.72f);
        };
        const int rows=distant?6:10,spans=distant?4:6;
        unsigned base=add(0,0);
        for(int j=1;j<rows;++j) {
            float u=.5f-.5f*std::cos((tau*.5f)*j/rows);
            for(int i=0;i<=spans;++i) {
                unsigned q=add(u,2.f*i/spans-1.f);
                if(i==0)continue;
                if(j==1)tri(base,q-1,q);
                else quad(q-spans-2,q-spans-1,q,q-1);
            }
        }
        unsigned tip=add(1,0);
        for(unsigned i=tip-spans-1;i<tip-1;i++)tri(i,i+1,tip);
    }
    void lotus(){
        vec3 cap(.038f,.275f,.02f);
        tube({{{0,-.34f,0},.008f},{{.012f,0,.007f},.007f},{cap,.006f}},10,vec3(.326f,.482f,.155f),Lotus,.12f);
        auto first=mesh.vertices.size();
        // Three overlapping whorls with increasingly upright inner petals.
        for(int layer=0;layer<3;++layer) {
            int count=8-layer;
            for(int i=0;i<count;i++){
                float angle=tau*i/count+turn*layer+draw(-.115f,.115f);
                vec3 d=heading(angle);
                float reach=draw(.112f,.128f)-.029f*layer;
                float height=draw(.037f,.057f)+.018f*layer;
                float width=draw(.036f,.044f)-.006f*layer;
                petal(cap+.002f*up*float(layer),d,reach,height,width,draw(-.091f,.10f));
            }
        }
        tube({{cap-.008f*up,.009f},{cap+.017f*up,.014f},
              {cap+.036f*up,.022f},{cap+.041f*up,.020f}},18,vec3(.91f,.681f,.109f),Lotus,.12f);
        for(int j=0;j<24;j++){
            vec3 d=heading(turn*j);
            vec3 tip=cap+up*draw(.037f,.052f)+.027f*d;
            vec3 elbow=cap+.019f*d+.021f*up;
            tube({{cap+.008f*d,.001f},{elbow,.00077f},{tip,.00083f},
                  {tip+.002f*up,.0017f},{tip+.005f*up,.0011f}},4,vec3(.92f,.571f,.104f),Lotus,.12f);
        }
        for(int j=0;j<7;++j) {
            vec3 p=cap+.039f*up;
            if(j)p+=.0129f*heading(tau*j/6.f);
            tube({{p,.0031f},{p+.00235f*up,.0027f},{p+.0034f*up,.0016f}},7,
                 vec3(.514f,.415f,.129f),Lotus,.12f);
        }
        // Incline the flower head along the stem. Instance yaw turns this
        // lean with the model, keeping the entire head attached at the cap.
        vec3 y=unit({.095f,1,.063f}),x=unit(cross(y,vec3(0,0,1)));
        mat3 frame(x,y,cross(x,y));
        for(auto i=first;i<mesh.vertices.size();++i){
            auto& a=mesh.vertices[i];
            a.p=cap+frame*(a.p-cap);a.n=frame*a.n;
        }
    }
    void reeds(){
        for(int i=0;i<5;++i) {
            vec3 d=heading(turn*i),a=draw(.03f,.23f)*d-up*.24f;
            vec3 c=mix(vec3(.30f,.45f,.117f),vec3(.61f,.63f,.19f),draw());
            float extent=draw(.73f,1.28f);
            vec3 top=a+extent*up+.092f*d;
            vec3 axis=unit(top-a);
            tube({{a,.006f},{top,.0036f}},4,c,Reed,.6f);
            tube({{top,.005f},{top+.017f*axis,.013f},{top+.149f*axis,.012f},
                  {top+.167f*axis,.007f},{top+.214f*axis,.001f}},7,vec3(.52f,.335f,.146f),Reed,.6f);
            for(int j=0;j<6;j++) {
                vec3 radial=heading(i*.46f+j*turn);
                float h=extent*draw(.54f,.96f);
                float r=draw(.07f,.39f);
                vec3 q=a+up*h+radial*r;
                float width=draw(.009f,.022f),arc=draw(.061f,.17f);
                blade(a,q,width,up-radial,c,Reed,draw(),6,arc);
            }
        }
    }
    void daisy(vec3 p,vec3 n,float radius,float phase) {
        vec3 side=transverse(n),crosswise=cross(n,side);
        auto around=[&](float a){return std::cos(a)*side+std::sin(a)*crosswise;};
        int count=7+int(draw(0,3));
        float begin=draw(0,tau),dish=draw(.04f,.29f);
        for(int i=0;i<count;i++){
            vec3 d=around(begin+tau*i/count+draw(-.054f,.054f)),w=cross(n,d);
            float width=draw(.221f,.291f)*(8.f/count);
            float reach=draw(.87f,1.07f),cup=dish+draw(-.22f,.13f);
            vec3 c=vec3(1.f,.969f,.857f)*draw(.916f,1.025f);
            auto add=[&](float u,float x) {
                float y=.013f+.14f*std::sin(.87f*tau*u)+cup*u*u+.081f*x*x;
                float slope=.122f*tau*std::cos(.87f*tau*u)+2*cup*u;
                vec3 pos=p+radius*((.11f+reach*u*.89f)*d+width*x*w+n*y);
                return v(pos,n-.83f*slope*d-.38f*x*w,c*(.88f+.14f*u),Wildflower,
                         u,.5f+.5f*x,phase);
            };
            unsigned root=add(0,0);
            if(distant) {
                // Preserve the root, tip and projected area of each petal.
                unsigned l=add(.67f,-1.255f),r=add(.67f,1.18f),tip=add(1,0);
                quad(root,l,tip,r);
                continue;
            }
            unsigned one=add(.44f,-.77f);
            add(.44f,.73f);add(.83f,-1);add(.83f,.88f);
            add(.972f,-.60f);add(.974f,.53f);
            unsigned tip=add(1,0);
            tri(root,one,one+1);
            quad(one,one+2,one+3,one+1);
            quad(one+2,one+4,one+5,one+3);
            tri(one+4,tip,one+5);
        }
        // Gold disc florets share a small domed receptacle above the stalk.
        const int disk=distant?6:9;
        auto centre=v(p+.22f*radius*n,n,{1,.807f,.18f},Wildflower,.5f,.5f,phase);
        for(int j=0;j<disk;j++){
            vec3 d=around(tau*j/disk);
            v(p+radius*(.214f*d+.087f*n),n+.95f*d,{.944f,.572f,.064f},Wildflower,.45f,.5f,phase);
        }
        auto base=v(p-.089f*radius*n,-n,{.56f,.403f,.074f},Wildflower,0,.5f,phase);
        for(int j=0;j<disk;j++) {
            unsigned a=centre+1+j,b=centre+1+(j+1)%disk;
            tri(centre,a,b);tri(base,b,a);
        }
    }
    void wildflowers(){
        // Keep one phase per branching plant so that a seasonal cutoff
        // removes the stalk and both its main and secondary blooms together.
        for(int j=0;j<8;j++){
            vec3 d=heading(j*turn),s=cross(d,up);
            float phase=.062f+.106f*j;
            float h=draw(.44f,.66f)+(j==0?.048f:0.f);
            float width=j?draw(.18f,.34f):.062f;
            vec3 a=.059f*d-.089f*up,b=d*(width*.5f)+up*(h*.37f);
            vec3 q=width*d+up*h+s*draw(-.067f,.076f);
            vec3 k=mix(b,q,.51f)+s*.034f;
            vec3 green=mix(vec3(.213f,.367f,.139f),vec3(.42f,.536f,.113f),draw());
            tube({{a,.006f},{b,.0043f},{k,.0034f},{q,.0023f}},4,green,Frond,phase);
            for(int i=0;i<4;i++){
                vec3 p=i==0?mix(a,b,.54f):i==1?b:i==2?mix(b,k,.4f):k;
                vec3 r=heading(i*turn+.72f*j);
                float span=draw(.164f,.217f)-.029f*i;
                float rise=draw(.031f,.106f);
                blade(p,p+span*r+rise*up,span*.23f,up+.32f*r,green,Frond,phase,3,.17f);
            }
            vec3 facing=unit(up+d*draw(.21f,1.08f));
            daisy(q,facing,draw(.043f,.069f),phase);
            if(j%2==0){
                vec3 tip=k+.11f*s+up*draw(.057f,.172f);
                vec3 bend=mix(b,tip,.53f)+.023f*d;
                tube({{b,.0037f},{bend,.0027f},{tip,.0019f}},4,green,Frond,phase);
                daisy(tip,unit(up+.47f*s-.31f*d),draw(.032f,.053f),phase);
            }
        }
    }
    // Summer shoots use the existing pedicel and its local frame. Each blade
    // meets the pedicel at a single pole. The poles and phases survive LOD.
    void flush(unsigned lod) {
        struct Blade {float azimuth, rise, roll, length, width, phase; vec3 pigment;};
        const Blade leaves[]={
            {.13f,.37f,-.27f,.167f,.0217f,.12f,{.265f,.486f,.149f}},
            {2.51f,.68f,.40f,.148f,.0201f,.46f,{.353f,.526f,.121f}},
            {4.43f,.98f,-.13f,.123f,.0179f,.84f,{.456f,.588f,.163f}}
        };
        // Match the peach leaf parameter grids. Preserve projected area on
        // the distant two-triangle blades by widening their central section.
        unsigned rows=lod==0?22:lod==1?5:2, spans=lod==0?6:lod==1?2:1;
        for(auto b:leaves) {
            vec3 radial=heading(b.azimuth);
            vec3 d=std::cos(b.rise)*radial+std::sin(b.rise)*up;
            vec3 across=cross(radial,up);
            vec3 face=std::cos(b.roll)*cross(across,d)+std::sin(b.roll)*across;
            vec3 side=cross(d,face);
            auto point=[&](float u,float x) {
                float mass=4*u*(1-u);
                float half=b.width*std::pow(mass,.84f)*(1+.29f*(.5f-u));
                float edge=lod?0.f:.00056f*smoothstep(.05f,.28f,mass)*
                    std::cos(11*tau*u)*std::pow(std::abs(x),6.f);
                float width=(lod==2?1.26f:1.f)*half+edge;
                float sweep=.23f*b.width*mass*(2*b.phase-1);
                float bend=b.length*(.118f*mass-.114f*u*u);
                float fold=half*(.22f*std::abs(x)+.114f*x*(2*u-1));
                return b.length*u*d+(sweep+x*width)*side+(bend+fold)*face;
            };
            auto vertex=[&](float u,float x) {
                vec3 tangent=point(std::min(1.f,u+.001f),x)-point(std::max(0.f,u-.001f),x);
                vec3 w=unit(point(u,x+.001f)-point(u,x-.001f),side);
                float ridge=std::exp(-x*x*140.f)*(1-u);
                vec3 c=mix(vec3(.427f,.519f,.153f),b.pigment,smoothstep(0.f,.62f,u));
                c*=.96f+.13f*ridge-.083f*x*x+.062f*u;
                return v(point(u,x),cross(w,tangent),c,Leaf,u,.5f+.5f*x,b.phase);
            };
            unsigned base=vertex(0,0),last=base;
            for(unsigned i=1;i<rows;++i) {
                for(unsigned j=0;j<=spans;++j) {
                    last=vertex(float(i)/rows,2.f*j/spans-1.f);
                    if(j==0)continue;
                    if(i==1)tri(base,last-1,last);
                    else quad(last-spans-2,last-spans-1,last,last-1);
                }
            }
            unsigned tip=vertex(1,0);
            for(unsigned j=last-spans;j<last;++j)tri(j,tip,j+1);
        }
    }
};
}
Mesh makeFlush(unsigned lod) {
    if(lod>2)throw std::out_of_range("Unknown peach flush LOD");
    Orchard o;
    o.flush(lod);
    return std::move(o.mesh);
}
Mesh makeArbor(int type){return makeArbor(type,false);}
Mesh makeArbor(int type,bool distant){
    if(type<0||type>10)throw std::invalid_argument("Unknown arbor model");
    Orchard o;
    o.type=type; o.distant=distant; o.seed+=137u*unsigned(type);
    // Large crowns grow once and are then instanced, regardless of season.
    if(type<=2) {
        o.mesh.vertices.reserve(type==0?304000:64000);
        o.mesh.indices.reserve(type==0?742000:150000);
    }
    if(type==0)o.ancient();
    else if(type==1||type==2)o.sapling(type==1);
    else if(type==3||type==4)o.bush(type==3);
    else if(type==5)o.understory();
    else if(type==6)o.waterLeaves();
    else if(type==7)o.lotus();
    else if(type==8)o.reeds();
    else if(type==9)o.azalea();
    else o.wildflowers();
    return std::move(o.mesh);
}
}
