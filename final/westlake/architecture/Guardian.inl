// A matched pair at the top landing. The round masses are separate from
// the shallow carving so the silhouette survives at the avenue distance.
void gateGuardian(Site& h,Frame a,float y,float handed){
    const Paint body(0xa39e90),worn(0xb0aa9d),mane(0x969388),cut(0x706d60),hole(0x57554e);
    auto mass=[&](Mesh& mesh,vec3 p,vec3 radius,Paint finish,int n,float roll=0){
        vec3 center=a(p.x,y+p.y,p.z),u=at(a.u),v=at(a.v);
        vec3 x=u*cosf(roll)+up*sinf(roll),b=-u*sinf(roll)+up*cosf(roll);
        auto rotate=[&](vec3 q){return x*q.x+b*q.y+v*q.z;};
        auto point=[&](vec3 normal){
            vec3 q=center+rotate(normal*radius);
            vec3 N=glm::normalize(rotate(normal/radius));
            mesh.vertices.push_back({q,N,{.5f+.5f*normal.x,.5f+.5f*normal.y},
                finish.c*(.932f+.068f*N.y),finish.k,finish.t});
        };
        int rings=std::max(2,n/2-1);
        auto base=std::uint32_t(mesh.vertices.size());
        point({0,-1,0});
        for(int i=0;i<rings;i++){
            float t=pi*((i+1.f)/(rings+1.f)-.5f);
            for(int j=0;j<n;j++)
                point({cosf(t)*cosf(j*tau/n),sinf(t),cosf(t)*sinf(j*tau/n)});
        }
        point({0,1,0});
        auto index=[&](int i,int j){return base+1+i*n+j%n;};
        for(int j=0;j<n;j++){
            mesh.indices.insert(mesh.indices.end(),{base,index(0,j),index(0,j+1),
                base+1+rings*n,index(rings-1,j+1),index(rings-1,j)});
            for(int i=0;i<rings-1;i++){
                auto x0=index(i,j),x1=index(i,j+1),y0=index(i+1,j),y1=index(i+1,j+1);
                mesh.indices.insert(mesh.indices.end(),{x0,y0,y1,x0,y1,x1});
            }
        }
    };
    // Raised, tapering seams on the face, collar and embroidered ball. A
    // continuous section keeps the turns smooth through the carved volutes.
    auto crest=[&](Mesh& mesh,auto path,int steps,float radius,Paint mat,
                   vec3 out=vec3(0,0,1),float taper=.73f){
        auto rotate=[&](vec3 v){return at(a.u)*v.x+up*v.y+at(a.v)*v.z;};
        constexpr int n=5;
        auto first=std::uint32_t(mesh.vertices.size());
        for(int i=0;i<=steps;i++){
            float t=float(i)/steps;
            vec3 u=glm::normalize(path(t+.001f)-path(t-.001f));
            vec3 v=glm::normalize(glm::cross(u,out));
            vec3 b=glm::cross(v,u);
            vec3 center=path(t);
            float r=radius*glm::mix(1.f,taper,t);
            for(int k=0;k<n;k++){
                float q=tau*k/n;
                vec3 normal=rotate(v*sinf(q)+b*cosf(q));
                mesh.vertices.push_back({at(a.p,y)+rotate(center)+normal*r,normal,
                    {t,float(k)/n},mat.c*(.934f+.066f*cosf(q)),mat.k,mat.t});
                if(!i)continue;
                auto j=first+(i-1)*n+k,d=first+(i-1)*n+(k+1)%n;
                mesh.indices.insert(mesh.indices.end(),{j,j+n,d+n,j,d+n,d});
            }
        }
    };
    box(h.m,a,y+.023f,1.128f,.124f,1.127f,mane);
    box(h.d,a,y+.097f,1.067f,.061f,1.094f,worn);
    mass(h.m,{0,.627f,-.103f},{.374f,.566f,.393f},body,12);
    mass(h.m,{0,.832f,.056f},{.414f,.348f,.328f},body,12);
    mass(h.m,{0,1.225f,.049f},{.421f,.397f,.38f},body,14);

    // Broad jaws under a raised lion's nose. The central gap and the teeth
    // follow the curve of the muzzle instead of sitting on the face plane.
    auto lip=[&](float t,float level,float depth){
        float u=2*t-1;
        return vec3(.296f*u,level+.078f*sq(u),depth-.168f*sq(u));
    };
    mass(h.d,{0,.912f,.325f},{.293f,.113f,.21f},body,12);
    mass(h.d,{0,1.038f,.391f},{.304f,.125f,.114f},hole,14);
    mass(h.d,{0,.984f,.435f},{.172f,.054f,.089f},mane,10);
    crest(h.d,[&](float t){return lip(t,.928f,.507f);},12,.046f,worn,{0,0,1},1);
    crest(h.d,[&](float t){return lip(t,1.104f,.523f);},12,.047f,worn,{0,0,1},1);
    for(int i=0;i<6;i++){
        float u=(i-2.5f)*.104f;
        mass(h.f,lip(.5f+u,1.066f,.52f),{.036f,.04f,.026f},body,8);
    }
    mass(h.d,{0,1.26f,.408f},{.089f,.142f,.114f},worn,10);
    mass(h.d,{0,1.194f,.457f},{.219f,.097f,.106f},worn,12);
    mass(h.d,{0,1.147f,.481f},{.121f,.081f,.099f},body,10);
    for(float k:{-1.f,1.f}){
        // Nose lobes turn back on themselves. Both eyes are part of the
        // same stone, the eyelid shadow doing the work of a pupil.
        mass(h.d,{.145f*k,1.187f,.483f},{.086f,.076f,.078f},worn,10);
        mass(h.d,{.124f*k,1.173f,.55f},{.047f,.028f,.018f},cut,9,.374f*k);
        mass(h.d,{.19f*k,1.292f,.368f},{.123f,.114f,.088f},cut.shade(1.11f),10);
        mass(h.d,{.19f*k,1.292f,.397f},{.078f,.071f,.071f},body,10);
        crest(h.d,[&](float t){
            float z=t*pi;
            return vec3(k*(.192f-.092f*cosf(z)),1.291f+.026f*t-.068f*sinf(z),.435f-.027f*t);
        },9,.024f,worn);
        crest(h.d,[&](float t){
            return vec3(k*(.037f+.326f*t),1.277f+.166f*t+.046f*sinf(t*pi),
                        .482f-.164f*t*t);
        },9,.055f,worn,{0,0,1},.64f);
        for(int i=0;i<2;i++){
            crest(h.f,[&](float t){
                return vec3(k*(.024f+.284f*t),1.325f+.049f*i+.15f*t+.039f*sinf(t*pi),
                            .456f-.041f*i-.143f*t*t);
            },7,.028f,body,{0,0,1},.61f);
        }
        mass(h.d,{.275f*k,1.158f,.324f},{.133f,.113f,.121f},body,10,-.376f*k);
        mass(h.d,{.183f*k,1.124f,.411f},{.14f,.082f,.103f},body,10,.117f*k);
        for(int i=0;i<2;i++){
            crest(h.f,[&](float t){
                return vec3(k*(.125f+.196f*t),1.093f+.081f*t+.034f*i,
                            .526f-.166f*t*t-.029f*i);
            },8,.027f,worn);
        }
        // Paired cheek curls, chin locks and rounded canine roots.
        crest(h.d,[&](float t){
            float u=t*4.97f;
            return vec3(k*(.269f+.081f*sinf(u)),1.053f+.087f*cosf(u),.38f-.075f*sinf(u));
        },10,.039f,worn);
        crest(h.d,[&](float t){
            return vec3(k*(.221f-.045f*sinf(t*pi)),1.121f-.107f*t,.441f+.034f*sinf(t*pi));
        },7,.035f,body,{0,0,1},.44f);
        for(int i=0;i<3;i++){
            crest(h.d,[&](float t){
                return vec3(k*(.043f+.065f*i+.036f*sinf(t*pi)),
                            .918f-.139f*t+.025f*i,.482f-.071f*t-.028f*i);
            },6,.037f,body,{0,0,1},.31f);
        }
        mass(h.d,{.384f*k,1.416f,.046f},{.158f,.107f,.121f},mane,10,.391f*k);
        mass(h.d,{.389f*k,1.411f,.104f},{.113f,.062f,.078f},cut.shade(1.18f),8,.391f*k);

        // Shoulders, gathered hindquarters and a planted forepaw. The other
        // paw compresses over a larger openwork-patterned stone ball.
        mass(h.m,{.259f*k,.375f,-.198f},{.218f,.29f,.315f},body,10,-.166f*k);
        mass(h.d,{.31f*k,.196f,-.044f},{.154f,.109f,.237f},worn,8);
        float lift=k==handed?.253f:0;
        mass(h.m,{.246f*k,.562f+.397f*lift,.201f},{.145f,.416f-.48f*lift,.194f},body,12,.159f*k);
        mass(h.m,{.234f*k,.213f+lift,.346f},{.171f,.119f,.198f},body,10);
        for(int i=0;i<4;i++){
            float q=i-1.5f;
            auto p=vec3(.232f*k+q*.073f,.198f+lift-.015f*fabsf(q),.49f-.015f*sq(q));
            mass(h.d,p,{.049f,.093f,.073f},worn,8,-.137f*q);
            crest(h.f,[&](float t){
                return p+vec3(.009f*q*t,.028f-.088f*t,.041f+.029f*sinf(t*2.63f));
            },5,.021f,body,{0,0,1},.27f);
        }
        if(lift>0){
            vec3 center(.225f*k,.299f,.377f);
            mass(h.m,center,{.188f,.186f,.188f},mane,14);
            for(int i=0;i<3;i++){
                float theta=pi*i/3.f;
                vec3 u(cosf(theta),sinf(theta),0),v(0,0,1);
                crest(h.d,[&](float t){
                    float q=tau*t;
                    return center+.187f*(u*cosf(q)+v*sinf(q));
                },16,.011f,worn,glm::cross(u,v),1);
            }
            crest(h.d,[&](float t){
                return center+vec3(.079f*cosf(tau*t),.079f*sinf(tau*t),.168f);
            },14,.012f,body,{0,0,1},1);
        }
    }
    // Cloud-scroll locks wrap from the brow over the crown to the neck.
    for(int i=0;i<13;i++){
        float t=-.584f+(pi+1.168f)*i/12.f;
        vec3 p(.414f*cosf(t),1.203f+.397f*sinf(t),.117f);
        vec3 radial(cosf(t),sinf(t),0),along(-sinf(t),cosf(t),0);
        vec3 out=radial*.64f+vec3(0,0,.7684f),cross=glm::cross(out,along);
        mass(h.d,p,{.117f,.106f,.143f},mane.shade(.956f+.111f*noise(i)),8,t);
        crest(h.f,[&](float v){
            float z=9.8f*v,r=.114f-.109f*v;
            return p+out*(.082f+.049f*v)+r*(along*cosf(z)+cross*sinf(z));
        },16,.028f,worn,out,.55f);
    }
    for(int i=0;i<12;i++){
        float t=tau*i/12;
        vec3 p(.339f*cosf(t),1.207f+.322f*sinf(t),-.194f);
        mass(h.d,p,{.167f,.141f,.173f},mane,8,t);
        crest(h.f,[&](float v){
            float z=8.17f*v+t,r=.113f-.107f*v;
            return p+vec3(r*cosf(z),r*sinf(z),-.123f-.042f*v);
        },12,.025f,body,{0,0,-1},.59f);
    }
    // Collar and pendant between the front paws.
    crest(h.d,[&](float t){
        return vec3(.352f*cosf(pi*t),.824f-.173f*sinf(pi*t),.104f+.276f*sinf(pi*t));
    },14,.043f,mane,{0,0,1},1);
    for(int i=0;i<=10;i++){
        float t=pi*i/10;
        mass(h.f,{.352f*cosf(t),.826f-.172f*sinf(t),.124f+.284f*sinf(t)},
             {.042f,.04f,.043f},worn,7);
    }
    lathe(h.d,a(0,.388f),y+.469f,1,10,body,{{0,.088f},{.02f,.092f},{.068f,.058f},
        {.12f,.066f},{.184f,.029f}},3);
}
