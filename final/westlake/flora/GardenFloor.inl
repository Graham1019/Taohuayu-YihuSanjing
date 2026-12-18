    // The early grass shoots were triangles rising directly from a
    // rectangular root. Replace just the trampled beds in the two walks.
    // The new leaves are longer sweeps. Keep the lamp feet, tree pits
    // and three stone courses clear, matching the original station axes.
    // Fallen peach petals are much shorter and rounder than the willow
    // leaves. A muted fold at the edge catches the sun. The two organs
    // use separate IDs for loss across the seasons, with an identical
    // identity in every vertex, so the wind cannot break them apart.
    Group scraps() {
        Group g;
        auto& source=groups[Litter].instances;
        const vec2 walk=unit(willowLane::endPoint-willowLane::origin);
        source.erase(std::remove_if(source.begin(),source.end(),[&](Instance a){
            vec2 p=flat(vec3(a.posScale));
            bool west=p.x< -980.f;
            vec2 d=west?p-anchor("yadi"):p-willowLane::origin;
            vec2 axis=west?spans[3].axis:walk;
            float x=dot(d,axis),z=dot(d,perp(axis));
            if(west){
                if(x< -153.f||x> -19.f||std::abs(z)>10.f)return false;
            }else if(x< -2.f||x>47.f||std::abs(z)>9.f)return false;
            a.info.z=-7.f;
            g.instances.push_back(a);return true;
        }),source.end());
        g.radius=.729f;
        for(int lod=0;lod<2;++lod){
            Pen sheet;
            for(int j=0;j<(lod?7:16);++j){
                Seed r(611183u+j*275u);
                vec3 p=direction(phyllo*j)*r(.053f,.524f);
                auto d=direction(r(0,tau)),v=cross(d,Y);
                bool flower=j%3;
                float reach=flower?r(.024f,.052f):r(.076f,.126f);
                float width=reach*(flower?r(.251f,.429f):r(.137f,.231f));
                float lift=r(.09f,.267f);
                float organ=(flower?2.f:0.f)+r();
                auto c=flower?mix(vec3(.786f,.441f,.503f),vec3(.983f,.819f,.807f),r()):
                              mix(vec3(.472f,.184f,.044f),vec3(.822f,.591f,.107f),r());
                int n=lod?2:5;
                uint32_t last=0;
                for(int i=0;i<=n;++i){
                    float t=float(i)/n,phase=std::pow(t,flower?1.36f:.93f);
                    float w=width*(.057f+.941f*std::sin(phase*pi));
                    vec3 mid=p+t*reach*d+Y*(.0011f+reach*lift*(t-.41f)*(t-.41f));
                    auto row=sheet.v(mid-w*v+Y*.084f*w,Y-.24f*v,c*.83f,Fallen,{t,0},organ);
                    sheet.v(mid,Y,c*(.784f+t*.26f),Fallen,{t,.5f},organ);
                    sheet.v(mid+w*v+Y*.286f*w,Y+.361f*v,c*.974f,Fallen,{t,1},organ);
                    if(i){
                        sheet.quad(last,row,row+1,last+1);
                        sheet.quad(last+1,row+1,row+2,last+2);
                    }
                    last=row;
                }
            }
            g.levels.push_back({std::move(sheet.mesh),lod?3.89f:0.f,lod?17.5f:3.89f,false});
        }
        return g;
    }
    void gardenFloor(){
        const vec2 walk=unit(willowLane::endPoint-willowLane::origin);
        const vec2 axis=spans[3].axis;
        for(auto form:{Tussock,Sward}){
            auto& row=groups[form].instances;
            row.erase(std::remove_if(row.begin(),row.end(),[&](Instance a){
                vec2 p=flat(vec3(a.posScale));
                bool west=p.x< -980.f;
                vec2 d=west?p-anchor("yadi"):p-willowLane::origin;
                vec2 u=west?axis:walk;
                float x=dot(d,u),z=dot(d,perp(u));
                if(west){
                    if(x< -148.f||x> -45.f||std::abs(z)>8.49f)return false;
                }else if(x<.81f||x>43.f||z< -8.63f||z>6.f)return false;
                Seed r(salt(p,6151481));
                bool broad=r()<(west?.234f:.381f);
                float size=a.posScale.w*r(.741f,1.036f)*(broad?1.084f:.931f);
                float gap=pathDistance(p);
                if(!west){
                    gap=std::min(std::abs(z)-willowLane::edge,willowLane::clearance(z));
                    if(z< -2.17f) {
                        float patch=smoothstep(-.623f,.984f,std::sin(x*1.119f+z*.837f));
                        size*=mix(.641f,1.071f,patch);
                    }
                }
                if(gap<.047f)return true;
                size=std::min(size,(gap-.028f)/(broad?.184f:.29f));
                if(size<.163f)return true;
                a.posScale.w=size;
                a.posScale.y=ground(p)-size*.005f;
                margin[broad?Basal:Shaded].instances.push_back(a);
                return true;
            }),row.end());
        }
    }
