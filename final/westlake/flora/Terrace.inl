    // Pinghu's terrace, O03: old scaffold branches are readable through the
    // autumn crown. Keep the twig geometry out to the opposite-bank view.
    // There is no dense winter canopy mask on these three exposed specimens.
    void terraceMaple() {
        bark={.397f,.306f,.231f};
        // Extend the upper crown without stretching the leaves, tree pit,
        // low forks, or the scaffold branch beside the eastern lantern.
        auto reach=[](vec3 p){
            p.y+=1.927f*glm::smoothstep(2.71f,5.86f,p.y);
            return p;
        };
        std::array<vec3,10> trunk{vec3(-.046f,-.227f,.006f),
            {.013f,.079f,.004f},{.032f,.542f,.006f},{.024f,1.181f,-.021f},
            {.164f,1.822f,-.073f},{.283f,2.239f,.011f},{.28f,2.668f,.103f},
            {.393f,3.095f,.034f},{.648f,3.588f,.073f},{.713f,4.027f,.094f}};
        for(auto& p:trunk)p=reach(p);
        if(lod==0)
            branch(smoothPath(smoothPath(trunk)),.189f,.041f,15,bark,Trunk,-1,true);
        else if(lod==1)
            branch(smoothPath(trunk),.189f,.043f,8,bark,Trunk,-1,true);
        else if(lod==2)
            branch(trunk,.189f,.043f,5,bark,Trunk,-1,true);
        else for(int j=0;j<9;++j)stem(trunk[j],trunk[j+1],.204f-j*.016f,.188f-j*.016f,bark,Trunk,-1,1);
        if(lod==0)for(int j=0;j<6;++j) {
            vec3 d=direction(phyllo*j);
            branch(std::array<vec3,4>{{trunk[1]+.196f*Y,trunk[1]+.148f*d,
                   .282f*d+.034f*Y,.489f*d-.034f*Y}},.087f,.017f,6,bark);
        }
        struct Arm {int fork;vec3 knee,shoulder,elbow,hand;float width;};
        Arm arms[]={
            {4,{-.241f,2.084f,-.104f},{-.463f,2.57f,-.196f},{-.491f,2.969f,-.174f},{-.889f,3.534f,-.206f},.137f},
            {5,{.74f,2.517f,-.114f},{1.113f,2.448f,-.297f},{1.542f,2.543f,-.244f},{2.069f,2.788f,-.377f},.096f},
            {5,{.308f,2.743f,-.393f},{.157f,3.178f,-.672f},{.134f,3.78f,-.811f},{.004f,4.266f,-1.033f},.081f},
            {6,{.064f,2.951f,.651f},{.156f,3.141f,1.276f},{.11f,3.314f,1.693f},{.233f,3.496f,1.944f},.086f},
            {7,{.771f,3.138f,.411f},{1.278f,3.52f,.47f},{1.447f,3.871f,.663f},{1.415f,4.381f,.568f},.073f},
            {8,{.283f,3.736f,.182f},{-.032f,3.986f,.374f},{-.44f,4.337f,.388f},{-.454f,4.919f,.651f},.064f},
            {9,{.963f,4.241f,-.145f},{1.122f,4.738f,-.211f},{1.174f,4.939f,-.533f},{1.452f,5.122f,-.581f},.048f},
            {9,{.473f,4.451f,-.146f},{.431f,4.912f,-.118f},{.526f,5.27f,.036f},{.446f,5.573f,.193f},.04f},
            {-1,{-.994f,2.701f,.031f},{-1.564f,2.768f,.151f},{-1.96f,3.048f,.068f},{-2.262f,3.451f,.081f},.079f},
            {-1,{-.739f,3.084f,.376f},{-.991f,3.394f,.918f},{-1.102f,3.85f,1.206f},{-1.499f,4.277f,1.225f},.068f}
        };
        for(auto& a:arms){
            a.knee=reach(a.knee);a.shoulder=reach(a.shoulder);
            a.elbow=reach(a.elbow);a.hand=reach(a.hand);
        }
        Seed rootSeed(743710);
        for(int k=0;k<10;++k) {
            auto& a=arms[k];
            vec3 foot=a.fork>=0?trunk[a.fork]:k==8?arms[0].shoulder:arms[0].elbow;
            auto path=std::array<vec3,5>{{foot,a.knee,a.shoulder,a.elbow,a.hand}};
            if(lod==0) {
                auto polish=smoothPath(smoothPath(path));
                branch(polish,a.width,.016f,9,bark);
                snowRidge(polish,a.width,.016f);
            }else if(lod==1)branch(smoothPath(path),a.width,.016f,6,bark);
            else if(lod==2)branch(path,a.width,.019f,3,bark);
            else for(int i=0;i<4;++i)
                stem(path[i],path[i+1],a.width*(1-.212f*i),a.width*(.788f-.212f*i),bark,Trunk,-1,1);
            Seed r{rootSeed.next()};
            for(int i=0;i<6;++i) {
                int slot=4-i%3;
                vec3 p=path[slot],dir=unit(path[slot]-path[slot-1]);
                vec3 v=unit(direction(phyllo*i+.88f*k)+.811f*dir+r(.149f,1.22f)*Y);
                vec3 q=p+v*r(.386f,1.063f);
                auto m=mix(p,q,.41f)+.061f*Y+.081f*direction(.72f*i+k);
                Seed tip{r.next()};
                if(lod>=3&&i>1)continue;
                if(lod<=1)branch(smoothPath(std::array<vec3,3>{p,m,q}),.029f,.005f,lod==0?5:3,bark);
                else stem(p,q,.029f,.006f,bark,Trunk,-1,lod==2?2:1);
                int n=lod==0?6:lod==1?5:lod==2?4:1;
                for(int j=0;j<n;++j) {
                    vec3 d=unit(v*.862f+direction(phyllo*j+k)+Y*tip(-.268f,1.034f));
                    vec3 u=j%3==1?m:q;
                    vec3 end=u+d*tip(.257f,.669f);
                    vec3 wrist=mix(u,end,.52f)+.037f*direction(i+.95f*j);
                    if(lod<=1) {
                        stem(u,wrist,.009f,.0057f,bark);
                        stem(wrist,end,.0057f,.0017f,bark);
                        if(lod==0)for(int kk=0;kk<3;++kk) {
                            vec3 ray=unit(d+direction(2.1f*kk+i)+.234f*Y);
                            vec3 st=kk?end:wrist;
                            stem(st,st+ray*tip(.106f,.357f),.0034f,.0011f,bark,Trunk,-1,1);
                        }
                    }else if(lod==2)stem(u,end,.013f,.003f,bark,Trunk,-1,1);
                    // Keep the nearer fan size on the low arm's two exposed
                    // tips. The usual LOD2 expansion used up their wind
                    // clearance at the rail lantern and the hall lintel.
                    bool byLantern=k==1 && i==5 && j==0;
                    bool byLintel=k==1 && i==3 && j==2;
                    int fan=lod==2 && (byLantern||byLintel)?1:lod;
                    float len=tip(.344f,.604f)*(fan==0?1.f:fan==1?1.18f:fan==2?1.527f:2.46f);
                    vec3 side=unit(cross(d,Y));
                    float angle=std::sin(float(k+i*3+j*7)*1.65f);
                    vec3 w=unit(side+.844f*angle*cross(side,d));
                    float light=tip(.798f,1.179f);
                    spray(wrist,end+d*(.776f*len),w*len*.856f,Y*.049f,unit(d+Y),vec3(1.f,.859f+.178f*angle,.891f)*light,
                          FireLeaf,lod==0?2:12,tip(),lod==0?2:1,1);
                    if(lod==0) {
                        float seed=fract(.219f*k+.731f*i+.173f*j);
                        vec3 n=unit(cross(w,d));
                        for(int lobe=-3;lobe<=3;++lobe) {
                            float a=.446f*lobe;
                            vec3 u=d*std::cos(a)+w*std::sin(a);
                            vec3 point=end+.091f*(1-.058f*lobe*lobe)*u;
                            blade(end,point,.011f*cross(n,u),n,vec3(1.19f,.95f,.72f),Blade,seed);
                        }
                    }
                }
            }
        }
    }
