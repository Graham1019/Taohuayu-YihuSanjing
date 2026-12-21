// Inspect architectural geometry without writing to it. Local indices are
// from wl::architecture followed by wl::villaArchitecture on an empty Model.
#include "Model.hpp"
#include <iomanip>
#include <iostream>
#include <map>
#include <fstream>
#include <array>
#include <algorithm>
#include <filesystem>
using Point=std::array<float,3>;
using Face=std::array<Point,3>;
int main(int argc,char**argv){
    if(argc!=3)return 2;
    const std::filesystem::path assets=argv[1],out=argv[2];
    std::filesystem::create_directories(out);
    wl::Model terrain,model;
    wl::geography(terrain,assets);
    model.studioRoot=assets/"studio";
    wl::architecture(model);
    auto rooms=model.batches.size();
    wl::villaArchitecture(model);

    std::ofstream batch(out/"fabric.csv"),err(out/"short_faces.csv");
    batch<<"id,start_m,end_m,verts,triangles,zero_area,uv_zero,least_double_area,duplicate_positions,skinny,x0,y0,z0,x1,y1,z1,vertex_kinds\n";
    err<<"id,local_face,kind,part,double_area,x0,y0,z0,x1,y1,z1,x2,y2,z2\n";
    err<<std::setprecision(12);
    batch<<std::setprecision(9);
    std::ofstream overlap(out/"coincident.csv");
    overlap << "batch,first_face,repeated_face,kind0,kind1,part0,part1,same_attributes,cx,cy,cz,area_m2\n";
    overlap << std::setprecision(10);
    size_t i=0,errors=0;
    for(const auto& b:model.batches){
        const auto& m=b.mesh;
        glm::vec3 lo(1e9f),hi(-1e9f);
        std::map<int,int> count;
        std::vector<std::pair<Face,size_t>> faces;
        for(const auto&v:m.vertices){
            lo=glm::min(lo,v.p);hi=glm::max(hi,v.p);++count[int(v.kind)];
        }
        double least=1e9;
        size_t zero=0,slender=0,uvZero=0;
        auto vertex=[&](size_t t)->const auto&{return m.vertices.at(m.indices.at(t));};
        for(size_t j=0;j+2<m.indices.size();j+=3){
            glm::dvec3 a=vertex(j).p,b=vertex(j+1).p,c=vertex(j+2).p;
            auto u=glm::dvec2(vertex(j+1).uv-vertex(j).uv);
            auto v=glm::dvec2(vertex(j+2).uv-vertex(j).uv);
            if(std::abs(u.x*v.y-u.y*v.x)<1.e-12)++uvZero;
            double area=length(cross(b-a,c-a));
            least=std::min(least,area);
            if(area<=1.e-12)++zero;
            if(area<1.e-9){
                err<<i<<','<<j/3<<','<<vertex(j).kind<<','<<vertex(j).part<<','<<area;
                for(auto q:{a,b,c})err<<','<<q.x<<','<<q.y<<','<<q.z;
                err<<'\n';
            }
            double edge2=std::max({dot(b-a,b-a),dot(b-c,b-c),dot(a-c,a-c)});
            if(area<.002*edge2)++slender;
            Face face;
            for(int k=0;k<3;++k){
                auto p=vertex(j+k).p;
                face[k]={p.x,p.y,p.z};
            }
            std::sort(face.begin(),face.end());
            faces.emplace_back(face,j);
        }
        std::sort(faces.begin(),faces.end());
        size_t duplicates=0;
        for(size_t k=1;k<faces.size();++k){
            if(faces[k].first!=faces[k-1].first)continue;
            ++duplicates;
            auto a=faces[k-1].second,b=faces[k].second;
            bool same=true;
            for(unsigned r=0;r<3;++r){
                auto& x=vertex(a+r);
                bool found=false;
                for(unsigned h=0;h<3;++h){
                    auto& y=vertex(b+h);
                    found=found||(x.p==y.p&&x.n==y.n&&x.color==y.color&&x.kind==y.kind&&x.part==y.part&&x.uv==y.uv);
                }
                same=same&&found;
            }
            glm::dvec3 p=vertex(a).p,q=vertex(a+1).p,r=vertex(a+2).p;
            auto c=(p+q+r)/3.;
            overlap<<i<<','<<a/3<<','<<b/3<<','<<vertex(a).kind<<','<<vertex(b).kind<<','
                   <<vertex(a).part<<','<<vertex(b).part<<','<<same<<','
                   <<c.x<<','<<c.y<<','<<c.z<<','<<length(cross(q-p,r-p))*.5<<'\n';
        }
        errors+=duplicates+zero;
        batch<<i++<<','<<b.near<<','<<b.far<<','<<m.vertices.size()<<','<<faces.size()<<','
             <<zero<<','<<uvZero<<','<<least<<','<<duplicates<<','<<slender;
        for(auto p:{lo,hi})batch<<','<<p.x<<','<<p.y<<','<<p.z;
        batch<<',';
        for(auto [kind,ct]:count)batch<<kind<<'/'<<ct<<' ';
        batch<<'\n';
    }
    std::cout<<"architecture batches="<<rooms<<" villa="<<i-rooms<<'\n';
    return batch.good()&&err.good()&&overlap.good()&&errors==0&&rooms>0?0:1;
}
