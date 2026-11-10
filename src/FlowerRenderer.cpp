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
}
void FlowerRenderer::draw(const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation) const {
    GLint program,vao;glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    auto cull=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);shader_.setVec3("lightDirection",light);
    for(const auto& f:instances_) {
        if(animation&&!animation->flowerVisible(f.id)) continue;
        shader_.setFloat("tone",f.tone);
        auto draw=[&](const Mesh& mesh,const glm::mat4& m,int material){shader_.setMat4("model",m);shader_.setInt("material",material);mesh.draw();};
        for(unsigned j=0;j<5;++j) {
            const auto& p=f.petals[j];
            shader_.setFloat("curl",animation?FlowerAnimation::curvature(animation->petalProgress(f.id,j)):0);
            draw(*petal_,f.root*petalTransform(p,animation?animation->angle(f.id,j,p.openAngle):p.openAngle),0);
        }
        shader_.setFloat("curl",0);
        draw(*support_,f.root,1);
        const float growth=animation?FlowerAnimation::ease(animation->flowerProgress(f.id)):1;
        // Skip tiny scales, keeping all inverse normal matrices well conditioned.
        if(growth>.02f) {
            auto stamen=f.root*glm::scale(glm::mat4(1),glm::vec3(1,growth,1));
            draw(*filaments_,stamen,2);draw(*anthers_,stamen,3);
            draw(*leaf_,f.root*f.leaf*glm::scale(glm::mat4(1),glm::vec3(growth)),4);
        }
    }
    if(cull) glEnable(GL_CULL_FACE);
    glBindVertexArray(vao);glUseProgram(program);
}
