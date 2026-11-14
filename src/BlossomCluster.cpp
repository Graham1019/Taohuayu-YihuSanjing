#include "BlossomCluster.h"
#include "FlowerGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <glm/gtc/quaternion.hpp>
namespace {
glm::quat transportRotation(glm::vec3 a,glm::vec3 b){
    auto cross=glm::cross(a,b);
    return glm::normalize(glm::quat(1+glm::dot(a,b),cross.x,cross.y,cross.z));
}
}
glm::vec3 twigPoint(const std::array<glm::vec3,4>& p,float t) {
    float u=1-t;return u*u*u*p[0]+3*u*u*t*p[1]+3*u*t*t*p[2]+t*t*t*p[3];
}
glm::vec3 twigDerivative(const std::array<glm::vec3,4>& p,float t) {
    float u=1-t;return 3*u*u*(p[1]-p[0])+6*u*t*(p[2]-p[1])+3*t*t*(p[3]-p[2]);
}
std::array<TwigSection,TWIG_RINGS> sampleTwig(const std::array<glm::vec3,4>& p,float endRadius) {
    if(!std::isfinite(endRadius)||endRadius<=0||endRadius>=.010f)throw std::invalid_argument("Twig radius");
    std::array<TwigSection,TWIG_RINGS> result;
    for(unsigned j=0;j<TWIG_RINGS;++j){
        float t=static_cast<float>(j)/(TWIG_RINGS-1);auto d=twigDerivative(p,t);
        if(!std::isfinite(glm::length(d))||glm::length(d)<1e-6f)throw std::invalid_argument("Singular twig tangent");
        auto tangent=glm::normalize(d);glm::vec3 x;
        if(j==0)x=glm::normalize(glm::cross(tangent,std::abs(tangent.y)<.9f?glm::vec3(0,1,0):glm::vec3(1,0,0)));
        else {
            const auto& previous=result[j-1];
            if(glm::dot(previous.tangent,tangent)<-.99f)throw std::invalid_argument("Twig tangent reversal");
            // Minimal rotation transports the frame without arbitrary per-ring roll.
            x=transportRotation(previous.tangent,tangent)*previous.x;
            x=glm::normalize(x-glm::dot(x,tangent)*tangent);
        }
        result[j]={twigPoint(p,t),tangent,x,glm::cross(x,tangent),endRadius+(.010f-endRadius)*std::pow(1-t,1.3f)};
    }
    return result;
}
namespace {
void twig(CpuMesh& mesh,const std::array<TwigSection,TWIG_RINGS>& sections) {
    unsigned base=static_cast<unsigned>(mesh.vertices.size());
    for(unsigned j=0;j<TWIG_RINGS;++j)for(unsigned k=0;k<TWIG_SIDES;++k){
        float q=glm::two_pi<float>()*k/TWIG_SIDES;const auto& f=sections[j];
        mesh.vertices.push_back({f.center+f.radius*(f.x*std::cos(q)+f.z*std::sin(q)),{0,0,0},{k/float(TWIG_SIDES),j/float(TWIG_RINGS-1)}});
    }
    for(unsigned j=0;j<TWIG_RINGS-1;++j)for(unsigned k=0;k<TWIG_SIDES;++k){
        unsigned u=base+j*TWIG_SIDES+k,v=base+j*TWIG_SIDES+(k+1)%TWIG_SIDES;
        mesh.indices.insert(mesh.indices.end(),{u,u+TWIG_SIDES,v+TWIG_SIDES,u,v+TWIG_SIDES,v});
    }
}
}
BlossomCluster generateBlossomClusters(const std::vector<BudAnchor>& anchors,const glm::mat4& tree,unsigned seed) {
    BlossomCluster result;
    std::vector<glm::vec3> occupied;
    for(const auto& a:anchors)occupied.push_back(glm::vec3(placeFlower(a,tree).root[3]));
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
            // Bounded deterministic search: maximize clearance without moving the anchor.
            auto initial=c.flower.root;auto initialTip=c.tip;float best=-1;glm::vec3 chosen(0);
            for(unsigned attempt=0;attempt<33;++attempt){
                glm::vec3 offset=attempt==0?glm::vec3(0):frame*glm::vec3(.22f*flowerVariation(a.id*113+j*37+attempt,seed+5),.18f*flowerVariation(a.id*113+j*37+attempt,seed+6),.24f*flowerVariation(a.id*113+j*37+attempt,seed+7));
                float clearance=1e9f;auto center=glm::vec3(initial[3])+offset;
                for(auto p:occupied)clearance=std::min(clearance,glm::distance(center,p));
                if(clearance>best){best=clearance;chosen=offset;}
                if(clearance>=.29f)break;
            }
            c.tip=initialTip+chosen;c.bend+=chosen*.45f;c.flower.root[3]+=glm::vec4(chosen,0);
            occupied.push_back(glm::vec3(c.flower.root[3]));
            // Derived IDs never enter FlowerAnimation; the composite identity is authoritative here.
            c.flower.id=0;
            c.delay=.6*(.5+.5*flowerVariation(a.id*7+j,seed+3));
            // Keep the accepted flower center, scale and roll; tilt the pedicel conservatively.
            auto center=glm::vec3(c.flower.root[3]);auto oldAxis=glm::normalize(glm::vec3(c.flower.root[1]));
            auto axis=glm::normalize(.85f*oldAxis+.15f*glm::normalize(c.tip-c.root));
            auto rotation=glm::mat3_cast(transportRotation(oldAxis,axis));
            for(unsigned k=0;k<3;++k)c.flower.root[k]=glm::vec4(rotation*glm::vec3(c.flower.root[k]),0);
            c.tip=center-axis*(.08f*c.flower.scale);
            c.flower.root[3]=glm::vec4(c.tip+axis*(.08f*c.flower.scale),1);
            auto branch=glm::normalize(glm::mat3(tree)*a.branchDirection);
            if(glm::dot(branch,c.tip-c.root)<0)branch=-branch;
            auto normal=glm::normalize(glm::transpose(glm::inverse(glm::mat3(tree)))*a.surfaceNormal);
            auto departure=glm::normalize(branch+.3f*normal);
            float length=glm::distance(c.root,c.tip);
            c.controls={c.root,c.root+departure*(.24f*length),c.tip-axis*std::min(.12f,.22f*length),c.tip};
            c.sections=sampleTwig(c.controls,.006f*c.flower.scale);
            twig(result.branches,c.sections);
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
