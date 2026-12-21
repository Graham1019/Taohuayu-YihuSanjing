// Exercise the production reader both on real deliverables and on deliberately
// damaged temporary copies. No OpenGL, writable source tree or Blender required.
#include "Model.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
namespace fs=std::filesystem;
namespace {
using Bytes=std::vector<unsigned char>;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
Bytes read(const fs::path& f){
    std::ifstream input(f,std::ios::binary|std::ios::ate);
    check(bool(input),"fixture input");
    Bytes b(size_t(input.tellg()));
    input.seekg(0);
    check(bool(input.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))),"fixture truncated");
    return b;
}
void write(const fs::path& f,const Bytes& b){
    std::ofstream out(f,std::ios::binary);
    check(bool(out.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()))),"temporary copy");
}
template<class T> void put(Bytes& b,size_t p,T x){
    check(p+sizeof(T)<=b.size(),"fixture offset");
    std::memcpy(b.data()+p,&x,sizeof(T));
}
uint32_t crc(const Bytes& b,size_t first){
    uint32_t c=~0u;
    for(size_t i=first;i<b.size();++i){
        c^=b[i];
        for(int j=0;j<8;j++)c=(c>>1)^((c&1u)?0xedb88320u:0u);
    }
    return ~c;
}
struct Scratch {
    fs::path root;
    Scratch(){
        root=fs::temp_directory_path()/
            fs::u8path("WL1 复核 "+std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
        check(fs::create_directory(root),"cannot reserve a fresh directory");
    }
    ~Scratch(){std::error_code ec;fs::remove_all(root,ec);}
};
unsigned rejected=0;
template<class F> void reject(F test,const char* needle){
    try{test();}
    catch(const std::runtime_error& e){
        check(std::strstr(e.what(),needle)!=nullptr,std::string("wrong diagnostic ")+e.what());
        ++rejected;
        return;
    }
    throw std::runtime_error(std::string("unexpectedly accepted ")+needle);
}
void damaged(const fs::path& root){
    Scratch d;
    wl::Model m;m.studioRoot=d.root;
    auto panel=read(root/"panel/lotus-crest.wlm");
    auto asset=d.root/"proof.wlm";
    write(asset,panel);
    auto mesh=wl::loadStudioMesh(m,"proof");
    const size_t nv=mesh.vertices.size(),ni=mesh.indices.size(),nt=mesh.studioTangents.size();
    const uint64_t key=mesh.studioKey;
    auto bad=[&](Bytes b,const char* reason,bool recalc=false){
        if(recalc)put(b,16,crc(b,44));
        write(asset,b);
        reject([&]{wl::appendStudio(m,mesh,"proof",{2,1,3});},reason);
        check(mesh.studioKey==key&&mesh.vertices.size()==nv&&mesh.indices.size()==ni&&
              mesh.studioTangents.size()==nt,"partial append on error");
    };
    auto t=panel;t.pop_back();bad(t,"file size");
    t=panel;t[4]=96;bad(t,"version");
    t=panel;t[47]^=1;bad(t,"CRC");
    t=panel;put(t,28,-std::numeric_limits<float>::infinity());bad(t,"local bounds");
    t=panel;put(t,32,111.f);bad(t,"loose bounds");
    t=panel;put(t,t.size()-4,uint32_t(nv));bad(t,"index",true);
    t=panel;put(t,44+(nv-1)*40+20,std::numeric_limits<float>::quiet_NaN());bad(t,"invalid vertex",true);
    t=panel;t[44+18]=31;bad(t,"invalid vertex",true);
    t=panel;t[44+39]=0;bad(t,"invalid vertex",true);
    reject([&]{wl::loadStudioMesh(m,"bad//part");},"asset id");
    reject([&]{wl::appendStudio(m,mesh,"proof",{},wl::vec2(.5f,0));},"orthonormal");
    {
        auto sheets=wl::loadSwatches(root);
        check(sheets.size()==size_t(4)*wl::swatchSide*wl::swatchSide*wl::swatchCount,"swatch stack");
        auto a=read(root/"coats.bin"),b=read(root/"scales.bin");
        auto test=[&]{wl::loadSwatches(d.root);};
        write(d.root/"coats.bin",a);
        reject(test,"scales.bin");
        write(d.root/"scales.bin",b);
        reject(test,"bay.bin");
        auto c=read(root/"bay.bin");
        constexpr size_t layer=4*wl::swatchSide*wl::swatchSide;
        check(std::equal(c.begin()+16,c.end(),sheets.begin()+(wl::finishCount+wl::fishPatterns)*layer),"east bay layer order");
        auto light=read(root/"porch.bin");
        check(std::equal(light.begin()+16,light.end(),sheets.end()-wl::porchCount*layer),"porch layer order");
        // Guard the surface shader's layer numbers. The lower east roof
        // sees the storey above it. Both tea-room positions see open sky
        // overhead, but only its lip sees the bright ground looking down.
        static_assert(wl::swatchCount-wl::porchCount==25 && wl::porchCount==13);
        auto sector=[&](int slot,int from,int to,int channel){
            constexpr int side=wl::swatchSide;
            double sum=0.;
            for(int y=from;y<to;++y)for(int x=0;x<side;++x)
                sum+=sheets[slot*layer+(y*side+x)*4+channel];
            return sum/(side*(to-from));
        };
        constexpr int n=wl::swatchSide;
        check(sector(30,n-8,n,3)<8 && sector(31,n-8,n,3)>247,"upper storey and east lip");
        check(sector(32,n-8,n,3)>247 && sector(33,n-8,n,3)>247,"tea-room sky");
        check(sector(30,n/2,n,3)>sector(27,n/2,n,3)+25,"east roof vs porch column");
        check(sector(33,0,n/4,0)>sector(32,0,n/4,0)+6,"tea slope vs exposed lip");
        check(sector(34,n-8,n,3)<8 && sector(35,n-8,n,3)>247,"upper storey and north lip");
        check(sector(34,n/2,n,3)>sector(30,n/2,n,3)+5,"north and east eave orientation");
        check(sector(35,0,n/4,0)>sector(34,0,n/4,0)+6,"north slope vs exposed lip");
        check(sector(36,n-8,n,3)>247 && sector(37,n-8,n,3)>247,"gable zenith");
        check(sector(37,n/2,n,3)>sector(36,n/2,n,3)+18,"open east vs sheltered west gable");
        write(d.root/"bay.bin",c);
        reject(test,"porch.bin");
        // Matching checksums cannot make an old, incomplete stack usable.
        for(uint32_t layers:{5u,9u,11u}){
            Bytes old(light.begin(),light.begin()+16+layers*layer);
            put(old,8,layers);put(old,12,crc(old,16));
            write(d.root/"porch.bin",old);
            reject(test,"porch.bin");
        }
        light.back()^=2;write(d.root/"porch.bin",light);
        reject(test,"porch.bin");
        c.back()^=128;write(d.root/"bay.bin",c);
        reject(test,"bay.bin");
        b.back()^=4;write(d.root/"scales.bin",b);
        reject(test,"scales.bin");
        a[4]^=8;write(d.root/"coats.bin",a);
        reject(test,"coats.bin");
    }
    {
        check(wl::loadShoots(root).size()==wl::shootBytes(),"foliage extent");
        auto test=[&]{wl::loadShoots(d.root);};
        reject(test,"dawn.bin");
        auto pack=read(root/"dawn.bin");
        pack[12]^=1;write(d.root/"dawn.bin",pack);
        reject(test,"dawn.bin");
        pack[12]^=1;pack.back()^=4;write(d.root/"dawn.bin",pack);
        reject(test,"dawn.bin");
    }
    m.add(std::move(mesh));
    auto& stream=m.batches.front().mesh.studioLight;
    auto load=[&]{wl::loadDaylight(m,true);};
    reject(load,"Missing indirect");
    auto file=d.root/"daylight.bin";
    Bytes lamp(32+nv*4,0);
    put(lamp,0,0x31424c57u);put(lamp,4,1u);put(lamp,8,128u);put(lamp,12,4u);
    put(lamp,16,key);put(lamp,24,uint32_t(nv));lamp[32]=137;
    put(lamp,28,crc(lamp,32));write(file,lamp);
    load();check(stream.size()==nv&&stream[0].x==137,"valid lighting skipped");
    stream[0].x=23;
    auto invalid=[&](const Bytes& bytes,const char* why){
        write(file,bytes);reject(load,why);
        check(stream.size()==nv&&stream[0].x==23,"partial light changes");
    };
    t=lamp;t.back()^=42;invalid(t,"lighting block");
    t=lamp;t.push_back(0);invalid(t,"Excess");
    t=lamp;put(t,16,key^uint64_t(361));invalid(t,"disagree");
    t=lamp;put(t,24,uint32_t(0));invalid(t,"lighting span");
    t=lamp;put(t,4,2u);t.insert(t.end(),lamp.begin()+16,lamp.end());invalid(t,"lighting span");
    t=lamp;put(t,8,0u);invalid(t,"lighting header");
    // Both streams must validate before any cached samples are replaced.
    auto& batch=m.batches.front();
    auto& secondary=batch.mesh.studioCourt;
    batch.courtReceiver=true;
    write(file,lamp);
    const auto next=d.root/"court.bin";
    reject(load,"Missing court");
    check(stream[0].x==23&&secondary.empty(),"partial installation on missing court stream");
    auto court=lamp;put(court,0,0x31524c57u);
    court[32]=45;put(court,28,crc(court,32));
    write(next,court);load();
    check(stream[0].x==137&&secondary.size()==nv&&secondary[0].x==45,"court lights not separated");
    stream[0].x=16;secondary[0].x=32;
    auto corrupt=[&](const Bytes& bytes,const char* why){
        write(next,bytes);reject(load,why);
        check(stream[0].x==16&&secondary[0].x==32,"lighting changed on bad court transfer");
    };
    corrupt(lamp,"lighting header");
    t=court;t.back()^=7;corrupt(t,"lighting block");
    t=court;t.push_back(1);corrupt(t,"Excess");
    t=court;put(t,16,key^uint64_t(1));corrupt(t,"disagree");
    t=court;put(t,4,2u);t.insert(t.end(),court.begin()+16,court.end());corrupt(t,"lighting span");
    t=court;put(t,24,9000001u);corrupt(t,"lighting span");
    std::cout<<"Invalid WLM, WLT, WLB and WLR samples rejected "<<rejected<<"\n";
}
void inventory(const fs::path& root){
    wl::Model m;m.studioRoot=root;
    std::map<std::string,std::array<uint64_t,3>> totals;
    for(const auto& file:fs::recursive_directory_iterator(root)){
        if(file.path().extension()!=".wlm")continue;
        auto path=file.path().lexically_relative(root);
        auto id=path.replace_extension().generic_string();
        auto mesh=wl::loadStudioMesh(m,id);
        auto& n=totals[path.begin()->string()];++n[0];n[1]+=mesh.vertices.size();n[2]+=mesh.indices.size()/3;
        for(size_t i=0;i<mesh.indices.size();i+=3){
            const auto& a=mesh.vertices[mesh.indices[i]];
            const auto& b=mesh.vertices[mesh.indices[i+1]];
            const auto& c=mesh.vertices[mesh.indices[i+2]];
            check(a.kind==b.kind&&a.kind==c.kind&&a.part==b.part&&a.part==c.part,id+" mixed triangle");
            auto n=glm::cross(glm::dvec3(b.p)-glm::dvec3(a.p),glm::dvec3(c.p)-glm::dvec3(a.p));
            check(glm::length(n)>1.e-11,id+" collapsed");
            check(glm::dot(n,glm::dvec3(a.n+b.n+c.n))>=-.031*glm::length(n),id+" opposed");
            auto u=glm::dvec2(a.uv)-glm::dvec2(b.uv),v=glm::dvec2(c.uv)-glm::dvec2(b.uv);
            check(std::abs(u.x*v.y-u.y*v.x)>1.e-14,id+" flat UV");
            if(a.kind<32)for(size_t j=i;j<i+3;++j)
                check(std::abs(int(mesh.studioTangents.at(mesh.indices[j]).w))==127,id+" bad bitangent");
        }
    }
    for(auto& entry:totals){
        auto& v=entry.second;
        std::cout<<entry.first<<" meshes "<<v[0]<<" vertices "<<v[1]<<" triangles "<<v[2]<<"\n";
    }
    for(auto name:{"architecture","botany","bridges","lakeside","panel"})
        check(totals[name][0]!=0,std::string("missing ")+name);
}
}
int main(int argc,char** argv){
    try{
        if(argc<2||argc>3)return 2;
        auto root=fs::u8path(argv[1]);
        damaged(root/"studio");
        inventory(root/"studio");
        if(argc==3&&std::string(argv[2])=="--meshes-only")return 0;
        wl::Model m;
        wl::geography(m,root);
        wl::architecture(m);
        wl::villaArchitecture(m);
        wl::loadDaylight(m,true);
        unsigned court=0;
        for(auto& b:m.batches)if(b.mesh.studioKey&&!b.mesh.studioTangents.empty()){
            check(b.mesh.vertices.size()==b.mesh.studioLight.size(),"missing daylight span");
            const auto& extra=b.mesh.studioCourt;
            if(!b.courtReceiver){check(extra.empty(),"unexpected court receiver");continue;}
            check(extra.size()==b.mesh.vertices.size(),"missing court span");
            std::array<uint64_t,4> sums{};
            for(auto sample:extra)for(int k=0;k<4;++k)sums[k]+=sample[k];
            check(sums[0]>sums[2]&&sums[1]>0&&sums[2]>0&&sums[3]>0,"court field directions");
            ++court;
        }
        check(court==4,"unexpected court group count");
        return 0;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<"\n";return 1;
    }
}
