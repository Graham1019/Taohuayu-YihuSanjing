#include "ForestRenderer.h"
void ForestRenderer::draw(const Model& tree,const Shader& shader,const FlowerRenderer& flowers,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation,bool dense,const BudRenderer& buds,const BudAnimation& budAnimation,bool showBuds)const {
    for(size_t i=1;i<trees_.size();++i){const auto& t=trees_[i];
        shader.use();shader.setMat4("view",view);shader.setMat4("projection",projection);shader.setMat4("model",t.model);shader.setVec3("barkColor",glm::vec3(.34,.25,.18)*t.tone);tree.draw();
        auto local=animation?forestBloom(*animation,t.id):FlowerAnimation{};
        if(animation&&showBuds){auto mask=local.budMask();buds.draw(view,projection,budAnimation,&mask,t.relative);}
        flowers.draw(view,projection,light,animation?&local:nullptr,t.relative,dense,t.tone);
    }
}
