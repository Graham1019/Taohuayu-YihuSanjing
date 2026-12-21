#include "Model.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#if defined(__aarch64__) && defined(__ARM_FEATURE_CRC32) && !defined(WL_PORTABLE_CRC)
#include <arm_acle.h>
#endif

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
// WLM, WLT and WLB use the same reflected IEEE CRC-32 as the cooker.
// These files total hundreds of MiB. Process complete little-endian words
// on the scenery worker. memcpy is intentional: offsets can be unaligned.
uint32_t digest(const unsigned char* bytes,size_t length){
    uint32_t c=~0u;
#if defined(__aarch64__) && defined(__ARM_FEATURE_CRC32) && !defined(WL_PORTABLE_CRC)
    while(length>=8){
        uint64_t block;
        std::memcpy(&block,bytes,8);
        c=__crc32d(c,block);
        bytes+=8;length-=8;
    }
    for(size_t i=0;i<length;++i)c=__crc32b(c,bytes[i]);
#else
    // x86's SSE4.2 instruction uses CRC-32C. Keep the IEEE polynomial
    // and advance eight bytes at once with a small table on those systems.
    static const auto lut=[](){
        std::array<std::array<uint32_t,256>,8> table{};
        for(uint32_t i=0;i<256;++i){
            uint32_t next=i;
            for(auto& block:table){
                for(int j=0;j<8;++j)next=(next>>1)^((next&1)?0xedb88320u:0u);
                block[i]=next;
            }
        }
        return table;
    }();
    while(length>=8){
        uint32_t a,b;
        std::memcpy(&a,bytes,4);std::memcpy(&b,bytes+4,4);
        a^=c;
        c=lut[7][a&255]^lut[6][(a>>8)&255]^lut[5][(a>>16)&255]^lut[4][a>>24]^
          lut[3][b&255]^lut[2][(b>>8)&255]^lut[1][(b>>16)&255]^lut[0][b>>24];
        bytes+=8;length-=8;
    }
    for(size_t i=0;i<length;++i)c=lut[0][(c^bytes[i])&255]^(c>>8);
#endif
    return ~c;
}
}
std::vector<unsigned char> loadSwatches(const std::filesystem::path& root){
    constexpr size_t layer=4*swatchSide*swatchSide;
    std::vector<unsigned char> data(layer*swatchCount);
    auto read=[&](const char* name,size_t offset,size_t count){
        std::ifstream file(root/name,std::ios::binary);
        std::array<uint32_t,4> h{};
        auto dst=data.data()+offset*layer;
        if(!file.read(reinterpret_cast<char*>(h.data()),sizeof h)||h[0]!=0x31544c57u||
            h[1]!=swatchSide||h[2]!=count||!file.read(reinterpret_cast<char*>(dst),layer*count)||
            file.peek()!=EOF||digest(dst,layer*count)!=h[3])
            throw std::runtime_error(std::string("Invalid studio material library ")+name);
    };
    read("coats.bin",0,finishCount);
    read("scales.bin",finishCount,fishPatterns);
    read("bay.bin",finishCount+fishPatterns,bayCount);
    read("porch.bin",finishCount+fishPatterns+bayCount,porchCount);
    return data;
}
std::vector<unsigned char> loadShoots(const std::filesystem::path& root){
    std::ifstream file(root/"dawn.bin",std::ios::binary);
    std::array<uint32_t,7> h{};
    std::vector<unsigned char> data(shootBytes());
    if(!file.read(reinterpret_cast<char*>(h.data()),sizeof h)||h[0]!=0x32464c57u||
       h[1]!=spraySide||h[2]!=sprayLayers||h[3]!=sprayMips||h[4]!=cortexSide||
       h[5]!=cortexLayers||
       !file.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size()))||
       file.peek()!=EOF||digest(data.data(),data.size())!=h[6])
        throw std::runtime_error("Invalid foliage, bark or bed in dawn.bin");
    return data;
}
void appendStudio(const Model& model,Mesh& mesh,const std::string& id,vec3 origin,vec2 axis){
    const auto fail=[&](const std::string& why){throw std::runtime_error("West Lake "+id+": "+why);};
    if(id.empty()||id.front()=='/'||id.back()=='/'||id.find("//")!=std::string::npos||
       id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-/")!=std::string::npos)
        fail("invalid asset id");
    if(model.studioRoot.empty())fail("asset directory unset");
    if(!(std::abs(dot(axis,axis)-1)<=1.e-4f) || !std::isfinite(dot(origin,origin)))fail("frame must be orthonormal");
    std::ifstream input(model.studioRoot/(id+".wlm"),std::ios::binary|std::ios::ate);
    if(!input)fail("missing studio mesh");
    auto bytes=input.tellg();input.seekg(0);
    Header h{};
    if(!input.read(reinterpret_cast<char*>(&h),sizeof h) || std::memcmp(h.magic,"WLM1",4) ||
       h.stride!=sizeof(Cooked)||!h.vertices||h.vertices>8000000||h.indices%3||!h.indices||h.indices>36000000)
        fail("mesh version or counts");
    if(mesh.vertices.size()>std::numeric_limits<uint32_t>::max()-h.vertices)fail("merged index limit");
    for(int j=0;j<3;++j)
        if(!(h.lo[j]>=-12000.f&&h.lo[j]<=h.hi[j]&&h.hi[j]<=12000.f))fail("local bounds");
    size_t offset=sizeof(Cooked)*h.vertices,expected=offset+sizeof(uint32_t)*h.indices;
    if(bytes!=std::streampos(sizeof h+expected))fail("file size");
    std::vector<unsigned char> data(expected);
    if(!input.read(reinterpret_cast<char*>(data.data()),std::streamsize(expected))||
       digest(data.data(),expected)!=h.crc)fail("payload CRC");
    const auto basis=[&](vec3 p){return vec3(p.x*axis.x-p.z*axis.y,p.y,p.z*axis.x+p.x*axis.y);};
    // Some users re-export a single edited panel into a running preview.
    // Do not strand a prefix of that panel or its key in a shared batch
    // when a later vertex, index or semantic fails validation.
    struct Append {
        Mesh& m;
        size_t v,i,t;
        uint64_t key;
        bool keep=false;
        ~Append(){
            if(!keep){
                m.vertices.resize(v);m.indices.resize(i);
                m.studioTangents.resize(t);m.studioKey=key;
            }
        }
    } append{mesh,mesh.vertices.size(),mesh.indices.size(),mesh.studioTangents.size(),mesh.studioKey};
    const auto start=uint32_t(mesh.vertices.size());
    // Indexing, paint and the local frame identify the optional near-field
    // stream. Round placement below visible precision for cross-compiler use.
    auto mix=[&](uint32_t value){
        if(!mesh.studioKey)mesh.studioKey=0xcbf29ce484222325ull;
        mesh.studioKey=(mesh.studioKey^value)*0x100000001b3ull;
    };
    mix(start);mix(h.crc);
    for(int i=0;i<3;++i)mix(uint32_t(std::lround(origin[i]*100)));
    for(int i=0;i<2;++i)mix(uint32_t(std::lround(axis[i]*10000)));
    if(!start)mesh.vertices.reserve(h.vertices);
    if(mesh.indices.empty())mesh.indices.reserve(h.indices);
    auto& ts=mesh.studioTangents;
    vec3 lower(12000),upper(-12000);
    for(unsigned i=0;i<h.vertices;++i){
        Cooked v;
        std::memcpy(&v,&data[i*sizeof(Cooked)],sizeof v);
        vec3 p{v.xyz[0],v.xyz[1],v.xyz[2]};
        vec3 n=vec3(v.normal[0],v.normal[1],v.normal[2])*(1.f/32767);
        vec3 t=vec3(v.tangent[0],v.tangent[1],v.tangent[2])*(1.f/127);
        for(int j=0;j<3;++j)if(!(h.lo[j]<=p[j]&&p[j]<=h.hi[j]))fail("bounds");
        lower=glm::min(lower,p);upper=glm::max(upper,p);
        if(!std::isfinite(v.uv[0])||!std::isfinite(v.uv[1])||!std::isfinite(v.part)||
           std::abs(dot(n,n)-1)>.001f||std::abs(dot(t,n))>.014f||std::abs(dot(t,t)-1)>.017f||
           std::abs(int(v.tangent[3]))!=127||v.kind>63||(v.kind>Glazing&&v.kind<Foliage)||
           v.zero||v.rgb[3]!=255)fail("invalid vertex");
        vec3 color=vec3(v.rgb[0],v.rgb[1],v.rgb[2])*(1.f/255);
        // The packed displacement of the two evaluated snow poses is a
        // vector in asset space. Its sign and frame must follow this chair.
        if(v.kind==Snowdrift && v.part==337.f)color=vec3(.5f)+basis(color-vec3(.5f));
        if(v.kind<32||v.kind==56||(v.kind==32&&v.part>=2&&v.part<4)||
           (v.kind==38&&v.uv[0]>=2&&v.uv[0]<3)){
            if(ts.size()!=mesh.vertices.size())ts.resize(mesh.vertices.size(),glm::i8vec4(0));
            auto dir=glm::round(glm::clamp(basis(t),vec3(-1),vec3(1))*127.f);
            ts.emplace_back(int8_t(dir.x),int8_t(dir.y),int8_t(dir.z),v.tangent[3]);
        }
        mesh.vertices.push_back({origin+basis(p),basis(n),{v.uv[0],v.uv[1]},color,float(v.kind),v.part});
    }
    for(int j=0;j<3;++j)if(lower[j]!=h.lo[j]||upper[j]!=h.hi[j])fail("loose bounds");
    for(unsigned i=0;i<h.indices;++i){
        uint32_t index;
        std::memcpy(&index,&data[offset+4*i],4);
        if(index>=h.vertices)fail("index out of range");
        mesh.indices.push_back(start+index);
    }
    append.keep=true;
}
namespace {
using Receivers=std::unordered_map<uint64_t,Mesh*>;
using Lighting=std::vector<glm::u8vec4>;
using Changes=std::vector<std::pair<Lighting*,Lighting>>;

void readLighting(const std::filesystem::path& path,const Receivers& receivers,
                  Changes& changed,bool court,bool complete){
    std::ifstream f(path,std::ios::binary);
    if(!f){
        if(complete)throw std::runtime_error(court?"Missing court lighting stream":"Missing indirect lighting stream");
        std::cout<<"West Lake lighting pending "<<path.filename().string()<<' '<<receivers.size()<<std::endl;
        return;
    }
    const uint32_t magic=court?0x31524c57u:0x31424c57u; // WLR1 / WLB1
    uint32_t info[4];
    if(!f.read(reinterpret_cast<char*>(info),sizeof info)||info[0]!=magic||
       !info[1]||info[1]>2048||!info[2]||info[2]>2048||info[3]!=4)
        throw std::runtime_error("Invalid lighting header in "+path.filename().string());
    std::unordered_set<uint64_t> seen;
    const auto start=changed.size();
    for(unsigned j=0;j<info[1];++j){
        uint64_t key;
        uint32_t count,crc;
        if(!f.read(reinterpret_cast<char*>(&key),8)||!f.read(reinterpret_cast<char*>(&count),4)||
           !f.read(reinterpret_cast<char*>(&crc),4)||!count||count>8000000||!key||!seen.insert(key).second)
            throw std::runtime_error("Invalid lighting span in "+path.filename().string());
        Lighting bytes(count);
        if(!f.read(reinterpret_cast<char*>(bytes.data()),count*4)||
           digest(reinterpret_cast<unsigned char*>(bytes.data()),count*4)!=crc)
            throw std::runtime_error("Invalid lighting block in "+path.filename().string());
        auto iter=receivers.find(key);
        if(iter!=receivers.end()&&iter->second->vertices.size()==count){
            auto& target=court?iter->second->studioCourt:iter->second->studioLight;
            changed.emplace_back(&target,std::move(bytes));
        }
    }
    if(f.peek()!=EOF)throw std::runtime_error("Excess lighting data in "+path.filename().string());
    auto matched=changed.size()-start;
    if(complete&&(matched!=info[1]||matched!=receivers.size()))
        throw std::runtime_error("Lighting stream and scene disagree in "+path.filename().string());
    std::cout<<"West Lake "<<(court?"court":"daylight")<<" blocks "<<matched<<"/"<<receivers.size()
             <<" file "<<info[1]<<" samples "<<info[2]<<std::endl;
}
}
void loadDaylight(Model& m,bool complete){
    // Unbaked edits can run on the existing sky probes. A corrupt second
    // stream must not leave even the first stream partially installed.
    Receivers scene,court;
    for(auto& b:m.batches){
        auto& mesh=b.mesh;
        if(!mesh.studioKey||mesh.studioTangents.empty())continue;
        if(!scene.emplace(mesh.studioKey,&mesh).second)
            throw std::runtime_error("Ambiguous lighting group");
        if(b.courtReceiver)court.emplace(mesh.studioKey,&mesh);
    }
    Changes pending;
    pending.reserve(scene.size()+court.size());
    readLighting(m.studioRoot/"daylight.bin",scene,pending,false,complete);
    if(!court.empty())readLighting(m.studioRoot/"court.bin",court,pending,true,complete);
    for(auto& job:pending)job.first->swap(job.second);
}
Mesh loadStudioMesh(const Model& model,const std::string& id){
    Mesh result;
    appendStudio(model,result,id,vec3(0),vec2(1,0));
    return result;
}
// The roses and pots use the exact same placement, though only the roses
// move with the wind. Do not tag these vessels as the interactive teapot.
void carpPot(Model& m,vec2 feet,float y,float scale,float heading,int variant){
    auto& slot=m.planterGroup.at(size_t(variant));
    if(!slot){
        Group g;g.center=vec3(0,.154f,0);g.radius=.348f;g.lensReach=209.f;
        const float cuts[]={0.f,11.f,37.f,132.f};
        for(int level=0;level<3;level++){
            std::string id="lakeside/planter"+std::to_string(variant)+"-"+std::to_string(level);
            g.levels.push_back({loadStudioMesh(m,id),cuts[level],cuts[level+1],true});
        }
        m.groups.push_back(std::move(g));
        slot=m.groups.size();
    }
    float a=-.5f*heading;
    m.groups[slot-1].instances.push_back({vec4(feet.x,y,feet.y,scale),{0,std::sin(a),0,std::cos(a)},vec4(0)});
    m.walls.push_back({feet,feet,(variant==1?.224f:.201f)*scale,y,y+.307f*scale});
}
} // namespace wl
