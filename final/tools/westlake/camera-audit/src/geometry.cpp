// CPU mesh accounting. Count topology by snapped 3D edges, not GPU indices:
// flat shading and material splits intentionally duplicate vertex positions.
#include "metric.hpp"
namespace check {
struct Point {
    int32_t x,y,z;
    explicit Point(P p):x(std::lround(p.x*4000)),y(std::lround(p.y*4000)),z(std::lround(p.z*4000)){}
    auto value()const{return std::tie(x,y,z);}
    bool operator<(Point b)const{return value()<b.value();}
    bool operator==(Point b)const{return value()==b.value();}
    P location()const{return P(x,y,z)/4000.;}
};
struct Edge {
    Point a,b;
    uint32_t batch,kind;
    Edge(P p,P q,uint32_t i,uint32_t k):a(p),b(q),batch(i),kind(k){if(b<a)std::swap(a,b);}
    bool operator<(const Edge& e)const{return a==e.a?b<e.b:a<e.a;}
    bool equal(const Edge& e)const{return a==e.a&&b==e.b;}
};
struct Count {
    size_t tris=0,open=0,seam=0,tall=0;
    double length=0;
    P mid{};
    uint32_t batch=0;
    void inspect(const Edge& e,size_t count){
        if(count>2)++seam;
        if(count!=1)return;
        ++open;
        P p=e.a.location(),q=e.b.location();
        double l=distance(p,q);
        if(l>.25)++tall;
        if(l>length){length=l;mid=(p+q)*.5;batch=e.batch;}
    }
};
bool inspect(const Model& model,int first,const std::string& base){
    size_t faces=0,far=0,points=0,badPoints=0,badNormals=0,badIndex=0,deg=0,
        invalid=0,isolated=0,motion=0,ropes=0,bands=0,badWall=0,badRoof=0,badDeck=0;
    std::vector<Edge> edges;
    std::map<int,Count> groups;
    Count all;
    size_t total=0;for(auto& b:model.batches)total+=b.mesh.indices.size();edges.reserve(total);
    for(size_t i=0;i<model.batches.size();i++){
        const auto& b=model.batches[i];
        auto& m=b.mesh;int idx=first+int(i);
        faces+=m.indices.size()/3;
        if(b.far>1200)far+=m.indices.size()/3;
        points+=m.vertices.size();
        std::vector<unsigned char> used(m.vertices.size());
        if(m.indices.size()%3||!(b.far>b.near))invalid++;
        for(auto& v:m.vertices){
            if(!std::isfinite(v.p.x+v.p.y+v.p.z+v.uv.x+v.uv.y+v.n.x+v.n.y+v.n.z+
                               v.color.x+v.color.y+v.color.z+v.part+v.kind))badPoints++;
            if(std::abs(length(v.n)-1.f)>1.e-4f)badNormals++;
        }
        for(size_t j=0;j+2<m.indices.size();j+=3){
            Tri t;
            bool ok=true;
            for(int k=0;k<3;++k){
                auto h=m.indices[j+k];
                if(h>=m.vertices.size()){ok=false;badIndex++;continue;}
                t[k]=P(m.vertices[h].p);used[h]=1;
            }
            if(!ok)continue;
            if(sq(cross(t[1]-t[0],t[2]-t[0]))<=1.e-24)++deg;
            const auto& v=m.vertices[m.indices[j]];
            int kind=int(v.kind+.5f);
            if(v.part==beamPart)++motion;
            if(v.part==ropePart)++ropes;
            if(v.kind==Bronze&&v.part==2.f)++bands;
            ++groups[kind].tris;
            for(int k=0;k<3;k++)edges.emplace_back(t[k],t[(k+1)%3],idx,kind);
        }
        isolated+=std::count(used.begin(),used.end(),0);
    }
    for(auto& d:model.decks)if(!std::isfinite(d.slope+d.y)||d.halfSize.x<=0||d.halfSize.y<=0||std::abs(length(d.u)-1)>1.e-4)badDeck++;
    for(auto& r:model.roofs)if(!std::isfinite(r.height)||r.halfSize.x<=0||r.halfSize.y<=0||std::abs(length(r.u)-1)>1.e-4)badRoof++;
    for(auto& v:model.walls)if(!std::isfinite(v.radius+v.top+v.bottom)||v.radius<0||v.top<v.bottom)badWall++;
    std::sort(edges.begin(),edges.end());
    size_t unique=0;
    for(size_t i=0;i<edges.size();){
        auto& e=edges[i];size_t j=i+1;
        while(j<edges.size()&&e.equal(edges[j]))++j;
        ++unique;
        groups[e.kind].inspect(e,j-i);
        all.inspect(e,j-i);
        i=j;
    }
    std::ofstream details(base+"_edges.csv");
    details<<"kind,triangles,single_edges,over_25cm,three_or_more_faces,longest_m,batch,mid_x,mid_y,mid_z\n";
    for(auto& kv:groups){
        const auto& g=kv.second;
        details<<kv.first<<","<<g.tris<<","<<g.open<<","<<g.tall<<","<<g.seam<<","<<g.length<<","<<g.batch<<","<<g.mid.x<<","<<g.mid.y<<","<<g.mid.z<<"\n";
    }
    std::ofstream out(base+"_mesh.csv");
    out<<"architecture_views,batches,vertices,triangles,far_gt1200,beam_faces,rope_faces,bell_band_faces,invalid_vertices,invalid_normals,invalid_indices,zero_area,unused_vertices,malformed_batches,unique_edges,single_edges,over_25cm,edges_three_plus,decks,bad_decks,roofs,bad_roofs,wall_capsules,bad_walls\n";
    out<<model.views.size()<<","<<model.batches.size()<<","<<points<<","<<faces<<","<<far<<","<<motion<<","<<ropes<<","<<bands<<","<<badPoints<<","<<badNormals<<","<<badIndex<<","<<deg<<","<<isolated<<","<<invalid<<","<<unique<<","<<all.open<<","<<all.tall<<","<<all.seam<<","<<model.decks.size()<<","<<badDeck<<","<<model.roofs.size()<<","<<badRoof<<","<<model.walls.size()<<","<<badWall<<"\n";
    std::cout<<"Architecture "<<model.views.size()<<" cameras, "<<faces<<" triangles, "<<far<<" with far>1200 m; "<<all.open<<" singly incident geometric edges, "<<all.tall<<" longer than .25m.\n";
    bool ok=badPoints+badNormals+badIndex+deg+isolated+invalid+badDeck+badRoof+badWall==0;
    if(!ok)std::cerr<<"Mesh validation needs review.\n";
    return ok && out.good() && details.good();
}
}
int main(int argc,char** argv){
    wl::Model model;
    wl::geography(model,"final/assets");
    int first=int(model.batches.size());
    const auto studio=model.studioRoot;
    model=wl::Model{};
    model.studioRoot=studio;
    wl::architecture(model);
    wl::villaArchitecture(model);
    return check::inspect(model,first,argc>1?argv[1]:"model")?0:1;
}
