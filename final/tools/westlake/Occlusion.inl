// Shared offline world-space occluder tree. Units are metres.
struct Ray {vec3 dir,inv;float reach;float first=.032f;};
struct Triangle {
    vec3 a,ab,ac;
#ifdef WL_PORCH
    vec3 pigment;
#endif
#ifdef WL_LOCAL_LIGHT
    float albedo;
#endif
    vec3 center() const {return a+(ab+ac)*(1.f/3.f);}
    float distance(vec3 o,const Ray& r)const{
        // Double-sided. The sky field and millimetre joinery probes use
        // different normal offsets and ray intervals.
        vec3 p=glm::cross(r.dir,ac);
        float det=glm::dot(ab,p);
        if(std::abs(det)<1.e-9f)return r.reach;
        float inv=1.f/det;
        vec3 s=o-a;
        float u=glm::dot(s,p)*inv;
        if(u<0.f||u>1.f)return r.reach;
        vec3 q=glm::cross(s,ab);
        float v=glm::dot(r.dir,q)*inv;
        if(v<0.f||u+v>1.f)return r.reach;
        float d=glm::dot(ac,q)*inv;
        return d>r.first&&d<r.reach?d:r.reach;
    }
};
struct Bounds {
    vec3 lo{1.e6f},hi{-1.e6f};
    void fit(vec3 p){lo=glm::min(lo,p);hi=glm::max(hi,p);}
    void fit(const Bounds& b){lo=glm::min(lo,b.lo);hi=glm::max(hi,b.hi);}
    void fit(const Triangle& t){fit(t.a);fit(t.a+t.ab);fit(t.a+t.ac);}
    float halfArea()const{
        vec3 d=glm::max(hi-lo,vec3(0));
        return d.x*(d.y+d.z)+d.y*d.z;
    }
    bool hit(vec3 o,const Ray& r)const{
        vec3 a=(lo-o)*r.inv,b=(hi-o)*r.inv;
        auto l=glm::min(a,b),h=glm::max(a,b);
        float nearD=std::max(std::max(l.x,l.y),std::max(l.z,r.first-.001f));
        float farD=std::min(std::min(h.x,h.y),std::min(h.z,r.reach));
        return nearD<=farD;
    }
};
struct Node:Bounds{
    unsigned start=0,n=0,axis=0;
};
struct Tree {
    std::vector<Triangle> faces;
    std::vector<Node> nodes;
    void split(unsigned cell,unsigned a,unsigned b){
        Node part;
        Bounds centers;
        for(unsigned j=a;j<b;++j){
            part.fit(faces[j]);centers.fit(faces[j].center());
        }
        part.lo-=vec3(.00046f);part.hi+=vec3(.00046f);
        part.start=a;part.n=b-a;
        if(part.n<=5){nodes[cell]=part;return;}
        constexpr unsigned bands=14;
        float best=part.halfArea()*float(part.n-1);
        int dimension=-1;float cut=0;
        for(int d=0;d<3;d++){
            float low=centers.lo[d],size=centers.hi[d]-low;
            if(size<.0001f)continue;
            Bounds bins[bands],left;
            unsigned counts[bands]{},n=0;
            float scale=bands/size,cost[bands];
            for(unsigned j=a;j<b;++j){
                auto& t=faces[j];
                unsigned s=std::min(bands-1,unsigned((t.center()[d]-low)*scale));
                ++counts[s];bins[s].fit(t);
            }
            for(unsigned j=0;j<bands;j++){
                left.fit(bins[j]);n+=counts[j];cost[j]=left.halfArea()*n;
            }
            Bounds right;n=0;
            for(unsigned j=bands-1;j>0;j--){
                right.fit(bins[j]);n+=counts[j];
                float c=right.halfArea()*n+cost[j-1];
                if(n&&n<part.n&&c<best){
                    best=c;dimension=d;cut=low+float(j)/scale;
                }
            }
        }
        if(dimension<0){nodes[cell]=part;return;}
        auto mid=std::partition(faces.begin()+a,faces.begin()+b,[&](const auto& t){
            return t.center()[dimension]<cut;
        });
        auto j=unsigned(mid-faces.begin());
        if(j==a||j==b){nodes[cell]=part;return;}
        part.n=0;part.axis=unsigned(dimension);part.start=unsigned(nodes.size());
        nodes.resize(part.start+2);nodes[cell]=part;
        split(part.start,a,j);split(part.start+1,j,b);
    }
    // Closest hit is only needed by the short-range reflectance bake.
    void closest(unsigned index,vec3 p,Ray& ray,unsigned& face)const{
        const Node* node=&nodes[index];
        for(;;){
            if(!node->hit(p,ray))return;
            if(node->n){
                for(unsigned i=node->start,e=i+node->n;i<e;i++){
                    float d=faces[i].distance(p,ray);
                    if(d<ray.reach){ray.reach=d;face=i;}
                }
                return;
            }
            unsigned first=ray.dir[node->axis]<0.f?1:0;
            closest(node->start+first,p,ray,face);
            node=&nodes[node->start+1-first];
        }
    }
    bool anyHit(unsigned index,vec3 p,const Ray& ray)const{
        const Node* node=&nodes[index];
        for(;;){
            if(!node->hit(p,ray))return false;
            if(node->n){
                for(unsigned i=node->start,e=i+node->n;i<e;i++)
                    if(faces[i].distance(p,ray)<ray.reach)return true;
                return false;
            }
            unsigned nearChild=ray.dir[node->axis]<0.f?1:0;
            if(anyHit(node->start+nearChild,p,ray))return true;
            node=&nodes[node->start+(1-nearChild)];
        }
    }
};
