#pragma once
#include "FlowerPlacement.h"
#include "BlossomCluster.h"
#include "AmbientEffects.h"
#include "Mesh.h"
#include "FlowerAnimation.h"
#include "Shader.h"
#include <memory>
class FlowerRenderer {
public:
    explicit FlowerRenderer(const std::filesystem::path& shaders);
    const BlossomCluster& clusters() const {return clusters_;}
    const std::vector<FlowerInstance>& instances() const { return instances_; }
    void updatePlacement(const std::vector<BudAnchor>& anchors,const glm::mat4& treeModel);
    void draw(const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light,const FlowerAnimation* animation=nullptr,const glm::mat4& relative=glm::mat4(1),bool dense=true,float tone=1) const;
    void setWind(double time,bool enabled){windTime_=time;windEnabled_=enabled;}
    void drawFalling(const FallingPetalSystem& petals,const glm::mat4& view,const glm::mat4& projection,const glm::vec3& light) const;
private:
    double windTime_=0;bool windEnabled_=false;
    std::vector<FlowerInstance> instances_;
    BlossomCluster clusters_;
    std::unique_ptr<Mesh> branches_;
    Shader shader_;
    std::unique_ptr<Mesh> petal_,support_,filaments_,anthers_,leaf_;
};
