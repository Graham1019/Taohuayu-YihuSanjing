// Build with run.sh. Native CPU test of wl::glide and the released mesh.
#include "metric.hpp"
namespace check {
#include "alpha.hpp"
static constexpr double limit=1.45;
static constexpr int RATE=60;
struct Row {
    double best=limit;
    std::string source="-";
    int tri=-1,kind=-1,tick=0,pass=0;
    P p{};
    void see(double gap,std::string id,int n,int k,int t,int code,P q){
        if(gap<best){best=gap;source=id;tri=n;kind=k;tick=t;pass=code;p=q;}
    }
};
struct Report {
    Row rect,eye,wall,water;
    int cuts=0,buried=0,inside=0,wallCut=0;
    std::map<std::tuple<std::string,std::string,int,int>,std::map<int,std::set<int>>> events;
    std::map<std::tuple<std::string,std::string,int,int>,P> first;
    void event(const char* code,const std::string& id,int tri,int kind,int tick,int pass,P q){
        auto tag=std::make_tuple(code,id,kind,pass);
        auto& intervals=events[tag];
        if(intervals.empty())first[tag]=q;
        intervals[tick].insert(tri);
    }
    void test(const Camera& c,Tri tri,const std::string& src,int idx,int kind,int k,int pass,const Mesh* card=nullptr,const std::vector<unsigned char>* atlas=nullptr){
        Box b=box(tri);
        double lower=b.distance2(c.eye);
        if(lower<eye.best*eye.best){
            double e=pointTriangle2(c.eye,tri);
            if(e<eye.best*eye.best)eye.see(sqrt(e),src,idx,kind,k,pass,c.eye);
        }
        if(lower>sq(P(c.diag+rect.best,0,0)))return;
        Tri t;for(int j=0;j<3;j++)t[j]=c.local(tri[j]);
        if(sq(cross(t[1]-t[0],t[2]-t[0]))<1.e-25)return;
        P witness;
        double plane=c.planeDistance2(t,std::max(1.e-12,rect.best*rect.best),witness);
        if(plane<rect.best*rect.best)rect.see(sqrt(plane),src,idx,kind,k,pass,plane==0?witness:c.world({0,0,c.near}));
        if(plane<=1.e-19){
            if(card&&atlas&&((kind>=33&&kind<=42)||kind==53)){
                std::array<vec2,3> uv;
                for(int j=0;j<3;++j)uv[j]=card->vertices[card->indices[3*idx+j]].uv;
                if(!leafActive(t,c,uv,*atlas,kind,witness)){
                    event("TRANSPARENT",src,idx,kind,k,pass,witness);return;
                }
            }
            ++cuts;event("CUT",src,idx,kind,k,pass,witness);
        }else if(lower<c.diag*c.diag&&c.cone(t,witness)){
            ++buried;event("BEHIND_NEAR",src,idx,kind,k,pass,witness);
        }
    }
    void dump(std::ostream& out,const std::string& name)const{
        for(auto& e:events){
            auto& rows=e.second;auto [code,id,kind,pass]=e.first;
            size_t mx=0;int tick=-1;
            std::set<int> faces;
            for(auto& s:rows){
                if(s.second.size()>mx){tick=s.first;mx=s.second.size();}
                for(auto f:s.second)faces.insert(f);
            }
            P p=first.at(e.first);
            out<<name<<","<<code<<","<<id<<","<<kind<<","<<pass<<","<<rows.begin()->first/double(RATE)<<","
               <<rows.rbegin()->first/double(RATE)<<","<<rows.size()<<","<<faces.size()<<","<<mx<<","<<tick/double(RATE)
               <<","<<p.x<<","<<p.y<<","<<p.z<<","<<*faces.begin()<<"\n";
        }
    }
};
struct StaticFace {
    Tri t;
    Box b;
    int idx,kind;
    std::array<double,3> cap;
    std::array<P,3> wetOffset{};
    std::array<double,3> slush{};
    std::array<bool,3> moves;
    bool mobile=false;
    StaticFace(const Mesh& m,int i){
        idx=i;
        for(int j=0;j<3;j++){
            const auto& v=m.vertices[m.indices[3*i+j]];
            t[j]=P(v.p);kind=int(v.kind+.5f);
            // westShape starts from a common welded world position. A depth
            // lookup sets the height in [0,.036] independently of the split
            // vertex normals. Check both limits without requiring a GL map.
            bool drain=kind==Bronze&&(v.part==-73.f||v.part==444.f);
            bool step=kind==Paving&&v.part==442.f;
            cap[j]=((kind>=Stone&&kind<=Tile&&v.part!=221.f)||drain||step)?.036:0;
            if(kind==Snowdrift){
                wetOffset[j]=(P(v.color)-P(.5))*.25;
                if(v.part==337.f){
                    float pocket=.61f+.21f*std::sin(v.p.z*34.f+v.p.x*17.f)+.18f*std::cos(v.p.x*43.f);
                    slush[j]=.008+.015*pocket;
                }
            }
            moves[j]=(v.part==beamPart||(v.part==ropePart&&v.p.y<13.5));
            mobile|=moves[j];
        }
        b=box(t);b.b.y+=.036;
        if(kind==Snowdrift)for(int j=0;j<3;j++){
            b.grow(t[j]-wetOffset[j]);b.grow(t[j]-wetOffset[j]-P(0,slush[j],0));
        }
        if(mobile)b.pad(.417);
    }
};
struct BatchInfo {
    Box b;
    unsigned index;
    const Batch& batch;
    BatchInfo(unsigned idx,const Batch& ba):index(idx),batch(ba){for(auto& v:ba.mesh.vertices)b.grow(P(v.p));b.pad(.42);}
};
struct Path {
    std::vector<Camera> frames;
    double reach=0;
    Box search;
    int ticks=12*RATE;
    Path(const View& v,double aspect){
        for(int i=0;i<=ticks;i++){
            Camera c(glide(v,float(i)/ticks),aspect);
            frames.push_back(c);reach=std::max(reach,c.diag);
            search.grow(c.eye);
        }
        reach+=limit;
        search.pad(reach);
    }
};
void staticTest(const World& w,const std::vector<BatchInfo>& bounds,const Path& path,Report& report){
    for(auto& item:bounds){
        if(!path.search.overlap(item.b))continue;
        const Mesh& m=item.batch.mesh;
        std::vector<StaticFace> faces;
        std::string source="s"+std::to_string(item.index);
        for(size_t i=0;i<m.indices.size()/3;i++){
            StaticFace face(m,int(i));
            if(face.b.overlap(path.search))faces.push_back(face);
        }
        if(faces.empty())continue;
        for(int k=0;k<=path.ticks;k++){
            const auto& c=path.frames[k];
            for(auto& f:faces){
                double r=std::max(report.eye.best,c.diag+report.rect.best);
                if(f.b.distance2(c.eye)>r*r)continue;
                report.test(c,f.t,source,f.idx,f.kind,k,0);
                if(f.cap[0]+f.cap[1]+f.cap[2]>0){
                    Tri t=f.t;for(int j=0;j<3;j++)t[j].y+=f.cap[j];
                    report.test(c,t,source,f.idx,f.kind,k,1);
                }
                // Accumulation, first emergence and the intervening slush
                // profile of the edited seat. The fully dry mesh is hidden.
                if(f.kind==Snowdrift)for(int p=0;p<4;p++){
                    Tri t=f.t;
                    constexpr double states[]={.4835,.023,.21,.39};
                    double s=states[p];
                    double cover=glm::smoothstep(.014,.953,s);
                    double melt=1.-glm::smoothstep(.077,.39,s);
                    for(int j=0;j<3;j++){
                        t[j]-=f.wetOffset[j]*(1.-cover);
                        t[j].y-=f.slush[j]*melt;
                    }
                    report.test(c,t,source,f.idx,f.kind,k,5+p);
                }
                if(f.mobile){
                    int j=2;
                    for(float offset:{.34f,1.302f,-1.f}){
                        Tri t=f.t;
                        auto s=P(strike(offset<0?float(k)/RATE:offset).offset);
                        for(int h=0;h<3;h++)if(f.moves[h])t[h]+=s;
                        report.test(c,t,source,f.idx,f.kind,k,j++);
                    }
                }
            }
        }
    }
    for(unsigned i=0;i<w.model.walls.size();i++){
        const auto& v=w.model.walls[i];
        Box b;
        b.grow(P(v.a.x,v.bottom,v.a.y));b.grow(P(v.b.x,v.top,v.b.y));b.pad(v.radius);
        if(!path.search.overlap(b))continue;
        Barrier wall(v,i);
        for(int k=0;k<=path.ticks;k++){
            auto& c=path.frames[k];
            double gap=wall.eyeGap(c.eye);
            if(gap<report.wall.best)report.wall.see(gap,"wall",i,-1,k,-1,c.eye);
            if(gap<=0){report.inside++;report.event("INSIDE","wall",i,-1,k,0,c.eye);}
            if(gap<=c.diag&&wall.contains(c)){
                report.wallCut++;report.event("PROXY_CUT","wall",i,-1,k,0,c.world({0,0,c.near}));}
        }
    }
    for(int k=0;k<=path.ticks;k++){
        auto& c=path.frames[k];
        report.water.see(c.lowPoint(),"lake level",-1,-1,k,-1,c.eye);
        // Height across the projected wave grid is bounded by clamp in
        // waterline.glsl. Retain the absolute height in rails.csv.
        if(c.lowPoint()<=.042)report.event("POSSIBLE_CREST_CONTACT","water",0,-1,k,0,c.eye);
    }
}
}
#include "motion.hpp"
int main(int argc,char** argv){
    using namespace check;
    auto world=wl::create("final/assets");
    const bool source=argc>1&&std::string(argv[1])=="native";
    const double aspect=source?0:argc>1?std::atof(argv[1]):16./9.;
    if(!source&&!(std::isfinite(aspect)&&aspect>.01&&aspect<16))return 2;
    std::string prefix=argc>2?argv[2]:"camera";
    std::ofstream events(prefix+"_events.csv"),summary(prefix+"_rails.csv");
    events<<"id,case,source,kind,pose,t0_s,t1_s,frames,unique_faces,peak_faces,peak_s,first_x,first_y,first_z,example_face\n";
    summary<<"id,near_min_m,near_max_m,plane_gap_m,eye_gap_m,wall_eye_gap_m,lowest_corner_y_m,closest_batch,face,kind,t_s,pose,plane_faces_samples,clipped_samples,eye_in_proxy,proxy_cut,actor_plane_m,actor_eye_m,actor_group,actor_kind,actor_pose,actor_time_s,aspect\n";
    events<<std::fixed<<std::setprecision(5);summary<<std::fixed<<std::setprecision(5);
    std::vector<BatchInfo> statics;
    for(unsigned i=0;i<world->model.batches.size();i++)statics.emplace_back(i,world->model.batches[i]);
    std::map<std::string,wl::View> views(world->views.begin(),world->views.end());
    std::ofstream optical;
    if(source){
        optical.open(prefix+"_views.csv");
        optical<<"id,width,height,x,y,z,aim_x,aim_y,aim_z,vfov_deg\n";
        optical<<std::fixed<<std::setprecision(8);
    }
    int warnings=0;
    size_t tested=0;
    if(views.size()!=world->model.views.size()+plates.size()||
       world->leaves.size()!=4*1024*1024||world->visitorEnd>world->driftBase||
       world->shadeGroup>=world->model.groups.size()){
        std::cerr<<"View, group or foliage atlas layout changed. Inspect the audit adapter.\n";
        return 2;
    }
    for(const auto& v:views){
        int plate=plateIndex(v.first);
        if(source&&plate<0)continue;
        double ratio=source?plates[plate].width/double(plates[plate].height):aspect;
        if(!(std::isfinite(ratio)&&ratio>0.))return 2;
        ++tested;
        if(source){
            const auto& view=v.second;
            optical<<v.first<<","<<plates[plate].width<<","<<plates[plate].height<<","
                   <<view.eye.x<<","<<view.eye.y<<","<<view.eye.z<<","
                   <<view.target.x<<","<<view.target.y<<","<<view.target.z<<","<<view.fov<<"\n";
        }
        Path path(v.second,ratio);
        Report r;
        staticTest(*world,statics,path,r);
        Report dyn;dyn.eye.best=dyn.rect.best=closeLimit;
        plants(*world,path,dyn);
        actors(*world,v.second,path,dyn);

        if(!dyn.events.empty()){dyn.dump(events,v.first);dyn.dump(std::cerr,v.first);events.flush();}
        if(!r.events.empty()||!dyn.events.empty())warnings++;
        const auto& a=path.frames.front();const auto& z=path.frames.back();
        summary<<v.first<<","<<std::min(a.near,z.near)<<","<<std::max(a.near,z.near)<<","<<r.rect.best<<","<<r.eye.best<<","<<r.wall.best<<","<<r.water.best<<","<<r.rect.source<<","<<r.rect.tri<<","<<r.rect.kind<<","<<double(r.rect.tick)/RATE<<","<<r.rect.pass<<","<<r.cuts<<","<<r.buried<<","<<r.inside<<","<<r.wallCut<<","<<dyn.rect.best<<","<<dyn.eye.best<<","<<dyn.rect.source<<","<<dyn.rect.kind<<","<<dyn.rect.pass<<","<<dyn.rect.tick/double(RATE)<<","<<ratio<<"\n";
        if(!r.events.empty()){r.dump(events,v.first);r.dump(std::cerr,v.first);events.flush();}
        summary.flush();
    }
    std::cout<<tested<<" tracks x "<<(12*RATE+1)<<" poses at "
             <<(source?std::string("native"):std::to_string(aspect))<<" aspect. Tracks to review "<<warnings<<"\n";
    return warnings||tested!=(source?plates.size():views.size())||!tested||(source&&!optical.good())||!events.good()||!summary.good()?1:0;
}
