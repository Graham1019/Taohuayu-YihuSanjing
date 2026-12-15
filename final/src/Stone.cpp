#include "Grove.hpp"
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace grove {
namespace {
// One indexed shell, no overlay at the letter faces. See tools/stone/bake.py.
// The file stores little-endian xyz+depth float tuples followed by u32 indices.
struct Header {
    char signature[8];
    std::uint32_t vertices, indices, checksum;
};
static_assert(sizeof(float)==4 && sizeof(Header)==20, "Stone requires binary32");
using Point = std::array<float,4>;

void check(bool pass, const char* message) {
    if (!pass) throw std::runtime_error(message);
}
template<class T>
void readArray(std::ifstream& file, std::vector<T>& data, std::uint32_t& hash) {
    const auto size = data.size()*sizeof(T);
    auto* bytes = reinterpret_cast<char*>(data.data());
    check(bool(file.read(bytes,static_cast<std::streamsize>(size))), "Truncated spring.stone");
    for (std::size_t i=0;i<size;++i)
        hash=(hash^static_cast<unsigned char>(bytes[i]))*16777619u;
}
}

Mesh makeStone(const std::filesystem::path& assetDir) {
    std::ifstream file(assetDir/"stone"/"spring.stone", std::ios::binary);
    Header hdr{};
    check(bool(file.read(reinterpret_cast<char*>(&hdr),sizeof(hdr))), "Cannot read stone/spring.stone");
    check(!std::memcmp(hdr.signature,"GROVEST1",8) && hdr.vertices>=4 && hdr.vertices<=300000 &&
          hdr.indices==6*(hdr.vertices-2), "Invalid stone format or topology count");
    std::vector<Point> positions(hdr.vertices);
    Mesh mesh;
    mesh.indices.resize(hdr.indices);
    std::uint32_t hash=2166136261u;
    readArray(file,positions,hash);
    readArray(file,mesh.indices,hash);
    check(hash==hdr.checksum && file.peek()==std::ifstream::traits_type::eof(), "Damaged spring.stone");
    mesh.vertices.reserve(positions.size());
    for (auto& v : positions) {
        const glm::vec3 p(v[0],v[1],v[2]);
        check(glm::dot(p,p)<16.f && v[3]>=0 && v[3]<=.02801f, "Invalid stone vertex");
        mesh.vertices.push_back({p,glm::vec3(0),{p.x,p.y},{.431f,.444f,.463f},Stone,v[3]});
    }
    for (std::size_t i=0;i<mesh.indices.size();i+=3) {
        auto& a=mesh.vertices.at(mesh.indices[i]);
        auto& b=mesh.vertices.at(mesh.indices[i+1]);
        auto& c=mesh.vertices.at(mesh.indices[i+2]);
        // Weight by sqrt(area) to avoid either large flat triangles or tiny
        // slivers disproportionately influencing the rim's shading normal.
        glm::vec3 n=glm::cross(b.p-a.p,c.p-a.p);
        float area=glm::length(n);
        check(area>1e-10f, "Degenerate stone triangle");
        n/=std::sqrt(area);
        a.n+=n; b.n+=n; c.n+=n;
    }
    for (auto& v : mesh.vertices) {
        check(glm::dot(v.n,v.n)>1e-12f, "Unreferenced stone vertex");
        v.n=glm::normalize(v.n);
    }
    return mesh;
}
}
