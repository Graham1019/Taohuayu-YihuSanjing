#include "ForestLayout.h"
#include <iostream>
#include <stdexcept>
void check(bool b){if(!b)throw std::runtime_error("Forest invariant");}
int main(){try{HeightField field;auto a=generateForest(field,glm::mat4(1)),b=generateForest(field,glm::mat4(1)),c=generateForest(field,glm::mat4(1),51);bool changed=false;
check(a[0].model==glm::mat4(1)&&a[0].relative==glm::mat4(1));
for(size_t i=0;i<a.size();++i){check(a[i].model==b[i].model);changed|=a[i].position!=c[i].position;check(field.heightAt(a[i].position.x,a[i].position.z).has_value());check(a[i].slope<=glm::radians(25.f));if(i)check(a[i].position.y==*field.heightAt(a[i].position.x,a[i].position.z));for(size_t j=0;j<i;++j)check(glm::length(glm::vec2(a[i].position.x-a[j].position.x,a[i].position.z-a[j].position.z))>=9);}
check(changed);FlowerAnimation main;check(forestBloom(main,3).state()==FlowerAnimation::State::Idle);main.start();main.advance(.1);check(forestBloom(main,3).state()==FlowerAnimation::State::Idle);for(int i=0;i<25;++i)main.advance(.1);auto pausedTime=forestBloom(main,3).time();main.togglePause();main.advance(.1);check(forestBloom(main,3).time()==pausedTime);main.togglePause();for(int i=0;i<90;++i)main.advance(.1);check(forestBloom(main,3).flowerProgress(8)>.999f);auto frozen=forestBloom(main,3).time();main.togglePause();main.advance(.1);check(forestBloom(main,3).time()==frozen);main.restart();check(forestBloom(main,3).state()==FlowerAnimation::State::Idle);std::cout<<"ForestCheck PASS\n";
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
