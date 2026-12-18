// Per-organ dynamics evaluated from the project's GLSL in float, then
// converted to camera-relative double coordinates for the distance test.
#include "deform.inl"
namespace check {
inline vec3 pose(const Instance& b,vec3 p){
    p*=b.posScale.w;
    auto q=vec3(b.rotation);
    return vec3(b.posScale)+p+2.f*cross(q,cross(q,p)+b.rotation.w*p);
}
struct Sample {
    int season,climate;
    float offset;
};
const Sample cases[]{
    {0,0,0.f},{1,1,0.f},{2,0,0.f},{3,3,0.f},{2,1,9.137f},{0,1,33.561f},
    {1,0,68.133f},{3,2,5.342f}
};
constexpr double closeLimit=.35;
struct RigFace {
    Box volume;
    int id,kind;
};
void plants(World& w,const Path& path,Report& r){
    Box roam=path.search;
    roam.pad(closeLimit-limit);
    const int ticks=path.ticks;
    std::array<mimic::Plant,8> setups{};
    for(unsigned j=0;j<setups.size();j++){
        auto p=cases[j];
        Weather weather;weather.set(p.climate,0,true);
        vec4 season(0);season[p.season]=1;
        auto& sample=setups[j];
        sample={p.offset,weather.snow,season,weather.wind(vec3(0))};
        sample.lakeViewer=vec3(path.frames.front().eye);
        sample.climate={weather.cover.y,weather.cover.z,weather.cover.w,weather.wet};
        sample.drift=vec3(vec2(weather.gust),float(weather.fetch));
        // The launch is moored in this test. No hand impulse or rain rings.
        sample.hull=vec4(w.cruise.position,w.cruise.heading);
    }
    for(unsigned id=w.visitorEnd;id<w.driftBase;id++){
        const Group& g=w.model.groups[id];
        if(g.levels.empty())continue;
        const auto& m=g.levels.front().mesh;
        double maxLocal=0;
        for(auto& v:m.vertices)maxLocal=std::max(maxLocal,sq(P(v.p)));
        maxLocal=sqrt(maxLocal);
        // Transform only crowns potentially touching this path, including
        // plant lean, dead lotus stems and the strongest recorded wind.
        for(unsigned i=0;i<g.instances.size();i++){
            const auto& inst=g.instances[i];
            P base=inst.posScale;
            double radius=(maxLocal+1.4)*inst.posScale.w+.85;
            if(roam.distance2(base)>radius*radius)continue;
            std::string source="g"+std::to_string(id)+"i"+std::to_string(i);
            std::vector<vec3> home(m.vertices.size());
            for(unsigned j=0;j<home.size();j++)home[j]=pose(inst,m.vertices[j].p);
            std::vector<int> faces;
            Box loose=roam;
            loose.pad(1.4*inst.posScale.w+.86);
            for(unsigned j=0;j<m.indices.size();j+=3){
                Box b;
                for(int k=0;k<3;++k)b.grow(P(home[m.indices[j+k]]));
                if(b.overlap(loose))faces.push_back(j);
            }
            if(faces.empty())continue;
            for(unsigned mode=0;mode<setups.size();mode++){
                auto params=setups[mode];
                std::vector<int> version(home.size(),-2);
                std::vector<P> buffer(home.size());
                auto vertex=[&](U j,int tick){
                    if(version[j]!=tick){
                        vec3 q=home[j];
                        const auto& v=m.vertices[j];
                        vec3 n=v.n,c=v.color;
                        params.mimicPlant(q,n,c,v.uv,v.kind,v.part,inst.info,inst.posScale);
                        buffer[j]=P(q);
                        version[j]=tick;
                    }
                    return buffer[j];
                };
                std::vector<RigFace> use;
                for(int face:faces){
                    Tri t;for(int k=0;k<3;k++)t[k]=vertex(m.indices[face+k],-1);
                    if(sq(cross(t[1]-t[0],t[2]-t[0]))<1.e-25)continue;
                    int kind=int(m.vertices[m.indices[face]].kind+.5f);
                    // Conservative difference from the first instant. tree lean
                    // and growth are constant within each weather sample.
                    Box b=box(t);
                    double bound=(kind<32||kind==48)?0.:kind==32?.194:kind==36||kind==43?.65:.41;
                    b.pad(bound);
                    if(b.overlap(roam))use.push_back({b,face/3,kind});
                }
                if(use.empty())continue;
                for(int k=0;k<=ticks;k++){
                    auto& c=path.frames[k];
                    params.seconds=cases[mode].offset+k/float(RATE);
                    params.lakeViewer=vec3(c.eye);
                    for(auto& f:use){
                        double reach=std::max(r.eye.best,c.diag+r.rect.best);
                        if(f.volume.distance2(c.eye)>reach*reach)continue;
                        Tri t;
                        for(int h=0;h<3;h++)t[h]=vertex(m.indices[3*f.id+h],k);
                        r.test(c,t,source,f.id,f.kind,k,10+mode,&m,&w.leaves);
                    }
                }
            }
        }
    }
}
void actors(World& w,const View& v,const Path& path,Report& r){
    // A stationary observer retains the launch pose of the corresponding
    // landing. Driving or boarding during a track is not a valid F9 action.
    w.cruise.distance=v.id=="landing-su"?w.cruise.metres.back():0;
    w.cruise.sample();w.cruise.aboard=false;
    std::vector<unsigned> actors;
    for(unsigned i=0;i<w.visitorEnd;i++)actors.push_back(i);
    for(unsigned i=w.shadeGroup;i<w.model.groups.size();i++)actors.push_back(i);
    for(int k=0;k<=path.ticks;k++){
        auto& c=path.frames[k];float seconds=k/float(RATE);
        w.animate(seconds);
        for(unsigned id:actors){
            const auto& g=w.model.groups[id];
            const auto& m=g.levels.front().mesh;
            for(unsigned i=0;i<g.instances.size();++i){
                Instance b=g.instances[i];
                auto& info=b.info;
                double margin=id==w.coachGroup?1.07:id>=w.observerBase?.34:.39;
                double R=(g.radius+margin)*b.posScale.w;
                P center=pose(b,g.center);
                if(distance(c.eye,center)>R+c.diag+closeLimit)continue;
                std::string src="g"+std::to_string(id)+"i"+std::to_string(i);
                // Evaluate dry and rainy variants of the moving figures,
                // including the inclined deck pose and the coach wipers.
                bool visitor=id>=w.observerBase&&id<w.visitorEnd;
                // Island punts and their oars are stowed after the shade
                // group too. Only snow-bearing meshes need melt passes.
                bool tender=id>w.shadeGroup&&std::any_of(m.vertices.begin(),m.vertices.end(),
                    [](const auto& point){return point.kind==Snowdrift;});
                for(int j=0;j<=(tender?2:id==w.catGroup||visitor?1:0);++j){
                    if(j&&id==w.catGroup)info.x=seconds;
                    vec3 wind=j&&visitor?vec3(0):vec3(4.14f,0,1.91f);
                    vec4 climate=j&&visitor?vec4(0):vec4(1,0,0,1);
                    std::vector<P> transformed;transformed.reserve(m.vertices.size());
                    for(auto& v:m.vertices){
                        vec3 p=v.p;
                        mimic::mimicActor(p,v.n,v.uv,v.color,v.part,int(v.kind+.5f),info,
                                          seconds,wind,climate,b.posScale,b.rotation);
                        if(v.kind==Snowdrift&&j>0)
                            p-=(v.color-vec3(.5f))*(j==1?.125f:.24995f);
                        transformed.emplace_back(p);
                    }
                    for(unsigned h=0;h<m.indices.size();h+=3){
                        Tri tri{transformed[m.indices[h]],transformed[m.indices[h+1]],transformed[m.indices[h+2]]};
                        r.test(c,tri,src,h/3,int(m.vertices[m.indices[h]].kind),k,20+j);
                    }
                }
            }
        }
    }
}
} // end namespace check
