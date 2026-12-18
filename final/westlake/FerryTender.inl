// A covered maintenance punt alongside the north-shore net (T04). Its
// shallow transom, canvas and fittings are interpretations of the small
// silhouette in the photograph. It has its own pile, clear of the net.
// All dimensions are metres. Local -X is the secured end, +Y is up.
void winterTender(Model& model) {
    const vec2 along=normalize(vec2(-1.f,.312f)),across=perpendicular(along);
    // Fence bay 7 on the curved run in flora/Ponds.inl.
    constexpr float t=7.f/34.f;
    const vec2 rail=vec2(110.63f,-1862.51f)+vec2(71.37f,67.91f)*t+vec2(6,-5)*(4*t*(1-t));
    constexpr float offset=2.714f;
    const vec2 pile=rail+.316f*along,centre=pile+offset*along;
    const float bed=ground(pile);
    const vec3 pitch(.107f,.093f,.087f),sapele(.369f,.171f,.092f),elm(.484f,.278f,.126f);
    const vec3 iron(.154f,.173f,.164f),linen(.649f,.692f,.687f),hemp(.594f,.456f,.276f);
    constexpr float halfLength=2.163f,clothEnd=5.f/6.f;
    auto width=[](float u) {
        float w=u*u;
        return .598f-.058f*u-.126f*w-.141f*w*w-.137f*w*w*u;
    };
    auto freeboard=[](float u) {
        float w=u*u;
        return .258f-.032f*u+.065f*w+.032f*w*w;
    };
    auto rib=[&](float u,float side,float v) {
        float h=mix(-.161f+.059f*u*u,freeboard(u),v);
        float flare=.632f+.368f*v+.084f*v*(1.f-v);
        return vec3((2.042f+.121f*v)*u,h,side*flare*width(u));
    };
    auto canvas=[&](float u,float v) {
        // The cloth rests on five sprung hoops. The gathered selvage
        // between the ties hangs over the gunwale.
        float ribbing=cos(3.f*tau*u);
        float crown=(1.f-v*v)*(.083f+.016f*ribbing);
        float wrinkle=sin(56.f*u+3.51f*v)*.0046f+.0034f*cos(17.f*v+11.f*u);
        return vec3(halfLength*u,freeboard(u)+.029f+crown+wrinkle,v*(width(u)+.022f));
    };
    Group group;
    group.instances.push_back({vec4(at(centre,0),1.f),faceAlong(along),vec4(0.f)});
    group.center={-.22f,-.37f,0};
    group.radius=3.36f;
    for(int lod=0;lod<3;++lod) {
        Tool b;
        const int count=lod==0?24:12;
        for(int i=0;i<count;++i) {
            float u=2.f*i/count-1.f,v=2.f*(i+1)/count-1.f;
            b.kind=Timber;
            b.face(rib(u,-1,0),rib(v,-1,0),rib(v,1,0),rib(u,1,0),pitch);
            for(float side:{-1.f,1.f}) {
                b.kind=Timber;
                int courses=lod==0?5:2;
                for(int j=0;j<courses;++j) {
                    float a=float(j)/courses,z=float(j+1)/courses;
                    auto p=rib(u,side,a),q=rib(v,side,a),s=rib(u,side,z),r=rib(v,side,z);
                    auto wood=j==0?pitch:j+1==courses?sapele:mix(pitch,sapele,.46f);
                    b.face(p,q,r,s,wood*(.92f+.099f*sin(float(j)*2.93f)));
                    if(lod==0&&j>=2)b.plank(p,q,.0031f,.005f,pitch*.63f);
                }
                auto p=rib(u,side,1),q=rib(v,side,1);
                b.kind=Lacquer;
                if(lod<=1)b.plank(p,q,.024f,.03f,pitch);
                if(lod==0) {
                    b.plank(p-.034f*up,q-.034f*up,.0071f,.029f,elm);
                    if(i%2==1) {
                        b.kind=Bronze;
                        vec3 stud=p+vec3(0,-.065f,.028f*side);
                        b.rod(stud,stud+vec3(0,0,.011f*side),.012f,.01f,iron,8);
                    }
                }
                b.kind=Timber;
                if(lod<=1&&u>=-clothEnd-.001f&&v<=clothEnd+.001f) {
                    auto a=canvas(u,side),d=canvas(v,side);
                    auto bottom=[&](vec3 p,float x) {
                        float sag=.047f+.013f*(1.f+cos(3.f*tau*x));
                        return p+vec3(0,-sag,.012f*side);
                    };
                    auto m=bottom(a,u),n=bottom(d,v);
                    b.kind=Wall;
                    b.face(a,d,n,m,linen*.816f);
                    if(lod==0) {
                        b.kind=Wood;
                        b.rod(m,n,.0047f,.0047f,hemp,5);
                        if((i-2)%4==0) {
                            vec3 loop=m+vec3(0,.004f,.004f*side);
                            vec3 eye=p+vec3(0,-.074f,.035f*side);
                            b.rod(loop,eye,.007f,.007f,hemp,6);
                            b.kind=Bronze;
                            b.rod(eye,eye-vec3(0,0,.069f*side),.012f,.012f,iron,8);
                        }
                    }
                }
            }
            // Fixed decking fore and aft. On the middle frames the
            // waterproof canvas itself closes the boat above the water.
            if(v<=-clothEnd+.001f||u>=clothEnd-.001f) {
                b.kind=Wood;
                b.face(rib(u,-1,1),rib(u,1,1),rib(v,1,1),rib(v,-1,1),elm);
                if(lod==0)b.plank(rib(u,-1,1),rib(u,1,1),.003f,.004f,pitch);
            }
        }
        for(float end:{-1.f,1.f}) {
            b.kind=Timber;
            b.face(rib(end,-1,0),rib(end,1,0),rib(end,1,1),rib(end,-1,1),sapele*.76f);
            b.plank(rib(end,-1,1),rib(end,1,1),.021f,.034f,pitch);
            if(!lod)b.plank(rib(end,-1,.639f),rib(end,1,.639f),.012f,.013f,pitch);
            b.kind=Bronze;
            vec3 peg(1.974f*end,freeboard(.912f*end)-.016f,0);
            b.rod(peg,peg+up*.194f,.026f,.024f,iron,lod==0?12:6);
            b.rod(peg+up*.182f,peg+up*.195f,.041f,.039f,iron,lod==0?12:6);
        }
        const int nx=lod==0?40:lod==1?20:10,nz=lod==0?16:lod==1?8:4;
        for(int layer=0;layer<2;++layer) {
            b.kind=layer?Snowdrift:Wall;
            for(int i=0;i<=nx;++i) {
                float a=2.f*i/nx-1.f,u=clothEnd*a;
                for(int j=0;j<=nz;++j) {
                    float v=2.f*j/nz-1.f;
                    auto pos=canvas(u,v);
                    auto color=linen*(.967f+.04f*cos(u*3.f*tau+v*.51f));
                    vec3 normal=normalize(cross(canvas(u,v+.01f)-canvas(u,v-.01f),
                                                canvas(u+.01f,v)-canvas(u-.01f,v)));
                    if(layer) {
                        // Snowdrift stores the offset from its buried dry
                        // surface in *world* axes, after instance rotation.
                        auto dry=canvas(u*.993f,v*.946f)-up*.011f;
                        float hem=sqrt(std::max(0.f,(1.f-std::pow(std::abs(a),14.f))*(1.f-std::pow(std::abs(v),12.f))));
                        float cap=.091f+.0084f*sin(12.5f*u+3.14f*v)+.005f*cos(21.f*v+u*11.f);
                        pos+=vec3(.013f*a,cap*hem-.006f,v*.012f);
                        vec3 shift=pos-dry;
                        color=vec3(.5f)+4.f*at(shift.x*along+shift.z*across,shift.y);
                        normal=normalize(normal+(1.f-hem)*vec3(a,.06f,v));
                    }
                    auto id=b.vertex(pos,normal,color,{u*halfLength,v*width(u)});
                    if(i&&j)b.quad(id-nz-2,id-nz-1,id,id-1);
                }
            }
            if(!layer)for(float end:{-clothEnd,clothEnd})for(int j=0;j<nz;++j) {
                float a=2.f*j/nz-1.f,d=2.f*(j+1)/nz-1.f;
                b.face(canvas(end,a),canvas(end,d),rib(end,d,1),rib(end,a,1),linen*.798f);
            }
        }
        // Wide sewn seams above the five hoops. They disappear beneath
        // the snow and re-emerge first on the raised parts of the canvas.
        if(lod<=1) {
            b.kind=Timber;
            for(int hoop=-2;hoop<=2;++hoop) {
                float u=hoop/3.f;
                auto seam=[&](float side,float across) {
                    return canvas(u+side*.0052f,across)+up*.0041f;
                };
                for(int j=0;j<nz;++j) {
                    float a=2.f*j/nz-1.f,d=2.f*(j+1)/nz-1.f;
                    b.face(seam(-1,a),seam(-1,d),seam(1,d),seam(1,a),linen*.824f);
                }
            }
        }
        // The short painter passes from a turn around the stern bollard,
        // with a small sag, to the top turn on the fixed mooring pile.
        b.kind=Timber;
        vec3 post(-offset,0,0);
        b.rod(post+up*(bed-.453f),post+.528f*up,.054f,.046f,pitch,lod==0?10:6);
        vec3 a(-1.974f,.495f,.033f),d(-offset,.451f,.055f);
        int n=lod==0?14:lod==1?6:2;
        auto line=[&](float s){return mix(a,d,s)-.201f*s*(1.f-s)*up;};
        for(int i=0;i<n;++i)b.rod(line(float(i)/n),line(float(i+1)/n),.011f,.011f,hemp,6);
        if(lod<=1) {
            for(vec3 point:{a,d}) {
                auto turn=[&](float s) {
                    return vec3(point.x+point.z*sin(2.5f*tau*s),point.y-.051f*s,point.z*cos(2.5f*tau*s));
                };
                for(int i=0;i<n*2;++i)b.rod(turn(.5f*i/n),turn(.5f*(i+1)/n),.009f,.009f,hemp,6);
            }
        }
        constexpr float range[]={16.f,66.f,334.f};
        group.levels.push_back({std::move(b.m),lod?range[lod-1]:0.f,range[lod],lod<2});
    }
    model.groups.push_back(std::move(group));
}
