// Each cultivar has its own architecture, branching order and envelope.
// The old trees lean toward local +X, turned toward light or the water by
// the planting plan. Colours on sprays are factors applied to the seasonal
// palette, not a permanent autumn tint.
enum Form {
    Camphor, Elder, Yellow, Avenue, Maple, LowMaple, Willow, Streamer, Peach,
    Cypress, Terrace, Overhang, Forecourt, TeaMaple, PoolMaple, Hedge, Rosebush, Rush, Tussock, MossRock, Cairn,
    Pads, Folded, PadRise, Blossom, Bud, Pod, Shredded, ReedStem, Dry, Litter, Flotsam, Sward, ClippedBush, TemplePine, ShoreAlder, Plume, WindowMaple,
    LakeCamphor, LakePlane, LakeFir, Redwood, BankShrub, DamCamphor, FormCount
};
struct TreeShape {
    int material;
    float height,radius,branchStart,trunk,lean;
    int limbs;
    uint32_t seed;
};
constexpr TreeShape treeShape[]={
    {Live,9.90f,4.66f,.246f,.299f,.77f,9,53007},
    {Live,11.4f,6.20f,.188f,.515f,1.92f,9,81945},
    {GoldLeaf,12.2f,5.14f,.233f,.283f,.84f,10,739832},
    {GoldLeaf,11.6f,4.80f,.293f,.278f,1.18f,8,286321},
    {FireLeaf,6.9f,4.13f,.188f,.163f,1.36f,9,86907},
    {FireLeaf,5.9f,3.92f,.261f,.143f,2.04f,8,964922},
    {WillowLeaf,7.42f,3.39f,.302f,.225f,1.14f,8,614353},
    {WillowLeaf,8.83f,3.21f,.286f,.164f,.488f,7,41337},
    {PeachLeaf,4.37f,2.62f,.219f,.157f,.62f,8,953367},
    {RedFir,17.7f,3.27f,.21f,.291f,.24f,48,68972},
    {GoldLeaf,6.2f,2.25f,.341f,.189f,.44f,7,598711},
    {GoldLeaf,10.9f,5.2f,.286f,.377f,-.41f,8,125321},
    {Live,11.24f,6.152f,.417f,.437f,.625f,9,505975},
    {FireLeaf,1.277f,.714f,.267f,.031f,.373f,6,398231},
    {FireLeaf,4.69f,3.82f,.187f,.148f,1.146f,8,197611}
};

// Keep newly authored trees at the end of the catalogue so they do not
// reseed existing perennials, pond leaves or the sampled wind emitters.
constexpr TreeShape shoreAlder{GoldLeaf,8.23f,3.84f,.413f,.257f,.653f,7,21621};
constexpr TreeShape windowMaple{FireLeaf,3.48f,4.8f,.117f,.133f,.85f,7,71173};
constexpr TreeShape lakeCamphor{Live,13.2f,6.82f,.178f,.428f,1.291f,12,57484};
constexpr TreeShape lakePlane{GoldLeaf,14.4f,6.63f,.178f,.41f,.946f,12,73288};
// Use the same ground and collision dimensions as the retained cypresses.
constexpr auto& cypress=treeShape[Cypress];
constexpr TreeShape lakeFir{Live,cypress.height,cypress.radius,.189f,cypress.trunk,.194f,60,537849};
constexpr TreeShape redwood{RedFir,cypress.height,cypress.radius,.189f,cypress.trunk,.219f,58,719345};
constexpr bool spireForm(Form f){return f==LakeFir||f==Redwood;}
constexpr bool bankForm(Form f){return f==LakeCamphor||f==LakePlane||f==DamCamphor;}
constexpr bool woody(Form f){return f<=PoolMaple||f==ShoreAlder||f==WindowMaple||bankForm(f)||spireForm(f);}
constexpr const TreeShape& shapeOf(Form f){
    switch(f) {
        case ShoreAlder:return shoreAlder;
        case WindowMaple:return windowMaple;
        case DamCamphor:
        case LakeCamphor:return lakeCamphor;
        case LakePlane:return lakePlane;
        case LakeFir:return lakeFir;
        case Redwood:return redwood;
        default:return treeShape[f];
    }
}

