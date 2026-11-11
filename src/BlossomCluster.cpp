#include "BlossomCluster.h"
#include "FlowerGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
namespace {
// A single continuous ring strip through both segments: no seam at the bend.
void twig(CpuMesh& mesh,glm::vec3 a,glm::vec3 b,glm::vec3 c) {
    unsigned base=static_cast<unsigned>(mesh.vertices.size());
    auto axis=glm::normalize(c-a);
    auto x=glm::normalize(glm::cross(axis,std::abs(axis.y)<.9f?glm::vec3(0,1,0):glm::vec3(1,0,0)));
    auto z=glm::cross(x,axis);
    for(unsigned j=0;j<3;++j) for(unsigned k=0;k<8;++k) {
        float q=glm::two_pi<float>()*k/8;
        auto p=j==0?a:(j==1?b:c);
        mesh.vertices.push_back({p+(x*std::cos(q)+z*std::sin(q))*(.009f-.002f*j),{0,0,0},{k/8.f,j/2.f}});
    }
    for(unsigned j=0;j<2;++j) for(unsigned k=0;k<8;++k) {
        unsigned u=base+j*8+k,v=base+j*8+(k+1)%8;
        mesh.indices.insert(mesh.indices.end(),{u,u+8,v+8,u,v+8,v});
    }
}
}
BlossomCluster generateBlossomClusters(const std::vector<BudAnchor>& anchors,const glm::mat4& tree,unsigned seed) {
    BlossomCluster result;
    for(const auto& a:anchors) {
        auto parent=placeFlower(a,tree,seed);
        auto attachment=glm::vec3(tree*glm::vec4(a.localPosition,1));
        auto frame=glm::mat3(parent.root)/parent.scale;
        unsigned count=3+a.id%3;
        for(unsigned j=0;j<count;++j) {
            ClusterFlower c;c.parentAnchorId=a.id;c.clusterIndex=j+1;
            c.flower=placeFlower(a,tree,seed+11+j);
            // Fan along the branch tangent, leaving the main blossom's central gap.
            float side=(j%2?1.f:-1.f), reach=.32f+.30f*(j/2)+.025f*flowerVariation(a.id*7+j,seed);
            glm::vec3 local(side*reach,.10f+.06f*(j%2),.16f*flowerVariation(a.id*9+j,seed+1));
            c.root=attachment;
            c.tip=attachment+frame*local;
            c.bend=attachment+frame*glm::vec3(local.x*.48f,local.y*.35f,local.z*.4f);
            c.flower.root[3]+=glm::vec4(c.tip-attachment,0);
            // Derived IDs never enter FlowerAnimation; the composite identity is authoritative here.
            c.flower.id=0;
            c.delay=.6*(.5+.5*flowerVariation(a.id*7+j,seed+3));
            twig(result.branches,c.root,c.bend,c.tip);
            result.flowers.push_back(c);
        }
    }
    if(!result.branches.vertices.empty()) finishFlowerMesh(result.branches);
    return result;
}
float clusterProgress(const ClusterFlower& c,const FlowerAnimation& animation,unsigned petal) {
    const auto& s=animation.schedules().at(c.parentAnchorId-1);
    double start=s.startDelay+c.delay+(petal<5?s.petalOffsets[petal]:0);
    // Finish with the parent; the validated main-tree clock and schedule remain untouched.
    return static_cast<float>(std::clamp((animation.time()-start)/(s.startDelay+s.bloomDuration-start),0.0,1.0));
}
