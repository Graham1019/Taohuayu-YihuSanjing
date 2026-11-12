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
 }check(changed,"seed variation");
 float realScale=6/(model.max.y-model.min.y);
 auto realTree=glm::scale(glm::mat4(1),glm::vec3(realScale));
 auto real=generateBlossomClusters(anchors,realTree);float minimum=1e9f;
 for(size_t i=0;i<real.flowers.size();++i){auto center=glm::vec3(real.flowers[i].flower.root[3]);
 for(auto a:anchors)minimum=std::min(minimum,glm::distance(center,glm::vec3(placeFlower(a,realTree).root[3])));
 for(size_t j=0;j<i;++j)minimum=std::min(minimum,glm::distance(center,glm::vec3(real.flowers[j].flower.root[3])));
 // Each final ring centroid coincides with the corrected twig endpoint.
 glm::vec3 ring(0);for(unsigned k=0;k<8;++k)ring+=real.branches.vertices[i*24+16+k].position;
 check(glm::distance(ring/8.f,real.flowers[i].tip)<1e-5,"adjusted mesh endpoint");
 }
 std::cout<<"Actual-tree minimum derived clearance="<<minimum<<'\n';check(minimum>.20f,"large flower overlap");
 animation.start();for(unsigned i=0;i<100;++i)animation.advance(.1);
 for(const auto& f:c.flowers)for(unsigned j=0;j<6;++j)check(clusterProgress(f,animation,j)==1,"mature completion");
 animation.restart();for(const auto& f:c.flowers)check(clusterProgress(f,animation)==0,"reset");
 std::cout<<"ClusterCheck PASS\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
