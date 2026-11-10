#include "FlowerRenderer.h"
#include "FlowerGeometry.h"
#include "LeafGeometry.h"
#include <iostream>
#include <stdexcept>
FlowerRenderer::FlowerRenderer(const std::filesystem::path& root):shader_(root/"flower.vert",root/"flower.frag") {
    auto g=generateFlowerGeometry();auto leaf=generateLeafGeometry();
    auto upload=[](const CpuMesh& m){return std::make_unique<Mesh>(m.vertices,m.indices);};
    petal_=upload(g.petal);support_=upload(g.support);filaments_=upload(g.filaments);anthers_=upload(g.anthers);leaf_=upload(leaf);
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("Flower GPU upload failed");
    std::cout<<"M3 shared meshes: petal="<<g.petal.vertices.size()<<" vertices, "<<g.petal.indices.size()/3<<" triangles; stamens=24; draws/flower=9; 15 flowers, 15 leaves, 135 draws\n";
}
void FlowerRenderer::draw(const std::vector<BudAnchor>& anchors,const glm::mat4& tree,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light) const {
    GLint program,vao;glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    auto cull=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);shader_.setVec3("lightDirection",light);
    for(const auto& a:anchors) {
        auto f=placeFlower(a,tree);shader_.setFloat("tone",f.tone);
        auto draw=[&](const Mesh& mesh,const glm::mat4& m,int material){shader_.setMat4("model",m);shader_.setInt("material",material);mesh.draw();};
        for(const auto& p:f.petals) draw(*petal_,f.root*petalTransform(p,p.openAngle),0);
        draw(*support_,f.root,1);draw(*filaments_,f.root,2);draw(*anthers_,f.root,3);draw(*leaf_,f.root*f.leaf,4);
    }
    if(cull) glEnable(GL_CULL_FACE);
    glBindVertexArray(vao);glUseProgram(program);
}
