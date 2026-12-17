    // Both garden ornaments are evergreen. The lower sweeps shade the
    // stems, and every spray has a facet normal facing out of the crown.
    void clippedBush() {
        vec3 wood(.256f,.184f,.113f);
        vec3 root(.01f,.013f,0),fork(0,.316f,.023f);
        if(lod<2)branch(std::array<vec3,3>{root,.184f*Y,fork},.058f,.024f,lod==0?7:4,wood);
        int n=lod==0?92:lod==1?38:lod==2?12:6;
        for(int j=0;j<n;++j) {
            float a=phyllo*j,q=(j+.5f)/n;
            float h=mix(-.79f,.998f,q);
            vec3 d=direction(a),across=cross(d,Y);
            vec3 out=unit(d*std::sqrt(1.f-h*h)+h*Y);
            vec3 tip=vec3(.74f,.585f,.696f)*out+.548f*Y;
            vec3 to=unit(.62f*out+.721f*Y-.217f*across);
            vec3 u=unit(cross(across,to));
            float length=lod==0?.381f:lod==1?.588f:lod==2?.868f:1.16f;
            vec3 end=tip+.026f*to,start=end-length*to;
            vec3 col=mix(vec3(.513f,.538f,.56f),vec3(1.174f,1.223f,1.067f),q)*rng(.843f,1.094f);
            if(lod==0&&j%4==0)stem(fork,start,.016f,.004f,wood);
            spray(start,end,across*length*1.29f,out*.062f,out,col,Live,
                  lod==0?rng.index(2):8,rng(),lod==0?2:1,lod==0?2:1);
            if(lod<=1&&j%3==0)
                spray(start,tip+.053f*to,u*length*1.36f,.02f*u,out,col,Live,9,rng(),1,1);
            if(lod==0&&j%2==0)
                blade(tip,to*.092f+tip,across*.032f,out,col,Blade,rng());
        }
    }
    void pineCushion(vec3 a,vec3 radial,float radius,Seed& r,float light) {
        vec3 bark(.319f,.227f,.138f);
        int n=lod==0?19:lod==1?11:lod==2?6:3;
        for(int i=0;i<n;++i) {
            float alpha=phyllo*i+r(-.163f,.164f);
            float u=std::sqrt((i+.5f)/n);
            vec3 d=direction(alpha),side=cross(d,Y);
            vec3 twig=radius*u*d;
            vec3 b=a+twig*.633f+Y*.074f;
            vec3 c=a+twig+Y*(radius*(.653f-.371f*u*u));
            if(lod==0)branch(std::array<vec3,3>{a,b,c},.009f,.0021f,3,bark);
            else if(lod==1)stem(a,c,.011f,.002f,bark,Trunk,-1,1);
            vec3 normal=unit(.56f*d+Y+.12f*radial);
            float width=radius*(lod==0?.832f:lod==1?1.27f:lod==2?1.762f:2.04f);
            float shade=r(.738f,1.219f)*light;
            vec3 tint=vec3(.812f,1.016f,1.069f)*shade;
            vec3 start=mix(a,c,lod==0?.542f:lod==1?.289f:.114f)-Y*.056f;
            vec3 end=c+Y*(.326f*width)+d*(.296f*width);
            spray(start,end,side*width,.047f*Y,normal,tint,Live,lod<2?6:8,r(),lod==0?2:1,1);
            if(lod<2) {
                spray(mix(a,c,.37f),end,unit(cross(normal,side))*width,.083f*Y,
                      normal,tint*.893f,Live,7,r(),2,1);
                if(lod==0)for(int k=0;k<6;++k) {
                    vec3 shoot=unit(direction(k*phyllo)+.46f*Y+.56f*d);
                    blade(c,c+shoot*r(.054f,.092f),side*.0036f,normal,tint,Blade,r());
                }
            }
        }
    }
    void trainedPine() {
        vec3 wood(.367f,.219f,.147f);
        std::array<vec3,8> trunk={vec3(-.195f,-.063f,.067f),{-.17f,.062f,.013f},
            {.082f,.223f,.087f},{.176f,.472f,-.036f},{-.045f,.648f,.13f},
            {-.133f,.909f,.074f},{-.013f,1.137f,.048f},{.162f,1.264f,.013f}};
        branch(smoothPath(trunk),.109f,.022f,lod<2?10:4,wood,Trunk,-1,true);
        for(int k=0;k<7;++k) {
            vec3 d=direction(k*phyllo);
            vec3 start=trunk[1];
            if(lod<2)branch(std::array<vec3,3>{start+.044f*Y,start+.213f*d,start+.397f*d-.089f*Y},
                            .048f,.016f,5,wood);
        }
        struct Tier {int joint;vec3 middle,tip;float size;};
        const Tier tiers[]={
            {3,{.413f,.533f,.094f},{.752f,.491f,.078f},.469f},
            {3,{.336f,.497f,-.318f},{.467f,.608f,-.596f},.394f},
            {4,{-.368f,.709f,.038f},{-.734f,.583f,-.053f},.451f},
            {4,{-.229f,.668f,.271f},{-.494f,.698f,.478f},.313f},
            {5,{-.289f,.907f,-.194f},{-.472f,.927f,-.359f},.366f},
            {5,{.13f,.884f,.27f},{.424f,.828f,.404f},.387f},
            {6,{-.23f,1.202f,.039f},{-.372f,1.138f,.136f},.376f},
            {7,{.237f,1.296f,-.018f},{.237f,1.358f,-.074f},.469f}
        };
        for(auto t:tiers) {
            vec3 p=trunk[t.joint];
            vec3 d=unit(t.tip-p);
            auto curve=smoothPath(std::array<vec3,4>{p,t.middle,mix(t.middle,t.tip,.712f)-.054f*Y,t.tip});
            if(lod<=1)branch(curve,.042f,.013f,lod==0?7:4,wood);
            else stem(p,t.tip,.043f,.014f,wood);
            Seed tips{rng.next()};
            pineCushion(t.tip,d,t.size,tips,.724f+.264f*t.tip.y);
            if(lod<2&&t.joint<7) {
                vec3 a=t.middle+.175f*unit(cross(d,Y))+.041f*Y;
                stem(t.middle,a,.021f,.004f,wood);
                pineCushion(a,d,t.size*.63f,tips,.77f);
            }
        }
    }
