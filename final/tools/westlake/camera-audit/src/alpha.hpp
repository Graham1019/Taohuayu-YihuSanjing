// Countercheck any intersections with alpha-tested cards against the
// actual leaf texture, using bilinear sampling of the full-resolution map.
inline double alpha(const std::vector<unsigned char>& atlas,V uv){
    uv=uv*1024.-.5;
    int x=int(std::floor(uv.x)),y=int(std::floor(uv.y));
    auto get=[&](int a,int b){return atlas[4*((b&1023)*1024+(a&1023))+3]/255.;};
    return glm::mix(glm::mix(get(x,y),get(x+1,y),uv.x-x),
                    glm::mix(get(x,y+1),get(x+1,y+1),uv.x-x),uv.y-y);
}
inline bool leafActive(Tri t,const Camera& c,const std::array<vec2,3>& uv,
                       const std::vector<unsigned char>& atlas,int kind,P& witness){
    Poly poly;for(auto p:t)poly.push(p);
    poly.cut({1,0,0},c.w);poly.cut({-1,0,0},c.w);
    poly.cut({0,1,0},c.h);poly.cut({0,-1,0},c.h);
    std::vector<P> hits;
    for(int j=0;j<poly.n;j++){
        P a=poly.p[j],b=poly.p[(j+1)%poly.n];
        if(std::abs(a.z-c.near)<1.e-9)hits.push_back(a);
        if((a.z-c.near)*(b.z-c.near)<0)hits.push_back(a+(b-a)*((c.near-a.z)/(b.z-a.z)));
    }
    if(hits.empty())return true;
    P origin=t[0],a=t[1]-origin,b=t[2]-origin,n=cross(a,b);
    auto st=[&](P p){
        double v=dot(cross(p-origin,b),n)/sq(n),w=dot(cross(a,p-origin),n)/sq(n);
        return V(uv[0])*(1-v-w)+V(uv[1])*v+V(uv[2])*w;
    };
    for(size_t j=0;j<hits.size();j++){
        P p=hits[j],q=hits[(j+1)%hits.size()];V start=st(p),end=st(q);
        int steps=std::max(1,int(std::ceil(distance(start,end)*4096)));
        for(int k=0;k<=steps;++k){
            double dt=double(k)/steps;
            if(alpha(atlas,glm::mix(start,end,dt))>=(kind==53?.186:.479)){
                witness=c.world(glm::mix(p,q,dt));return true;
            }
        }
    }
    return false;
}
