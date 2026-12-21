// Liulang. Use the 55 m survey axis, not a projection from the camera.
// Joints are the cells of a clipped Voronoi diagram in metres, with a
// second, inset ring for worn arrises. The load-bearing deck remains the
// original surface. These are shallow dress stones, never a bridge.
struct WillowCourt : Tool {
    using Polygon=std::vector<vec2>;
    std::mt19937 gen{0x49514d75u};
    const vec2 u=normalize(willowLane::endPoint-willowLane::origin),v=perpendicular(u);
    vec2 plan(vec2 s) const{return willowLane::origin+s.x*u+s.y*v;}
    vec3 point(vec2 s,float lift)const{
        auto p=plan(s);
        return at(p,ground(p)+lift);
    }
    float dice(){return std::generate_canonical<float,24>(gen);}
    static void trim(Polygon& cell,Polygon& scratch,vec2 middle,vec2 normal){
        scratch.clear();
        auto a=cell.back();
        float h=dot(a-middle,normal);
        for(auto b:cell){
            float d=dot(b-middle,normal);
            if((d>0)!=(h>0))scratch.push_back(mix(a,b,h/(h-d)));
            if(d<=0)scratch.push_back(b);
            a=b;h=d;
        }
        cell.swap(scratch);
    }
    void lay(const Polygon& cell,bool strip){
        // Preserve handedness in xz. Both the top and its chipped edge
        // share the polygonal footprint but use different normals.
        size_t n=cell.size();
        if(n<3)return;
        vec2 o(0);for(auto p:cell)o+=p;o/=float(n);
        float size=10.f;
        for(size_t i=0;i<n;++i){
            auto a=cell[i],d=cell[(i+1)%n]-a;
            if(length(d)<.00015f)throw std::logic_error("Liulang duplicate course point");
            size=std::min(size,std::abs(dot(a-o,perpendicular(normalize(d)))));
        }
        if(size<.003f)throw std::logic_error("Liulang degenerate paver");
        float gap=(strip?.0031f:.0028f)+dice()*.0023f;
        float bevel=std::min(.51f*size,strip?.0074f:.0071f+.006f*dice());
        float rise=(strip?.0095f:.0049f)+dice()*(strip?.0023f:.0048f);
        float hue=dice();
        auto c=strip?mix(vec3(.588f,.537f,.454f),vec3(.665f,.632f,.579f),dice()):
                     mix(vec3(.371f,.409f,.459f),vec3(.534f,.516f,.492f),hue);
        c*=strip?.911f+.117f*dice():.864f+.249f*dice();
        part=strip?62.f:61.f;
        const auto root=vertex(point(o,rise+.0011f),up,c*1.036f,o);
        for(auto p:cell){
            auto d=p-o;
            float span=length(d);
            float shrink=std::min(.565f,(gap+bevel)/span);
            vec2 inside=p-shrink*d;
            vec2 outside=p-d*std::min(.271f,gap/span);
            float lift=rise+.0012f*(dice()-.59f);
            auto a=point(inside,lift),b=point(outside,strip?.001f:.0004f);
            vec3 dir=normalize(at(u*d.x+v*d.y,0));
            vec3 normal=normalize(dir*(a.y-b.y)+up*length(xz(a-b)));
            vertex(a,normalize(up+dir*.074f),c*(.927f+.086f*dice()),inside);
            vertex(a,normalize(normal+.481f*up),c*.908f,inside);
            vertex(b,normal,c*(strip?.806f:.754f),outside);
        }
        for(unsigned j=0;j<n;++j){
            auto a=root+1+3*j,b=root+1+unsigned(3*((j+1)%n));
            m.indices.insert(m.indices.end(),{root,a,b});
            quad(a+1,a+2,b+2,b+1);
        }
    }
    void make(Model& model){
        kind=Stone;
        // The water channel begins beyond the last tree bay. Stop before
        // it rather than bridging a break in the shore with flagstones.
        constexpr int along=173,across=15;
        using namespace willowLane;
        constexpr float ds=(end-start)/along,dv=2*edge/across;
        std::array<vec2,along*across> seed;
        for(int i=0;i<along;++i)for(int j=0;j<across;++j){
            float a=.08f+.84f*dice(),b=.071f+.858f*dice();
            seed[i*across+j]={start+(i+a)*ds,-edge+(j+b)*dv};
        }
        Polygon cell,scratch;
        cell.reserve(12);scratch.reserve(12);
        // Neighbours farther than three jittered cells cannot dominate.
        for(int i=0;i<along;++i){
            for(int j=0;j<across;++j){
                auto site=seed[i*across+j];
                cell={{start,-edge},{start,edge},{end,edge},{end,-edge}};
                for(int y=std::max(0,i-3);y<=std::min(along-1,i+3);++y){
                    for(int z=std::max(0,j-3);z<=std::min(across-1,j+3);++z){
                        auto other=seed[y*across+z];
                        if(site==other)continue;
                        trim(cell,scratch,(site+other)*.5f,other-site);
                    }
                }
                // When a bisector lands near a corner, weld the two
                // ends of a microscopic edge instead of dropping the cell.
                for(size_t k=cell.size();k>0;--k){
                    if(length(cell[k-1]-cell[k%cell.size()])<.00092f)
                        cell.erase(cell.begin()+k-1);
                }
                lay(cell,false);
            }
            if((i+1)%37==0||i==along-1){
                model.add(std::move(m),0,89.f,false);
                m=Mesh{};
            }
        }
        for(auto [center,w]:courses){
            float s=start+dice()*.433f;
            while(s<end-.264f){
                float next=std::min(end,s+.841f+.571f*dice());
                float v=center+.011f*(dice()-.5f);
                lay({{s,v-w},{s,v+w},{next,v+w},{next,v-w}},true);
                s=next;
            }
        }
        model.add(std::move(m),0,87.f,false);
    }
};
