#include "ForestLayout.h"
#include "FlowerPlacement.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <set>
#include <stdexcept>
void check(bool b){if(!b)throw std::runtime_error("Forest invariant");}
int main(int argc,char** argv){try{
 check(argc==2);auto root=std::filesystem::path(argv[1]);auto geometry=loadModelGeometry(root/"models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb");auto anchors=BudAnchors::load(root/"config/tree_anchors.txt",geometry.meshes);
 HeightField field;float scale=6/(geometry.max.y-geometry.min.y);
 auto mainModel=glm::translate(glm::mat4(1),glm::vec3(-scale*(geometry.min.x+geometry.max.x)*.5f,-scale*geometry.min.y,-scale*(geometry.min.z+geometry.max.z)*.5f))*glm::scale(glm::mat4(1),glm::vec3(scale));
 auto a=generateForest(field,mainModel),b=generateForest(field,mainModel),c=generateForest(field,mainModel,51),original=a;
 std::vector<glm::vec3> crown;for(auto& mesh:geometry.meshes)for(auto v:mesh.vertices)if(v.position.y>geometry.min.y+.45f*(geometry.max.y-geometry.min.y))crown.push_back(v.position);
 orientForest(a,mainModel,crown);orientForest(b,mainModel,crown);check(a[0].model==mainModel&&a[0].relative==glm::mat4(1));std::set<float> angles;bool changed=false;
 auto width=[&](const TreeInstance& t){float lo=1e9f,hi=-1e9f;for(auto p:crown){float x=glm::dot(glm::normalize(glm::vec3(1,0,-.38)),glm::vec3(t.model*glm::vec4(p,1)));lo=std::min(lo,x);hi=std::max(hi,x);}return hi-lo;};
 for(size_t i=0;i<a.size();++i){check(a[i].model==b[i].model&&a[i].yaw==b[i].yaw);check(a[i].position==original[i].position);changed|=a[i].position!=c[i].position;check(field.heightAt(a[i].position.x,a[i].position.z).has_value());check(a[i].slope<=glm::radians(25.f));if(i){angles.insert(a[i].yaw);check(width(a[i])>=.92f*width(original[i]));check(a[i].position.y==*field.heightAt(a[i].position.x,a[i].position.z));}
 for(size_t j=0;j<i;++j)check(glm::length(glm::vec2(a[i].position.x-a[j].position.x,a[i].position.z-a[j].position.z))>=9);
 for(auto anchor:anchors){auto f=placeFlower(anchor,mainModel);check(f.id==anchor.id);auto flowerBase=glm::vec3(a[i].relative*f.root*glm::vec4(0,-.08,0,1));auto anchorWorld=glm::vec3(a[i].model*glm::vec4(anchor.localPosition,1));check(glm::distance(flowerBase,anchorWorld)<1e-4f);auto budBase=glm::vec3(a[i].relative*glm::vec4(glm::vec3(mainModel*glm::vec4(anchor.localPosition,1)),1));check(glm::distance(budBase,flowerBase)<1e-4f);}
 std::cout<<"Tree "<<i<<" crown width "<<width(original[i])<<" -> "<<width(a[i])<<" yaw "<<a[i].yaw<<'\n';
 }check(changed&&angles.size()>1);
 for(bool hero:{false,true}){auto camera=frameForest(a,geometry.min,geometry.max,16.f/9,hero);check(glm::length(camera.eye-camera.target)>0);std::cout<<"Camera "<<hero<<" eye "<<camera.eye.x<<","<<camera.eye.y<<","<<camera.eye.z<<" target "<<camera.target.x<<","<<camera.target.y<<","<<camera.target.z<<'\n';}
 FlowerAnimation main;
 for(int step=0;step<100;++step){if(step==1)main.start();main.advance(.1);for(unsigned tree=0;tree<6;++tree){auto local=forestBloom(main,tree);auto mask=local.budMask();for(unsigned id=1;id<=15;++id)check(mask[id-1]!=local.flowerVisible(id));}}
 main.restart();main.start();for(int i=0;i<25;++i)main.advance(.1);auto time=main.time();auto background=forestBloom(main,3).time();main.togglePause();main.advance(.1);check(forestBloom(main,3).time()==background);main.advance(.1,false);check(main.time()==time);main.restart();check(forestBloom(main,3).state()==FlowerAnimation::State::Idle);check(a[0].model==mainModel);std::cout<<"ForestCheck PASS\n";
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
