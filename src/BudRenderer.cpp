#include "BudRenderer.h"
#include "BudGeometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
constexpr float BASE_LENGTH=0.19f;
constexpr float BASE_RADIUS=0.043f;
constexpr float ROOT_OFFSET=0.0025f; // 世界单位，独立于调试标记 0.009 的偏移。
bool finite(glm::vec3 v) { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z); }
template<class Matrix> bool finiteMatrix(const Matrix& m,unsigned columns)
{
    for (unsigned c=0;c<columns;++c) for (unsigned r=0;r<columns;++r)
        if (!std::isfinite(m[c][r])) return false;
    return true;
}
glm::vec3 unit(glm::vec3 v,const char* label)
{
    const float length=glm::length(v);
    if (!finite(v)||!std::isfinite(length)||length<1e-7f)
        throw std::runtime_error(std::string("Invalid bud ")+label);
    return v/length;
}
float variation(unsigned id,std::uint32_t salt)
{
    // unsigned 整数散列只由 ID 决定；不依赖时钟或全局随机状态。
    std::uint32_t bits=static_cast<std::uint32_t>(id)^salt;
    bits^=bits>>16;bits*=0x7feb352du;bits^=bits>>15;bits*=0x846ca68bu;bits^=bits>>16;
    return 2.f*static_cast<float>(bits&65535u)/65535.f-1.f;
}
}
BudRenderer::Instance BudRenderer::place(const BudAnchor& a,const glm::mat4& treeModel)
{
    if (!finiteMatrix(treeModel,4)||std::abs(glm::determinant(treeModel))<1e-10f)
        throw std::runtime_error("Invalid tree transform for bud attachment");
    const auto position=glm::vec3(treeModel*glm::vec4(a.localPosition,1));
    const auto normal=unit(glm::transpose(glm::inverse(glm::mat3(treeModel)))*a.surfaceNormal,"surface normal");
    const auto direction=unit(glm::mat3(treeModel)*a.branchDirection,"branch direction");
    const auto tangent=unit(direction-glm::dot(direction,normal)*normal,"tangent");
    const auto axis=unit(0.65f*tangent+0.75f*normal,"axis");
    glm::vec3 reference=normal;
    if (glm::length(glm::cross(axis,reference))<1e-6f)
        reference=std::abs(axis.y)<0.9f?glm::vec3(0,1,0):glm::vec3(1,0,0);
    const auto x=unit(glm::cross(axis,reference),"frame X");
    const auto z=unit(glm::cross(x,axis),"frame Z");
    // GLM 按列：X、Y=axis、Z；cross(X,Y)=Z，确保右手系。
    const glm::mat3 frame(x,axis,z);
    if (std::abs(glm::dot(x,axis))>1e-5f || std::abs(glm::dot(x,z))>1e-5f ||
        std::abs(glm::dot(axis,z))>1e-5f || std::abs(glm::determinant(frame)-1)>1e-5f)
        throw std::runtime_error("Invalid bud orthonormal frame");
    Instance result{a.id,position+ROOT_OFFSET*normal,axis,
        BASE_LENGTH*(1.f+0.08f*variation(a.id,0x10u)),
        BASE_RADIUS*(1.f+0.06f*variation(a.id,0x20u)),
        1.f+0.04f*variation(a.id,0x30u),12.f*variation(a.id,0x40u),glm::mat4(1)};
    if (!finite(result.base)||!std::isfinite(result.length)||!std::isfinite(result.radius)||
        !std::isfinite(result.tone)||!std::isfinite(result.rollDegrees)||result.length<=0||result.radius<=0)
        throw std::runtime_error("Invalid bud base or dimensions");
    result.model=glm::translate(glm::mat4(1),result.base)*glm::mat4(frame)
                 *glm::rotate(glm::mat4(1),glm::radians(result.rollDegrees),glm::vec3(0,1,0))
                 *glm::scale(glm::mat4(1),{result.radius,result.length,result.radius});
    const auto normalMatrix=glm::transpose(glm::inverse(glm::mat3(result.model)));
    if (!finiteMatrix(result.model,4)||!finiteMatrix(normalMatrix,3))
        throw std::runtime_error("Non-finite bud model/normal matrix");
    const auto roll=glm::rotate(glm::mat4(1),glm::radians(result.rollDegrees),glm::vec3(0,1,0));
    result.finalRotation=glm::normalize(glm::quat_cast(frame*glm::mat3(roll)));
    const auto initialAxis=unit(0.90f*tangent+0.45f*normal,"initial axis");
    // 仅向枝条收拢约 22.5 度；以最小轴向旋转保留已有 longitudinal roll。
    const float openingAngle=std::acos(std::clamp(glm::dot(axis,initialAxis),-1.f,1.f));
    const auto openingAxis=unit(glm::cross(axis,initialAxis),"opening rotation axis");
    result.initialRotation=glm::normalize(glm::angleAxis(openingAngle,openingAxis)*result.finalRotation);
    return result;
}
BudRenderer::BudRenderer(const std::vector<BudAnchor>& anchors,const glm::mat4& treeModel,
                         const std::filesystem::path& root,std::size_t count)
    :shader_(root/"bud.vert",root/"bud.frag")
{
    std::set<unsigned> ids;
    for (const auto& a:anchors) ids.insert(a.id);
    if (anchors.size()!=15 || ids.size()!=15 || *ids.begin()!=1 || *ids.rbegin()!=15)
        throw std::runtime_error("Static buds require exactly validated anchor IDs 1–15");
    if (count!=1 && count!=15) throw std::runtime_error("Invalid static bud checkpoint count");
    auto geometry=generateBudGeometry();
    const auto preexisting=glGetError();
    if (preexisting!=GL_NO_ERROR) throw std::runtime_error("OpenGL error before bud buffer creation");
    mesh_=std::make_unique<Mesh>(geometry.vertices,geometry.indices);
    const auto error=glGetError();
    if (error!=GL_NO_ERROR) {
        std::ostringstream message;message<<"Bud GPU buffer creation/upload failed: GL error 0x"<<std::hex<<error;
        throw std::runtime_error(message.str());
    }
    std::cout<<"Bud mesh generated: vertices="<<geometry.vertices.size()<<", indices="<<geometry.indices.size()
             <<", triangles="<<geometry.indices.size()/3<<std::endl;
    for (unsigned id=1;id<=count;++id) {
        const auto found=std::find_if(anchors.begin(),anchors.end(),[&](const auto& a){return a.id==id;});
        instances_.push_back(place(*found,treeModel));
        const auto& b=instances_.back();
        std::cout<<"Static bud ID="<<b.id<<", base=("<<b.base.x<<','<<b.base.y<<','<<b.base.z
                 <<"), axis=("<<b.axis.x<<','<<b.axis.y<<','<<b.axis.z<<"), length="<<b.length<<", radius="<<b.radius<<", roll="<<b.rollDegrees<<", tone="<<b.tone<<std::endl;
    }
    float minLength=std::numeric_limits<float>::max(),maxLength=0;
    float minRadius=minLength,maxRadius=0,minAnchorDistance=minLength,minPlaneDistance=minLength;
    struct Bounds { glm::vec3 low,high; };
    std::vector<Bounds> bounds;
    std::vector<glm::vec3> attachmentPositions;
    for (const auto& b:instances_) {
        minLength=std::min(minLength,b.length);maxLength=std::max(maxLength,b.length);
        minRadius=std::min(minRadius,b.radius);maxRadius=std::max(maxRadius,b.radius);
        const auto& anchor=*std::find_if(anchors.begin(),anchors.end(),[&](const auto& a){return a.id==b.id;});
        const auto point=glm::vec3(treeModel*glm::vec4(anchor.localPosition,1));
        const auto normal=unit(glm::transpose(glm::inverse(glm::mat3(treeModel)))*anchor.surfaceNormal,"diagnostic normal");
        attachmentPositions.push_back(point);
        Bounds box{glm::vec3(std::numeric_limits<float>::max()),glm::vec3(std::numeric_limits<float>::lowest())};
        for (const auto& v:geometry.vertices) {
            const auto world=glm::vec3(b.model*glm::vec4(v.position,1));
            box.low=glm::min(box.low,world);box.high=glm::max(box.high,world);
            minPlaneDistance=std::min(minPlaneDistance,glm::dot(world-point,normal));
        }
        bounds.push_back(box);
    }
    unsigned possibleOverlaps=0;
    for (std::size_t i=0;i<bounds.size();++i) for (std::size_t j=i+1;j<bounds.size();++j) {
        minAnchorDistance=std::min(minAnchorDistance,glm::distance(attachmentPositions[i],attachmentPositions[j]));
        if (glm::all(glm::lessThanEqual(bounds[i].low,bounds[j].high)) &&
            glm::all(glm::lessThanEqual(bounds[j].low,bounds[i].high))) {
            ++possibleOverlaps;
            std::cout<<"Possible bud overlap: IDs "<<instances_[i].id<<" / "<<instances_[j].id<<std::endl;
        }
    }
    std::cout<<"Bud dimensions: length min="<<minLength<<", max="<<maxLength
             <<", radius min="<<minRadius<<", max="<<maxRadius<<std::endl;
    if (instances_.size()>1) std::cout<<"Bud spacing: min anchor distance="<<minAnchorDistance<<std::endl;
    std::cout<<"Bud diagnostics: possible AABB overlaps="<<possibleOverlaps
             <<", min supporting-plane distance="<<minPlaneDistance
             <<" (not a tree collision guarantee)"<<std::endl;
    if (minPlaneDistance<0) std::cout<<"Warning: bud geometry extends behind an anchor tangent plane."<<std::endl;
    // 初始化时检查相同局部进度的保守样本；不是逐帧树碰撞检测。
    for(float progress:{0.10f,0.25f,0.50f,0.75f,1.00f}) {
        std::vector<Bounds> sampleBounds;
        float supportDistance=std::numeric_limits<float>::max();
        float maxFinalError=0;
        for(const auto& b:instances_) {
            const auto growth=BudAnimation::evaluate({b.id,0,1},progress);
            const auto pose=BudAnimation::orientedPose(b.model,b.initialRotation,b.finalRotation,growth);
            const auto& a=*std::find_if(anchors.begin(),anchors.end(),[&](const auto& a){return a.id==b.id;});
            const auto point=glm::vec3(treeModel*glm::vec4(a.localPosition,1));
            const auto normal=unit(glm::transpose(glm::inverse(glm::mat3(treeModel)))*a.surfaceNormal,"sample normal");
            if(!finiteMatrix(pose,4)||!finiteMatrix(glm::transpose(glm::inverse(glm::mat3(pose))),3))
                throw std::runtime_error("Invalid intermediate bud pose");
            if(pose[3]!=b.model[3]) throw std::runtime_error("Bud root moved during growth");
            if(progress==1) for(int c=0;c<4;++c) for(int r=0;r<4;++r)
                maxFinalError=std::max(maxFinalError,std::abs(pose[c][r]-b.model[c][r]));
            Bounds box{glm::vec3(std::numeric_limits<float>::max()),glm::vec3(std::numeric_limits<float>::lowest())};
            for(const auto& v:geometry.vertices) {
                const auto world=glm::vec3(pose*glm::vec4(v.position,1));
                box.low=glm::min(box.low,world);box.high=glm::max(box.high,world);
                supportDistance=std::min(supportDistance,glm::dot(world-point,normal));
            }
            sampleBounds.push_back(box);
        }
        unsigned overlaps=0;
        for(std::size_t i=0;i<sampleBounds.size();++i) for(std::size_t j=i+1;j<sampleBounds.size();++j)
            if(glm::all(glm::lessThanEqual(sampleBounds[i].low,sampleBounds[j].high))&&
               glm::all(glm::lessThanEqual(sampleBounds[j].low,sampleBounds[i].high))) {
                ++overlaps;
                std::cout<<"Growth AABB warning: IDs "<<instances_[i].id<<" / "<<instances_[j].id<<'\n';
            }
        std::cout<<"Growth sample: progress="<<progress<<", AABB overlaps="<<overlaps
                 <<", min supporting-plane distance="<<supportDistance<<", mature matrix error="<<maxFinalError<<'\n';
    }
    std::cout<<"Static buds: count="<<instances_.size()<<", attachment offset="<<ROOT_OFFSET<<std::endl;
}
void BudRenderer::draw(const glm::mat4& view,const glm::mat4& projection, const BudAnimation& animation, const std::array<bool,15>* visibility,const glm::mat4& relativeModel) const
{
    GLint program,vao,cullMode,frontFace;
    glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
    const auto culling=glIsEnabled(GL_CULL_FACE);
    glGetIntegerv(GL_CULL_FACE_MODE,&cullMode);glGetIntegerv(GL_FRONT_FACE,&frontFace);
    glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);
    shader_.setVec3("lightDirection",{-0.5f,-1.0f,-0.3f});
    for (const auto& b:instances_) {
        if(visibility&&!(*visibility)[b.id-1]) continue;
        const auto growth=animation.growth(b.id);
        if (!growth.visible) continue; // 不把零缩放传入 shader 的 inverse。
        shader_.setMat4("model",relativeModel*BudAnimation::orientedPose(b.model,b.initialRotation,b.finalRotation,growth));shader_.setFloat("tone",b.tone);mesh_->draw();
    }
    glCullFace(static_cast<GLenum>(cullMode));glFrontFace(static_cast<GLenum>(frontFace));
    if (!culling) glDisable(GL_CULL_FACE);
    glBindVertexArray(static_cast<GLuint>(vao));glUseProgram(static_cast<GLuint>(program));
}
