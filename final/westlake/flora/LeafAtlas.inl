// Fifteen ink drawings of shoots and a tile of bark. The trunk, large boughs and forked
// branches stay in 3D. Only the outermost fans of leaves use these drawings.
// Channels: red = value, green = leaf rather than twig, blue = hue variation,
// alpha = covered area. The empty corners have zero weight in all channels.
struct Illustrator {
    static constexpr int size=256, oversample=2, res=size*oversample;
    Seed rng{0x23108u};
    using Pixel = std::array<unsigned char,4>;
    std::vector<Pixel> tile=std::vector<Pixel>(res*res);
    float jitter() {return rng(-1,1);}
    Pixel pigment(float value,float leaf,float hue) {
        auto byte=[](float x){return static_cast<unsigned char>(255.f*clamp(x,0.f,1.f)+.5f);};
        return {byte(value),byte(leaf),byte(hue),255};
    }
    // Rasterise into the current tile only. Coordinates are normalised,
    // y=0 is the parent end of the shoot and x=.5 is its centre.
    void tri(vec2 a,vec2 b,vec2 c,Pixel color) {
        a*=res; b*=res; c*=res;
        if(a.y>b.y)std::swap(a,b);
        if(b.y>c.y)std::swap(b,c);
        if(a.y>b.y)std::swap(a,b);
        int low=std::max(0,int(std::ceil(a.y-.5f))), end=std::min(res,int(std::ceil(c.y-.5f)));
        if(low>=end)return;
        auto step=[](vec2 p,vec2 q) {return (q.x-p.x)/std::max(1.e-10f,q.y-p.y);};
        float ac=step(a,c), ab=step(a,b), bc=step(b,c);
        for(int row=low;row<end;++row) {
            float v=row+.5f;
            float x=a.x+ac*(v-a.y), y=(v<b.y)?a.x+ab*(v-a.y):b.x+bc*(v-b.y);
            if(x>y)std::swap(x,y);
            const int left=std::max(0,int(std::ceil(x-.5f))),right=std::min(res,int(std::ceil(y-.5f)));
            if(left<right)std::fill(tile.begin()+row*res+left,tile.begin()+row*res+right,color);
        }
    }
    void line(vec2 a,vec2 b,float r,float s,Pixel pigment) {
        vec2 n=perp(unit(b-a));
        tri(a-r*n,a+r*n,b+s*n,pigment);tri(b+s*n,b-s*n,a-r*n,pigment);
    }
    // Split lighting across the central rib. The adaxial and abaxial tint
    // are applied later, with the current sky, season, rain and snow.
    void blade(vec2 a,vec2 tip,float width,float value,float hue,float curl=0) {
        vec2 delta=tip-a, n=perp(unit(delta));
        Pixel dark=pigment(value*.86f,1,hue),light=pigment(value,1,hue);
        if(rng.index(2))std::swap(dark,light);
        vec2 b=a+.33f*delta+curl*n, c=a+.64f*delta+.78f*curl*n;
        for(float side:{-1.f,1.f}) {
            auto color=side<0?dark:light;
            vec2 u=b+width*side*n, v=c+.82f*width*side*n;
            tri(a,u,b,color);
            tri(u,b,c,color);tri(u,v,c,color);tri(v,c,tip,color);
        }
        if(width>.014f) {
            Pixel rib=pigment(value*1.2f,1,.8f);
            line(a,b,.0017f,.0012f,rib);
            line(b,c,.0012f,.0005f,rib);
        }
    }
    void palmate(vec2 root,float angle,float r,float value,float hue) {
        const float tilt=rng(.38f,.5f);
        vec2 m=root+.22f*r*spin(angle);
        vec2 last=m-.26f*r*perp(spin(angle));
        // Five long lobes and two smaller side lobes, each with a tooth.
        for(int j=-3;j<=3;++j) {
            float a=angle+j*tilt,l=r*(.84f-.047f*j*j)*rng(.89f,1.05f);
            vec2 tip=m+l*spin(a);
            vec2 left=m+l*.71f*spin(a-.16f),right=m+l*.7f*spin(a+.17f);
            vec2 split=m+.43f*l*spin(a+.23f);
            auto pigmentA=pigment(value*rng(.94f,1.06f),1,hue);
            auto pigmentB=pigment(value*rng(.78f,.94f),1,hue);
            tri(m,last,left,pigmentA);tri(m,left,tip,pigmentA);
            tri(m,tip,right,pigmentB);tri(m,right,split,pigmentB);
            last=split;
        }
        line(root,m,.024f*r,.019f*r,pigment(value,1,hue));
    }
    void flower(vec2 p,float a,float r,float value) {
        for(int i=0;i<5;++i) {
            vec2 t=spin(a+tau*i/5.f);float h=r*rng(.85f,1.09f);
            blade(p,p+h*t,h*.415f,value*rng(.82f,1.07f),rng(.49f,.98f));
        }
        for(int i=0;i<7;++i)
            tri(p,p+spin(i*.9f)*r*.28f,p+spin((i+1)*.9f)*r*.28f,pigment(.66f,1,.07f));
    }
    void stick(vec2 p,vec2 q,float a,float b) {
        line(p,q,a,b,pigment(.48f,0,.3f));
    }
    enum Draw { Simple, Maple, Blossom, Dense, Fine, Needles };
    void broad(Draw type,bool left=false) {
        const bool dense=type==Dense, maple=type==Maple, blossom=type==Blossom;
        const bool fine=type==Fine;
        int branches=dense?16:(blossom?10:11);
        float tilt=(left?-.068f:.068f);
        vec2 axis{.5f,.006f};
        for(int i=0;i<branches;++i) {
            float t=float(i)/branches;
            vec2 tip=axis+vec2((tilt+.12f*jitter())/branches,.79f/branches);
            stick(axis,tip,.009f-.006f*t,.008f-.006f*t);
            float side=((i&1)?1.f:-1.f);
            float span=.27f*std::pow(std::max(.02f,1.f-t*t),.67f)*rng(.73f,1.11f);
            vec2 dir=vec2(side*span-tilt*.45f,rng(.13f,.22f)*(1.1f-t*.53f));
            vec2 prev=tip;
            int n=dense?13:(blossom?8:(fine?12:9));
            for(int j=1;j<=n;++j) {
                float w=float(j)/float(n);
                vec2 p=tip+w*dir + vec2(.016f*jitter(),-.071f*w*(1-w));
                stick(prev,p,.0052f-.0036f*w,.0048f-.0033f*w);
                float turn=std::atan2(dir.y,dir.x)+jitter()*.23f;
                float l=rng(.063f,.127f)*(fine?.77f:1.f);
                float lite=rng(.61f,.95f)*(.74f+.29f*w+.06f*t);
                int num=dense||maple?3:2;
                for(int k=0;k<num;++k) {
                    float a=turn+(k==0?-1.f:(k==1?1.f:0.f))*rng(.37f,1.48f);
                    float hue=rng(.16f,.99f),v=lite*rng(.83f,1.14f);
                    vec2 d=spin(a+rng(-.19f,.19f));
                    if(maple)palmate(p,a,.84f*l,v,hue);
                    else if(blossom) {
                        vec2 off=p+d*rng(.01f,.053f);
                        stick(p,off,.0022f,.0013f);
                        if(rng()<.11f)blade(off,off+d*l*.85f,.14f*l,v,.025f);
                        else flower(off,a,l*rng(.26f,.52f),v);
                    }else blade(p,p+d*l,l*(fine?.19f:rng(.18f,.33f)),v,hue,rng(-.111f,.111f)*l);
                }
                prev=p;
            }
            axis=tip;
        }
    }
    // One level coarser than a single shoot. A curved branch divides
    // recursively into many forks; uneven spacing breaks up its silhouette.
    void cloud(bool acer=false,bool sparse=false) {
        vec2 axis{.5f,.004f};
        int n=15;
        float lean=rng(-.06f,.06f);
        for(int j=0;j<n;++j) {
            float t=float(j)/(n-.5f);
            vec2 b{.5f+lean*t+.014f*jitter(),.132f+.716f*t};
            stick(axis,b,.006f-.004f*t,.0057f-.004f*t);
            axis=b;
            float amp=std::sqrt(std::max(0.f,1.f-(t-.508f)*(t-.508f)*3.5f));
            float x=(j%2?1.f:-1.f)*rng(.232f,.393f)*amp;
            vec2 d{x,.103f+.061f*jitter()};
            vec2 a=b;
            for(int k=0;k<6;++k) {
                float u=(k+1)/6.f;
                vec2 c=b+d*u-.015f*vec2(jitter(),jitter());
                stick(a,c,.0038f-.0026f*u,.0035f-.00265f*u);
                float phase=rng(0,tau);
                float light=rng(.55f,.93f)*(.85f+.23f*u);
                int sprigs=sparse?2:3;
                for(int i=0;i<sprigs;++i) {
                    float angle=phase+phyllo*i+rng(-.27f,.27f);
                    vec2 ray=spin(angle)*rng(.029f,.089f);
                    vec2 tip=c+ray;
                    stick(c,tip,.0026f,.001f);
                    float radius=rng(.023f,.047f);
                    float hue=rng(.23f,.92f);
                    for(int l=0;l<8;++l) {
                        vec2 bud=c+ray*(.27f+.102f*l);
                        float ang=angle+(l%2?1.f:-1.f)*rng(.12f,1.43f);
                        float len=radius*rng(.71f,1.27f);
                        float value=light*rng(.78f,1.19f);
                        if(acer)palmate(bud,ang,len,value,hue);
                        else blade(bud,bud+len*spin(ang),len*rng(.19f,.36f),value,hue,.006f*jitter());
                    }
                }
                a=c;
            }
        }
    }
    void winterFork(vec2 start,float a,float extent,float r,int level) {
        vec2 d=spin(a)*extent, mid=start+d*rng(.39f,.66f)+perp(d)*rng(-.14f,.14f);
        vec2 b=start+d;
        stick(start,mid,r,r*.82f);
        stick(mid,b,r*.89f,r*.71f);
        if(level) {
            float side=rng.index(2)?-1.f:1.f;
            winterFork(mid,a+side*rng(.38f,1.07f),extent*rng(.49f,.79f),r*.61f,level-1);
            winterFork(b,a-side*rng(.13f,.56f),extent*rng(.52f,.79f),r*.72f,level-1);
            if(level<4||rng()<.56f)
                winterFork(b,a+side*rng(.11f,.76f),extent*rng(.42f,.75f),r*.59f,level-1);
        }
    }
    void winter() {
        for(int j=-2;j<=2;++j)
            winterFork({.5f,.004f},pi*.5f+.25f*j,rng(.254f,.32f)-.023f*std::abs(j),.013f,5);
    }
    void willow(bool dense) {
        // Built in stretched UV space. After unwrapping onto drooping
        // shoots the blades become slender and the spray tapers below.
        int number=dense?7:3;
        for(int j=0;j<number;++j) {
            float length=rng(.57f,.92f),splay=(float(j)/(number-1.f)-.5f)*.68f;
            if(!j){splay=.035f;length=.931f;}
            vec2 a{.5f+splay*.47f,.008f};
            int count=int(44*length);
            float bend=rng(-.088f,.088f);
            for(int i=1;i<=count;++i) {
                float t=float(i)/count;
                vec2 p{.5f+splay*(.50f+.50f*std::pow(t,.55f))+.014f*jitter()+bend*std::sin(t*pi),t*length};
                stick(a,p,.008f-.005f*t,.008f-.005f*t);
                for(float side:{-1.f,1.f}) {
                    float u=rng(.047f,.108f)*(dense?.78f:1.f);
                    blade(p,p+vec2(side*u,rng(.011f,.036f)),rng(.0043f,.0114f),
                          rng(.51f,.98f),rng(.12f,.99f),jitter()*.023f);
                }
                a=p;
            }
        }
    }
    void conifer(bool full) {
        int count=full?26:14;
        vec2 a{.5f,0};
        for(int i=0;i<count;++i) {
            float t=float(i+1)/count;
            vec2 b{.5f+.014f*jitter(),.89f*t};
            stick(a,b,.009f-.006f*t,.009f-.006f*t);
            for(float side:{-1.f,1.f}) {
                vec2 arm{side*(.38f-.29f*t)*rng(.72f,1.15f),rng(.015f,.104f)};
                vec2 p=b;int n=full?16:12;
                for(int k=1;k<=n;++k) {
                    float m=float(k)/n;
                    vec2 q=b+m*arm+vec2(.009f*jitter(),-.096f*m*(1-m));
                    stick(p,q,.004f,.0026f);
                    float angle=std::atan2(arm.y,arm.x);
                    for(float l:{-1.f,1.f})
                        blade(q,q+spin(angle+l*rng(.33f,1.38f))*rng(.023f,.087f),
                              full?.01f:.007f,rng(.5f,.95f),rng(.15f,.99f));
                    p=q;
                }
            }
            a=b;
        }
    }
    void grass() {
        for(int j=0;j<44;++j) {
            vec2 a{rng(.26f,.74f),.01f};
            float h=rng(.47f,.94f),w=rng(-.28f,.28f),r=rng(.0055f,.018f);
            vec2 b=a+vec2(.15f*w,h*.45f),c=a+vec2(.536f*w,h*.78f);
            float shade=rng(.57f,.95f),hue=rng(.1f,1.f);
            line(a,b,r*.75f,r,pigment(.74f*shade,1,hue));
            line(b,c,r,r*.82f,pigment(shade,1,hue));
            line(c,a+vec2(w,h),r*.82f,.001f,pigment(shade*1.06f,1,hue));
        }
    }
    // Tile 15 stores fissure relief, lichen and knot variation. The streams
    // are periodic to either side of the atlas seam. A small warp gives the
    // striations vertical continuity without a repeating striped appearance.
    void bark() {
        auto noise=[](vec2 q,int nx,int ny,uint32_t salt) {
            auto tap=[&](int x,int y) {
                uint32_t a=(x%nx+nx)%nx,b=(y%ny+ny)%ny;
                uint32_t h=salt^(a*0x9e3779b9u)^(b*0x655e9fu);
                h=(h^(h>>16))*0x7feb352du;
                h=(h^(h>>15))*0x846ca68bu;
                h=h^(h>>16);
                return float(h>>8)*(1.f/16777216.f);
            };
            vec2 p=q*vec2(nx,ny),uv=fract(p);
            int x=int(std::floor(p.x)),y=int(std::floor(p.y));
            uv=uv*uv*(3.f-2.f*uv);
            return mix(mix(tap(x,y),tap(x+1,y),uv.x),
                       mix(tap(x,y+1),tap(x+1,y+1),uv.x),uv.y);
        };
        for(int j=0;j<size;++j)for(int i=0;i<size;++i) {
            vec2 p((i+.5f)/size,(j+.5f)/size);
            float island=noise(p,8,6,15651);
            float grain=noise(p,98,122,6174);
            vec2 u=p;
            u.x+=.048f*island+.017f*noise(p,24,19,88051)+.007f*grain;
            float knot=noise(u,28,9,1688);
            float rib=noise(u,47,12,8281);
            float small=noise(u,108,36,1956);
            float split=1.f-smoothstep(.019f,.153f,std::abs(rib+.148f*(small-.5f)-.449f));
            float value=.086f+.287f*knot+.293f*rib+.181f*small+.203f*grain-.278f*split;
            float lichen=.44f*island+.341f*noise(p,31,19,19411)+.219f*grain;
            auto ink=pigment(value,lichen,island*.676f+knot*.324f);
            for(int v=0;v<oversample;++v)for(int u=0;u<oversample;++u)
                tile[(j*oversample+v)*res+i*oversample+u]=ink;
        }
    }
    void draw(int cell) {
        switch(cell) {
        case 0: broad(Simple);break;
        case 1: broad(Simple,true);break;
        case 2: broad(Maple);break;
        case 3: broad(Blossom,true);break;
        case 4: willow(false);break;
        case 5: willow(true);break;
        case 6: conifer(false);break;
        case 7: conifer(true);break;
        case 8: cloud(false,false);break;
        case 9: cloud(false,true);break;
        case 10: broad(Fine,true);break;
        case 11: grass();break;
        case 12: cloud(true,true);break;
        case 13: winter();break;
        case 14: broad(Fine);break;
        default: bark();
        }
    }
    std::vector<unsigned char> generate() {
        std::vector<unsigned char> ret(size*size*16*4);
        for(int i=0;i<16;++i) {
            std::fill(tile.begin(),tile.end(),Pixel{0,0,0,0});
            draw(i);
            for(int y=0;y<size;++y)for(int x=0;x<size;++x) {
                int offset=(x+(i%4)*size+(y+i/4*size)*size*4)*4;
                for(int c=0;c<4;++c) {
                    int value=0;
                    for(int v=0;v<oversample;++v)for(int u=0;u<oversample;++u)
                        value+=tile[(y*oversample+v)*res+x*oversample+u][c];
                    ret[offset+c]=static_cast<unsigned char>((value+2)/4);
                }
            }
        }
        return ret;
    }
};
