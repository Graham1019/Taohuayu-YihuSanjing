    // A little Japanese maple trained over the tea terrace. At tea-table
    // distance use full lobed leaves, attached in opposite pairs to a shoot.
    // The petioles, serrated edges and central folds are also visible in relief.
    void teaLeaf(vec3 tip,vec3 d,vec3 n,float size,float seed,float shade) {
        vec3 side=unit(cross(d,n));
        n=unit(cross(side,d));
        auto root=tip+.42f*size*d;
        vec3 tint=vec3(shade);
        stem(tip,root,.0011f,.0008f,bark,Trunk,-1,1);
        if(lod>0) {
            for(int k=-2;k<=2;++k) {
                float angle=.63f*k;
                vec3 u=d*std::cos(angle)+side*std::sin(angle);
                blade(root,root+u*size*(1.f-.127f*k*k),.133f*size*cross(n,u),n,tint,Blade,seed);
            }
            return;
        }
        for(int i=-3;i<=3;++i) {
            float a=.497f*i;
            vec3 u=std::cos(a)*d+std::sin(a)*side;
            vec3 w=unit(cross(u,n));
            float reach=size*(1.f-.063f*i*i);
            auto at=[&](float x,float y,float z) {
                return root+reach*(u*x+w*y+n*z);
            };
            // Vary normals and colour across the folded midrib. The same
            // identity runs through every lobe for wind and autumn loss.
            auto axis=v(at(.467f,0,.032f),n+.029f*d,tint*1.12f,Blade,{.49f,.5f},seed);
            auto foot=v(root,n-.174f*d,tint*.651f,Blade,{0,.5f},seed);
            auto end=v(at(1,0,-.088f),n+.24f*u,tint*1.22f,Blade,{1,.5f},seed);
            for(float sign:{-1.f,1.f}) {
                vec3 normal=n+sign*w*.257f;
                auto left=v(at(.325f,sign*.104f,-.038f),normal,tint*.789f,Blade,{.44f,.5f+.5f*sign},seed);
                auto edge=v(at(.638f,sign*.137f,-.031f),normal,tint,Blade,{.69f,.5f+.46f*sign},seed);
                tri(axis,foot,left);
                tri(axis,left,edge);
                tri(axis,edge,end);
            }
        }
    }
    void teaShoot(vec3 a,vec3 d,Seed& r) {
        vec3 side=unit(cross(d,Y));
        auto b=a+d*r(.086f,.166f)+Y*r(-.037f,.073f);
        vec3 mid=mix(a,b,.49f)+.025f*Y;
        if(lod==0)branch(std::array<vec3,3>{{a,mid,b}},.0034f,.0013f,4,bark);
        else stem(a,b,.0037f,.0016f,bark,Trunk,-1,1);
        if(lod>=2) {
            spray(a,b+.096f*d,side*.274f,.027f*Y,unit(Y+d),vec3(.945f),FireLeaf,2,r(),1,1);
            return;
        }
        for(int i=0;i<4;++i) {
            float angle=i*1.44f+r(-.268f,.262f);
            vec3 radial=side*std::cos(angle)+cross(d,side)*std::sin(angle);
            vec3 u=unit(.618f*d+.96f*radial-Y*.346f);
            vec3 normal=unit(.76f*Y-.54f*vec3(0,0,1)+.29f*u+r(-.77f,.77f)*side);
            vec3 start=i<2?mid:b;
            teaLeaf(start,u,normal,r(.038f,.065f),r(),r(.741f,1.18f));
        }
    }
    void teaMaple() {
        bark={.462f,.274f,.157f};
        std::array<vec3,8> stemLine{vec3(-.007f,-.061f,-.011f),{0,.013f,0},{-.015f,.186f,.036f},
            {.054f,.317f,.028f},{.018f,.475f,-.011f},{.082f,.624f,.026f},
            {.008f,.761f,.049f},{.109f,.926f,.084f}};
        branch(smoothPath(stemLine),.031f,.0065f,lod==0?10:5,bark,Trunk,-1,true);
        if(lod==0)for(int i=0;i<5;++i) {
            vec3 ray=direction(i*phyllo);
            branch(std::array<vec3,4>{stemLine[1]+.042f*Y,.037f*ray+.018f*Y,.092f*ray,-.04f*Y+.123f*ray},
                  .015f,.003f,5,bark);
        }
        struct Limb {int fork;vec3 joint,elbow,end;};
        Limb limbs[]={
            {3,{.136f,.413f,.036f},{.268f,.483f,.011f},{.437f,.596f,.022f}},
            {4,{.184f,.584f,.053f},{.417f,.606f,.019f},{.675f,.743f,.052f}},
            {5,{.178f,.733f,.103f},{.276f,.792f,.063f},{.379f,.993f,.067f}},
            {4,{.13f,.522f,-.165f},{.216f,.634f,-.188f},{.228f,.796f,-.254f}},
            {3,{-.117f,.416f,.052f},{-.169f,.582f,.044f},{-.331f,.62f,.109f}},
            {5,{-.116f,.719f,.078f},{-.149f,.798f,.12f},{-.115f,.881f,.224f}},
            {7,{.151f,.973f,.109f},{.191f,1.011f,.084f},{.161f,1.102f,.072f}},
            {5,{.115f,.709f,.153f},{.274f,.752f,.212f},{.405f,.766f,.248f}}
        };
        Seed r{8230317};
        for(auto& limb:limbs) {
            auto path=smoothPath(std::array<vec3,4>{{stemLine[limb.fork],limb.joint,limb.elbow,limb.end}});
            if(lod<=1)branch(path,.012f,.0027f,lod==0?7:4,bark);
            else {
                stem(path[0],path[3],.013f,.008f,bark);
                stem(path[3],path[6],.008f,.003f,bark);
            }
            if(lod==0)snowRidge(path,.012f,.0027f);
            for(int i=1;i<=6;++i) {
                vec3 a=path[i];
                vec3 outward=unit(path[i]-path[i-1]);
                vec3 radial=direction(i*phyllo+r(-.636f,.638f));
                vec3 u=unit(.63f*outward+radial*.869f+r(-.549f,.539f)*Y);
                vec3 b=a+u*r(.062f,.145f);
                if(lod==3&&i!=2&&i!=5)continue;
                stem(a,b,.006f,.0023f,bark,Trunk,-1,2);
                Seed end(r.next());
                for(int k=0;k<(lod<=1?3:2);++k)
                    teaShoot(b,unit(u+.956f*direction(phyllo*k)+Y*end(-.783f,.432f)),end);
            }
        }
    }
