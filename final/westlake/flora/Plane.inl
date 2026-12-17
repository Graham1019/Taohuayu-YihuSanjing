    // A lower scaffold limb on the Beishan plane tree. It runs over the
    // water and carries the pendant dry seed balls seen after leaf fall.
    template<size_t N>
    void snowRidge(const std::array<vec3,N>& path,float radius,float tipRadius) {
        // Snow clings to the upper sill of the limb, never its underside.
        // The accumulated depth follows the world's precipitation memory.
        float identity=fract(std::abs(path[0].x*.747f+path[1].z*.365f));
        uint32_t prev=0;
        for(unsigned i=0;i<N;++i) {
            vec3 p=path[i],d=unit(path[std::min<size_t>(N-1,i+1)]-path[i?i-1:0]);
            vec3 side=unit(cross(d,Y),vec3(1,0,0));
            vec3 up=unit(cross(side,d));
            float t=float(i)/(N-1);
            float r=mix(tipRadius,radius,std::pow(1-t,.78f));
            float w=.914f*r+.0008f;
            float h=std::min(.046f,.67f*r+.006f)*std::max(.22f,up.y);
            h*=.798f+.189f*std::sin(11.f*p.z+7.f*p.x);
            uint32_t row=uint32_t(mesh.vertices.size());
            for(int j=0;j<=4;++j) {
                float u=(j-2)*.5f;
                float q=std::sqrt(1.f-u*u*.826f);
                vec3 n=unit(side*u+up*q);
                vec3 c=mix(vec3(.712f,.772f,.824f),vec3(.905f,.933f,.974f),q);
                auto id=v(p+side*w*u+up*(q*r+.001f),n,c,TwigSnow,{h*q,t},identity);
                if(i&&j)quad(prev+j-1,prev+j,id,id-1);
            }
            prev=row;
        }
    }
    void buttonball(vec3 p,Seed& r) {
        if(lod>1||r.index(3))return;
        vec3 center=p-Y*r(.063f,.227f)+direction(r(0,tau))*.027f;
        stem(p,center,.0027f,.0014f,bark,Trunk,-1,1);
        float radius=r(.015f,.031f);
        uint32_t top=v(center+Y*radius,Y,bark,Trunk,{},.02f);
        v(center-Y*radius,-Y,bark*.716f,Trunk,{},.02f);
        for(int j=0;j<5;++j) {
            vec3 side=direction(tau*j/5.f);
            v(center+side*radius,side,bark*.93f,Trunk,{},.02f);
        }
        for(int j=0;j<5;++j) {
            uint32_t k=top+2+j,l=top+2+(j+1)%5;
            tri(top,k,l);tri(top+1,l,k);
        }
    }
    void forkEnd(vec3 p,vec3 d,float reach,float width,int level,Seed& r) {
        vec3 side=unit(cross(d,Y),vec3(1,0,0));
        vec3 bend=side*r(-.118f,.116f)+Y*r(-.084f,.136f);
        vec3 mid=p+(.553f*d+bend)*reach;
        vec3 end=p+reach*d;
        if(width>.012f||lod==0) {
            auto spine=smoothPath(std::array<vec3,3>{p,mid,end});
            branch(spine,width,width*.57f,width>.019f?6:3,bark);
            if(width>.011f)snowRidge(spine,width,width*.57f);
        }
        else stem(p,end,width,width*.55f,bark,Trunk,-1,1);
        if(!level) {
            buttonball(end,r);
            if(lod==0) {
                for(int i=0;i<3;++i) {
                    vec3 tip=end+unit(d+r(-1.36f,1.322f)*side+r(-1.14f,.827f)*Y)*r(.157f,.369f);
                    vec3 joint=mix(end,tip,.472f)+bend*.174f;
                    stem(end,joint,.0031f,.002f,bark,Trunk,-1,1);
                    stem(joint,tip,.002f,.001f,bark,Trunk,-1,1);
                    if(i==2)buttonball(joint,r);
                }
            }
            vec3 top=end+unit(.766f*d+Y*.52f)*r(.363f,.814f);
            spray(mid,top,side*.673f,Y*.05f,unit(.54f*Y+d),vec3(.826f),GoldLeaf,
                  r.index(2),r(),lod==0?2:1,1);
            return;
        }
        float angle=r(-.289f,.41f);
        vec3 run=unit(d+angle*side+r(-.41f,.296f)*Y);
        Seed a(r.next()),b(r.next()),c(r.next());
        forkEnd(end,run,reach*r(.554f,.813f),width*.569f,level-1,a);
        float turn=r.index(2)?1.f:-1.f;
        vec3 nearSide=unit(d*.458f+turn*side*r(.467f,.946f)+r(-.646f,.61f)*Y);
        forkEnd(mid,nearSide,reach*r(.452f,.776f),width*.481f,level-1,b);
        if(!r.index(3)) {
            vec3 farSide=unit(.34f*d-.44f*turn*side+r(-.292f,.927f)*Y);
            forkEnd(end,farSide,reach*.553f,width*.334f,level-1,c);
        }
    }
    void overhanging() {
        if(lod>=3)return;
        vec3 origin=mix(main[3],main[4],.107f);
        std::array<vec3,7> path{origin,origin+vec3(.452f,.417f,.137f),origin+vec3(1.194f,.822f,.047f),
            origin+vec3(2.111f,.986f,-.094f),origin+vec3(2.721f,1.186f,.213f),
            origin+vec3(3.233f,1.598f,.31f),origin+vec3(4.016f,1.71f,.182f)};
        auto curved=smoothPath(smoothPath(path));
        branch(curved,.146f,.038f,lod==0?10:5,bark);
        snowRidge(curved,.146f,.038f);
        Seed r(280824);
        for(int i=0;i<18;++i) {
            int j=1+i%6;
            vec3 d=unit(vec3(r(.297f,.887f),r(-.043f,.826f),r(-.921f,.826f)));
            float reach=r(.894f,1.675f),width=r(.038f,.053f);
            if(lod<=1) {
                Seed twig(r.next());
                forkEnd(path[j],d,reach,width,lod==0?4:3,twig);
            }else {
                stem(path[j],path[j]+d*(2.6f*reach),width,.007f,bark);
                spray(path[j],path[j]+(2.411f*d+Y)*reach,direction(.414f*i)*2.1f,
                      vec3(0),Y,bark,Twigs,13,r(),1,1);
            }
        }
    }
