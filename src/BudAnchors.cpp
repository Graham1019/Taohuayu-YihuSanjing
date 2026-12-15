#include "BudAnchor.h"
#include "CandidateExport.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
constexpr float EPS = 1e-7f;
bool finite(glm::vec3 v) { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z); }
struct Triangle { const ModelVertex &a, &b, &c; };
Triangle triangle(const std::vector<CpuMesh>& meshes, std::size_t m, std::size_t t)
{
    if (m >= meshes.size()) throw std::runtime_error("Anchor mesh index invalid");
    const auto& mesh = meshes[m];
    if (t >= mesh.indices.size()/3) throw std::runtime_error("Anchor triangle index invalid");
    return {mesh.vertices.at(mesh.indices[t*3]),mesh.vertices.at(mesh.indices[t*3+1]),mesh.vertices.at(mesh.indices[t*3+2])};
}
glm::vec3 tangent(glm::vec3 hint, glm::vec3 normal)
{
    if (!finite(hint)) throw std::runtime_error("Anchor direction is non-finite");
    const auto projected = hint-glm::dot(hint,normal)*normal;
    const float length = glm::length(projected);
    if (!std::isfinite(length)||length<EPS) throw std::runtime_error("Anchor hint is parallel to normal; choose another hint");
    return projected/length;
}
}
BudAnchor BudAnchors::evaluate(const std::vector<CpuMesh>& meshes, BudAnchor anchor)
{
    const auto w=anchor.barycentric;
    if (!finite(w)||std::abs(w.x+w.y+w.z-1.f)>1e-4f||glm::any(glm::lessThan(w,glm::vec3(-1e-6f)))||
        glm::any(glm::greaterThan(w,glm::vec3(1.000001f)))) throw std::runtime_error("Invalid anchor barycentric weights");
    // 消除仅由数值舍入产生的微小负权重，再统一归一化。
    anchor.barycentric=glm::max(w,glm::vec3(0));
    anchor.barycentric/=anchor.barycentric.x+anchor.barycentric.y+anchor.barycentric.z;
    const auto tr=triangle(meshes,anchor.meshIndex,anchor.triangleIndex);
    const auto geometric=glm::cross(tr.b.position-tr.a.position,tr.c.position-tr.a.position);
    if (!finite(geometric)||glm::length(geometric)<1e-12f) throw std::runtime_error("Degenerate anchor triangle");
    const auto b=anchor.barycentric;
    anchor.localPosition=b.x*tr.a.position+b.y*tr.b.position+b.z*tr.c.position;
    auto normal=b.x*tr.a.normal+b.y*tr.b.normal+b.z*tr.c.normal;
    if (!finite(normal)||glm::length(normal)<EPS) normal=geometric;
    if (glm::dot(normal,geometric)<=0)
        throw std::runtime_error("Interpolated normal opposes triangle winding; choose another surface point");
    anchor.surfaceNormal=glm::normalize(normal);
    if (!finite(anchor.localPosition)||!finite(anchor.surfaceNormal)) throw std::runtime_error("Invalid evaluated anchor surface");
    anchor.branchDirection=tangent(anchor.directionHint,anchor.surfaceNormal);
    return anchor;
}
std::optional<BudAnchor> BudAnchors::raycast(const std::vector<CpuMesh>& meshes,
                                             const Picking::Ray& worldRay, const glm::mat4& model)
{
    const float determinant=glm::determinant(model);
    if (!std::isfinite(determinant)||std::abs(determinant)<1e-12f) throw std::runtime_error("Invalid tree transform for raycast");
    const auto inverse=glm::inverse(model);
    const auto origin4=inverse*glm::vec4(worldRay.origin,1);
    const auto rawDirection=glm::mat3(inverse)*worldRay.direction;
    if (!std::isfinite(origin4.w)||std::abs(origin4.w)<EPS||!finite(rawDirection)||glm::length(rawDirection)<EPS)
        throw std::runtime_error("Invalid local tree ray");
    const auto origin=glm::vec3(origin4)/origin4.w;
    const auto direction=glm::normalize(rawDirection);
    if (!finite(origin)) throw std::runtime_error("Invalid local ray origin");
    float nearest=std::numeric_limits<float>::max();
    std::optional<BudAnchor> result;
    for (std::size_t m=0;m<meshes.size();++m) {
        for (std::size_t t=0;t<meshes[m].indices.size()/3;++t) {
            const auto tr=triangle(meshes,m,t);
            const auto e1=tr.b.position-tr.a.position, e2=tr.c.position-tr.a.position;
            const auto cross=glm::cross(direction,e2);
            const float det=glm::dot(e1,cross);
            // 双面 Möller–Trumbore，不按法线朝向跳过近处表面。
            if (!std::isfinite(det)||std::abs(det)<1e-12f) continue;
            const auto delta=origin-tr.a.position;
            const float u=glm::dot(delta,cross)/det;
            const auto q=glm::cross(delta,e1);
            const float v=glm::dot(direction,q)/det;
            const float distance=glm::dot(e2,q)/det;
            if (!std::isfinite(u)||!std::isfinite(v)||!std::isfinite(distance)||u<0||v<0||u+v>1||distance<=0||distance>=nearest) continue;
            BudAnchor candidate;
            candidate.meshIndex=m;candidate.triangleIndex=t;candidate.barycentric={1-u-v,u,v};
            // 使用插值法线选一个不平行的初始提示；这不是最终枝条方向。
            auto normal=(1-u-v)*tr.a.normal+u*tr.b.normal+v*tr.c.normal;
            if (!finite(normal)||glm::length(normal)<EPS) normal=glm::cross(e1,e2);
            normal=glm::normalize(normal);
            candidate.directionHint=std::abs(normal.y)<0.9f?glm::vec3(0,1,0):glm::vec3(1,0,0);
            nearest=distance;result=candidate;
        }
    }
    if (result) return evaluate(meshes,*result);
    return std::nullopt;
}
void BudAnchors::rotateDirection(BudAnchor& anchor, float degrees)
{
    anchor.branchDirection=glm::normalize(glm::mat3(glm::rotate(glm::mat4(1),glm::radians(degrees),anchor.surfaceNormal))*anchor.branchDirection);
    anchor.directionHint=anchor.branchDirection;
}
std::string BudAnchors::geometrySignature(const std::vector<CpuMesh>& meshes)
{
    // 有序位置、法线、索引的 FNV-1a 签名用于拒绝过期引用，不作为安全校验。
    std::uint64_t hash=14695981039346656037ull;
    auto word=[&](std::uint32_t v) { for (unsigned i=0;i<4;++i) { hash^=(v>>(i*8))&255;hash*=1099511628211ull; } };
    auto scalar=[&](float f) {std::uint32_t bits;std::memcpy(&bits,&f,4);word(bits);};
    word(static_cast<std::uint32_t>(meshes.size()));
    for (const auto& mesh:meshes) {
        word(static_cast<std::uint32_t>(mesh.vertices.size()));word(static_cast<std::uint32_t>(mesh.indices.size()));
        for (const auto& v:mesh.vertices) for (int i=0;i<3;++i) {scalar(v.position[i]);scalar(v.normal[i]);}
        for (auto index:mesh.indices) word(index);
    }
    std::ostringstream out;out<<std::hex<<hash;return out.str();
}
std::vector<BudAnchor> BudAnchors::load(const std::filesystem::path& path,const std::vector<CpuMesh>& meshes)
{
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open anchor configuration: "+path.u8string());
    std::string header,signature;
    if (!(in>>header>>signature)||header!="TREE_ANCHORS_V1"||signature!=geometrySignature(meshes))
        throw std::runtime_error("Anchor schema/geometry signature mismatch: "+path.u8string());
    std::vector<BudAnchor> anchors;std::set<unsigned> ids;
    while (in>>std::ws && in.peek()!=std::char_traits<char>::eof()) {
        BudAnchor a;
        if (!(in>>a.id>>a.meshIndex>>a.triangleIndex>>a.barycentric.x>>a.barycentric.y>>a.barycentric.z
              >>a.directionHint.x>>a.directionHint.y>>a.directionHint.z)||a.id==0||a.id>1000000||!ids.insert(a.id).second)
            throw std::runtime_error("Malformed/duplicate anchor entry: "+path.u8string());
        try { anchors.push_back(evaluate(meshes,a)); }
        catch (const std::exception& error) { throw std::runtime_error("Invalid anchor "+std::to_string(a.id)+" in "+path.u8string()+": "+error.what()); }
    }
    std::cout<<"Anchor configuration validated: count="<<anchors.size()<<", signature="<<signature<<std::endl;
    return anchors;
}
void BudAnchors::save(const std::filesystem::path& path,const std::vector<CpuMesh>& meshes,const std::vector<BudAnchor>& anchors)
{
    std::set<unsigned> ids;
    for (const auto& a:anchors) { if (!a.id||!ids.insert(a.id).second) throw std::runtime_error("Duplicate/zero anchor ID");evaluate(meshes,a); }
    std::ostringstream out;
    out<<"TREE_ANCHORS_V1 "<<geometrySignature(meshes)<<'\n'<<std::setprecision(std::numeric_limits<float>::max_digits10);
    for (const auto& a:anchors) out<<a.id<<' '<<a.meshIndex<<' '<<a.triangleIndex<<' '<<a.barycentric.x<<' '<<a.barycentric.y<<' '<<a.barycentric.z
                                 <<' '<<a.directionHint.x<<' '<<a.directionHint.y<<' '<<a.directionHint.z<<'\n';
    if (!out) throw std::runtime_error("Anchor serialization failed: "+path.u8string());
    replaceCandidateFile(path,out.str());
    std::cout<<"Anchors exported: "<<path<<", count="<<anchors.size()<<std::endl;
}
void BudAnchors::print(const BudAnchor& a)
{
    auto vec=[](glm::vec3 v){std::cout<<'('<<v.x<<','<<v.y<<','<<v.z<<')';};
    std::cout<<"Candidate anchor: id="<<a.id<<", mesh="<<a.meshIndex<<", triangle="<<a.triangleIndex<<", barycentric=";vec(a.barycentric);
    std::cout<<", localPosition=";vec(a.localPosition);std::cout<<", surfaceNormal=";vec(a.surfaceNormal);
    std::cout<<", branchDirection=";vec(a.branchDirection);std::cout<<std::endl;
}
