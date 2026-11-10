#include "FlowerAnimation.h"
#include "FlowerPlacement.h"
#include "FlowerGeometry.h"
#include "FlowerBend.generated.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void run(FlowerAnimation& a,double seconds,int fps){for(int i=0;i<int(seconds*fps);++i)a.advance(1.0/fps);}
int main(){try{
 FlowerAnimation a,b;using S=FlowerAnimation::State;
 check(a.state()==S::Idle,"Idle");a.advance(1);check(a.time()==0,"no autostart");
 unsigned order[]{5,11,2,14,7,1,12,9,4,15,6,13,3,10,8};
 for(unsigned r=0;r<15;++r){auto s=a.schedules()[order[r]-1];check(s.id==order[r]&&std::abs(s.startDelay-r*.42)<1e-12,"schedule order");check(s.bloomDuration>=2&&s.bloomDuration<=2.4,"duration");for(double o:s.petalOffsets)check(o>=0&&o<=.2,"offset");}
 check(a.duration()>7&&a.duration()<10,"total duration");check(a.start()&&!a.start(),"start once");
 for(double dt:{-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})a.advance(dt);
 check(a.time()==0,"invalid time");a.advance(100);check(a.time()==.1,"clamp");
 a.togglePause();double t=a.time();a.advance(.1);check(a.time()==t&&a.state()==S::Paused&&!a.start(),"pause/repeated B");
 a.togglePause();a.advance(.1);check(a.time()>t,"resume");t=a.time();a.advance(.1,false);check(a.time()==t,"inactive focus/minimize/preview gate");
 a.restart();check(a.state()==S::Idle&&a.time()==0,"reset");a.start();b.start();
 std::array<std::array<float,5>,15> previous{};
 std::array<std::array<float,5>,15> previousAngles{};for(auto& row:previousAngles)row.fill(2);bool coexist=false,independent=false;
 for(int frame=0;frame<1200;++frame){
  a.advance(1./120);b.advance(1./120);unsigned waiting=0,opening=0,done=0;
  for(unsigned id=1;id<=15;++id){auto fp=a.flowerProgress(id);check(fp>=0&&fp<=1,"flower range");waiting+=!a.flowerVisible(id);opening+=fp>0&&fp<1;done+=fp==1;
   check(a.budMask()[id-1]!=a.flowerVisible(id),"exclusive masks");
   for(unsigned j=0;j<5;++j){auto p=a.petalProgress(id,j);check(p>=previous[id-1][j]&&p<=1,"monotonic/range");check(p==b.petalProgress(id,j),"determinism");previous[id-1][j]=p;
    independent|=p!=a.petalProgress(id,(j+1)%5);
    PetalPose pose;pose.pivot={.01,.008,.013};pose.openAngle=.08;
    float angle=a.angle(id,j,pose.openAngle);check(angle>=pose.openAngle&&angle<=1.35,"angle bounds");
    check(angle<=previousAngles[id-1][j]+1e-6,"angle monotonic");previousAngles[id-1][j]=angle;
    auto m=petalTransform(pose,angle);check(glm::distance(glm::vec3(m*glm::vec4(0,0,0,1)),pose.pivot)<1e-6,"pivot");check(std::isfinite(glm::determinant(m))&&glm::determinant(m)>0,"valid matrix");
   }
  }coexist|=waiting&&opening&&done;
  check((a.state()==S::Finished)==(done==15),"finish exactly after last flower");
 }
 check(coexist&&independent,"staggering");check(a.state()==S::Finished,"last finish");t=a.time();a.advance(.1);check(a.time()==t,"stable finish");
 for(unsigned id=1;id<=15;++id)for(unsigned j=0;j<5;++j)check(a.petalProgress(id,j)==1&&a.angle(id,j,.08f)==.08f,"exact mature pose");
 check(a.start()&&a.time()==0,"finished B replay");b.restart();b.start();run(a,4,60);run(b,4,144);
 for(unsigned id=1;id<=15;++id)for(unsigned j=0;j<5;++j)check(std::abs(a.petalProgress(id,j)-b.petalProgress(id,j))<1e-6,"frame independence");
 t=a.time();for(int i=0;i<120;++i)a.advance(1./60,false);check(a.time()==t,"preview freeze");a.advance(.01);check(a.time()>t,"preview exit");
 auto mesh=generateFlowerGeometry().petal;
 for(float p:{0.f,.2f,.5f,.8f,1.f}){float c=FlowerAnimation::curvature(p);check(bendPosition(glm::vec3(0),c)==glm::vec3(0),"bend pivot");
  for(auto v:mesh.vertices){auto n=bendNormal(v.position,v.normal,c);auto q=bendPosition(v.position,c);check(std::isfinite(glm::length(n))&&glm::length(n)>0&&std::isfinite(glm::length(q)),"finite bend");if(p==1)check(q==v.position&&n==v.normal,"mature geometry");
   auto tangent=glm::normalize(glm::cross(v.normal,std::abs(v.normal.x)<.9f?glm::vec3(1,0,0):glm::vec3(0,1,0)));
   auto jt=tangent;jt.x*=1-5*c;jt.y+=2*c*v.position.z*tangent.z;check(std::abs(glm::dot(n,jt))<1e-5,"inverse transpose normal");
  }
 }
 std::cout<<"BloomCheck PASS: state/control, schedule, stagger, determinism, frame rates, masks, pivots, exact mature endpoint, shader deformation and normals\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
