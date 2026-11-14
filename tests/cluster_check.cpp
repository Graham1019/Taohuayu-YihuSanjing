#include "BlossomCluster.h"
#include <glm/gtc/matrix_transform.hpp>
#include <set>
#include <iostream>
#include <stdexcept>
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(int argc,char** argv){try{
 check(argc==2,"assets");auto root=std::filesystem::path(argv[1]);
 auto model=loadModelGeometry(root/"models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb");
 auto anchors=BudAnchors::load(root/"config/tree_anchors.txt",model.meshes);
 auto tree=glm::scale(glm::mat4(1),glm::vec3(.03));
 auto c=generateBlossomClusters(anchors,tree),same=generateBlossomClusters(anchors,tree),other=generateBlossomClusters(anchors,tree,31);
 auto moved=generateBlossomClusters(anchors,glm::translate(glm::mat4(1),{2,3,4})*tree);
 check(c.flowers.size()==60,"60 derived flowers");check(anchors.size()==15,"15 authoritative anchors");
 std::set<std::pair<unsigned,unsigned>> ids;bool changed=false;FlowerAnimation animation;
 for(size_t i=0;i<c.flowers.size();++i){const auto& f=c.flowers[i];
 check(ids.emplace(f.parentAnchorId,f.clusterIndex).second,"unique composite IDs");check(f.flower.id==0,"no authoritative ID overwrite");
 check(f.tip==same.flowers[i].tip,"deterministic");changed|=f.tip!=other.flowers[i].tip;
 check(glm::distance(glm::vec3(f.flower.root*glm::vec4(0,-.08,0,1)),f.tip)<1e-5,"pedicel/twig continuity");
 check(glm::distance(moved.flowers[i].tip-f.tip,glm::vec3(2,3,4))<1e-5,"tree transform");
 auto anchor=anchors.at(f.parentAnchorId-1);check(glm::distance(f.root,glm::vec3(tree*glm::vec4(anchor.localPosition,1)))<1e-5,"root attachment");
 check(clusterProgress(f,animation)==0,"idle");
 check(glm::distance(twigPoint(f.controls,0),f.root)<1e-6&&glm::distance(twigPoint(f.controls,1),f.tip)<1e-6,"Bezier endpoints");
 check(glm::dot(glm::normalize(twigDerivative(f.controls,1)),glm::normalize(glm::vec3(f.flower.root[1])))>.99999f,"pedicel tangent");
 for(unsigned j=0;j<TWIG_RINGS;++j){auto frame=f.sections[j];
 check(std::isfinite(glm::length(frame.center))&&frame.radius>0,"finite ring");
 for(unsigned k=0;k<TWIG_SIDES;++k){auto v=c.branches.vertices[i*TWIG_RINGS*TWIG_SIDES+j*TWIG_SIDES+k];check(glm::dot(v.normal,v.position-frame.center)>0,"outward normals");}
 check(std::abs(glm::length(frame.x)-1)<1e-5&&std::abs(glm::length(frame.z)-1)<1e-5&&std::abs(glm::dot(frame.x,frame.tangent))<1e-5&&std::abs(glm::dot(frame.z,frame.tangent))<1e-5&&std::abs(glm::dot(frame.x,frame.z))<1e-5,"orthonormal frame");
 if(j){check(frame.radius<=f.sections[j-1].radius,"monotone taper");check(glm::dot(frame.x,f.sections[j-1].x)>0&&glm::dot(frame.tangent,f.sections[j-1].tangent)>0,"continuous frame");}
 }

 }check(changed,"seed variation");
 check(c.branches.vertices.size()==60*TWIG_RINGS*TWIG_SIDES,"shared ring count");
 check(c.branches.indices.size()==60*(TWIG_RINGS-1)*TWIG_SIDES*6,"connected strip count");
 for(auto v:c.branches.vertices)check(std::isfinite(glm::length(v.position))&&std::abs(glm::length(v.normal)-1)<1e-4,"valid normals");
 for(size_t i=0;i<c.branches.indices.size();i+=3){auto a=c.branches.vertices[c.branches.indices[i]],b=c.branches.vertices[c.branches.indices[i+1]],d=c.branches.vertices[c.branches.indices[i+2]];auto n=glm::cross(b.position-a.position,d.position-a.position);check(glm::length(n)>1e-12&&glm::dot(n,a.normal+b.normal+d.normal)>0,"triangle winding and area");}

 float realScale=6/(model.max.y-model.min.y);
 auto realTree=glm::scale(glm::mat4(1),glm::vec3(realScale));
 auto real=generateBlossomClusters(anchors,realTree);float minimum=1e9f;
 for(size_t i=0;i<real.flowers.size();++i){auto center=glm::vec3(real.flowers[i].flower.root[3]);
 for(auto a:anchors)minimum=std::min(minimum,glm::distance(center,glm::vec3(placeFlower(a,realTree).root[3])));
 for(size_t j=0;j<i;++j)minimum=std::min(minimum,glm::distance(center,glm::vec3(real.flowers[j].flower.root[3])));
 // Each final ring centroid coincides with the corrected twig endpoint.
 glm::vec3 ring(0);for(unsigned k=0;k<8;++k)ring+=real.branches.vertices[i*TWIG_RINGS*TWIG_SIDES+(TWIG_RINGS-1)*TWIG_SIDES+k].position;
 check(glm::distance(ring/8.f,real.flowers[i].tip)<1e-5,"adjusted mesh endpoint");
 }
 std::cout<<"Actual-tree minimum derived clearance="<<minimum<<'\n';check(minimum>.20f,"large flower overlap");
 animation.start();for(unsigned i=0;i<100;++i)animation.advance(.1);
 for(const auto& f:c.flowers)for(unsigned j=0;j<6;++j)check(clusterProgress(f,animation,j)==1,"mature completion");
 animation.restart();for(const auto& f:c.flowers)check(clusterProgress(f,animation)==0,"reset");
 std::cout<<"ClusterCheck PASS\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
