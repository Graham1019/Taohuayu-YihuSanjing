#include "AmbientEffects.h"
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <limits>
void check(bool b){if(!b)throw std::runtime_error("Ambient invariant");}
int main(){try{for(int i=0;i<1000;++i){float a=windAngle(i*.01,{1,2,3});check(a==windAngle(i*.01,{1,2,3})&&std::abs(a)<=.02401f);}
HeightField terrain;FallingPetalSystem a,b;std::vector<PetalSource> sources{{2,5,{0,5,0},1}};
for(int i=0;i<3000;++i){a.advance(.01,i*.01,terrain,sources);b.advance(.01,i*.01,terrain,sources);unsigned count=0;for(size_t j=0;j<a.capacity;++j){auto p=a.particles()[j];if(p.alive){++count;check(p.treeId==2&&p.flowerId==5&&p.age<=10&&p.position==b.particles()[j].position&&std::isfinite(p.position.y));}}check(count<=a.capacity);}
for(int i=0;i<120;++i)a.advance(.1,30+i*.1,terrain,{});for(auto p:a.particles())check(!p.alive);
a.advance(std::numeric_limits<double>::quiet_NaN(),0,terrain,sources);a.advance(-1,0,terrain,sources);a.reset();for(auto p:a.particles())check(!p.alive);sources[0].progress=0;for(int i=0;i<100;++i)a.advance(.1,i*.1,terrain,sources);for(auto p:a.particles())check(!p.alive);
std::cout<<"AmbientCheck PASS\n";}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
