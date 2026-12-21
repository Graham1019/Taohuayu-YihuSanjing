// Material codes local to flora. Twig surfaces use the four-channel map.
// Blossoms and leaflets on the tips, pond plants, rushes and litter are meshes.
enum Surface {
    Trunk=32, Live=33, GoldLeaf, FireLeaf, WillowLeaf, PeachLeaf, RedFir,
    Shrub, Meadow, Rose, PeachBloom,
    Blade, LotusLeaf, LotusFlower, Spent, Sedge, Fallen, Floater,
    LotusStem, PeachPetal, SeedHead, Twigs, RosePetal, TwigSnow
};
static_assert(int(Trunk)==int(Foliage),"flora material range");

struct Pen {
    Mesh mesh;
    uint32_t v(vec3 p,vec3 n,vec3 c,int kind,vec2 uv={},float part=0) {
        mesh.vertices.push_back({p,unit(n),uv,clamp(c,vec3(0),vec3(1.27f)),float(kind),part});
        return uint32_t(mesh.vertices.size()-1);
    }
    void tri(uint32_t a,uint32_t b,uint32_t c,bool orient=true) {
        const auto& x=mesh.vertices[a]; const auto& y=mesh.vertices[b]; const auto& z=mesh.vertices[c];
        // Polar fans can have equal endpoints but different UVs. Reject
        // before the cross product, which may use fused arithmetic.
        if(x.p==y.p||x.p==z.p||y.p==z.p)return;
        vec3 n=cross(y.p-x.p,z.p-x.p);
        if(dot(n,n)<1.e-21f)return;
        if(orient && dot(n,x.n+y.n+z.n)<0)std::swap(b,c);
        mesh.indices.insert(mesh.indices.end(),{a,b,c});
    }
    void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d,bool orient=true) {
        tri(a,b,c,orient);tri(c,d,a,orient);
    }
    static vec3 tangent(vec3 d) {
        return unit(cross(d,std::abs(d.y)>.92f?vec3(0,0,1):Y));
    }
    // Interpolate the measured forks, retaining every parent/child join.
    template<size_t N>
    static std::array<vec3,2*N-1> smoothPath(const std::array<vec3,N>& path) {
        std::array<vec3,2*N-1> out{};
        for(size_t i=0;i<N;++i) {
            out[i*2]=path[i];
            if(i+1==N)break;
            auto a=path[i],b=path[i+1];
            auto u=i?path[i-1]:a;
            auto w=i+2<N?path[i+2]:b;
            out[i*2+1]=.5625f*(a+b)-.0625f*(u+w);
        }
        return out;
    }
    // A swept branch, slightly fluted on old trees. Index rows pass through
    // every fork used by child branches at the current resolution.
    template<size_t N>
    void branch(const std::array<vec3,N>& path,float radius,float tipRadius,int sides,
                vec3 col,int surface=Trunk,float seed=-1,bool buttress=false) {
        vec3 axis=tangent(unit(path[1]-path[0]));
        float arc=0,total=0;
        if(buttress)
            for(unsigned k=1;k<N;++k)total+=length(path[k]-path[k-1]);
        for(unsigned i=0;i<N;++i) {
            float t=float(i)/(N-1);
            vec3 p=path[i],prev=path[i?i-1:0],next=path[i+1<N?i+1:i];
            vec3 d=unit(next-prev);
            axis=unit(axis-dot(axis,d)*d,tangent(d));vec3 side=cross(d,axis);
            arc+=distance(p,prev);
            if(buttress)t=clamp(arc/std::max(.001f,total),0.f,1.f);
            float r=mix(tipRadius,radius,std::pow(1.f-t,.78f));
            if(buttress)r*=1.f+.52f*std::exp(-std::max(0.f,p.y)*4.1f);
            uint32_t row=uint32_t(mesh.vertices.size());
            for(int j=0;j<=sides;++j) {
                float a=float(j)*tau/sides;
                vec3 n=axis*std::cos(a)+side*std::sin(a);
                float ridge=0;
                if(sides>=6)
                    ridge=(.029f*std::sin(3*a+arc*.7f)+.032f*std::sin(5*a-arc*.31f));
                float deco=surface==Trunk?r:seed;
                auto idx=v(p+n*(r*(1+ridge)),n+d*(radius-tipRadius)/std::max(.07f,distance(path.front(),path.back())),
                           col*(1.f+1.52f*ridge),surface,{arc,a*radius},deco);
                if(i && j)quad(row+j-1-sides-1,row+j-sides-1,idx,idx-1);
            }
        }
    }
    // A narrow crossed splinter, used only when trunk width is a few pixels.
    void stem(vec3 a,vec3 b,float r,float end,vec3 color,int kind=Trunk,float seed=-1,int axes=2) {
        vec3 dir=unit(b-a);
        vec3 orth=tangent(dir);
        for(int i=0;i<axes;++i) {
            vec3 n=unit(cross(dir,orth));
            float val=kind==Trunk?r:seed;
            uint32_t k=v(a-r*orth,n-.58f*orth,color,kind,{0,0},val);
            v(a+r*orth,n+.58f*orth,color,kind,{0,r},val);
            v(b+end*orth,n+.58f*orth,color,kind,{length(a-b),end},val);
            v(b-end*orth,n-.58f*orth,color,kind,{length(a-b),0},val);
            quad(k,k+1,k+2,k+3);
            orth=n;
        }
    }
    static vec2 tileUV(int cell,float u,float v) {
        // Outer pixels outside the cluster remain empty to protect mip maps.
        return (vec2(float(cell%4),float(cell/4))+vec2(.021f+.958f*u,.006f+.979f*v))*.25f;
    }
    // Bend a fan around the centre rib, or along a hanging shoot. The top
    // and bottom halves are lit from different normals even at middle LOD.
    void spray(vec3 a,vec3 b,vec3 across,vec3 bend,vec3 cap,vec3 col,int surface,
               int cell,float seed,int rows=2,int cols=2) {
        vec3 width=unit(across);
        vec3 axis=unit(b-a);
        vec3 face=unit(cross(axis,width));
        if(dot(face,cap)<0)face=-face;
        float arc=length(b-a);
        float crease=cols==1?0.f:.087f*length(across);
        for(int i=0;i<=rows;++i) {
            float t=float(i)/rows,mid=t*(1-t)*4;
            vec3 center=mix(a,b,t)+bend*mid;
            uint32_t row=uint32_t(mesh.vertices.size());
            // Inset toward the root: first row only has a small shoot.
            float taper=rows==1?1.f:(i==0?.51f:1.f);
            vec3 baseNormal=unit(mix(cap,face,.29f)+axis*(.29f*t-.12f)+bend*((2*t-1)/std::max(.7f,arc)));
            for(int j=0;j<=cols;++j) {
                float u=float(j)/cols, side=2*u-1;
                vec3 here=center+across*(taper*.5f*side)-face*(crease*std::abs(side)*mid);
                auto k=v(here,baseNormal+.54f*side*width,col*mix(.84f,1.08f,t),surface,tileUV(cell,u,t),seed);
                if(i && j)quad(row+j-1-cols-1,row+j-cols-1,k,k-1);
            }
        }
    }
    void blade(vec3 p,vec3 tip,vec3 span,vec3 up,vec3 color,int kind,float seed) {
        vec3 a=mix(p,tip,.43f)+up*(.25f*length(span));
        uint32_t k=v(p,up,color*.72f,kind,{0,.5f},seed);
        v(a-span,up-unit(span)*.32f,color,kind,{.44f,0},seed);
        v(tip,up+unit(tip-p)*.28f,color*1.06f,kind,{1,.5f},seed);
        v(a+span,up+unit(span)*.32f,color,kind,{.44f,1},seed);
        quad(k,k+1,k+2,k+3);
    }
};
