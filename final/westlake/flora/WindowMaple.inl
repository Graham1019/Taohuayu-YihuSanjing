    // 1473 study. The narrow bed is at the lip of an existing paved quay.
    // Local Z crosses above the pool, X follows the bank. Keep the back of
    // the trunk clear for walking. Every low fork grows out of the wood.
    void latticeMaple(){
        const std::array<vec3,8> stemLine{{{.02f,-.21f,-.02f},{0,.117f,.0f},{.09f,.38f,.12f},
            {.154f,.649f,.391f},{.188f,1.004f,.651f},{.101f,1.441f,.786f},
            {-.059f,1.91f,.733f},{-.11f,2.291f,.947f}}};
        bark=vec3(.301f,.221f,.144f);
        auto growWood=[&](const auto& line,float width,float end){
            if(lod==0){
                auto smooth=smoothPath(smoothPath(line));
                branch(smooth,width,end,width>.074f?12:8,bark,Trunk,-1,width>.1f);
                snowRidge(smooth,width,end);
            }
            else if(lod==1)branch(smoothPath(line),width,end,6,bark);
            else branch(line,width,end,lod==2?5:3,bark);
        };
        growWood(stemLine,.151f,.041f);
        struct Arm { int fork; vec3 a,b,c,d,e; float r; };
        const Arm arms[]={
            {2,{.27f,.416f,.841f},{.32f,.52f,1.684f},{.339f,.422f,2.866f},{.522f,.612f,3.81f},{.394f,.694f,5.031f},.068f},
            {3,{.143f,.774f,.967f},{.249f,.837f,1.573f},{.053f,1.096f,2.545f},{-.195f,1.546f,3.736f},{-.015f,1.633f,4.918f},.089f},
            {4,{-.087f,1.218f,1.217f},{-.184f,1.487f,2.022f},{-.245f,1.676f,2.749f},{-.478f,2.021f,3.762f},{-.385f,2.155f,4.63f},.071f},
            {4,{.625f,1.211f,1.116f},{1.34f,1.208f,1.774f},{2.018f,1.482f,2.689f},{2.683f,1.601f,3.021f},{2.758f,1.887f,3.888f},.054f},
            {5,{-.428f,1.691f,1.083f},{-.641f,1.968f,1.651f},{-.676f,2.348f,2.097f},{-.764f,2.499f,2.721f},{-.697f,2.861f,3.527f},.054f},
            {5,{.667f,1.642f,1.393f},{1.241f,1.88f,2.023f},{1.719f,2.256f,2.876f},{1.801f,2.348f,3.8f},{1.747f,2.817f,4.36f},.061f},
            {6,{.213f,2.084f,.586f},{.906f,2.162f,.521f},{1.617f,2.307f,.772f},{1.955f,2.477f,1.395f},{2.351f,2.819f,1.953f},.051f},
            {7,{-.14f,2.44f,1.253f},{.057f,2.837f,1.621f},{.218f,3.156f,2.121f},{.396f,3.271f,2.487f},{.653f,3.546f,2.721f},.041f}
        };
        Seed evolution(581113);
        for(auto& a:arms){
            std::array<vec3,6> body{stemLine[a.fork],a.a,a.b,a.c,a.d,a.e};
            growWood(body,a.r,.008f);
            Seed r{evolution.next()};
            for(int i=0;i<21;++i){
                const auto t=r(.08f,.99f);
                int k=1+i%4;
                auto p=mix(body[k],body[k+1],t);
                float h=r(-.282f,.681f);
                float side=(i%2?1.f:-1.f)*r(.49f,1.27f);
                auto d=unit(vec3(side,h,r(.142f,1.22f)));
                auto b=p+d*r(.234f,.569f)+Y*.071f;
                auto c=b+unit(vec3(side*.528f,h+.13f,.817f))*r(.281f,.756f);
                c.z=std::min(5.08f,c.z);
                if(lod<=1)branch(smoothPath(std::array<vec3,3>{p,b,c}),.012f,.0026f,lod==0?6:4,bark);
                else if(lod==2)stem(p,c,.014f,.004f,bark);
                Seed tip{r.next()};
                float light=r(.966f,1.263f);
                if(lod>=2){
                    spray(b,c+.168f*Y,unit(cross(d,Y))*.756f,Y*.071f,unit(d+Y),vec3(light),FireLeaf,2,tip(),1,1);
                    continue;
                }
                for(int j=0;j<5;++j){
                    vec3 root=mix(b,c,j*.25f);
                    vec3 sprig=unit(d+direction(j*phyllo+tip(-.35f,.35f))*1.221f+Y*tip(-.46f,.232f));
                    auto q=root+sprig*tip(.157f,.34f);
                    if(lod==0)stem(root,q,.0029f,.0008f,bark,Trunk,-1,1);
                    if(lod==1){
                        spray(root,q+sprig*.124f,unit(cross(sprig,Y))*.322f,.041f*Y,unit(Y+sprig),vec3(light),FireLeaf,2,tip(),1,1);
                        continue;
                    }
                    for(int l=0;l<6;++l){
                        auto start=mix(root,q,(l/2+1)*.33333f);
                        auto ray=unit(direction(l*phyllo+i)+sprig*.53f-Y*tip(.012f,.697f));
                        auto n=unit(cross(unit(cross(ray,Y)),ray)+vec3(tip(-.724f,.579f),0,tip(-.607f,.783f)));
                        auto side=unit(cross(ray,n));
                        float radius=tip(.051f,.091f),seed=tip();
                        vec3 base=start+ray*radius*.336f;
                        stem(start,base,.0013f,.0006f,bark,Trunk,-1,1);
                        for(int f=-3;f<=3;++f){
                            auto vein=ray*std::cos(.49f*f)+side*std::sin(.49f*f);
                            float size=radius*(1-.056f*f*f);
                            blade(base,base+vein*size,unit(cross(n,vein))*.154f*radius,n,vec3(light),Blade,seed);
                        }
                    }
                }
            }
        }
        // Train high forks away from the frame and from the beam over
        // the water. Apply the same profile to leaves, twigs and snow.
        // Normals follow the inverse transpose of the local deformation.
        for(auto& v:mesh.vertices){
            auto& p=v.p;
            auto train=[&](float& x,float& nx,float start,float end,float limit,float amount){
                if(x>=limit)return;
                float t=glm::clamp((p.y-start)/(end-start),0.f,1.f);
                float k=amount*t*t*(3.f-2.f*t);
                nx/=(1.f-k);
                v.n.y-=nx*amount*6.f*t*(1.f-t)/(end-start)*(limit-x);
                x+=k*(limit-x);
            };
            train(p.x,v.n.x,1.14f,2.31f,-.528f,.817f);
            float neg=-p.z,normal=-v.n.z;
            train(neg,normal,2.38f,2.97f,-4.772f,.77f);
            p.z=-neg;v.n.z=-normal;
            v.n=unit(v.n);
        }
    }
