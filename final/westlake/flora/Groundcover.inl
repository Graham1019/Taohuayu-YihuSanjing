// Waist-high and underfoot details. Hardscape shares the stone and glazed
// ceramic materials of the architecture, without seasonal disappearance.
struct Border : Nelumbo {
    Border(Form f,int l):Nelumbo(f,l) {}
    void hedge() {
        vec3 bark(.278f,.209f,.153f);
        for(int i=0;i<14;++i) {
            float t=i/13.f,angle=phyllo*i;
            vec3 d=direction(angle),side=cross(d,Y);
            float reach=.66f*std::sqrt(1-t)*rng(.71f,1.16f);
            float rise=.368f+.306f*t+rng(-.153f,.143f);
            vec3 tip=d*reach+rise*Y;
            vec3 base=-Y*.084f+d*.06f;
            vec3 col(rng(.768f,1.041f));
            Seed r{rng.next()};
            if(lod==0)stem(base,tip,.023f,.004f,bark);
            else if(lod==1)stem(base,tip,.024f,.004f,bark,Trunk,-1,1);
            if(lod==2&&i<3)spray(base,Y*.88f+d*.412f,side*1.612f,vec3(0),unit(d+Y),
                                 col,Shrub,8,r(),1,1);
            if(lod<2 || (lod==2&&i%2==0)) {
                int count=lod==0?4:lod==1?2:1;
                for(int j=0;j<count;++j) {
                    vec3 to=unit(d+r(-1.13f,1.13f)*side+Y*r(.148f,1.42f));
                    vec3 a=mix(base,tip,r(.28f,.86f));
                    float size=lod==0?.459f:lod==1?.683f:1.01f;
                    vec3 b=tip+to*(size*.524f);
                    vec3 width=unit(side+Y*r(-.785f,.79f))*size;
                    int cell=lod==0?r.index(2):8;
                    spray(a,b,width,Y*.069f,unit(to+.7f*Y),col,Shrub,cell,r(),lod==0?2:1,lod==0?2:1);
                    if(lod==0) {
                        vec3 c=b+to*.034f;
                        blade(c-to*.106f,c,side*.029f,unit(Y+to),col,Blade,r());
                    }
                }
            }else if(lod==3 && i<4) {
                spray(d*.32f-Y*.18f,Y*1.1f+d*.473f,side*1.893f,vec3(0),unit(d+Y),col,Shrub,8,r(),1,1);
            }
        }
    }
    void bowl() {
        struct Band{float y,r;vec3 c;};
        vec3 white(.801f,.849f,.863f),ink(.12f,.259f,.478f),soil(.165f,.115f,.074f);
        Band rim[]={{0,.146f,ink},{.026f,.146f,ink},{.037f,.143f,white},
                    {.167f,.191f,white*.93f},{.264f,.202f,white},{.274f,.207f,ink},
                    {.294f,.216f,white},{.307f,.216f,white},{.307f,.191f,white},
                    {.266f,.181f,soil},{.267f,.002f,soil}};
        int sides=lod==0?24:lod==1?12:8;
        uint32_t prev=0;
        for(int i=0;i<11;++i) {
            if(lod>=2 && (i==1||i==2||i==3||i==5||i==8||i==9))continue;
            auto ring=rim[i];
            uint32_t row=uint32_t(mesh.vertices.size());
            for(int j=0;j<=sides;++j) {
                float a=tau*j/sides;
                vec3 n=direction(a);
                vec3 tint=ring.c;
                if(i==3)tint=mix(tint,ink,.67f*float(j%3==0));
                auto k=v(n*ring.r+ring.y*Y,i>=7?Y:n-Y*.19f,tint,Ceramic,{float(j)/sides,ring.y},-1);
                if(i&&j)quad(prev+j-1,prev+j,k,k-1);
            }
            prev=row;
        }
    }
    void roses() {
        bowl();
        const vec3 deep(.337f,.441f,.172f),stalk(.241f,.316f,.131f);
        const vec3 base(0,.243f,0);
        // Flowering shoots drape over the coping on the pond side.
        for(int i=0;i<26;++i) {
            float t=i/25.f,theta=phyllo*i;
            vec3 d=direction(theta),side=cross(d,Y);
            float r=.613f-.448f*t;
            float h=rng(.168f,.716f)+.677f*t;
            vec3 tip=d*r+h*Y;
            if(i<9) {
                tip=vec3(.706f-.015f*i+.104f*std::cos(theta),
                         -.429f+.097f*i,.369f*std::sin(theta));
                d=unit(vec3(.751f+.53f*d.x,.0f,d.z));
                side=cross(d,Y);
            }
            auto curve=[&](float u) {
                if(i<9) {
                    // A long cane, initially upright, turns over the rim.
                    return mix(base,tip,u)+vec3(.124f,.649f-.023f*i,.081f*std::sin(theta))*std::sin(pi*u);
                }
                return mix(base,tip,u)+Y*(.114f*std::sin(pi*u));
            };
            vec3 mid=curve(.5f);
            if(lod==0) {
                branch(std::array<vec3,5>{base,curve(.25f),mid,curve(.75f),tip},.009f,.0037f,4,stalk);
            }else {
                stem(base,mid,.009f,.005f,stalk,Trunk,-1,1);
                stem(mid,tip,.005f,.003f,stalk,Trunk,-1,1);
            }
            float shade=rng(.645f,1.064f);
            float identity=rng();
            Seed roll(rng.next());
            {
                auto a=curve(lod==2?.046f:.193f);
                vec3 b=curve(.866f);
                spray(a,b,unit(side+Y*roll(-.51f,.51f))*(lod==2?.535f:.42f),.132f*Y,unit(d+Y),vec3(shade),Shrub,
                      lod==2?8:i%2,roll(),lod==0?2:1,lod==0?2:1);
                if(i<9&&lod<2) {
                    spray(mid,tip-Y*.016f,side*.41f,Y*.049f,unit(d-Y*.346f),
                          vec3(shade)*vec3(.853f,.972f,1.107f),Shrub,1-i%2,roll(),2,2);
                }
                if(lod==0)for(int j=1;j<10;++j) {
                    vec3 at=curve(j*.09f);
                    vec3 run=unit(direction(phyllo*j+theta)+Y*roll(-.77f,.72f));
                    blade(at,at+run*roll(.119f,.19f),cross(run,Y)*.039f,Y+run*.53f,deep*shade,Sedge,roll());
                }
            }
            vec3 axis=unit(d+Y*(i<9?.068f:.616f)),a=tangent(axis),b=cross(axis,a);
            vec3 petalColor=mix(vec3(.968f,.093f,.173f),vec3(1.12f,.363f,.571f),identity);
            int count=lod==0?19:lod==1?9:4;
            float size=rng(.871f,1.34f);
            for(int j=0;j<count;++j) {
                float layer=(j+.26f)/count;
                vec3 ray=a*std::cos(phyllo*j)+b*std::sin(phyllo*j);
                float u=std::max(.0f,1.f-layer);
                vec3 c=mix(petalColor*.813f,petalColor,u);
                petal(tip,axis,ray,(.011f+.024f*u)*size,(.029f+.023f*layer)*size,
                      size*(.008f+.045f*u),c*.502f,c*1.213f,RosePetal,
                      lod==0?3:2,lod==0?3:1,identity);
            }
        }
    }
    void grass() {
        bool plume=form==Plume;
        bool reed=form==Rush||plume;
        float h=reed?.844f:.224f;
        vec3 green=reed?vec3(.351f,.467f,.188f):vec3(.217f,.395f,.211f);
        if(lod==0||(plume&&lod==1))for(int j=0;j<(reed?36:28);++j) {
            float a=j*phyllo+rng(-.18f,.18f);
            float t=float(j)/(reed?36.f:28.f);
            vec3 d=direction(a),side=cross(d,Y);
            vec3 origin=d*rng(.0f,reed?.158f:.203f)-Y*.069f;
            float span=(reed?.013f:.0094f)*rng(.57f,1.256f);
            float rise=h*rng(.741f,1.234f),lean=(.616f-.511f*t);
            float run=lean*(plume?1.32f:reed?1.f:.39f);
            vec3 tint=green*rng(.708f,1.257f);
            float flex=rng(-.087f,.087f);
            uint32_t prev=0;
            for(int i=0;i<=4;++i) {
                float u=i*.25f;
                vec3 p=origin+d*(run*u*u)+side*flex*u;
                p.y+=rise*(u-.94f*(1.f-t)*u*u*u);
                float width=span*(1-u*u);
                vec3 n=unit(Y*(1.16f*u)-d*(.93f-.672f*u));
                vec3 c=tint*(.48f+.656f*u);
                auto k=v(p-side*width,n-side*.32f,c,Sedge,{u,0},0);
                v(p+side*width,n+side*.32f,c,Sedge,{u,1},0);
                if(i)quad(prev,prev+1,k+1,k);
                prev=k;
            }
        }else {
            int count=lod==1?6:lod==2?4:3;
            for(int j=0;j<count;++j) {
                vec3 d=direction(phyllo*j),side=cross(d,Y);
                vec3 a=-Y*.071f+d*.093f;
                vec3 b=h*Y*rng(.687f,1.147f)+d*(reed?.303f:.197f);
                float w=reed?.732f:.447f;
                spray(a,b,w*side,Y*.054f,unit(Y+d),vec3(.739f),Meadow,11,rng(),lod==1?2:1,1);
            }
        }
        if(reed && lod<=2) {
            for(int j=0;j<(plume?3:5);++j) {
                vec3 d=direction(phyllo*j);
                vec3 tip=d*(.155f+.092f*j)+Y*(1.26f-.074f*j);
                vec3 p=tip-Y*.239f-d*.088f;
                stem(-.12f*Y,p,.006f,.0031f,green,Sedge,0,lod==0?2:1);
                if(plume) {
                    vec3 honey(.788f,.698f,.483f);
                    auto axis=unit(tip-p);
                    stem(p,tip,.0059f,.0018f,honey,Sedge,0,2);
                    int n=lod==0?26:lod==1?14:6;
                    for(int j=0;j<n;++j) {
                        float t=j/float(n);
                        vec3 out=direction(phyllo*j),a=mix(p,tip,t);
                        vec3 ray=unit(axis+out*(.276f+.193f*t));
                        vec3 b=a+ray*rng(.089f,.18f)*(1.f-.594f*t);
                        blade(a,b,cross(out,Y)*.0063f,Y+.51f*out,honey*rng(.65f,1.13f),Sedge,0);
                        if(lod==0) {
                            vec3 q=mix(a,b,.43f);
                            blade(q,b-.027f*out,cross(out,Y)*.004f,Y+.51f*out,honey,Sedge,0);
                        }
                    }
                    continue;
                }
                vec3 golden(.856f,.738f,.496f);
                stem(p,tip,lod==0?.012f:.024f,.008f,golden,Sedge,0,lod==0?2:1);
                if(lod==0)for(int i=0;i<21;++i) {
                    float u=i/22.f;
                    vec3 a=mix(p,tip,u),n=direction(phyllo*i);
                    vec3 to=unit(.481f*n+Y+d*.318f);
                    blade(a,a+to*.076f,cross(n,Y)*.011f,n+Y,golden*rng(.712f,1.15f),Sedge,0);
                }
            }
        }
    }
    void sward() {
        // A basal clump of low Ophiopogon. The instance follows the slope,
        // the tips bend outwards to shelter the dry leaves below.
        if(lod) {
            int count=lod==1?5:3;
            for(int i=0;i<count;++i) {
                vec3 d=direction(phyllo*i);
                vec3 a=d*.117f-Y*.039f,b=d*.241f+Y*rng(.089f,.147f);
                spray(a,b,cross(d,Y)*.481f,Y*.031f,unit(.64f*d+Y),
                      vec3(.836f),Meadow,11,rng(),1,1);
            }
            return;
        }
        for(int i=0;i<55;++i) {
            vec3 center=direction(i*phyllo)*rng(.01f,.229f);
            vec3 d=direction(i*phyllo+rng(-1.8f,1.91f));
            vec3 side=cross(d,Y)*rng(.0034f,.0095f);
            vec3 b=center-Y*.027f;
            float run=rng(.019f,.173f),h=rng(.083f,.187f);
            vec3 m=center+.34f*d*run+h*.729f*Y;
            vec3 e=center+run*d+Y*(h-.433f*run);
            vec3 c=mix(vec3(.221f,.331f,.135f),vec3(.405f,.526f,.208f),rng());
            auto a=v(b-side,Y-d,c*.41f,Sedge,{0,0},0);
            v(b+side,Y-d,c*.41f,Sedge,{0,1},0);
            v(m-.763f*side,Y-.671f*d,c*.79f,Sedge,{.55f,0},0);
            v(m+.763f*side,Y-.671f*d,c*.79f,Sedge,{.55f,1},0);
            v(e,Y+.19f*d,c*1.13f,Sedge,{1,.5f},0);
            quad(a,a+1,a+3,a+2);
            tri(a+2,a+3,a+4);
        }
    }
    void boulder() {
        bool tall=form==Cairn;
        int rings=lod==0?8:lod==1?5:3;
        int sides=lod==0?14:lod==1?9:6;
        vec3 dims=tall?vec3(.798f,.594f,.615f):vec3(.484f,.312f,.386f);
        vec3 cool=tall?vec3(.458f,.403f,.327f):vec3(.431f,.423f,.389f);
        auto shape=[&](float t,float a) {
            float h=std::sin(t*pi),y=-std::cos(t*pi);
            float taper=std::pow(std::max(.0f,h),tall?.512f:.677f);
            float k=1+.113f*std::sin(3*a+.77f*t)+.046f*std::sin(7*a-2.77f*t);
            vec3 offset=direction(a)*taper*k;
            if(tall) {
                offset.x=std::copysign(std::pow(std::abs(offset.x),.822f),offset.x);
                offset.z=std::copysign(std::pow(std::abs(offset.z),.791f),offset.z);
                offset*=.927f+.135f*std::cos(t*26.3f+a*2);
            }
            float strata=.063f*std::sin(18.f*t+3*a)+.052f*std::sin(4*a-.81f);
            float q=y+h*(strata+.144f*std::cos(a+.53f));
            return dims*(offset+vec3(.161f*y,q+.032f,.133f*std::sin(4.f*t)));
        };
        for(int i=0;i<=rings;++i) {
            float t=float(i)/rings;
            uint32_t row=uint32_t(mesh.vertices.size());
            for(int j=0;j<=sides;++j) {
                float u=float(j)/sides,a=tau*u;
                vec3 p=shape(t,a);
                vec3 n=unit(cross(shape(t+.019f,a)-shape(t-.019f,a),shape(t,a+.062f)-shape(t,a-.062f)));
                if(!i)n=-Y;else if(i==rings)n=Y;
                vec3 c=cool*(.51f+.555f*t+.109f*std::sin(3*a+.8f));
                // Local +Z faces the lake in shoreline placements. Lichen
                // follows that damp aspect and the flatter upper shelves.
                float toward=smoothstep(-.37f,.36f,p.z/dims.z);
                c*=1.f-.128f*toward*(1.f-.726f*t);
                float m=clamp((n.y-.462f)*.627f+.341f*toward+.275f*std::sin(5*a+11*t),0.f,.671f);
                c=mix(c,vec3(.249f,.326f,.107f),m);
                auto k=v(p,n,c,Moss,{a*dims.x,t*dims.y},-1);
                if(i&&j)quad(row+j-sides-2,row+j-sides-1,k,k-1);
            }
        }
    }
    void confetti() {
        int count=form==Litter?15:8;
        for(int i=0;i<count;++i) {
            float a=rng(0,tau);
            vec3 d=direction(a);
            vec3 p=direction(phyllo*i)*rng(.052f,.611f);
            float size=rng(.065f,.146f);
            float h=rng(.008f,.017f);
            vec3 c=mix(vec3(.598f,.135f,.052f),vec3(.912f,.663f,.134f),rng());
            float seed=rng();
            float width=size*rng(.123f,.257f);
            if(lod>0&&i%2)continue;
            p.y=form==Litter?h:.017f+h;
            blade(p,p+d*size,cross(d,Y)*width,Y,c,form==Litter?Fallen:Floater,seed);
            if(lod==0 && i%3==0) {
                for(float angle:{-.932f,-.466f,.466f,.932f}) {
                    vec3 side=direction(a+angle);
                    blade(p,p+size*.763f*side,cross(side,Y)*(.592f*width),Y,c,form==Litter?Fallen:Floater,seed);
                }
            }
        }
    }
#include "Topiary.inl"
    Mesh grow() {
        switch(form) {
        case Hedge:hedge();break;
        case Rosebush:roses();break;
        case Tussock:case Rush:case Plume:grass();break;
        case Sward:sward();break;
        case ClippedBush:clippedBush();break;
        case TemplePine:trainedPine();break;
        case MossRock:case Cairn:boulder();break;
        case Litter:case Flotsam:confetti();break;
        default:break;
        }
        return std::move(mesh);
    }
};
