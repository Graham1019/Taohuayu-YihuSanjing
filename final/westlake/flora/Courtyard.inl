    // Jingci forecourt. Its canopy is high, with two long low boughs
    // reaching across the walk. The knot and fork locations are fixed.
    void courtyardTree() {
        if(lod>2)return;
        const auto& p=main;
        std::array<std::array<vec3,6>,9> boughs={{
            {{p[3],{.437f,2.614f,-.017f},{.924f,2.893f,.059f},{1.711f,2.928f,-.216f},
               {2.353f,3.203f,-.094f},{2.912f,3.496f,-.015f}}},
            {{p[3],{-.603f,2.746f,.113f},{-1.211f,2.859f,.445f},{-1.903f,2.883f,.724f},
               {-2.814f,3.231f,.756f},{-3.554f,3.911f,.197f}}},
            {{p[4],{-.249f,3.824f,.328f},{-.381f,4.581f,.117f},{-1.224f,5.157f,.176f},
               {-1.721f,5.503f,.714f},{-2.731f,5.747f,.483f}}},
            {{p[5],{1.438f,5.083f,.045f},{1.967f,5.381f,-.181f},{3.03f,5.298f,-.377f},
               {4.732f,5.121f,-.288f},{6.563f,5.139f,.307f}}},
            {{p[4],{.213f,3.978f,1.021f},{.511f,4.252f,1.931f},{.74f,4.506f,2.513f},
               {1.192f,4.644f,3.748f},{2.239f,5.117f,4.371f}}},
            {{p[5],{.837f,5.129f,-.71f},{.341f,5.731f,-1.327f},{.416f,5.904f,-2.213f},
               {1.218f,6.387f,-2.974f},{1.373f,6.412f,-3.727f}}},
            {{p[3],{-.348f,2.533f,-.571f},{-.713f,2.697f,-1.054f},{-.728f,3.379f,-1.611f},
               {-1.373f,3.526f,-2.136f},{-2.26f,3.71f,-2.269f}}},
            // Open forks along the east arm catch light against the sky.
            {{{3.03f,5.298f,-.377f},{3.81f,5.721f,-.957f},{4.872f,5.969f,-1.255f},
               {5.191f,6.188f,-1.681f},{6.141f,6.295f,-1.872f},{7.174f,6.09f,-2.392f}}},
            {{{4.732f,5.121f,-.288f},{5.648f,4.812f,-.162f},{6.717f,4.927f,.434f},
               {7.441f,4.646f,1.103f},{8.519f,4.292f,1.555f},{9.113f,3.941f,2.12f}}}
        }};
        Seed r{15829};
        for(int k=0;k<9;++k) {
            auto& path=boughs[k];
            float width=k==0?.187f:k==2?.26f:k==3?.194f:k>=7?.081f:k==6?.093f:.144f;
            auto curve=smoothPath(smoothPath(path));
            if(lod==0) {
                branch(curve,width,.037f,10,bark);
                snowRidge(curve,width,.037f);
            }else branch(path,width,.042f,lod==1?7:3,bark);
            for(int j=0;j<7;++j) {
                int start=2+(j%4);
                auto origin=path[start];
                vec3 arm=unit(origin-path[start-1]);
                vec3 side=unit(cross(arm,Y));
                vec3 v=unit(arm+side*r(-.95f,1.21f)+Y*r(-.41f,1.073f));
                float reach=r(.752f,1.681f)*(k==0?.429f:1.f);
                auto end=origin+reach*v;
                auto elbow=mix(origin,end,.354f)+.124f*Y-.073f*side;
                float thick=r(.023f,.058f)*(k==0?.68f:1.f);
                if(lod<=1)
                    branch(smoothPath(std::array<vec3,3>{{origin,elbow,end}}),thick,.007f,lod==0?5:3,bark);
                else stem(origin,end,thick,.006f,bark,Trunk,-1,1);
                Seed twig{r.next()};
                float light=k==4?.851f:k>=7?1.371f:k==3?1.299f:1.132f;
                int count=lod==0?5:lod==1?3:1;
                for(int i=0;i<count;++i) {
                    vec3 ray=unit(v+side*twig(-1.413f,1.464f)+Y*twig(-.972f,.796f));
                    vec3 a=i==1?elbow:end;
                    float l=twig(.41f,.869f)*(k==0?.414f:1.f);
                    vec3 b=a+l*ray;
                    if(lod<2)stem(a,b,.011f,.003f,bark);
                    fan(twig,b,ray,light,l*(lod==0?1.18f:lod==1?1.644f:2.736f),
                        lod==0?3:2,lod==0?2:1);
                }
            }
        }
    }
