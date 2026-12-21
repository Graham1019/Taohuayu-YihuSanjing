    // Low arching maple on the pond. Trunk and forks are drawn individually
    // in the tree's frame. A split petiole and seven lobes give the nearest
    // red leaves their own silhouette and distinct orientations.
    void acerTip(vec3 a,vec3 out,Seed& r,float light) {
        vec3 side=unit(cross(out,Y)),up=unit(cross(side,out));
        float shade=r(.714f,1.227f)*light;
        int count=lod==0?3:2;
        for(int j=0;j<count;++j) {
            float angle=phyllo*j+.11f;
            vec3 ray=unit(out+.772f*std::cos(angle)*side+.572f*std::sin(angle)*up);
            vec3 axis=unit(cross(ray,Y));
            float len=r(.437f,.824f)*(lod==0?1.f:1.196f);
            spray(a,a+len*ray,axis*len*.979f,.117f*Y,unit(Y+ray),vec3(shade),
                  FireLeaf,lod==0?2:12,r(),lod==0?2:1,lod==0?2:1);
        }
        if(lod>0)return;
        for(int i=0;i<4;++i) {
            vec3 start=a+i*.211f*out;
            vec3 d=unit(out+r(-.962f,1.22f)*side+r(-1.43f,.843f)*Y);
            vec3 q=unit(cross(d,Y));
            vec3 n=unit(cross(q,d));
            float seed=r(),radius=r(.051f,.091f);
            vec3 base=start+d*.033f;
            stem(start,base,.0017f,.001f,bark,Trunk,-1,1);
            for(int k=-3;k<=3;++k) {
                float t=.436f*k;
                vec3 direction=d*std::cos(t)+q*std::sin(t);
                vec3 tip=base+radius*(1-.049f*k*k)*direction;
                blade(base,tip,.102f*radius*cross(direction,n),n,vec3(shade),Blade,seed);
            }
        }
    }
    void lakeMaple() {
        bark={.319f,.227f,.144f};
        const std::array<vec3,8> trunk{vec3(-.103f,-.313f,-.034f),{0,.151f,0},{.056f,.851f,.026f},
            {-.267f,1.514f,-.011f},{-.232f,2.137f,.061f},{-.173f,2.793f,-.137f},
            {-.254f,3.236f,.104f},{-.464f,3.753f,.314f}};
        const std::array<vec3,8> arc{trunk[2],{.231f,1.163f,.379f},{.337f,1.636f,.622f},
            {.493f,1.983f,1.147f},{.606f,2.174f,1.662f},{.783f,2.584f,2.097f},
            {1.079f,2.736f,2.536f},{1.139f,3.067f,3.161f}};
        auto core=smoothPath(trunk);
        auto wing=smoothPath(arc);
        branch(core,.148f,.026f,lod==0?12:6,bark,Trunk,-1,true);
        branch(wing,.086f,.023f,lod==0?9:5,bark);
        if(lod==0)snowRidge(wing,.086f,.023f);
        struct Bough {vec3 start,mid,end;};
        const Bough limbs[]={
            {trunk[3],{-.13f,2.416f,-.374f},{.036f,3.268f,-1.598f}},
            {trunk[4],{.816f,2.888f,-.268f},{1.079f,3.411f,-.701f}},
            {trunk[5],{-1.144f,3.026f,.207f},{-1.673f,3.616f,.362f}},
            {trunk[5],{.147f,3.524f,.815f},{.287f,4.156f,1.509f}},
            {trunk[6],{.486f,4.041f,.136f},{.658f,4.746f,.667f}},
            {trunk[7],{-.804f,4.239f,-.163f},{-.917f,4.812f,-.852f}},
            {arc[4],{1.124f,2.817f,2.082f},{1.727f,3.211f,2.763f}},
            {arc[5],{.863f,3.189f,2.549f},{.513f,3.636f,2.877f}},
            {arc[6],{.72f,2.76f,3.56f},{.123f,2.63f,4.316f}},
            {arc[7],{1.812f,3.279f,3.637f},{2.662f,3.402f,3.719f}},
            {arc[7],{.873f,3.658f,3.394f},{.483f,4.238f,3.995f}},
            {trunk[7],{-1.336f,4.063f,.896f},{-1.771f,4.367f,1.341f}}
        };
        Seed r(19489);
        for(auto& limb:limbs) {
            auto a=limb.start,b=limb.mid,c=limb.end;
            float w=r(.033f,.057f);
            auto path=smoothPath(std::array<vec3,5>{{a,mix(a,b,.5f)+.073f*Y,b,mix(b,c,.5f)-.068f*Y,c}});
            branch(path,w,.009f,lod==0?7:4,bark);
            if(lod==0)snowRidge(path,w,.008f);
            int count=lod==2?2:6;
            for(int i=0;i<count;++i) {
                float t=float(i)/count;
                vec3 start=path[4+int(4*t)];
                vec3 radial=direction(i*phyllo+r(-.374f,.351f));
                vec3 d=unit(.747f*radial+.496f*(c-b)+Y*r(-.721f,.429f));
                vec3 end=start+d*r(.416f,1.023f);
                vec3 mid=mix(start,end,.37f)+.156f*Y;
                if(lod<2)branch(std::array<vec3,3>{{start,mid,end}},.015f,.0032f,lod==0?5:3,bark);
                else stem(start,end,.016f,.005f,bark,Trunk,-1,1);
                Seed tips(r.next());
                if(lod<2) {
                    for(int j=0;j<6;++j) {
                        vec3 u=unit(d+.917f*direction(j*phyllo)+Y*tips(-.621f,.221f));
                        vec3 p=j==0?mid:end;
                        vec3 q=p+u*tips(.151f,.594f);
                        stem(p,q,.005f,.0017f,bark,Trunk,-1,1);
                        acerTip(q,u,tips,1.f+.156f*(q.y-3.4f));
                    }
                }else {
                    fan(tips,end,d,.877f,1.546f,5,1);
                    spray(mid,end+.376f*Y,radial,vec3(0),Y,bark,Twigs,13,tips(),1,1);
                }
            }
        }
    }
