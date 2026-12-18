#include "West.hpp"
#include <iostream>
#include <array>
#include <cmath>
using namespace glm;
using namespace wl;
// Fit seven independent inscribed sections to the body, transformed
// according to the GPU tail wave and actual published swim depth. This
// checks solid flanks, not the free edges of the pectoral or caudal fins.
int main(int argc,char** argv){
 auto w=wl::create(argc>1?std::filesystem::u8path(argv[1]):"final/assets");
 // Independent of the simulation's obstacle cache. Enclose every rendered
 // vertex, including the maximum lateral sweep at the free tip of the tail.
 float radius=0,margin=100;
 for(const auto& lod:w->model.groups[w->fishGroup].levels)
   for(const auto& vertex:lod.mesh.vertices){
     float x=vertex.p.x,tail=clamp(.35f-x,0.f,1.f);
     radius=max(radius,length(vec2(x,abs(vertex.p.z)+tail*tail*.242f)));
   }
 std::vector<Deck> nearby;
 for(const Deck& d:w->model.decks)
   if(distance(d.center,w->shoal)<length(d.halfSize)+5.6f)nearby.push_back(d);
 if(nearby.empty()||radius<.54f)return 4;
 Controls c;
 float worst=0,turn=0,dry=0;int total=0,over=0,deep=0; unsigned marks=0;
 constexpr int N=7;
 constexpr float f[N][2]={{.414,.070},{.31,.103},{.197,.111},{.065,.103},{-.05,.088},{-.159,.068},{-.249,.047}};
 std::array<vec2,52> last{};
 for(unsigned q=0;q<=10800;++q){
   float t=q/60.f;
   if(q<=3600){
     if(q%701==136)w->water(w->shoal);
     if(q>0)w->stepFish(1.f/60,t);
     w->animate(t);
   }else{
     // Two more minutes of off-axis taps, four weathers and three hours,
     // also while walking, changing views or aboard the tour boat.
     unsigned leg=(q-3601)/600;
     if((q-3601)%600==0){
       const char* views[]={"huagang-walk","huagang-fish","retake-T06","boat"};
       w->setView(views[leg%4],c,leg%4==0);
       w->weather.set(int(leg%4),int(leg/4));
     }
     if(q%120==60)w->water(w->shoal+1.5f*vec2(cos(t*.47f),sin(t*.233f)));
     c.forward=q%600<46;
     w->control(c,1.f/60,1./60);
     w->update(c,1.f/60,t,vec4(0,1,0,0));
   }
   marks=max(marks,unsigned(w->finMarks.size()));
   for(auto m:w->finMarks)
       if(m.z<0||m.z>2.4f||m.w<=0||m.w>1||ground(vec2(m))>-.12f)return 2;
   auto& a=w->fish;auto& v=w->model.groups[w->fishGroup].instances;
   vec3 sp[52][N];
   for(unsigned i=0;i<a.size();i++){
     auto& p=a[i];vec2 heading=normalize(p.v);
     if(!std::isfinite(p.p.x+p.p.y+p.length+p.depth+heading.x+heading.y)||ground(p.p)>-.47f)return 3;
     for(const auto& deck:nearby){
       vec2 r=p.p-deck.center;
       vec2 face=abs(vec2(dot(r,deck.u),dot(r,vec2(-deck.u.y,deck.u.x))))-deck.halfSize;
       margin=min(margin,length(max(face,vec2(0)))-radius*p.length);
       if(margin<0){
         std::cerr<<"Koi "<<i<<" intersects quay envelope at "<<t<<" s, margin "<<margin<<" m\n";
         return 5;
       }
     }
     if(q>0)turn=max(turn,length(last[i]-heading));
     last[i]=heading;
     vec2 side(-heading.y,heading.x);
     for(int k=0;k<N;k++){
       float x=f[k][0],tail=max(.35f-x,0.f),phase=t*(5.3f+4.2f*p.phase*.16f)+p.phase*3.012f+3.8f*x;
       vec2 c=p.p+(heading*x+side*(tail*tail*(.149f+.093f*min(1.f,length(p.v)))*sinf(phase)))*p.length;
       sp[i][k]=vec3(c,v[i].posScale.y+.016f*tail*cosf(phase)*p.length);
       dry=max(dry,sp[i][k].z+f[k][1]*p.length);
     }
     for(unsigned j=0;j<i;j++){
        ++total;if(distance(a[i].p,a[j].p)>.72f)continue;
        float depth=0;
        for(int k=0;k<N;k++)for(int b=0;b<N;b++)
           depth=max(depth,f[k][1]*p.length+f[b][1]*a[j].length-distance(sp[i][k],sp[j][b]));
        if(depth>0)++over;
        if(depth>.012f)++deep;
        worst=max(worst,depth);
     }
   }
   if(q==0||q==600||q==3600||q==10800)std::cout<<q<<" pairs "<<total<<" overlaps "<<over<<" deep "<<deep<<" max "<<worst<<" turn "<<turn<<" dry "<<dry<<std::endl;
 }
 std::cout<<"max_active_fin_marks "<<marks<<std::endl;
 std::cout<<"minimum_quay_clearance_m "<<margin<<std::endl;
 // The same contacts may be resolved in different orders across libm
 // implementations. Set physically meaningful tolerances in metres.
 return deep==0&&turn<.13f&&dry<.001f&&marks>0&&marks<=10 ? 0 : 1;
}
