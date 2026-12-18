    // Follow the zero contour of the actual bank. Some of the stones
    // remain just under water. Others carry rushes on the dry side.
    void wetEdge(vec2 a,vec2 b) {
        vec2 u=unit(b-a),land=-perp(u);
        Seed edge(salt(a,17805));
        float span=distance(a,b);
        for(float d=.25f;d<span;d+=edge(.483f,.968f)) {
            vec2 q=a+u*d;
            float lo=-1.21f,hi=1.21f;
            if(ground(q+land*lo)>.02f||ground(q+land*hi)<.14f)continue;
            for(int j=0;j<8;++j) {
                float s=(lo+hi)*.5f;
                if(ground(q+land*s)<0)lo=s;
                else hi=s;
            }
            vec2 p=q+land*hi;
            if(occupied(p,.546f)||pathDistance(p)<.571f)continue;
            float fan=.5f+.27f*std::sin(d*.619f)+.238f*std::cos(d*1.381f);
            Seed out(salt(p,1733));
            if(out()<.62f+.35f*fan) {
                vec2 root=p+land*out(-.066f,.117f);
                float h=ground(root);
                bool tall=out()<.572f;
                float size=out(.531f,.934f);
                float ang=yaw(u)+out(-.362f,.471f);
                if(h>-.126f&&h<.167f)
                    place(tall?Cairn:MossRock,root,h-(tall?.145f:.067f)*size,size,ang);
            }
            if(out()>.281f+.67f*fan)continue;
            vec2 root=p+land*out(.217f,.472f);
            float y=ground(root),angle=out(0,tau);
            if(y<.071f||y>.54f||occupied(root,.33f)||pathDistance(root)<.247f||!room(root,.437f))continue;
            float tint=out(.176f,.721f);
            place(out.index(4)?Rush:BankShrub,root,y-.067f,.389f+.32f*fan,angle,tint);
            under(Tussock,root+.19f*u,out(.528f,1.113f),angle+.432f);
        }
    }
    // The court has a succession of crowns along both approaches to the
    // eastern arch. Keep the planted forms local to the garden without
    // changing the global catalogue or the autumn leaf emitter indices.
    enum CourtTree {Copper,Laurel,Curtain,Lime,Weeping,CourtCount};
    std::array<Group,CourtCount> gallery;
    static Form reference(CourtTree kind) {
        return kind==Copper?Redwood:kind==Laurel||kind==Weeping?LakeCamphor:kind==Curtain?Willow:Avenue;
    }
    // These trees already have surveyed ground heights, lime wash and
    // collision cylinders. Retain the trunk diameter through a species
    // change. The small maples warm to amber as their green fades.
    void gardenColour() {
        // Turn the two existing broad crowns towards the woodland,
        // keeping the lower eaves out of their longest branches.
        auto& near=groups[Camphor].instances;
        for(auto& i:near) {
            vec2 p{i.posScale.x,i.posScale.z};
            if(distance(p,vec2(-1676.11f,-899.71f))<.72f) {
                auto q=angleAxis(.337f,Y);
                i.rotation={q.x,q.y,q.z,q.w};
            }
        }
        near.erase(std::remove_if(near.begin(),near.end(),[&](Instance i) {
            vec2 p{i.posScale.x,i.posScale.z};
            if(distance(p,vec2(-1693.69f,-903.63f))>=.72f)return false;
            i.posScale.w*=shapeOf(Camphor).trunk/shapeOf(LakeCamphor).trunk;
            auto q=angleAxis(1.14f,Y);
            i.rotation={q.x,q.y,q.z,q.w};
            gallery[Laurel].instances.push_back(i);
            return true;
        }),near.end());
        for(auto& i:groups[Maple].instances) {
            vec2 p{i.posScale.x,i.posScale.z};
            if(p.x> -1675&&p.x< -1658&&p.y> -896&&p.y< -887) {
                i.info.z=-1.f;
                i.info.x=.368f;
            }
        }
        auto& planted=groups[Cypress].instances;
        planted.erase(std::remove_if(planted.begin(),planted.end(),[&](Instance i) {
            vec2 p{i.posScale.x,i.posScale.z};
            bool bend=p.x> -1648&&p.x< -1641&&p.y> -859&&p.y< -852;
            bool spit=p.x> -1650&&p.x< -1626&&p.y> -861&&p.y< -834;
            bool west=p.x> -1744&&p.x< -1707&&p.y> -907&&p.y< -886;
            bool east=p.x> -1676&&p.x< -1654&&p.y> -903&&p.y< -886;
            bool grove=p.x> -1745&&p.x< -1711&&p.y> -932&&p.y<= -907;
            if(!spit&&!west&&!east&&!grove)return false;
            CourtTree kind=bend?Curtain:grove||(!spit&&i.posScale.w<.873f)?Copper:Laurel;
            const auto& s=shapeOf(reference(kind));
            i.posScale.w*=cypress.trunk/s.trunk;
            i.info.w=float(s.material);
            if(kind==Laurel)i.info.x=.264f+.453f*i.info.x;
            if(kind==Curtain) {
                auto q=angleAxis(-.245f,Y);
                i.rotation={q.x,q.y,q.z,q.w};
                i.info.x=.584f;
            }
            gallery[kind].instances.push_back(i);
            return true;
        }),planted.end());
    }
    // The gravel margin of the embankment is narrower than the woodland.
    // Test the actual trestle, walking path and crown sightlines rather
    // than relying on the more generous exclusion zone used inland.
    void wetTree(CourtTree kind,vec2 p,float scale,float turn,float hue) {
        float y=ground(p);
        Form type=reference(kind);
        if(y<.552f||bankDistance(p)<.72f||!room(p,2.27f)||occupied(p,.73f)||
           pathDistance(p)<.289f||accessLane(p)||!sight(p,y,scale*shapeOf(type).height))return;
        place(type,p,y-.035f,scale,turn,hue);
        auto& source=groups[type].instances;
        auto& group=gallery[kind];
        group.instances.push_back(source.back());
        source.pop_back();
    }
    void wetBanks() {
        // The four leaders on the north landing appear in both _K1A1558
        // and _K1A1566. A lower, light-coloured braid faces the water.
        wetTree(Copper,{-1655.48f,-892.718f},1.619f,2.4f,.897f);
        wetTree(Copper,{-1657.32f,-898.72f},1.446f,.39f,.477f);
        wetTree(Copper,{-1657.643f,-907.021f},1.499f,1.232f,.79f);
        wetTree(Copper,{-1661.23f,-911.77f},1.412f,-1.469f,.427f);
        wetTree(Copper,{-1645.11f,-922.99f},1.316f,2.69f,.46f);
        wetTree(Laurel,{-1671.502f,-921.439f},1.271f,-.092f,.197f);
        wetTree(Weeping,{-1643.96f,-919.558f},1.265f,2.572f,.273f);
        wetTree(Laurel,{-1677.81f,-891.37f},1.093f,1.617f,.491f);
        wetTree(Laurel,{-1671.88f,-894.42f},1.157f,2.473f,.649f);
        wetTree(Laurel,{-1663.1f,-903.672f},1.264f,2.181f,.241f);
        wetTree(Lime,{-1662.63f,-888.72f},.733f,1.111f,.607f);
        wetTree(Lime,{-1669.579f,-888.981f},.756f,.641f,.527f);
        wetTree(Lime,{-1659.671f,-888.613f},.659f,.218f,.614f);
        wetTree(Lime,{-1656.466f,-895.433f},.695f,2.452f,.586f);
        wetTree(Lime,{-1673.13f,-890.57f},.739f,.761f,.388f);

        wetTree(Copper,{-1638.322f,-916.41f},1.247f,1.383f,.583f);
        wetTree(Copper,{-1696.761f,-903.77f},1.341f,.243f,.439f);
        wetTree(Copper,{-1782.75f,-923.f},1.344f,.835f,.42f);
        wetTree(Copper,{-1777.f,-922.5f},1.238f,-2.814f,.233f);
        wetTree(Copper,{-1727.5f,-894.25f},1.044f,.432f,.394f);

        // The farther spires show through the shoulder of the pavilion.
        wetTree(Copper,{-1784.25f,-919.f},1.196f,-.541f,.436f);
        wetTree(Copper,{-1770.f,-915.25f},1.202f,-1.772f,.712f);
        wetTree(Copper,{-1767.5f,-916.25f},1.108f,1.57f,.253f);
        wetTree(Copper,{-1724.25f,-899.75f},1.014f,2.823f,.323f);
        wetTree(Copper,{-1772.75f,-925.75f},1.103f,-1.719f,.244f);
        wetTree(Copper,{-1733.186f,-908.257f},1.362f,-2.916f,.93f);
        wetTree(Copper,{-1728.5f,-907.5f},1.197f,1.461f,.538f);
        wetTree(Copper,{-1726.23f,-909.f},1.214f,2.881f,.519f);
        wetTree(Copper,{-1720.f,-909.75f},1.143f,.39f,.331f);
        wetTree(Copper,{-1722.25f,-913.75f},1.135f,-2.98f,.749f);
        wetTree(Copper,{-1713.23f,-909.46f},1.072f,-.53f,.661f);

        // A low, dark curtain just west of the garden room. These trunks
        // stay behind the shore, arching over the reflecting pool.
        wetTree(Weeping,{-1723.f,-894.5f},1.044f,1.644f,.337f);
        wetTree(Weeping,{-1720.24f,-894.75f},1.091f,1.918f,.755f);
        wetTree(Laurel,{-1715.75f,-898.75f},1.031f,1.391f,.325f);
        wetTree(Weeping,{-1709.06f,-894.27f},.956f,1.397f,.679f);
        wetTree(Laurel,{-1708.02f,-899.01f},.901f,-1.363f,.526f);
        wetTree(Laurel,{-1710.612f,-901.619f},1.117f,.855f,.42f);
        wetTree(Curtain,{-1730.49f,-894.57f},1.074f,1.633f,.267f);

        copse({-1705.77f,-894.014f},{1,0},1.773f,.364f,1.736f);
        copse({-1717.066f,-894.121f},{1,0},3.52f,.682f,1.461f);
        copse({-1722,-894},{1,0},11.54f,1.03f,1.711f);
        copse({-1709,-894.03f},{1,0},5.246f,.84f,1.622f);
        copse({-1672,-892},{1,0},7.73f,.818f,1.647f);
        copse({-1663.4f,-889.f},{1,0},3.81f,.617f,1.264f);
        wetEdge({-1732.4f,-893.2f},{-1704.74f,-893.65f});
        wetEdge({-1678.87f,-890.11f},{-1661.f,-886.51f});
        wetEdge({-1654.65f,-888.52f},{-1656.76f,-907.12f});
        wetEdge({-1656.76f,-907.12f},{-1671.71f,-923.26f});
    }

    // The buttresses are short near the thin strip of soil above a pond.
    // Keep the submerged skirt and bark on the same axis as the foot.
    struct WetWood : Sapling {
        explicit WetWood(Form type,int quality):Sapling(type,quality) {}
        void bole(const std::array<vec3,9>& axis) {
            main=axis;
            if(lod<4) {
                if(lod==0)branch(smoothPath(main),s.trunk,.039f,13,bark,Trunk,-1,true);
                else branch(main,s.trunk,.039f,lod==1?8:lod==2?6:4,bark,Trunk,-1,true);
            }else {
                for(int j=0;j<8;++j) {
                    float r=(1.072f-.117f*j)*s.trunk;
                    stem(main[j],main[j+1],r,r-.117f*s.trunk,bark,Trunk,-1,1);
                }
            }
            if(lod>1)return;
            Seed cuts(s.seed);
            for(int j=0;j<7;++j) {
                auto d=direction(j*tau/7.f+cuts(-.132f,.137f));
                auto mid=d*(1.263f*s.trunk)+Y*.023f;
                branch(std::array<vec3,3>{main[1]+d*s.trunk*.756f,mid,
                    mid+.119f*d-.451f*Y},s.trunk*.262f,.018f,lod==0?6:3,bark*.863f);
            }
        }
    };

    // A whorl bears both ascending tips and pendulous deciduous sprays.
    // Keep each bend and its child attachments stable across resolutions.
    struct AutumnSpire : WetWood {
        explicit AutumnSpire(int quality):WetWood(Redwood,quality) {
            bark=vec3(.332f,.236f,.201f);
        }

        // At a distance the fork tips are thinner than one pixel. Keep
        // the same centreline and let each stroke taper to one vertex.
        void twig(vec3 a,vec3 b,float radius,float tip,int sides) {
            if(lod<=2) {
                stem(a,b,radius,tip,bark,Trunk,-1,sides);
                return;
            }
            vec3 d=unit(b-a),u=tangent(d),n=cross(d,u);
            uint32_t k=v(a-u*radius,n-.49f*u,bark,Trunk,{0,0},radius);
            v(a+u*radius,n+.49f*u,bark,Trunk,{0,radius},radius);
            v(b,n,bark,Trunk,{distance(a,b),0},radius);
            tri(k,k+1,k+2);
        }

        void tuft(vec3 p,vec3 axis,vec3 out,float length,float rank,float age,Seed r) {
            vec3 u=unit(cross(axis,Y),cross(out,Y)),v=cross(axis,u);
            float angle=r(-1.612f,1.61f);
            vec3 edge=u*std::cos(angle)+v*std::sin(angle);
            vec3 tip=p+axis*length;
            float shade=r(.781f,1.098f)*(1.074f-.213f*age);
            vec3 tint=mix(vec3(.746f,.693f,1.092f),vec3(.904f,.827f,1.172f),rank)*shade;
            vec3 normal=unit(.44f*axis+.09f*out+Y*2.208f);
            float width=length*r(.493f,.819f);
            float seed=r();
            int pattern=r.index(2)?14:9;
            if(lod<4)twig(p,tip,.0121f,.0038f,lod<2?2:1);
            float widthScale=lod==4?1.437f:1.f;
            spray(mix(p,tip,.241f),tip,edge*width*widthScale,-Y*.019f,normal,tint,
                  RedFir,lod==4?9:pattern,seed,lod==0?2:1,1);
            if(lod==4)return;
            int count=lod<2?5:lod==2?3:2;
            for(int j=0;j<count;++j) {
                float side=(j%2?1.f:-1.f);
                float f=j==0?.681f:j==1?.473f:j==2?.253f:j==3?.813f:.316f;
                vec3 a=mix(p,tip,f);
                float bend=j==1?r(-2.311f,-.669f):r(-1.414f,1.253f);
                vec3 q=unit(.413f*axis+side*.641f*u+Y*bend);
                vec3 across=unit(cross(q,v),u);
                float extent=length*r(.603f,.894f)*(j==1?1.39f:j==0?1.039f:.516f);
                vec3 b=a+q*extent;
                if((lod==0&&j<2)||(j==0&&rank>.824f))twig(a,b,.006f,.0016f,1);
                vec3 up=unit(normal+.286f*q+across*.183f);
                float size=extent*r(.51f,.813f)*(j==1?1.04f:1.f);
                // Pendulous terminal flushes shed as a cohort, while the inner
                // shoots turn one by one with each tree's seasonal phase.
                float identity=j==1?r(.301f,.406f):r();
                spray(a,b,across*size,-Y*.021f,up,tint,RedFir,j==0?10:j==1?9:6,identity,1,1);
            }
        }

        Mesh tree() {
            bole({{{0,-.76f,0},{0,.213f,0},{.032f,.89f,0},{.038f,3.221f,.043f},
                  {-.038f,6.187f,.058f},{-.077f,8.617f,.029f},{-.013f,11.53f,-.024f},
                  {.091f,14.41f,-.047f},{.164f,17.7f,.056f}}});
            for(auto& v:mesh.vertices) {
                float s=1.f-.49f*smoothstep(.47f,6.98f,v.p.y)-.137f*smoothstep(9.f,17.f,v.p.y);
                auto shaft=shaftAt(v.p.y);
                v.p.x=glm::mix(shaft.x,v.p.x,s);
                v.p.z=glm::mix(shaft.z,v.p.z,s);
                v.part*=s;
            }
            constexpr int limbs=111;
            for(int i=0;i<limbs;++i) {
                float t=clamp((i+rng(-.43f,.42f))/(limbs-1.f),0.f,1.f);
                vec3 p=shaftAt(mix(3.863f,17.522f,t));
                float a=i*phyllo+rng(-.618f,.545f);
                vec3 d=direction(a),w=cross(d,Y);
                float flank=.679f+.321f*smoothstep(.01f,.133f,t);
                float envelope=std::pow(1.f-t,.542f)*flank;
                float reach=2.282f*envelope*rng(.728f,1.163f)+.039f;
                float slope=rng(-.343f,.426f)+.674f*t;
                float bow=rng(.093f,.249f);
                vec3 end=p+reach*(d+Y*slope);
                vec3 elbow=mix(p,end,.493f)+reach*(w*rng(-.164f,.142f)-Y*bow);
                float radius=.0098f+.031f*envelope;
                Seed tips(rng.next());
                if(lod<2)
                    branch(std::array<vec3,3>{p,elbow,end},radius,.0061f,lod==0?6:4,bark);
                else if(lod<4) {
                    stem(p,elbow,radius,radius*.63f,bark,Trunk,-1,2);
                    stem(elbow,end,radius*.63f,.0054f,bark,Trunk,-1,lod<=2?2:1);
                }else stem(p,end,radius,.012f,bark,Trunk,-1,1);

                bool bare=i<4||(i%13==3&&t<.68f)||(t>.51f&&i%13==2);
                if(bare)continue;
                // The younger trees inland have short bottom sprays above the path.
                float spread=(.166f+.926f*envelope)*(.644f+.356f*smoothstep(.04f,.167f,t));
                int n=5+tips.index(2);
                for(int j=0;j<n;++j) {
                    float rank=clamp(1.f-.843f*(j+tips(-.31f,.31f))/(n-1.f),.116f,1.f);
                    vec3 edge=rank<.493f?mix(p,elbow,rank/.493f):mix(elbow,end,(rank-.493f)/.507f);
                    float turn=j?(j%2?-1.f:1.f)*tips(.461f,2.614f):0.f;
                    float lift=tips(-1.533f,1.737f)+1.11f*t+.319f*rank;
                    vec3 u=unit(unit(d+turn*w)+Y*lift);
                    float len=spread*tips(.799f,1.212f)*(1.f-.264f*smoothstep(.912f,.985f,t));
                    Seed fan(tips.next());
                    tuft(edge,u,d,len,rank,t,fan);
                }
            }
            return std::move(mesh);
        }
    };

    // Waterside camphors. The oldest, south-facing arms reach beyond
    // the stones, and the upward inner sprays carry the brighter new leaf.
    struct OldCamphor : WetWood {
        bool atWater;
        explicit OldCamphor(int quality,bool pool):WetWood(LakeCamphor,quality),atWater(pool) {
            bark=vec3(.236f,.214f,.191f);
        }
        void bud(vec3 p,vec3 d,float spread,float arc,Seed plume) {
            float shade=(.57f+.334f*smoothstep(1.f,12.f,p.y))*plume(.794f,1.09f);
            int n=lod==0?13:lod==1?13:lod==2?12:lod==3?9:3;
            vec3 outward=unit(vec3(d.x,.047f,d.z));
            for(int j=0;j<n;++j) {
                Seed leaf(plume.next());
                vec3 ray=direction(j*phyllo+arc+leaf(-.329f,.356f));
                float slope=leaf(-.718f,1.22f);
                vec3 aim=unit(.524f*d+ray+slope*Y);
                vec3 width=unit(cross(aim,Y)+Y*leaf(-.854f,.871f));
                float reach=spread*leaf(.609f,1.159f);
                float span=reach*(lod==0?.713f:lod==1?1.021f:lod==2?1.11f:lod==3?1.16f:1.807f);
                vec3 head=p+aim*span;
                vec3 cap=unit(.526f*outward+.479f*aim+Y*.931f);
                float lit=shade*(.955f+.224f*slope)*leaf(.876f,1.235f);
                vec3 tint=vec3(.976f,.956f,1.095f)*lit;
                if(lod==0) {
                    auto tip=p+aim*(.41f*reach);
                    stem(p,tip,.013f,.0084f,bark);
                    head+=tip-p;
                    if(!(j%3))terminal(leaf,tip,aim,cap,lit);
                }
                int tile=lod==0?leaf.index(2):lod<=3&&!(j%3)?10:8+leaf.index(2);
                float face=span*leaf(1.031f,1.39f)*(lod==3?1.168f:1.f);
                spray(p,head,width*face,Y*.113f,cap,tint,Live,tile,leaf(),lod==0?2:1,lod==0?2:1);
                if(lod==0||(lod<=3&&j%4==0)) {
                    auto side=unit(cross(aim,width));
                    spray(p,head,side*face*.819f,-Y*.072f,cap,tint*.84f,Live,9,leaf(),1,1);
                }
            }
        }
        void angleBranch(float split,vec3 tip,float thick,Seed growth,bool hangs) {
            vec3 p=shaftAt(split);
            vec3 d=unit(lift(flat(tip-p)));
            auto w=cross(d,Y);
            float climb=hangs?1.57f:.412f;
            float side=growth(-.64f,.621f);
            std::array<vec3,5> arc{{p,mix(p,tip,.216f)+Y*.49f-w*side*.41f,
                mix(p,tip,.491f)+w*side+Y*climb,mix(p,tip,.816f)+.673f*climb*Y,tip}};
            if(lod==0)branch(smoothPath(arc),thick,.03f,7,bark);
            else if(lod==1)branch(arc,thick,.038f,5,bark);
            else if(lod<=3) {
                for(int j=1;j<=4;++j)
                    stem(arc[j-1],arc[j],mix(thick,.036f,(j-1)*.25f),mix(thick,.036f,j*.25f),bark,Trunk,-1,j<3?2:1);
            }else stem(p,tip,thick,.052f,bark,Trunk,-1,1);
            for(int j=0;j<8;++j) {
                Seed sprigs(growth.next());
                if(lod==4&&j%2)continue;
                vec3 start=lod==4?tip:arc[j<2?2:j<5?3:4];
                float a=j*phyllo+sprigs(-.384f,.475f);
                float y=sprigs(-.243f,1.13f)-(hangs?.934f:0.f);
                vec3 axis=unit(d*.54f+direction(a)+Y*y);
                float length=sprigs(.729f,1.431f);
                vec3 head=start+length*axis;
                if(hangs)head.y=std::max(.792f,head.y);
                else if(!atWater)head.y=std::max(4.87f,head.y);
                Seed cluster(sprigs.next());
                if(lod<=1) {
                    vec3 elbow=mix(start,head,.64f)+w*sprigs(-.22f,.24f)+Y*.192f;
                    branch(std::array<vec3,3>{start,elbow,head},.056f,.012f,lod==0?5:3,bark);
                }else if(lod<=3)stem(start,head,.052f,.013f,bark,Trunk,-1,1);
                auto span=hangs?.896f:1.037f;
                bud(lod==4?tip:head,axis,span,a,cluster);
            }
        }
        Mesh tree() {
            bole({{{0,-.837f,0},{0,.133f,0},{.06f,.896f,.022f},
                  {.141f,2.338f,.144f},{.36f,4.156f,.08f},{.25f,6.319f,-.078f},
                  {.688f,8.113f,-.036f},{.414f,9.32f,.118f},{.637f,10.537f,.313f}}});
            struct Branch {float neck;vec3 end;float thick;};
            constexpr Branch crown[]={
                {3.29f,{3.48f,5.327f,.34f},.223f},
                {3.426f,{3.021f,5.501f,-2.011f},.172f},
                {3.277f,{2.61f,5.411f,2.374f},.149f},
                {3.682f,{3.328f,6.937f,1.917f},.148f},
                {4.141f,{3.713f,7.472f,-.997f},.153f},
                {4.327f,{1.967f,6.193f,-3.139f},.127f},
                {4.724f,{-.545f,7.614f,3.343f},.165f},
                {5.446f,{-1.714f,7.693f,-2.644f},.139f},
                {5.715f,{-2.706f,7.776f,.373f},.107f},
                {5.922f,{1.985f,8.643f,-2.819f},.146f},
                {6.529f,{3.161f,9.37f,.884f},.131f},
                {6.787f,{.091f,9.24f,2.784f},.116f},
                {7.118f,{-1.847f,9.417f,1.441f},.098f},
                {7.553f,{-1.911f,9.993f,-1.258f},.093f},
                {7.92f,{.619f,10.221f,-2.046f},.117f},
                {8.471f,{2.426f,10.669f,-.631f},.081f},
                {8.841f,{1.713f,10.927f,1.51f},.078f},
                {9.996f,{.337f,11.323f,-.465f},.057f}
            };
            for(auto& branch:crown)
                angleBranch(branch.neck,branch.end,branch.thick,Seed(rng.next()),false);
            if(!atWater) {
                angleBranch(3.261f,{4.292f,4.536f,.733f},.126f,Seed(29337),false);
                angleBranch(4.051f,{4.151f,5.477f,-1.051f},.117f,Seed(35241),false);
            }else {
                angleBranch(1.68f,{4.976f,1.386f,.478f},.217f,Seed(112237),true);
                angleBranch(2.117f,{4.156f,1.988f,-2.568f},.175f,Seed(67832),true);
                angleBranch(2.678f,{3.903f,2.332f,2.486f},.182f,Seed(62178),true);
                angleBranch(3.132f,{5.778f,3.219f,-1.734f},.164f,Seed(65412),true);
                angleBranch(4.431f,{4.972f,5.233f,2.353f},.113f,Seed(35356),false);
                angleBranch(2.217f,{5.499f,1.226f,2.155f},.131f,Seed(54132),true);
            }
            return std::move(mesh);
        }
    };

    // A willow leans from the south landing. Each hanging spray is built
    // from a real fork on the outer canopy. Shorten the switches on the
    // path side and leave the long strands over open water.
    struct PoolWillow : WetWood {
        explicit PoolWillow(int quality):WetWood(Willow,quality) {}
        void drops(vec3 p,vec3 radial,Seed r,float tone) {
            vec3 side=unit(cross(radial,Y));
            int count=lod==0?8:lod==1?7:lod==2?6:lod==3?5:2;
            for(int i=0;i<count;++i) {
                Seed sprig(r.next());
                float turn=sprig(-.729f,.833f);
                vec3 u=unit(radial+turn*side);
                vec3 width=unit(side+sprig(-.834f,.829f)*radial);
                float over=smoothstep(1.437f,3.49f,p.x);
                float least=mix(2.249f,.194f,over);
                float tip=sprig(least,least+1.389f);
                float drop=std::min(p.y-tip,sprig(1.521f,4.79f));
                if(drop<.33f)continue;
                vec3 end=p+u*sprig(.108f,.583f)-Y*drop;
                vec3 bend=radial*.247f+side*sprig(-.113f,.174f);
                float w=sprig(.283f,.533f)*(lod<2?.796f:lod==2?1.f:lod==3?1.22f:2.114f);
                if(lod<3) {
                    auto mid=mix(p,end,.513f)+bend;
                    stem(p,mid,.0057f,.0036f,bark,Trunk,-1,1);
                    stem(mid,end,.0036f,.0021f,bark,Trunk,-1,1);
                }
                vec3 tint=vec3(.978f,.949f,1.169f)*(tone*sprig(.734f,1.109f));
                spray(p,end,width*w,bend,unit(radial+.282f*Y),tint,
                      WillowLeaf,lod<2?4:5,sprig(),lod==0?5:lod<=2?3:1,1);
            }
        }
        Mesh tree() {
            bole({{{0,-.737f,0},{0,.166f,0},{.067f,.887f,.092f},{-.067f,1.824f,.148f},
                   {.283f,2.832f,.119f},{.307f,3.45f,-.105f},{.511f,4.19f,-.072f},
                   {.333f,4.78f,-.354f},{.181f,5.41f,-.226f}}});
            struct Arm {float y;vec3 end;};
            constexpr Arm arms[]={
                {1.86f,{2.147f,3.511f,1.131f}}, {2.37f,{1.714f,3.478f,-1.911f}},
                {2.439f,{2.187f,4.221f,-.291f}}, {2.74f,{.38f,4.021f,2.145f}},
                {2.955f,{-1.546f,4.18f,.978f}}, {3.164f,{-1.384f,4.185f,-1.063f}},
                {3.352f,{.223f,4.721f,-1.942f}}, {3.63f,{1.693f,4.97f,1.64f}},
                {3.806f,{1.827f,5.19f,-1.232f}}, {4.189f,{-.643f,5.178f,1.468f}},
                {4.368f,{-.826f,5.536f,-.965f}}, {4.794f,{.626f,5.689f,.239f}},
                {2.677f,{3.441f,4.299f,-1.46f}}, {3.395f,{3.582f,5.761f,-1.03f}}
            };
            for(auto& arm:arms) {
                auto p=shaftAt(arm.y);
                vec3 q=arm.end*vec3(1.414f,.861f,.557f)+.139f*Y;
                auto d=unit(q-p);
                vec3 w=unit(cross(d,Y));
                vec3 mid=mix(p,q,.576f)+Y*.57f+w*rng(-.28f,.26f);
                if(lod<=1)branch(std::array<vec3,3>{p,mid,q},.126f,.028f,5,bark);
                else {
                    stem(p,mid,.116f,.068f,bark);
                    stem(mid,q,.068f,.023f,bark);
                }
                int n=lod==4?4:8;
                for(int i=0;i<n;++i) {
                    Seed twig(rng.next());
                    vec3 start=i<2?mid:q;
                    float a=i*phyllo+.741f*arm.y+twig(-.268f,.247f);
                    vec3 radial=unit(direction(a)+d*.421f);
                    float reach=twig(.613f,.995f);
                    vec3 tip=start+radial*vec3(1.274f,.92f,.573f)*reach+Y*twig(-.331f,.412f);
                    float shade=(.48f+.073f*tip.y)*twig(.817f,1.179f);
                    if(lod<4)stem(start,tip,.021f,.0087f,bark,Trunk,-1,1);
                    auto crown=unit(radial+1.139f*Y);
                    auto horizontal=unit(cross(radial,Y));
                    for(int j=0;j<(lod==4?2:4);++j) {
                        vec3 edge=unit(radial+Y*twig(-.861f,.226f)+horizontal*(j%2?1.f:-1.f));
                        float hue=shade*twig(.669f,1.073f);
                        auto end=tip+.412f*edge;
                        spray(tip,end,horizontal*.243f,.065f*Y,crown,
                              vec3(.744f,.888f,.913f)*hue,WillowLeaf,10,twig(),2,1);
                        if(lod<4)spray(end,end+.144f*edge-.592f*Y,horizontal*.216f,
                              .033f*edge,crown,vec3(.871f,.981f,1.04f)*hue,WillowLeaf,4,twig(),1,1);
                    }
                    drops(tip,radial,Seed(twig.next()),shade);
                }
            }
            return std::move(mesh);
        }
    };

    // A belt of smaller trees between the copper spires and the low
    // bridge. Fine twigs remain visible through a thinning autumn crown.
    struct HoneyTree : WetWood {
        explicit HoneyTree(int quality):WetWood(Avenue,quality) {
            bark=vec3(.348f,.307f,.241f);
        }
        Mesh tree() {
            bole({{{0,-.778f,0},{0,.183f,0},{.047f,.749f,.064f},
                   {.141f,1.912f,.059f},{.406f,3.654f,-.171f},{.662f,4.311f,-.132f},
                   {.249f,5.566f,-.347f},{.273f,6.246f,-.419f},{.751f,7.911f,-.421f}}});
            constexpr int boughs=18;
            for(int i=0;i<boughs;++i) {
                Seed bend(rng.next());
                float t=i/(boughs-1.f);
                vec3 p=shaftAt(2.481f+5.07f*t);
                vec3 d=direction(i*phyllo+bend(-.262f,.286f)),w=cross(d,Y);
                float reach=3.139f*std::sqrt(1.f-t)*bend(.691f,1.256f);
                vec3 q=p+d*reach+Y*(3.342f-1.622f*t+bend(-.247f,.331f));
                vec3 elbow=mix(p,q,.59f)+w*bend(-.643f,.543f)-Y*.316f;
                if(lod<=1)branch(std::array<vec3,3>{p,elbow,q},.107f,.024f,5,bark);
                else {
                    stem(p,elbow,.112f,.066f,bark);
                    stem(elbow,q,.066f,.024f,bark);
                }
                int count=lod==4?4:11;
                for(int j=0;j<count;++j) {
                    Seed fin(bend.next());
                    vec3 root=j<3?elbow:q;
                    float a=j*phyllo+i*.442f;
                    vec3 side=direction(a);
                    vec3 dir=unit(.743f*d+side+Y*fin(.136f,1.473f));
                    vec3 head=root+dir*fin(.644f,1.816f);
                    auto b=unit(cross(dir,Y));
                    if(lod<4)stem(root,head,.024f,.0094f,bark,Trunk,-1,1);
                    int n=lod==0?8:lod==1?7:lod==2?6:lod==3?4:3;
                    for(int k=0;k<n;++k) {
                        Seed bud(fin.next());
                        float turn=(k%2?1.f:-1.f)*bud(.268f,1.318f);
                        vec3 out=unit(dir*.81f+turn*b+Y*bud(-.673f,.66f));
                        float size=bud(.478f,1.209f)*(lod<4?1.f:1.759f);
                        vec3 tip=head+size*out;
                        if(lod<4)stem(head,tip,.0112f,.0039f,bark,Trunk,-1,1);
                        float value=(.542f+.023f*head.y)*bud(.732f,1.106f);
                        vec3 tint=vec3(.778f,1.209f,1.165f)*value;
                        int tile=lod<2?bud.index(2):lod<=3?10:9;
                        auto width=unit(cross(out,Y)+Y*bud(-.571f,.598f));
                        spray(head,tip,width*size*.964f,
                              Y*.066f,unit(Y+dir),tint,GoldLeaf,tile,bud(),1,1);
                    }
                }
            }
            return std::move(mesh);
        }
    };

    void lotusCrowns() {
        lotusLeaves();
        constexpr float ranges[]={5.3f,14.f,31.f,119.f,1106.f};
        for(int k=0;k<CourtCount;++k) {
            auto& group=gallery[k];
            if(group.instances.empty())continue;
            Form type=reference(CourtTree(k));
            auto s=shapeOf(type);
            group.center=Y*(.5f*s.height);
            float r2=0;
            for(int lod=0;lod<5;++lod) {
                Mesh mesh=k==Copper?AutumnSpire(lod).tree():
                          k==Laurel||k==Weeping?OldCamphor(lod,k==Weeping).tree():
                          k==Curtain?PoolWillow(lod).tree():HoneyTree(lod).tree();
                for(auto& v:mesh.vertices) {
                    auto d=v.p-group.center;
                    r2=std::max(r2,dot(d,d));
                }
                group.levels.push_back({std::move(mesh),lod?ranges[lod-1]:0.f,ranges[lod],lod<4});
            }
            group.radius=std::sqrt(r2)+.84f;
            for(auto& i:group.instances) {
                auto p=i.posScale;
                world.roots.emplace_back(p.x,p.z,p.w*s.trunk,p.w*s.radius*(type==LakeCamphor?-1.f:1.f));
            }
            world.groups.push_back(std::move(group));
        }
    }
