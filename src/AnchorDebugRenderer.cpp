#include "AnchorDebugRenderer.h"
#include <cstddef>
#include <cmath>
#include <stdexcept>

namespace {
struct LineVertex { glm::vec3 position, color; };
constexpr std::size_t VERTICES_PER_ANCHOR=18;
}
AnchorDebugRenderer::AnchorDebugRenderer(const std::filesystem::path& root)
    :shader_(root/"anchor_debug.vert",root/"anchor_debug.frag")
{
    GLint vao,binding;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&binding);
    glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);
    glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferData(GL_ARRAY_BUFFER,MAX_ANCHORS*VERTICES_PER_ANCHOR*sizeof(LineVertex),nullptr,GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(LineVertex),reinterpret_cast<void*>(offsetof(LineVertex,position)));
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(LineVertex),reinterpret_cast<void*>(offsetof(LineVertex,color)));
    glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
    glBindVertexArray(static_cast<GLuint>(vao));glBindBuffer(GL_ARRAY_BUFFER,static_cast<GLuint>(binding));
}
AnchorDebugRenderer::~AnchorDebugRenderer() {glDeleteVertexArrays(1,&vao_);glDeleteBuffers(1,&vbo_);}
void AnchorDebugRenderer::update(const std::vector<BudAnchor>& anchors,std::size_t selected,
                                  const glm::mat4& model,float height)
{
    if (anchors.size()>MAX_ANCHORS) throw std::runtime_error("Too many debug anchors");
    std::vector<LineVertex> vertices;vertices.reserve(anchors.size()*VERTICES_PER_ANCHOR);
    const auto normalMatrix=glm::transpose(glm::inverse(glm::mat3(model)));
    auto line=[&](glm::vec3 a,glm::vec3 b,glm::vec3 color){vertices.push_back({a,color});vertices.push_back({b,color});};
    auto arrow=[&](glm::vec3 p,glm::vec3 d,float length,glm::vec3 color){
        const auto tip=p+d*length;
        const auto axis=std::abs(d.y)<0.9f?glm::vec3(0,1,0):glm::vec3(1,0,0);
        const auto side=glm::normalize(glm::cross(d,axis))*length*0.15f;
        line(p,tip,color);line(tip,tip-d*length*0.25f+side,color);line(tip,tip-d*length*0.25f-side,color);
    };
    for (std::size_t i=0;i<anchors.size();++i) {
        const auto& a=anchors[i];
        const auto normal=glm::normalize(normalMatrix*a.surfaceNormal);
        const auto direction=glm::normalize(glm::mat3(model)*a.branchDirection);
        // 精确表面数据保持不变；只有标记沿世界法线偏移高度的 0.15%。
        const auto p=glm::vec3(model*glm::vec4(a.localPosition,1))+normal*height*0.0015f;
        const float radius=height*(i==selected?0.006f:0.0035f);
        for (int axis=0;axis<3;++axis) {glm::vec3 offset(0);offset[axis]=radius;line(p-offset,p+offset,{1,1,0});}
        arrow(p,normal,height*0.035f,{0.15f,0.55f,1});
        arrow(p,direction,height*0.055f,{0.1f,1,0.15f});
    }
    count_=static_cast<GLsizei>(vertices.size());
    GLint binding;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&binding);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    if (!vertices.empty()) glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(vertices.size()*sizeof(LineVertex)),vertices.data());
    glBindBuffer(GL_ARRAY_BUFFER,static_cast<GLuint>(binding));
}
void AnchorDebugRenderer::draw(const glm::mat4& view,const glm::mat4& projection) const
{
    GLint program,vao;GLfloat width;
    glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetFloatv(GL_LINE_WIDTH,&width);
    // 使用正常深度测试，不透视树干；不改变 depth mask、culling 或 point 状态。
    shader_.use();shader_.setMat4("view",view);shader_.setMat4("projection",projection);
    glLineWidth(1);glBindVertexArray(vao_);glDrawArrays(GL_LINES,0,count_);
    glBindVertexArray(static_cast<GLuint>(vao));glLineWidth(width);glUseProgram(static_cast<GLuint>(program));
}
