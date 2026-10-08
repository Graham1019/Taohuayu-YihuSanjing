#include "AnchorAuthoring.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <algorithm>

AnchorAuthoring::AnchorAuthoring(const Model& tree,const glm::mat4& model,float height,
                                 const std::filesystem::path& root)
    :tree_(tree),treeModel_(model),height_(height),exportPath_(root/"config/anchor_candidates.txt"),renderer_(root/"shaders")
{
    const auto path=root/"config/tree_anchors.txt";
    if (std::filesystem::exists(path)) anchors_=BudAnchors::load(path,tree_.surfaceMeshes());
    else std::cout<<"No final anchor configuration yet; authoring candidates only."<<std::endl;
    for (const auto& a:anchors_) {nextId_=std::max(nextId_,a.id+1);BudAnchors::print(a);}
    refresh();
}
void AnchorAuthoring::refresh() {renderer_.update(anchors_,selected_,treeModel_,height_);}
void AnchorAuthoring::pick(const Picking::Ray& ray)
{
    std::optional<BudAnchor> hit;
    try { hit=BudAnchors::raycast(tree_.surfaceMeshes(),ray,treeModel_); }
    catch (const std::runtime_error& error) { std::cout<<"Tree anchor rejected: "<<error.what()<<std::endl;return; }
    if (!hit) {std::cout<<"Tree surface pick missed."<<std::endl;return;}
    if (anchors_.size()>=AnchorDebugRenderer::MAX_ANCHORS) {std::cout<<"Anchor capacity reached."<<std::endl;return;}
    auto anchor=*hit;anchor.id=nextId_++;anchors_.push_back(anchor);selected_=anchors_.size()-1;
    BudAnchors::print(anchor);refresh();
}
void AnchorAuthoring::key(int key)
{
    if (key==GLFW_KEY_ENTER) {
        try {
            std::filesystem::create_directories(exportPath_.parent_path());
            BudAnchors::save(exportPath_,tree_.surfaceMeshes(),anchors_);
        } catch (const std::exception& error) {
            std::cerr<<"Anchor export failed: "<<exportPath_<<": "<<error.what()<<std::endl;
        }
        return; // 导出失败不清空候选、不改变选中点，也不退出编辑器。
    }
    if (anchors_.empty()) return;
    if (key==GLFW_KEY_LEFT_BRACKET) selected_=(selected_+anchors_.size()-1)%anchors_.size();
    else if (key==GLFW_KEY_RIGHT_BRACKET) selected_=(selected_+1)%anchors_.size();
    else if (key==GLFW_KEY_BACKSPACE) {
        std::cout<<"Removed candidate: "<<anchors_[selected_].id<<std::endl;
        anchors_.erase(anchors_.begin()+static_cast<std::ptrdiff_t>(selected_));
        if (!anchors_.empty()) selected_=std::min(selected_,anchors_.size()-1);
    } else if (key==GLFW_KEY_Q||key==GLFW_KEY_E) BudAnchors::rotateDirection(anchors_[selected_],key==GLFW_KEY_Q?-10.f:10.f);
    else if (key==GLFW_KEY_F) {anchors_[selected_].branchDirection=-anchors_[selected_].branchDirection;anchors_[selected_].directionHint=anchors_[selected_].branchDirection;}
    else return;
    if (!anchors_.empty()) BudAnchors::print(anchors_[selected_]);refresh();
}
void AnchorAuthoring::draw(const glm::mat4& view,const glm::mat4& projection) const {renderer_.draw(view,projection);}
