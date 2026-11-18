#include "FlowerGeometry.h"
#include "LeafGeometry.h"
#include "FlowerPlacement.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <stdexcept>
#include <cmath>
void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
void mesh(const CpuMesh& m){
 check(m.vertices.size()>3&&m.indices.size()%3==0,"mesh counts");
 for(auto v:m.vertices){for(int i=0;i<3;++i)check(std::isfinite(v.position[i])&&std::isfinite(v.normal[i]),"finite vertex");check(std::abs(glm::length(v.normal)-1)<1e-4,"unit normals");check(std::isfinite(v.texCoord.x)&&std::isfinite(v.texCoord.y)&&v.texCoord.x>=0&&v.texCoord.x<=1&&v.texCoord.y>=0&&v.texCoord.y<=1,"UV range");}
 for(size_t i=0;i<m.indices.size();i+=3){for(int k=0;k<3;++k)check(m.indices[i+k]<m.vertices.size(),"index bounds");auto a=m.vertices[m.indices[i]],b=m.vertices[m.indices[i+1]],c=m.vertices[m.indices[i+2]];auto n=glm::cross(b.position-a.position,c.position-a.position);check(glm::length(n)>1e-12,"triangle area");check(glm::dot(n,a.normal+b.normal+c.normal)>0,"normal winding");}
}
template<class F>void rejects(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,"invalid parameter accepted");}
int main(int argc,char** argv){try{
 check(argc==2,"asset root argument");auto g=generateFlowerGeometry(),same=generateFlowerGeometry(),other=generateFlowerGeometry(19);
 for(auto m:{&g.petal,&g.support,&g.filaments,&g.anthers})mesh(*m);
 check(g.petal.vertices.size()==257&&g.petal.indices.size()/3==480,"petal topology");
 check(g.filamentTips.size()==24,"stamen count");
 for(auto pair:{std::make_pair(&g.petal,&same.petal),std::make_pair(&g.support,&same.support),std::make_pair(&g.filaments,&same.filaments),std::make_pair(&g.anthers,&same.anthers)}) {
 check(pair.first->indices==pair.second->indices,"deterministic indices");
 for(size_t i=0;i<pair.first->vertices.size();++i) {auto a=pair.first->vertices[i],b=pair.second->vertices[i];check(a.position==b.position&&a.normal==b.normal&&a.texCoord==b.texCoord,"deterministic vertex attributes");}
 }
 bool different=false;for(size_t i=0;i<g.filamentTips.size();++i){check(g.filamentTips[i]==same.filamentTips[i],"determinism");different|=g.filamentTips[i]!=other.filamentTips[i];check(glm::distance(g.filamentTips[i],other.filamentTips[i])<.019,"bounded variation");
 // Each tube's end cap is the anther center, and inside its ellipsoid.
 check(glm::distance(g.filaments.vertices[i*42+41].position,g.filamentTips[i])<1e-7,"filament endpoint");check(glm::distance(g.anthers.vertices[i*86].position,g.filamentTips[i]+glm::vec3(0,-.0018,0))<1e-7,"anther connection");}
 check(different,"seed difference");
 float minY=1,maxZ=0;for(auto v:g.support.vertices)minY=std::min(minY,v.position.y);check(minY<=-.08f,"pedicel");check(g.support.vertices.size()==148,"receptacle and five sepals");
 for(auto v:g.petal.vertices)maxZ=std::max(maxZ,v.position.z);check(maxZ>g.petal.vertices[225].position.z+.015,"real notch");check(glm::length(g.petal.vertices[241].position)<1e-6,"petal base origin");
 auto leaf=generateLeafGeometry();mesh(leaf);float maxX=0;unsigned peaks=0;for(auto v:leaf.vertices)maxX=std::max(maxX,std::abs(v.position.x));check(1/(2*maxX)>3.5,"lanceolate aspect");for(unsigned j=2;j<62;++j){float a=std::abs(leaf.vertices[1+(j-2)*5].position.x),b=std::abs(leaf.vertices[1+(j-1)*5].position.x),c=std::abs(leaf.vertices[1+j*5].position.x);if(b>a&&b>c)++peaks;}check(peaks>20,"geometric serrations");check(leaf.vertices[1+31*5+2].position.y>leaf.vertices[1+31*5].position.y,"raised midrib");
 auto root=std::filesystem::path(argv[1]);auto model=loadModelGeometry(root/"models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb");auto anchors=BudAnchors::load(root/"config/tree_anchors.txt",model.meshes);check(anchors.size()==15,"anchor count");check(BudAnchors::geometrySignature(model.meshes)=="fb6b52c057cb5717","protected signature");
 for(auto a:anchors){auto tree=glm::translate(glm::mat4(1),{2,3,4})*glm::scale(glm::mat4(1),{.02,.03,.04});auto f=placeFlower(a,tree);check(f.petals.size()==5,"five petals");check(glm::distance(glm::vec3(f.root*glm::vec4(0,-.08,0,1)),glm::vec3(tree*glm::vec4(a.localPosition,1)))<1e-5,"stem attachment");auto moved=placeFlower(a,glm::translate(glm::mat4(1),{1,2,3})*tree);check(glm::distance(glm::vec3(moved.root[3]-f.root[3]),glm::vec3(1,2,3))<1e-5,"tree following");for(unsigned i=0;i<5;++i){auto p=f.petals[i];check(std::abs(p.azimuth-6.2831853f*i/5)<1e-5,"azimuth coverage");for(float angle:{0.f,.7f,1.4f}){auto m=petalTransform(p,angle);check(glm::distance(glm::vec3(m*glm::vec4(0,0,0,1)),p.pivot)<1e-6,"fixed pivot");check(std::isfinite(glm::determinant(m))&&glm::determinant(m)>0,"pose matrix");check(glm::vec3(m*glm::vec4(0,0,1,1)).y>=p.pivot.y-1e-6,"opening direction");}}}
 rejects([]{generateFlowerGeometry(17,0);});rejects([]{generateFlowerGeometry(17,24,15);});rejects([]{generateLeafGeometry(3);});rejects([]{PetalPose p;p.length=0;petalTransform(p,0);});rejects([&]{placeFlower(anchors[0],glm::mat4(0));});
 std::cout<<"FlowerCheck PASS: mesh topology/normals/UV/notch, 24 connected stamens, support, serrated leaf, deterministic seeds, 15 attachments, three pivot poses, invalid parameters\n";
}catch(const std::exception& e){std::cerr<<"FlowerCheck FAIL: "<<e.what()<<'\n';return 1;}}
