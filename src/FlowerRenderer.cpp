#include "RenderCounters.h"
#include "FlowerRenderer.h"
#include "FlowerGeometry.h"
#include "LeafGeometry.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <set>
#include <stdexcept>
FlowerRenderer::FlowerRenderer(const std::filesystem::path& root):shader_(root/"flower.vert",root/"flower.frag") {
    auto g=generateFlowerGeometry();auto leaf=generateLeafGeometry();
    auto upload=[](const CpuMesh& m){return std::make_unique<Mesh>(m.vertices,m.indices);};
    petal_=upload(g.petal);support_=upload(g.support);filaments_=upload(g.filaments);anthers_=upload(g.anthers);leaf_=upload(leaf);
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Flower GPU upload failed");
    std::cout<<"M3 shared meshes: petal="<<g.petal.vertices.size()<<" vertices, "<<g.petal.indices.size()/3<<" triangles; stamens=24; draws/flower=9; 15 flowers, 15 leaves, 135 draws\n";
}
void FlowerRenderer::updatePlacement(const std::vector<BudAnchor>& anchors,const glm::mat4& tree) {
    std::vector<FlowerInstance> next;std::set<unsigned> ids;
    for(const auto& a:anchors) { next.push_back(placeFlower(a,tree));ids.insert(a.id); }
    if(next.size()!=15||ids.size()!=15) throw std::invalid_argument("Expected 15 unique flower anchors");
    instances_=std::move(next);
    clusters_=generateBlossomClusters(anchors,tree);
    branches_=std::make_unique<Mesh>(clusters_.branches.vertices,clusters_.branches.indices);
    std::cout<<"M5-A flowers="<<instances_.size()+clusters_.flowers.size()<<", auxiliary branch triangles="<<clusters_.branches.indices.size()/3<<std::endl;
}
void FlowerRenderer::draw(const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation,const glm::mat4& relative,bool dense,float tone) const {
    GLint program,vao;glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    auto cull=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);shader_.setVec3("lightDirection",light);
    shader_.setFloat("curl",0);shader_.setFloat("tone",tone);shader_.setInt("material",5);shader_.setMat4("model",relative);
    if(dense&&branches_) branches_->draw();
    auto render=[&](const FlowerInstance& f,const ClusterFlower* cluster) {
        auto progress=[&](unsigned j){return cluster?clusterProgress(*cluster,*animation,j):(j<5?animation->petalProgress(f.id,j):animation->flowerProgress(f.id));};
        if(animation && (cluster ? (animation->state()==FlowerAnimation::State::Idle || progress(5)<=0) : !animation->flowerVisible(f.id))) return;
        ++RenderCounters::flowers;
        shader_.setFloat("tone",f.tone*tone);
        auto draw=[&](const Mesh& mesh,const glm::mat4& m,int material){shader_.setMat4("model",relative*m);shader_.setInt("material",material);mesh.draw();};
        for(unsigned j=0;j<5;++j) {
            auto p=f.petals[j];
            float wind=windEnabled_?windAngle(windTime_,glm::vec3(relative*f.root[3]),f.anchorId):0;
            p.openAngle+=wind;
            shader_.setFloat("curl",animation?FlowerAnimation::curvature(progress(j)):0);
            draw(*petal_,f.root*petalTransform(p,animation?(cluster?p.openAngle+(1.28f-p.openAngle)*(1-FlowerAnimation::ease(progress(j))):animation->angle(f.id,j,p.openAngle)):p.openAngle),0);
        }
        shader_.setFloat("curl",0);
        draw(*support_,f.root,1);
        const float growth=animation?FlowerAnimation::ease(progress(5)):1;
        // Skip tiny scales, keeping all inverse normal matrices well conditioned.
        if(growth>.02f) {
            auto stamen=f.root*glm::scale(glm::mat4(1),glm::vec3(1,growth,1));
            draw(*filaments_,stamen,2);draw(*anthers_,stamen,3);
            ++RenderCounters::leaves;
            draw(*leaf_,f.root*f.leaf*glm::rotate(glm::mat4(1),windEnabled_?2*windAngle(windTime_,glm::vec3(relative*f.root[3]),f.anchorId):0,glm::vec3(1,0,0))*glm::scale(glm::mat4(1),glm::vec3(growth)),4);
        }
    };
    for(const auto& f:instances_) render(f,nullptr);
    if(dense) for(const auto& c:clusters_.flowers) render(c.flower,&c);
    if(cull) glEnable(GL_CULL_FACE);
    glBindVertexArray(vao);glUseProgram(program);
}

void FlowerRenderer::drawFalling(const FallingPetalSystem& system,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light) const {
    GLint program,vao;glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    auto cull=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);shader_.setVec3("lightDirection",light);shader_.setFloat("curl",0);shader_.setInt("material",0);
    for(const auto& p:system.particles())if(p.alive){
        shader_.setMat4("model",glm::translate(glm::mat4(1),p.position)*glm::rotate(glm::mat4(1),p.angle,glm::normalize(glm::vec3(1,.4,.3)))*glm::scale(glm::mat4(1),glm::vec3(p.size)));
        shader_.setFloat("tone",p.tone);petal_->draw();
    }
    if(cull) glEnable(GL_CULL_FACE);
    glBindVertexArray(vao);glUseProgram(program);
}
