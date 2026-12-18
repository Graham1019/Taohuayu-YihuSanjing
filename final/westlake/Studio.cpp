#include "Model.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>

// Cooked local prototypes, little endian on the macOS arm64 and Win64 targets.
// Stored data contains no native pointers, paths, padding or GL object names.
namespace wl {
namespace {
struct Header {
    char magic[4];uint32_t stride,vertices,indices,crc;
    float lo[3],hi[3];
};
struct Cooked {
    float xyz[3];
    int16_t normal[3];
    uint8_t kind,zero;
    float uv[2];
    uint8_t rgb[4];
    float part;
    int8_t tangent[4];
};
static_assert(sizeof(Header)==44 && sizeof(Cooked)==40);
uint32_t digest(const unsigned char* bytes,size_t length){
    static const auto lut=[](){
        std::array<uint32_t,256> table{};
        for(uint32_t i=0;i<256;++i){
            uint32_t c=i;
            for(int j=0;j<8;++j)c=(c>>1)^((c&1)?0xedb88320u:0u);
            table[i]=c;
        }
        return table;
    }();
    uint32_t c=~0u;
    for(size_t i=0;i<length;++i)c=lut[(c^bytes[i])&255]^(c>>8);
    return ~c;
}
}
void appendStudio(const Model& model,Mesh& mesh,const std::string& id,vec3 origin,vec2 axis){
    const auto fail=[&](const std::string& why){throw std::runtime_error("West Lake "+id+": "+why);};
    if(id.empty()||id.front()=='/'||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-/")!=std::string::npos)
        fail("invalid asset id");
    if(model.studioRoot.empty())fail("asset directory unset");
    if(std::abs(dot(axis,axis)-1)>1.e-4f)fail("frame must be orthonormal");
    std::ifstream input(model.studioRoot/(id+".wlm"),std::ios::binary|std::ios::ate);
    if(!input)fail("missing studio mesh");
    auto bytes=input.tellg();input.seekg(0);
    Header h{};
    if(!input.read(reinterpret_cast<char*>(&h),sizeof h) || std::memcmp(h.magic,"WLM1",4) ||
       h.stride!=sizeof(Cooked)||!h.vertices||h.vertices>8000000||h.indices%3||!h.indices||h.indices>36000000)
        fail("mesh version or counts");
    size_t offset=sizeof(Cooked)*h.vertices,expected=offset+sizeof(uint32_t)*h.indices;
    if(bytes!=std::streampos(sizeof h+expected))fail("file size");
    std::vector<unsigned char> data(expected);
    if(!input.read(reinterpret_cast<char*>(data.data()),std::streamsize(expected))||
       digest(data.data(),expected)!=h.crc)fail("payload CRC");
    const auto basis=[&](vec3 p){return vec3(p.x*axis.x-p.z*axis.y,p.y,p.z*axis.x+p.x*axis.y);};
    const auto start=uint32_t(mesh.vertices.size());
    mesh.vertices.reserve(std::max(size_t(start)+h.vertices,mesh.vertices.capacity()));
    auto& ts=mesh.studioTangents;
    for(unsigned i=0;i<h.vertices;++i){
        Cooked v;
        std::memcpy(&v,&data[i*sizeof(Cooked)],sizeof v);
        vec3 p{v.xyz[0],v.xyz[1],v.xyz[2]};
        vec3 n=vec3(v.normal[0],v.normal[1],v.normal[2])*(1.f/32767);
        vec3 t=vec3(v.tangent[0],v.tangent[1],v.tangent[2])*(1.f/127);
        for(int j=0;j<3;++j)if(!(std::abs(p[j])<=12000 && h.lo[j]<=p[j]&&p[j]<=h.hi[j]))fail("bounds");
        if(!std::isfinite(v.uv[0])||!std::isfinite(v.uv[1])||!std::isfinite(v.part)||
           std::abs(dot(n,n)-1)>.001f||std::abs(dot(t,n))>.014f||std::abs(dot(t,t)-1)>.017f||
           std::abs(int(v.tangent[3]))!=127||v.kind>63||v.zero||v.rgb[3]!=255)fail("invalid vertex");
        vec3 color=vec3(v.rgb[0],v.rgb[1],v.rgb[2])*(1.f/255);
        if(v.kind<32){
            if(ts.size()!=mesh.vertices.size())ts.resize(mesh.vertices.size(),glm::i8vec4(0));
            auto dir=glm::round(glm::clamp(basis(t),vec3(-1),vec3(1))*127.f);
            ts.emplace_back(int8_t(dir.x),int8_t(dir.y),int8_t(dir.z),v.tangent[3]);
        }
        mesh.vertices.push_back({origin+basis(p),basis(n),{v.uv[0],v.uv[1]},color,float(v.kind),v.part});
    }
    for(unsigned i=0;i<h.indices;++i){
        uint32_t index;
        std::memcpy(&index,&data[offset+4*i],4);
        if(index>=h.vertices)fail("index out of range");
        mesh.indices.push_back(start+index);
    }
}
Mesh loadStudioMesh(const Model& model,const std::string& id){
    Mesh result;
    appendStudio(model,result,id,vec3(0),vec2(1,0));
    return result;
}
} // namespace wl