struct Sapling : Pen {
    Form form;
    TreeShape s;
    int lod;
    Seed rng;
    vec3 bark;
    std::array<vec3,9> main{};
    Sapling(Form f,int quality):form(f),s(shapeOf(f)),lod(quality),rng(s.seed),
        bark(f==Overhang?vec3(.236f,.214f,.197f):(f==Avenue||f==LakePlane)?vec3(.413f,.382f,.343f):(f==Cypress||spireForm(f))?vec3(.376f,.256f,.19f):
             f==Peach?vec3(.333f,.22f,.185f):vec3(.306f,.269f,.222f)) {}
    int cell(Seed& r,bool large=false) const {
        switch(s.material) {
        case RedFir:return large?8:6;
        case FireLeaf:return large||r.index(5)?12:2;
        case PeachLeaf:return r.index(2)?10:14;
        case WillowLeaf:return large?5:4;
        case Live:return large||r.index(5)?8+r.index(2):r.index(2);
        default:return large||r.index(4)?8+r.index(2):r.index(2);
        }
    }
    void root() {
        float h=s.height*((form==Cypress||spireForm(form))?1.f:.79f);
        float tilt=rng(-.55f,.55f),curve=rng(-.53f,.52f),drift=rng(-.4f,.34f);
        for(int i=0;i<=8;++i) {
            float t=i/8.f;
            float y=(i==0?-.42f:(i==1?.22f:(i==2?.91f:h*((i-2)/6.f)+.91f*(8-i)/6.f)));
            float q=std::max(.0f,y/h);
            float bend=.57f*std::sin(q*4.01f)+.24f*std::sin(q*9.4f);
            vec3 p{q*s.lean+curve*bend,y,tilt*std::sin(4.6f*q)*.63f+drift*q};
            if(i>1) {
                p.x+=rng(-.12f,.13f)*t;
                p.z+=rng(-.135f,.13f)*t;
            }
            if(form==Cypress||spireForm(form))p*=vec3(.33f,1,.38f);
            main[i]=p;
        }
        if(form==Forecourt) {
            main={vec3(-.091f,-.472f,.021f),{0,.163f,0},{-.097f,.938f,.102f},{.106f,2.212f,-.061f},
                 {.354f,3.212f,.071f},{.789f,4.559f,.104f},{1.291f,5.938f,-.122f},
                 {1.013f,7.496f,-.345f},{1.694f,8.919f,-.169f}};
        }
        if(lod<3) {
            // Two short rings give the lime wash a crisp, irregular edge.
            std::array<vec3,11> shaft{};
            shaft[0]=main[0];shaft[1]=main[1];
            shaft[2]=mix(main[1],main[2],.833f);
            shaft[3]=mix(main[1],main[2],.888f);
            for(int i=2;i<9;++i)shaft[i+2]=main[i];
            if(form==Forecourt&&lod==0)
                branch(smoothPath(smoothPath(shaft)),s.trunk,.067f,22,bark,Trunk,-1,true);
            else branch(shaft,s.trunk,.044f,lod==0?13:lod==1?7:4,bark,Trunk,-1,true);
        }
        else if(lod==3) {
            for(int i=0;i<8;++i)stem(main[i],main[i+1],s.trunk*(1.1f-.115f*i),s.trunk*(.994f-.115f*i),bark);
        }
        Seed r{rng.next()};
        if(lod>1||form==Overhang)return;
        for(int i=0;i<9;++i) {
            vec3 d=direction(i*phyllo+r(-.23f,.23f));
            vec3 a=main[1]-.038f*Y;
            float reach=s.trunk*r(3.1f,6.5f);
            vec3 elbow=a+d*(.49f*reach)-Y*.196f+r(-.29f,.29f)*cross(d,Y);
            vec3 tip=a+d*reach-Y*r(.38f,.80f);
            std::array<vec3,4> curvePts{{a+Y*(.26f*s.trunk),a+.20f*d*reach-.16f*Y,elbow-.063f*Y,tip}};
            branch(curvePts,s.trunk*.499f,.018f,lod==0?7:3,bark*.82f);
        }
    }
    // A small three-dimensional flower or leaf tuft at the outermost forks.
    void terminal(Seed& r,vec3 p,vec3 d,vec3 n,float shade) {
        vec3 u=tangent(d),v=cross(d,u);
        for(int j=0;j<4;++j) {
            vec3 petal=u*std::cos(j*phyllo)+v*std::sin(j*phyllo);
            vec3 tip=p+unit(.50f*d+petal+Y*r(-.4f,.5f))*r(.101f,.19f);
            vec3 w=unit(cross(tip-p,n),u);
            float width=s.material==WillowLeaf?.009f:r(.027f,.051f);
            blade(p,tip,w*width,unit(cross(w,tip-p)),vec3(shade),Blade,r());
        }
        if(form==Peach) {
            vec3 axis=unit(d+Y*.39f);
            auto right=tangent(axis),side=cross(axis,right);
            for(int i=0;i<5;++i) {
                vec3 radial=std::cos(tau*i/5)*right+std::sin(tau*i/5)*side;
                blade(p,p+.041f*radial+.019f*axis,.017f*cross(axis,radial),axis,vec3(1.f,.87f,.89f),PeachPetal,.17f);
            }
        }
    }
    // Short woody tips and long, separately flexible descending switches.
    void droop(Seed& r,vec3 a,vec3 outward,float light,float reach,int count) {
        int steps=lod==0?6:lod==1?3:1;
        for(int i=0;i<count;++i) {
            vec3 side=unit(cross(outward,Y));float wave=r(-.32f,.32f);
            float ang=r(-1.f,1.f);
            vec3 u=side*std::cos(ang)+outward*std::sin(ang);
            float drop=std::min(std::max(.84f,a.y-r(.11f,1.02f)),r(2.01f,5.58f)*reach);
            if(form==Streamer)
                drop=std::min(drop*.731f,std::max(.46f,a.y-(3.99f+.761f*wave)));
            else drop=std::min(drop*.941f,std::max(.39f,a.y-1.043f));
            vec3 horizontal=unit(outward+r(-.68f,.68f)*side);
            float seed=r();
            vec3 b=a+horizontal*r(.21f,.64f)-Y*drop;
            vec3 bend=.147f*horizontal+wave*side;
            float w=(lod==0?r(.25f,.432f):lod==1?r(.432f,.619f):r(.527f,1.02f));
            if(form==Streamer)w*=.823f;
            if(lod<2) {
                std::array<vec3,4> tail{{a,mix(a,b,.3333f)+.89f*bend,mix(a,b,.6667f)+.89f*bend,b}};
                if(lod==0)branch(tail,.0047f,.00185f,3,bark);
                else stem(a,b,.008f,.0017f,bark,Trunk,-1,1);
            }
            spray(a,b,u*w,bend,unit(horizontal+.26f*Y),vec3(light*r(.89f,1.07f)),WillowLeaf,
                  lod<=1?4:5,seed,steps,1);
        }
    }
    void fan(Seed& r,vec3 p,vec3 d,float light,float reach,int count,int detail) {
        vec3 side=unit(cross(d,Y));
        vec3 crown=unit(Y+unit(flat(p).x*vec3(1,0,0)+flat(p).y*vec3(0,0,1)));
        for(int i=0;i<count;++i) {
            float angle=(i*phyllo+r(-.49f,.49f));
            vec3 bough=unit(.38f*d+std::cos(angle)*side+.93f*std::sin(angle)*Y+r(-.47f,.47f)*d);
            if(s.material==FireLeaf)bough.y*=.77f;
            
            float tilt=r(-1.55f,1.55f);
            vec3 edge=tangent(unit(bough));
            vec3 u=unit(std::cos(tilt)*edge+std::sin(tilt)*cross(edge,bough));
            float l=reach*r(.81f,1.22f);
            vec3 endpoint=p+l*bough;
            vec3 c=vec3(light*r(.84f,1.09f));
            float width=l*r(1.07f,1.43f);
            int cellId=cell(r,lod>0);
            if(s.material==WillowLeaf)cellId=r.index(2)?9:10;
            float seed=r();
            vec3 bend=.129f*l*Y;
            spray(p,endpoint,u*width,bend,crown,c,s.material,cellId,seed,detail,detail);
            if(form==Peach) {
                spray(p,endpoint,u*width*.87f,bend,crown,c,PeachBloom,3,seed,detail,detail);
            }
        }
    }
    void shoots(Seed& r,vec3 a,vec3 radial,vec3 end,float l,float light) {
        vec3 side=cross(radial,Y);
        int n=form==Peach?4:5;
        for(int i=0;i<n;++i) {
            float ang=i*phyllo+r(-.52f,.52f);
            vec3 d=unit((.45f+.44f*std::sin(ang))*radial+std::cos(ang)*side+
                         (r(.13f,.84f)+std::sin(ang)*.48f)*Y);
            if(s.material==FireLeaf)d.y*=.69f;
            vec3 p=i==0?a:end;
            vec3 tip=p+d*l*r(.67f,1.17f);
            vec3 elbow=mix(p,tip,.47f)+(.121f*Y+.103f*side*r(-1,1))*l;
            branch(std::array<vec3,3>{{p,elbow,tip}},.020f*l,.0047f*l,3,bark);
            if(i%2==0) {
                vec3 q=tip+.20f*Y+side*(l*r(.12f,.37f));
                stem(elbow,q,.011f*l,.0029f*l,bark);
            }
            float shade=light*r(.84f,1.09f);
            if(s.material==WillowLeaf) {
                fan(r,tip,d,shade,.86f,2,2);
                droop(r,tip,radial,shade,1,form==Streamer?1:1+(i%3==1));
            }else fan(r,tip,d,shade,l*(s.material==Live?1.19f:1.062f),4,2);
            terminal(r,tip,d,unit(radial+.7f*Y),shade);
        }
    }
    void minor(Seed& r,const std::array<vec3,6>& points,vec3 radial,float order,float light) {
        vec3 side=cross(radial,Y);
        int count=(s.material==Live||form==Yellow)?5:4;
        for(int j=0;j<count;++j) {
            vec3 start=points[j==0?2:(j==1?3:(j==2?4:5))];
            float a=j*phyllo+r(-.21f,.24f);
            float run=r(.78f,1.28f)*s.radius*.27f;
            vec3 outward=unit(radial*(.59f+.6f*std::sin(a))+std::cos(a)*side);
            float lift=r(.44f,1.56f)+.41f*(1-order);
            if(s.material==FireLeaf)lift*=.44f;
            if(s.material==WillowLeaf)lift*=.51f;
            if(s.material==GoldLeaf)lift*=.73f;
            vec3 p=start+run*(outward+lift*Y);
            vec3 b=mix(start,p,.33f)+(.27f*Y+.23f*r(-1,1)*side)*run;
            vec3 c=mix(start,p,.69f)+(.17f*Y+.19f*r(-1,1)*side)*run;
            std::array<vec3,4> arm{{start,b,c,p}};
            float l=std::min(1.11f,s.radius*.247f)*r(.81f,1.08f);
            float val=light*r(.82f,1.13f);
            float rr=std::min(.07f,s.trunk*.192f);
            Seed tail{r.next()};
            if(lod>0 && s.material!=Live)
                spray(c,p+(outward*.7f+1.41f*Y)*l,side*l*1.86f,vec3(0),unit(Y+outward),bark,Twigs,13,float(j)*.143f,1,1);
            if(lod==0) {
                branch(smoothPath(arm),rr,.012f*l,5,bark);
                shoots(tail,c,outward,p,l,val);
            }else if(lod==1) {
                branch(arm,rr,.018f*l,3,bark);
                int countSpray=s.material==Live?12:10;
                if(s.material==WillowLeaf) {
                    fan(tail,p,outward,val,1.09f,5,1);
                    droop(tail,p,outward,val,1.097f,form==Streamer?2:3);
                } else fan(tail,p,outward,val,l*1.57f,countSpray,1);
            }else if(lod==2) {
                stem(start,p,rr*1.09f,.017f,bark,Trunk,-1,1);
                if(s.material==WillowLeaf) {
                    fan(tail,p,outward,val,1.44f,2,1);
                    droop(tail,p,outward,val,1.37f,1);
                } else fan(tail,p,outward,val,l*2.19f,s.material==Live?5:4,1);
            }
        }
    }
    void coarseBough(vec3 p,vec3 end,vec3 radial,float light,Seed& r) {
        float size=std::min(4.62f,s.radius*.908f);
        vec3 side=unit(cross(radial,Y));
        vec3 center=end+Y*(s.material==FireLeaf?.27f:.68f);
        // Cross the centre in several directions. Intersecting the arms
        // close to their middles keeps the projected mass at a steep angle.
        for(int i=0;i<4;++i) {
            vec3 axis=direction(phyllo*i+r(-.3f,.3f));
            vec3 tip=center+axis*.34f*size+Y*.64f*size;
            vec3 root=center-axis*.42f*size-Y*.52f*size;
            if(i==3){root=center-side*.58f*size-.22f*Y*size;tip=center+side*.62f*size+Y*.42f*size;axis=side;}
            vec3 w=cross(axis,Y)*size*1.60f;
            int t=cell(r,true);
            if(form==Peach)t=9;
            float mark=1.f+r();
            spray(root,tip,w,vec3(0),unit(radial+.6f*axis+Y),vec3(light),s.material,t,mark,1,1);
            if(form==Peach)spray(root,tip,w,vec3(0),unit(radial+axis+Y),vec3(light),PeachBloom,3,mark,1,1);
        }
        if(s.material==WillowLeaf)droop(r,end,radial,light,1.32f,3);
        if(s.material!=Live) {
            vec3 top=end+size*(.75f*Y+.29f*radial);
            spray(p,top,side*size*1.35f,vec3(0),unit(Y+radial),bark,Twigs,13,r(),1,1);
        }
    }
    void spreading() {
        float phase=rng(-.34f,.34f);
        for(int i=0;i<s.limbs;++i) {
            float t=float(i)/(s.limbs-1);
            float a=phase+phyllo*i+rng(-.26f,.26f);
            vec3 d=direction(a), side=cross(d,Y);
            float y=mix(s.branchStart,.728f,t)*s.height;
            if(form==LowMaple&&i==0)y=.31f*s.height;
            int at=1;while(at<8 && main[at].y<y)++at;
            vec3 a0=main[at-1],a1=main[at];
            vec3 start=mix(a0,a1,clamp((y-a0.y)/(a1.y-a0.y),0.f,1.f));
            float run=s.radius*(.75f-.51f*t*t)*rng(.80f,1.12f);
            float rise=(s.height-y)*mix(.41f,.51f,t)*rng(.77f,1.16f);
            if(s.material==FireLeaf) {
                rise*=.77f;
                run*=1.08f;
            }
            if(s.material==WillowLeaf){run*=.90f;rise*=1.1f;}
            float elbow=rng(-.25f,.22f);
            vec3 tip=start+d*run+rise*Y;
            std::array<vec3,6> pts{{start,{},{},{},{},tip}};
            for(int j=1;j<5;++j) {
                float u=j*.20f;
                float arch=.17f*std::sin(u*pi);
                float curve=(.52f+std::abs(elbow))*std::sin(u*pi);
                pts[j]=mix(start,tip,u)+curve*elbow*run*side+
                    arch*(rise*Y-.42f*run*d)+rng(-.08f,.08f)*run*side+Y*run*rng(-.037f,.037f);
            }
            float r=s.trunk*rng(.46f,.65f)*(1.f-.55f*t);
            float light=rng(.76f,.946f)+.121f*t;
            Seed r2{rng.next()};
            if(lod<=2) {
                if(lod==0) {
                    auto curved=smoothPath(pts);
                    branch(curved,r,.029f,7,bark);
                    if(form==Overhang)snowRidge(curved,r,.029f);
                }else if(lod==1)branch(pts,r,.029f,4,bark);
                else for(int j=0;j<5;++j)stem(pts[j],pts[j+1],r*(1.f-.152f*j),r*(.855f-.152f*j),bark);
                minor(r2,pts,d,t,light);
            }else if(lod==3) {
                stem(start,pts[3],r,.59f*r,bark,Trunk,-1,1);
                stem(pts[3],tip,.59f*r,.024f,bark,Trunk,-1,1);
                coarseBough(pts[3],tip,d,light,r2);
            }
        }
    }
    void pinnate() {
        for(int i=0;i<s.limbs;++i) {
            float t=float(i)/(s.limbs-1),y=mix(.24f,.972f,t)*s.height;
            int at=1;while(at<8&&main[at].y<y)++at;
            vec3 p=mix(main[at-1],main[at],(y-main[at-1].y)/(main[at].y-main[at-1].y));
            vec3 d=direction(i*phyllo+rng(-.37f,.37f));
            vec3 side=cross(d,Y);
            float run=s.radius*(.73f-.64f*t*t)*rng(.65f,1.17f);
            vec3 tip=p+d*run+Y*(.18f+1.22f*t+rng(-.68f,.22f));
            vec3 q=mix(p,tip,.41f)+side*rng(-.23f,.22f)-Y*.26f;
            vec3 color{rng(.72f,1.056f)};
            Seed r{rng.next()};
            float scale=std::max(.71f,run*.69f);
            if(lod>1&&i%2==0)stem(p,tip,.092f,.019f,bark,Trunk,-1,1);
            if(lod<2) {
                if(lod==0)branch(std::array<vec3,3>{{p,q,tip}},.061f*scale,.006f,4,bark);
                else stem(p,tip,.057f*scale,.01f,bark);
                for(int j=0;j<7;++j) {
                    float u=(j+1.f)/7;
                    vec3 b=u<.41f?mix(p,q,u/.41f):mix(q,tip,(u-.41f)/.59f);
                    vec3 ray=(j%2?.64f:-.64f)*side+d*.64f+Y*r(-.35f,.45f);
                    vec3 end=b+ray*scale;
                    if(lod==0)stem(b,end,.019f,.004f,bark);
                    fan(r,end,unit(ray),color.r,(lod==0?.87f:1.18f)*scale,lod==0?4:2,lod==0?2:1);
                }
            }else if(lod==2) {
                if(i%2)stem(p,tip,.08f,.015f,bark,Trunk,-1,1);
                fan(r,tip,d,color.r,1.71f*scale,4,1);
            }else if(lod==3 && i%2==0) {
                vec3 end=tip+d*scale+Y*scale;
                spray(p,end,side*scale*2.84f,-.29f*Y,unit(d+Y),color,RedFir,8,r(),1,1);
                spray(q,end,Y*scale*1.99f,-.29f*Y,unit(d+Y),color,RedFir,8,r(),1,1);
            }
        }
    }
    // Several tilted crowns meet over the parent. No camera-facing turns.
    void horizon() {
        float radius=s.radius*(s.material==Live?1.46f:1.291f);
        float height=s.height*1.158f;
        if(s.material==FireLeaf)height*=.95f;
        float bottom=s.height*(form==Willow?.076f:form==Streamer?.334f:form==Cypress?.228f:s.material==Live?.159f:.28f);
        if(form==Cypress)height*=.91f;
        stem(main[0],main[6],s.trunk*1.4f,s.trunk*.52f,bark,Trunk,-1,1);
        if(form==Cypress) {
            // Broken tiered silhouette at long focal lengths. The lower
            // sprays spread, while only the final couple reach the tip.
            for(int j=0;j<11;++j) {
                float t=j*.1f;
                vec3 d=direction(j*phyllo+.22f);
                float w=radius*(1.14f-.49f*t);
                vec3 p=main[1]+Y*(height*(.151f+.621f*t))+d*(.181f*w);
                vec3 tip=p+d*(w*rng(.342f,.671f))+Y*(.286f*height);
                spray(p,tip,cross(d,Y)*w*1.644f,vec3(0),unit(d+Y),vec3(rng(.724f,1.f)),
                      RedFir,j%2?8:9,1.f+rng(),1,1);
            }
            for(int j=0;j<2;++j)spray(main[2],main[8],direction(j*1.57f)*radius*1.49f,
                                        vec3(0),Y,bark,Twigs,13,rng(),1,1);
            return;
        }
        for(int j=0;j<4;++j) {
            vec3 d=direction(j*phyllo+.22f);
            float r=radius*.52f;
            vec3 p=.65f*main[5]+d*r;
            p.y=bottom;
            vec3 tip=p+d*(rng(-.64f,.09f)*r);
            tip.y=height*rng(.91f,1.08f);
            if(s.material==WillowLeaf)std::swap(p,tip);
            vec3 w=cross(d,Y)*radius*1.71f;
            int t=s.material==WillowLeaf?5:8+j%2;
            float val=rng(.82f,1.02f);
            spray(p,tip,w,vec3(0),unit(Y+d),vec3(val),s.material,t,1.f+rng(),1,1);
            if(form==Peach)spray(p,tip,w,vec3(0),unit(Y+d),vec3(.88f),PeachBloom,3,rng(),1,1);
        }
        if(s.material!=Live) {
            vec3 p=main[4],q=main[6];
            q.y=height;
            for(int i=0;i<2;++i)spray(p,q,direction(i*1.57f)*radius*1.76f,vec3(0),Y,bark,Twigs,13,float(i)*.31f,1,1);
        }
    }
#include "Plane.inl"
#include "Maple.inl"
#include "TeaMaple.inl"
#include "Terrace.inl"
#include "WindowMaple.inl"
#include "BoatTree.inl"
#include "Courtyard.inl"
#include "BankTrees.inl"
    Mesh grow() {
        if(form==WindowMaple) {
            latticeMaple();
            return std::move(mesh);
        }
        if(form==Terrace) {
            terraceMaple();
            return std::move(mesh);
        }
        if(form==TeaMaple) {
            teaMaple();
            return std::move(mesh);
        }
        if(form==PoolMaple&&lod<=2) {
            lakeMaple();
            return std::move(mesh);
        }
        root();
        if(bankForm(form)||spireForm(form)) {
            if(lod>=4)stem(main[0],main[8],s.trunk*1.13f,.034f,bark);
            if(bankForm(form))bankTree();
            else spire();
        }else if(lod>=4)horizon();
        else if(form==Cypress)pinnate();
        else spreading();
        if(form==ShoreAlder)landingLimb();
        if(form==Overhang)overhanging();
        if(form==Forecourt)courtyardTree();
        return std::move(mesh);
    }
};
