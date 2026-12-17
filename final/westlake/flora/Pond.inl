// Curved peltate leaves, folded emergent shoots, cupped tepals and spent
// receptacles. Local origin is the waterline at each root, +X is the lean.
struct Nelumbo : Pen {
    Form form;
    int lod;
    Seed rng;
    const vec3 stemColor{.365f,.453f,.154f};
    const vec3 oldStem{.369f,.272f,.162f};
    Nelumbo(Form f,int l):form(f),lod(l),rng(2093+f*311u) {}

    void stalk(vec3 top,vec3 c,int kind,float radius=.0075f) {
        vec3 foot=-Y*.11f;
        vec3 bend=vec3(-.033f,.011f,.014f);
        if(lod==0) {
            std::array<vec3,4> spine{foot,mix(foot,top,.28f)+bend,mix(foot,top,.79f)+bend*.61f,top};
            branch(spine,radius,radius*.82f,5,c,kind,0);
        }else if(lod<=2)stem(foot,top,radius*1.21f,radius,c,kind,0,lod==2?1:2);
        else if(form!=Pads)stem(foot,top,radius*1.67f,radius*1.33f,c,kind,0,1);
    }
    // A shallow cup at the petiole, then an asymmetric upturn and a
    // ruffled outer rim. Us and Vs run along and around the radial ribs.
    void leaf(vec3 center,bool floating) {
        int sides=lod==0?44:lod==1?20:lod==2?10:6;
        int bands=lod==0?5:lod==1?2:1;
        float r=floating?.245f:.304f;
        auto point=[&](float a,float t) {
            float cut=std::min(1.f,std::abs(std::sin(a*.5f))*16.f);
            float ripple=std::sin(6*a+.4f)+.51f*std::sin(a*11.0f);
            float margin=(.942f+.083f*std::sin(3*a+.73f)+.038f*ripple);
            float taper=t*(margin-.132f*(1.f-cut)*t);
            float x=r*taper*std::cos(a),z=r*taper*std::sin(a);
            float slope=std::sin(2*a+.82f)*.208f+std::cos(a+.23f)*.391f;
            float h=t*(.379f+.82f*slope)+t*t*(.068f*ripple-.249f*t);
            if(floating)h=.083f*h+.029f*t;
            return center+vec3(x,r*h,z);
        };
        for(int j=0;j<=sides;++j) {
            float u=float(j)/sides,a=tau*u;
            uint32_t col=uint32_t(mesh.vertices.size());
            for(int i=0;i<=bands;++i) {
                float t=i/float(bands);
                float q=std::max(.03f,t);
                vec3 along=point(a,q+.013f)-point(a,q-.013f);
                vec3 around=point(a+.041f,q)-point(a-.041f,q);
                vec3 n=i?unit(cross(around,along)):Y;
                n=unit(mix(n,Y,.116f));
                vec3 c=mix(vec3(.439f,.559f,.276f),freshColor(floating),std::sqrt(t));
                c*=.948f+.082f*std::cos(a-.28f)+.037f*std::cos(a*13.f);
                uint32_t k=v(point(a,t),n,c,LotusLeaf,{t,u},0);
                if(i && j)quad(col+i-bands-2,col+i-bands-1,k,k-1);
            }
        }
    }
    static vec3 freshColor(bool floating) {
        return floating?vec3(.231f,.462f,.277f):vec3(.159f,.366f,.236f);
    }
    void rolled(vec3 center) {
        vec3 axis=unit(vec3(.53f,.74f,.06f)),along=tangent(axis),up=cross(axis,along);
        int rings=lod==0?5:lod==1?4:2;
        int sides=lod==0?13:lod==1?8:4;
        for(int i=0;i<=rings;++i) {
            float t=float(i)/rings;
            float g=.36f+.64f*std::sin(t*pi);
            uint32_t row=uint32_t(mesh.vertices.size());
            for(int j=0;j<=sides;++j) {
                float a=float(j)/sides;
                float k=a*7.25f;
                vec3 n=std::cos(k)*along+std::sin(k)*up;
                vec3 p=center+axis*((t-.48f)*.367f)+(.027f+std::abs(.5f-a)*.042f)*g*n;
                vec3 c=mix(vec3(.307f,.523f,.143f),vec3(.664f,.75f,.345f),a);
                auto ix=v(p,n+.39f*(t-.5f)*axis,c,LotusLeaf,{a,t},0);
                if(i && j)quad(row+j-sides-2,row+j-sides-1,ix,ix-1);
            }
        }
    }
    // A rose and a lotus use the same thin shell, with distinct profiles.
    void petal(vec3 base,vec3 axis,vec3 ray,float w,float h,float outreach,
               vec3 foot,vec3 rim,int kind,int rows,int cols,float identity=0) {
        vec3 side=unit(cross(ray,axis));
        auto point=[&](float t,float u) {
            float width=.037f+.963f*std::pow(std::max(.0f,std::sin(t*pi)),.896f);
            if(kind==LotusFlower)t=.5f-.5f*std::cos(t*pi);
            if(kind!=LotusFlower)width=.284f+.716f*std::sin(t*2.31f);
            float dip=width*w*u*u;
            float y=h*(t*(1.51f-.51f*t))-.245f*dip;
            float run=outreach*t-w*(.205f*width-.088f+.218f*width*u*u);
            return base+side*(w*width*u)+axis*y+ray*run;
        };
        for(int i=0;i<=rows;++i) {
            uint32_t row=uint32_t(mesh.vertices.size());
            float t=i/float(rows);
            for(int j=0;j<=cols;++j) {
                float u=2.f*j/cols-1.f;
                vec3 p=point(t,u);
                vec3 n=unit(cross(point(t,u+.018f)-point(t,u-.018f),
                                  point(t+.018f,u)-point(t-.018f,u)));
                if(dot(n,axis)<0)n=-n;
                float blend=clamp(t*t+.184f*std::abs(u),0.f,1.f);
                vec3 c=mix(foot,rim,blend)*(.862f+.192f*t);
                auto id=v(p,n,c,kind,{t,(u+1)*.5f},identity);
                if(i && j)quad(row+j-cols-2,row+j-cols-1,id,id-1);
            }
        }
    }
    void receptacle(vec3 center,vec3 axis,float radius,int kind) {
        vec3 a=tangent(axis),b=cross(axis,a);
        int sides=lod==0?14:lod==1?9:5;
        bool fresh=kind==LotusFlower;
        vec3 c=fresh?vec3(.992f,.756f,.165f):vec3(.435f,.443f,.133f);
        vec3 face=center+axis*(radius*.82f);
        uint32_t top=v(face,axis,c*1.15f,kind,{0,0},0);
        for(int i=0;i<=sides;++i) {
            float t=float(i)/sides;
            vec3 n=std::cos(t*tau)*a+std::sin(t*tau)*b;
            auto k=v(center+radius*.276f*n,n-axis*.511f,c*.678f,kind,{0,t},0);
            v(face+radius*n,n-axis*.353f,c,kind,{1,t},0);
            v(face+radius*n,axis+n*.132f,c*1.087f,kind,{1,t},0);
            if(i){quad(k-2,k-1,k+1,k);tri(top,k-1,k+2);}
        }
        if(lod==0) {
            for(int i=0;i<16;++i) {
                float t=.762f*std::sqrt(i/16.f);
                vec3 d=a*std::cos(phyllo*i)+b*std::sin(phyllo*i);
                vec3 at=face+radius*t*d+.002f*axis;
                uint32_t k=v(at,.92f*axis,c*.75f,kind,{},0);
                for(int j=0;j<=5;++j) {
                    vec3 n=std::cos(tau*j/5)*a+std::sin(tau*j/5)*b;
                    v(at+n*(radius*.118f),axis+.31f*n,c*.36f,kind,{},0);
                    if(j)tri(k,k+j,k+j+1);
                }
            }
        }
    }
    // A closed bud has an asymmetric pear-shaped core. Independent,
    // overlapping tepals wind up it. The shorter outer sepals cup the
    // base just above the stem and leave the pointed pink tip visible.
    void closedBud(vec3 base,vec3 axis) {
        vec3 a=tangent(axis),b=cross(axis,a);
        auto spoke=[&](float phi){return std::cos(phi)*a+std::sin(phi)*b;};
        auto profile=[](float t){
            float belly=std::pow(std::max(0.f,4*t*(1-t)),.622f);
            return .0062f*(1-t)+.0358f*belly*(1.239f-.697f*t);
        };
        auto core=[&](float t){return base+.117f*t*axis+.0051f*t*t*b;};
        int rings=lod==0?12:lod==1?7:lod==2?4:3;
        int sides=lod==0?16:lod==1?9:lod==2?6:4;
        vec3 baseGreen(.363f,.486f,.166f);
        vec3 rose(.901f,.194f,.412f);
        for(int j=0;j<=rings;++j) {
            uint32_t row=uint32_t(mesh.vertices.size());
            float t=float(j)/rings;
            vec3 col=mix(baseGreen,vec3(.982f,.601f,.661f),smoothstep(.0f,.45f,t));
            col=mix(col,rose,smoothstep(.41f,.941f,t));
            float slope=(profile(clamp(t-.017f,0.f,1.f))-profile(clamp(t+.017f,0.f,1.f)))/.0037f;
            for(int k=0;k<=sides;++k) {
                float u=float(k)/sides;
                vec3 d=spoke(tau*u);
                auto i=v(core(t)+profile(t)*d,d+axis*slope,col,LotusFlower,{t,u},.31f);
                if(j&&k)quad(row+k-sides-2,row+k-sides-1,i,i-1);
            }
        }
        if(lod>1)return;
        const int count=lod==0?12:8;
        for(int n=0;n<count;++n) {
            bool sepal=n<4;
            float angle=phyllo*n+.197f;
            float stop=sepal?rng(.287f,.467f):rng(.716f,1.f);
            float start=sepal?.004f:rng(.056f,.229f);
            float span=sepal?.931f:.705f;
            float twist=rng(.261f,.597f);
            float peel=(sepal?.0017f:.00049f)+.0061f*(1.f-n/float(count));
            auto point=[&](float t,float u) {
                float q=mix(start,stop,clamp(t,0.f,1.f));
                float w=std::pow(std::max(0.f,std::sin(pi*t)),.723f);
                vec3 ray=spoke(angle+(w+.041f)*span*u+twist*(t-.37f));
                float offset=peel*(.121f+.86f*w+.217f*u*w+.616f*t*t*t);
                return core(q)+ray*(profile(q)+offset)+axis*(.0031f*t*t);
            };
            int rows=lod==0?9:4,cols=lod==0?5:3;
            for(int j=0;j<=rows;++j) {
                uint32_t row=uint32_t(mesh.vertices.size());
                float t=float(j)/rows;
                for(int k=0;k<=cols;++k) {
                    float u=2.f*k/cols-1;
                    vec3 x=point(t,u);
                    vec3 norm=unit(cross(point(t,u+.016f)-point(t,u-.016f),
                                         point(t+.016f,u)-point(t-.016f,u)));
                    if(dot(norm,x-core(mix(start,stop,t)))<0)norm=-norm;
                    vec3 c=sepal?mix(baseGreen,vec3(.747f,.637f,.344f),t):
                               mix(vec3(1.f,.694f,.687f),vec3(.973f,.349f,.562f),t);
                    c=mix(c,sepal?vec3(.718f,.459f,.307f):rose,smoothstep(.464f,1.08f,t+.203f*u*u));
                    c*=.858f+.173f*t+.062f*u;
                    auto i=v(x,norm,c,LotusFlower,{t,.5f+.5f*u},.41f);
                    if(j&&k)quad(row+k-cols-2,row+k-cols-1,i,i-1);
                }
            }
        }
    }
    // Three whorls. The inner tepals lean inward at the rim while the
    // lower, wider outer ones catch the light on either side of a crease.
    void openLotus(vec3 base,vec3 axis) {
        vec3 a=tangent(axis),b=cross(axis,a);
        if(lod>=3) {
            for(int j=0;j<5;++j) {
                vec3 d=std::cos(tau*j/5)*a+std::sin(tau*j/5)*b;
                vec3 tip=base+axis*(j%2?.087f:.057f)+d*.127f;
                blade(base,tip,.073f*cross(axis,d),axis-.22f*d,
                      mix(vec3(.962f,.495f,.602f),vec3(1.f,.789f,.779f),j*.233f),LotusFlower,0);
            }
            return;
        }
        for(int ring=0;ring<3;++ring) {
            int m=lod==0?(ring==1?9:7):lod==1?(ring==2?4:6):(ring==0?5:3);
            for(int j=0;j<m;++j) {
                float phi=tau*j/m+ring*phyllo+rng(-.079f,.077f);
                vec3 ray=std::cos(phi)*a+std::sin(phi)*b;
                vec3 side=cross(axis,ray);
                float width=(.050f-.0081f*ring)*rng(.891f,1.098f);
                float h=(.042f+.026f*ring)*rng(.777f,1.119f);
                float reach=(.136f-.0312f*ring)*rng(.917f,1.085f);
                float twist=rng(-.29f,.26f);
                float turn=rng(.003f,.009f)+.006f*ring;
                float blush=rng(.179f,.892f);
                auto point=[&](float t,float u) {
                    float q=std::max(0.f,std::sin(t*pi));
                    float w=.016f+.984f*std::pow(q,.624f)*(.796f+.377f*t);
                    float bend=t*(1.f+.251f*ring*(1-t));
                    float span=.013f+reach*bend+turn*q-width*.286f*w*u*u;
                    float rise=h*(.32f*t+.68f*t*t)+width*w*(.171f*u*u+.112f*twist*u);
                    rise-=.0135f*t*t*t*t;
                    return base+ray*span+axis*(rise+.0024f*ring)+side*(width*(w*u+twist*t*t));
                };
                int rows=lod==0?8:lod==1?5:2,cols=lod==0?6:lod==1?3:2;
                for(int r=0;r<=rows;++r) {
                    float t=float(r)/rows;
                    uint32_t row=uint32_t(mesh.vertices.size());
                    for(int c=0;c<=cols;++c) {
                        float u=float(c)*2/cols-1.f;
                        vec3 n=unit(cross(point(t+.015f,u)-point(t-.015f,u),
                                          point(t,u+.016f)-point(t,u-.016f)));
                        if(dot(n,axis)<0)n=-n;
                        vec3 warm(1.f,.79f,.715f),rose(.964f,.235f,.454f);
                        float dye=smoothstep(.225f,1.f,t+.153f*u*u);
                        vec3 tint=mix(warm,rose,dye*(.58f+.398f*blush));
                        tint*=.747f+.268f*smoothstep(0.f,.426f,t)+.044f*u*u;
                        auto i=v(point(t,u),n,tint,LotusFlower,{t,.5f+.5f*u},.52f);
                        if(r&&c)quad(row+c-cols-2,row+c-cols-1,i,i-1);
                    }
                }
            }
        }
        receptacle(base+.013f*axis,axis,.027f,LotusFlower);
        if(lod<2)for(int i=0;i<(lod==0?74:21);++i) {
            float angle=i*phyllo;
            vec3 ray=std::cos(angle)*a+std::sin(angle)*b;
            float r=rng(.029f,.044f),h=rng(.028f,.049f);
            vec3 tip=base+r*ray+axis*h;
            stem(base+.021f*ray,tip,.00087f,.0013f,{1.f,.728f,.227f},LotusFlower,0,1);
            if(lod==0) {
                vec3 e=tip+.0046f*ray+.0033f*axis;
                blade(tip,e,cross(axis,ray)*.0024f,axis,{1.17f,.829f,.12f},LotusFlower,0);
            }
        }
    }
    void flower(bool bud) {
        vec3 axis=unit(bud?vec3(.094f,1,.048f):vec3(.066f,1,.385f));
        vec3 base=bud?vec3(.16f,.869f,.027f):vec3(.181f,.954f,.04f);
        stalk(base,stemColor,LotusFlower,.0074f);
        if(bud)closedBud(base,axis);
        else openLotus(base,axis);
    }
    // The blade buckles across a main vein. Its two sides dry at different
    // rates. One type retains a broad section, the other crumples and hangs
    // below the petiole. Preserve the folded silhouettes even at mid-lake.
    void spentBlade(vec3 center) {
        bool broad=form==Shredded;
        int n=lod==0?32:lod==1?17:lod==2?11:lod==3?8:5;
        int m=lod==0?4:lod==1?2:1;
        auto point=[&](float a,float t) {
            float wave=.117f*std::sin(a*5-.761f)+.081f*std::sin(a*11+.6f);
            float tear=std::pow(.5f+.5f*std::sin(a*7-.729f),6.f);
            float reach=(.939f+wave+.12f*std::cos(3*a)-.396f*tear)*t;
            float x=std::cos(a)*reach,z=std::sin(a)*reach;
            float fold=.195f*std::sin(a*3+.411f)*t+.127f*std::sin(a*6-.552f)*t;
            if(broad) {
                float y=fold+.716f*x+.312f*z+.414f*std::abs(z)-.581f*t*t*t;
                return center+vec3(.223f*x+.022f*z*t,.218f*y,.139f*z+.037f*x);
            }
            float y=fold-.212f*x+.519f*z-1.053f*t*t;
            return center+vec3(.125f*x+.083f*t*t,.213f*y,.061f*z-.074f*x*t);
        };
        auto color=[&](float a,float t) {
            vec3 c=broad?vec3(.674f,.615f,.286f):vec3(.599f,.427f,.194f);
            vec3 straw=broad?vec3(.913f,.714f,.317f):vec3(.787f,.591f,.327f);
            c=mix(c,straw,.565f+.33f*std::sin(3*a+.12f));
            float burn=smoothstep(.612f,1.15f,t+.114f*std::cos(11*a));
            return mix(c,vec3(.397f,.286f,.134f),burn*.87f);
        };
        for(int j=0;j<=n;++j) {
            float u=j/float(n),a=tau*u;
            uint32_t col=uint32_t(mesh.vertices.size());
            for(int i=0;i<=m;++i) {
                float t=i/float(m),r=std::max(.058f,t);
                auto along=point(a,r+.023f)-point(a,r-.023f);
                auto around=point(a+.073f,r)-point(a-.073f,r);
                vec3 normal=unit(cross(around,along)+.000005f*Y);
                auto k=v(point(a,t),normal,color(a,t),Spent,{t,u},.69f);
                bool cut=m>=2&&i==m&&((j*17+1)%13<3);
                if(i&&j&&!cut)quad(col+i-m-2,col+i-m-1,k,k-1);
            }
        }
        // Do not interrupt the indexed columns of the lamina above.
        if(lod==0)for(int j=1;j<n;j+=4) {
            float a=tau*j/n;
            vec3 mid=point(a,.58f);
            vec3 toe=point(a,1.f)+vec3(.014f,-.034f,.011f);
            stem(center,mid,.0016f,.0013f,oldStem,Spent,0,1);
            stem(mid,toe,.0013f,.0006f,oldStem,Spent,0,1);
        }
    }
    void winter() {
        vec3 split(-.124f,.327f,.057f);
        vec3 grain(.573f,.433f,.229f);
        if(form==ReedStem) {
            vec3 tip(.203f,.772f,-.12f);
            vec3 splitEnd=split+vec3(-.226f,-.146f,-.027f);
            if(lod<=2) {
                auto bent=std::array<vec3,4>{-.11f*Y,{.011f,.236f,.013f},{.113f,.641f,-.048f},tip};
                if(lod==0)branch(smoothPath(bent),.0068f,.0043f,4,grain,Spent,0);
                else for(int k=0;k<3;++k)stem(bent[k],bent[k+1],.0074f,.0057f,grain,Spent,0,1);
            }else stem(-.11f*Y,tip,.009f,.007f,grain,Spent,0,1);
            vec3 elbow=tip+vec3(.098f,-.147f,.043f);
            stem(tip,elbow,.0056f,.0038f,grain*1.17f,Spent,0,1);
            if(lod<=2)stem(elbow,tip+vec3(.113f,-.272f,.038f),.0042f,.0013f,oldStem,Spent,0,1);
            stem(-.09f*Y,split,.0078f,.0039f,oldStem,Spent,0,1);
            stem(split,splitEnd,.0039f,.0011f,grain,Spent,0,1);
            return;
        }
        bool broad=form==Shredded;
        vec3 tip=broad?vec3(-.071f,.582f,.094f):vec3(.162f,.686f,-.126f);
        vec3 end=broad?vec3(.024f,.759f,.131f):vec3(.383f,.465f,-.157f);
        stalk(tip,grain,Spent,.0077f);
        if(lod<=1) {
            vec3 bend=mix(tip,end,.56f)+vec3(.0f,.038f,.019f);
            stem(tip,bend,.0072f,.0061f,grain,Spent,0);
            stem(bend,end,.0062f,.0051f,grain,Spent,0);
        }else stem(tip,end,.0091f,.0067f,grain,Spent,0,1);
        spentBlade(end);
        vec3 broken(-.154f,broad?.427f:.576f,-.139f);
        stem(-.12f*Y,broken,.0072f,.0048f,oldStem,Spent,0,1);
        stem(broken,broken+vec3(.09f,-.172f,.087f),.0049f,.0023f,grain,Spent,0,1);
    }
    Mesh grow() {
        switch(form) {
        case Pads:leaf(.021f*Y,true);break;
        case PadRise:{
            vec3 center(.108f,.512f,.15f);
            stalk(center,stemColor,LotusStem);
            leaf(center,false);break;
        }
        case Folded:{
            vec3 center(.032f,.634f,-.083f);
            stalk(center,stemColor,LotusStem);
            rolled(center);break;
        }
        case Blossom:case Bud:flower(form==Bud);break;
        case Pod:{
            vec3 center(.166f,.821f,.173f);
            stalk(center,stemColor,SeedHead,.0083f);
            receptacle(center,unit(vec3(.742f,.497f,.193f)),.064f,SeedHead);break;
        }
        case Shredded:case ReedStem:case Dry:winter();break;
        default:break;
        }
        return std::move(mesh);
    }
};
