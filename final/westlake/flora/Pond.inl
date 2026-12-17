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
    void leaf(vec3 center,bool floating,bool spent=false) {
        int sides=lod==0?30:lod==1?16:lod==2?9:6;
        int bands=lod==0?4:lod==1?2:1;
        float r=floating?.245f:spent?(form==Shredded?.193f:.175f):.304f;
        auto point=[&](float a,float t) {
            float cut=std::min(1.f,std::abs(std::sin(a*.5f))*16.f);
            float ripple=std::sin(6*a+.4f)+.51f*std::sin(a*11.0f);
            float margin=(.942f+.083f*std::sin(3*a+.73f)+.038f*ripple);
            float taper=t*(margin-(spent?.49f:.132f)*(1.f-cut)*t);
            float x=r*taper*std::cos(a),z=r*taper*std::sin(a);
            float slope=std::sin(2*a+.82f)*.208f+std::cos(a+.23f)*.391f;
            float h=t*(.379f+.82f*slope)+t*t*(.086f*ripple-.252f*t);
            if(spent) {
                if(form==Shredded) {
                    h=h*.784f+t*(.433f*std::sin(4*a+.91f)+.413f*std::cos(a+.4f))-.451f*t*t;
                    z*=.634f;
                    x*=.746f;
                }else {
                    h=h*.39f+.31f*std::sin(5*a+.82f)*t-1.31f*t*t+.41f*t*std::sin(a);
                    z*=.32f;
                }
            }else if(floating)h=.117f*h+.032f*t;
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
                vec3 c=spent?mix(vec3(.641f,.518f,.219f),vec3(.316f,.211f,.114f),t)
                  :mix(vec3(.451f,.538f,.236f),freshColor(floating),std::sqrt(t));
                c*=.948f+.082f*std::cos(a-.28f)+.037f*std::cos(a*13.f);
                uint32_t k=v(point(a,t),n,c,spent?Spent:LotusLeaf,{t,u},0);
                bool tear=spent&&t>.46f&&((j*13+5)%11<2);
                if(i && j && !tear)quad(col+i-bands-2,col+i-bands-1,k,k-1);
            }
        }
    }
    static vec3 freshColor(bool floating) {
        return floating?vec3(.24f,.478f,.231f):vec3(.189f,.379f,.187f);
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
    void flower(bool bud) {
        vec3 axis=unit(bud?vec3(.149f,1,.042f):vec3(.27f,1,.122f));
        vec3 a=tangent(axis),b=cross(axis,a);
        vec3 base=bud?vec3(.16f,.869f,.027f):vec3(.181f,.954f,.04f);
        stalk(base,stemColor,LotusFlower,.0076f);
        if(lod>=3) {
            blade(base,base+axis*.128f,a*(bud?.043f:.147f),b,{1,.454f,.593f},LotusFlower,0);
            blade(base,base+axis*.128f,b*(bud?.043f:.147f),a,{1,.598f,.723f},LotusFlower,0);
            return;
        }
        vec3 cream(.975f,.708f,.682f),pink(.939f,.169f,.369f);
        int count=bud?7:21;
        if(lod==1)count=bud?5:12;
        if(lod==2)count=bud?4:7;
        for(int i=0;i<count;++i) {
            float t=i/float(count),angle=phyllo*i;
            vec3 d=std::cos(angle)*a+std::sin(angle)*b;
            float h=bud?.138f:.064f+.071f*t;
            float run=bud?.011f:.133f-.077f*t;
            float w=bud?.028f:.055f-.022f*t;
            h*=rng(.935f,1.14f);run*=rng(.928f,1.09f);
            vec3 c=bud?mix(pink,stemColor,i<2?.857f:.13f):cream;
            vec3 e=bud?mix(pink,vec3(.971f,.535f,.622f),t*.56f):mix(pink,cream,t*.41f);
            petal(base+d*(bud?.007f:.014f),axis,d,w,h,run,c,e,LotusFlower,
                  lod==0?7:lod==1?4:2,lod==0?4:lod==1?2:1);
        }
        if(bud)return;
        receptacle(base,axis,.030f,LotusFlower);
        if(lod==0)for(int i=0;i<34;++i) {
            float angle=i*phyllo;
            vec3 d=std::cos(angle)*a+std::sin(angle)*b;
            float run=rng(.032f,.05f),h=rng(.026f,.043f);
            stem(base+.024f*d,base+run*d+axis*h,.0013f,.0024f,
                 {1.12f,.741f,.136f},LotusFlower,0,1);
        }
    }
    void winter() {
        vec3 tip(.212f,.719f,-.124f);
        vec3 end(.479f,.54f,-.203f);
        if(form==Shredded){tip=vec3(-.054f,.518f,.076f);end=vec3(.023f,.694f,.096f);}
        if(form==ReedStem) {
            stem(-.11f*Y,tip,.0081f,.0062f,oldStem,Spent,0,lod<2?2:1);
            stem(tip,tip+vec3(.242f,-.207f,.038f),.0062f,.003f,oldStem,Spent,0,1);
            vec3 split(-.081f,.41f,.054f);
            stem(-.09f*Y,split,.009f,.0041f,oldStem*.834f,Spent,0,1);
            stem(split,split+vec3(-.235f,-.19f,-.015f),.0041f,.001f,oldStem,Spent,0,1);
            return;
        }
        stalk(tip,oldStem,Spent,.009f);
        stem(tip,end,.0094f,.0068f,oldStem,Spent,0);
        if(lod<=2)leaf(end,false,true);
        else blade(end-.18f*Y,end+.037f*Y,direction(.2f)*.168f,Y,
                   {.361f,.267f,.147f},Spent,0);
        vec3 broken(-.145f,.536f,-.189f);
        stem(-.12f*Y,broken,.008f,.006f,oldStem*.827f,Spent,0,1);
        stem(broken,broken+vec3(.08f,-.212f,.073f),.005f,.002f,oldStem,Spent,0,1);
    }
    Mesh grow() {
        switch(form) {
        case Pads:leaf(.039f*Y,true);break;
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
