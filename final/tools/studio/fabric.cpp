// Re-evaluate the historical architecture checks on assembled, world-space
// floats. New WLM parts have also been checked in local space by the cooker.
// Separate prototype LODs never share an exact-face lookup table.
#include "West.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <tuple>
#include <unordered_map>

namespace {
namespace fs=std::filesystem;
using namespace glm;
using Point=std::array<float,3>;

struct Signature {
    std::array<Point,3> xyz;
    unsigned batch, face;
    bool operator<(const Signature& b)const{
        if(xyz!=b.xyz)return xyz<b.xyz;
        if(batch!=b.batch)return batch<b.batch;
        return face<b.face;
    }
};
// Vegetation prototypes can add procedural twigs to a cooked shaft.
// Only the prefix of that shared buffer actually belongs to the WLM.
struct Provenance {
    std::string id;
    size_t vertices=0;
};
struct Row {
    const wl::Batch *b;
    int group,level;
    Provenance source{};
    unsigned flat=0,uv=0,coincident=0,other=0,thin=0,opposed=0;
    unsigned tangents=0,bad=0,newUV=0,newOpposed=0;
    double least=1.e20;
    vec3 lo{1.e20f},hi{-1.e20f};
    const grove::Vertex& at(unsigned j)const{
        return b->mesh.vertices.at(b->mesh.indices.at(j));
    }
    bool exported(unsigned j)const{
        auto& m=b->mesh;
        auto i=m.indices[j];
        return (i<m.studioTangents.size()&&m.studioTangents[i].w!=0) ||
            (i<source.vertices);
    }
    dvec3 normal(unsigned j)const{
        dvec3 a=at(j).p;
        return cross(dvec3(at(j+1).p)-a,dvec3(at(j+2).p)-a);
    }
};
bool equalAttributes(const Row& a,unsigned j,const Row& b,unsigned k){
    for(int u=0;u<3;++u){
        auto& p=a.at(j+u);
        bool found=false;
        for(int v=0;v<3;++v){
            auto& q=b.at(k+v);
            if(p.p==q.p && p.kind==q.kind && p.part==q.part && p.n==q.n &&
               p.color==q.color && p.uv==q.uv)found=true;
        }
        if(!found)return false;
    }
    return true;
}
struct Summary {
    size_t duplicates=0;
    std::vector<Row> rows;
    std::vector<Signature> faces;
    std::ofstream fabric,layers,faults,attributes,orientations;
    std::unordered_map<uint64_t,Provenance> prototypes;
    void mapPrototypes(const wl::Model& model){
        for(auto& item:fs::recursive_directory_iterator(model.studioRoot/"botany")){
            auto p=item.path();
            if(!item.is_regular_file()||p.extension()!=".wlm")continue;
            std::string id="botany/"+p.stem().string();
            auto mesh=wl::loadStudioMesh(model,id);
            prototypes[mesh.studioKey]={id,mesh.vertices.size()};
        }
    }
    using Key=std::tuple<bool,int,float>;
    struct Counts {size_t faces=0,collapsed=0,uv=0,opposed=0;};
    std::map<Key,Counts> kinds;
    explicit Summary(const fs::path& dest):fabric(dest/"fabric.csv"),
        layers(dest/"coincident.csv"),faults(dest/"short_faces.csv"),attributes(dest/"attributes.csv"),
        orientations(dest/"orientations.csv"){
        orientations<<"id,face,source,kind,part,normal_dot,double_area,x,y,z,first_index\n";
        fabric<<"id,start_m,end_m,verts,triangles,zero_area,uv_zero,least_double_area,duplicate_positions,skinny,x0,y0,z0,x1,y1,z1,group,level,key,tangents,bad_vertex,other_batch,opposed,export_uv_zero,export_opposed,label,prototype,prefix_size\n";
        layers<<"batch,first_face,second_batch,repeated_face,kind0,kind1,part0,part1,face_dot,normal_dot,same_attributes,cx,cy,cz,area_m2,export_a,export_b\n";
        faults<<"id,local_face,kind,part,double_area,x0,y0,z0,x1,y1,z1,x2,y2,z2,export\n";
        attributes<<"export,kind,part,triangles,zero_area,uv_zero,opposed\n";
        for(auto* out:{&fabric,&layers,&faults,&attributes,&orientations})*out<<std::setprecision(12);
    }
    void visit(const wl::Batch& b,int group=-1,int level=-1){
        auto id=unsigned(rows.size());
        rows.push_back({&b,group,level});auto& row=rows.back();auto& m=b.mesh;
        auto key=prototypes.find(m.studioKey);
        if(key!=prototypes.end())row.source=key->second;
        if(m.indices.size()%3)throw std::runtime_error("Partial triangle");
        for(size_t i=0;i<m.vertices.size();++i){
            auto& v=m.vertices[i];
            row.lo=min(row.lo,v.p);row.hi=max(row.hi,v.p);
            if(!std::isfinite(dot(v.p,v.p)+dot(v.n,v.n)+dot(v.uv,v.uv)+
                     dot(v.color,v.color)+v.kind+v.part))throw std::runtime_error("Nonfinite vertex");
            bool t=i<m.studioTangents.size()&&m.studioTangents[i].w;
            if(t)++row.tangents;
            if(t&&(std::abs(length(v.n)-1.f)>.008f ||
               std::abs(dot(vec3(m.studioTangents[i])/127.f,v.n))>.021f))++row.bad;
        }
        for(unsigned j=0;j<m.indices.size();j+=3){
            auto& v=row.at(j);auto& w=row.at(j+1);auto& u=row.at(j+2);
            bool authored=row.exported(j);
            auto& count=kinds[Key(authored,int(v.kind),v.kind>=32?0.f:v.part)];++count.faces;
            dvec3 a=v.p,bp=w.p,c=u.p;
            dvec2 t=dvec2(w.uv)-dvec2(v.uv),s=dvec2(u.uv)-dvec2(v.uv);
            if(std::abs(t.x*s.y-t.y*s.x)<1.e-12){
                ++row.uv;++count.uv;if(authored)++row.newUV;
            }
            auto n=cross(bp-a,c-a);double area=length(n);
            row.least=std::min(row.least,area);
            if(area<=1.e-12){++row.flat;++count.collapsed;}
            if(area<1.e-9){
                faults<<id<<','<<j/3<<','<<v.kind<<','<<v.part<<','<<area;
                for(auto p:{a,bp,c})faults<<','<<p.x<<','<<p.y<<','<<p.z;
                faults<<','<<authored<<'\n';
            }
            if(dot(n,dvec3(v.n+w.n+u.n))<-.03*area){
                ++row.opposed;++count.opposed;
                if(authored){
                    ++row.newOpposed;
                    auto p=(a+bp+c)/3.;
                    orientations<<id<<','<<j/3<<','<<row.source.id<<','<<v.kind<<','<<v.part
                        <<','<<dot(n,dvec3(v.n+w.n+u.n))/(3.*area)<<','<<area
                        <<','<<p.x<<','<<p.y<<','<<p.z<<','<<m.indices[j]<<'\n';
                }
            }
            double edge2=std::max({dot(bp-a,bp-a),dot(bp-c,bp-c),dot(a-c,a-c)});
            if(area<.002*edge2)++row.thin;
            Signature face{{},id,j/3};
            for(int k=0;k<3;k++){
                auto p=row.at(j+k).p;
                face.xyz[k]={p.x,p.y,p.z};
            }
            std::sort(face.xyz.begin(),face.xyz.end());
            faces.push_back(face);
        }
    }
    void finishSet(){
        std::sort(faces.begin(),faces.end());
        for(size_t i=1;i<faces.size();++i){
            auto& x=faces[i-1];auto& y=faces[i];
            if(x.xyz!=y.xyz)continue;
            auto& a=rows[x.batch];auto& b=rows[y.batch];
            for(size_t u=i;u>0 && faces[u-1].xyz==y.xyz;--u){
                auto& z=faces[u-1];
                if(equalAttributes(rows[z.batch],3*z.face,b,3*y.face)){
                    ++duplicates;break;
                }
            }
            if(x.batch==y.batch)++b.coincident;else ++b.other;
            unsigned j=x.face*3,k=y.face*3;
            auto n=a.normal(j),m=b.normal(k);
            auto& p=a.at(j);auto& q=b.at(k);
            auto c=(dvec3(p.p)+dvec3(a.at(j+1).p)+dvec3(a.at(j+2).p))/3.;
            auto d=std::max(length(n)*length(m),1.e-30);
            layers<<x.batch<<','<<x.face<<','<<y.batch<<','<<y.face<<','<<p.kind<<','<<q.kind
                <<','<<p.part<<','<<q.part<<','<<dot(n,m)/d<<','<<dot(p.n,q.n)
                <<','<<equalAttributes(a,j,b,k)<<','<<c.x<<','<<c.y<<','<<c.z<<','<<length(n)*.5
                <<','<<a.exported(j)<<','<<b.exported(k)<<'\n';
        }
        faces.clear();
    }
    int save(){
        size_t id=0,triangles=0,critical=0,same=0,other=0,flat=0,uv=0,reversed=0;
        for(auto& r:rows){
            auto& b=*r.b;auto& m=b.mesh;
            fabric<<id++<<','<<b.near<<','<<b.far<<','<<m.vertices.size()<<','<<m.indices.size()/3<<','
                <<r.flat<<','<<r.uv<<','<<r.least<<','<<r.coincident<<','<<r.thin;
            for(auto p:{r.lo,r.hi})fabric<<','<<p.x<<','<<p.y<<','<<p.z;
            fabric<<','<<r.group<<','<<r.level<<','<<m.studioKey<<','<<r.tangents<<','<<r.bad
                <<','<<r.other<<','<<r.opposed<<','<<r.newUV<<','<<r.newOpposed<<','<<(b.label?b.label:"")
                <<','<<r.source.id<<','<<r.source.vertices<<'\n';
            triangles+=m.indices.size()/3;
            same+=r.coincident;other+=r.other;flat+=r.flat;uv+=r.uv;reversed+=r.newOpposed;
            critical+=r.newUV+r.bad;
        }
        for(auto& [key,count]:kinds){
            attributes<<std::get<0>(key)<<','<<std::get<1>(key)<<','<<std::get<2>(key)<<','
                <<count.faces<<','<<count.collapsed<<','<<count.uv<<','<<count.opposed<<'\n';
        }
        critical+=reversed+duplicates+flat;
        std::cout<<"rows "<<id<<" triangles "<<triangles<<" zero "<<flat<<" flatUV "<<uv
            <<" exactDuplicates "<<duplicates<<" repeated "<<same<<" crossBatch "<<other<<" exportOpposed "<<reversed<<" critical "<<critical<<'\n';
        for(auto* out:{&fabric,&layers,&faults,&attributes,&orientations})if(!out->flush())return 2;
        return critical?1:0;
    }
};
}
int main(int argc,char** argv){
    if(argc!=4)return 2;
    auto assets=fs::u8path(argv[1]),dest=fs::u8path(argv[2]);
    std::string mode=argv[3];
    fs::create_directories(dest);
    Summary summary(dest);
    wl::World world;
    auto& m=world.model;
    if(mode=="architecture"){
        wl::Model terrain;
        wl::geography(terrain,assets);m.studioRoot=terrain.studioRoot;
        wl::architecture(m);wl::villaArchitecture(m);
    }else if(mode=="full"){
        world.build(assets);
        wl::loadDaylight(m,true);
        summary.mapPrototypes(m);
    }else return 2;
    size_t total=0;
    for(auto& b:m.batches)total+=b.mesh.indices.size()/3;
    summary.faces.reserve(total);
    for(auto& b:m.batches)summary.visit(b);
    summary.finishSet();
    if(mode=="full"){
        for(size_t i=0;i<m.groups.size();++i){
            auto& levels=m.groups[i].levels;
            for(size_t j=0;j<levels.size();++j){
                summary.visit(levels[j],int(i),int(j));
                summary.finishSet();
            }
        }
    }
    return summary.save();
}
