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
    enum CourtTree {Copper,Laurel,Curtain,Lime,Weeping,Windward,Forked,CourtCount};
    std::array<Group,CourtCount> gallery;
    static Form reference(CourtTree kind) {
        return kind==Copper||kind==Windward||kind==Forked?Redwood:kind==Laurel||kind==Weeping?LakeCamphor:kind==Curtain?Willow:Avenue;
    }
    // The three old cypresses in the rear stand keep the negative
    // ambient occlusion radius registered by Garden::sow.
    static bool oldCypress(vec2 p) {
        return distance(p,vec2(-1882.804f,-923.452f))<.071f||
               distance(p,vec2(-1774.62f,-910.586f))<.071f||
               distance(p,vec2(-1795.509f,-907.468f))<.071f;
    }
    // These trees already have surveyed ground heights, lime wash and
    // collision cylinders. Retain the trunk diameter through a species
    // change. Keep both low maples on the same autumn schedule as the
    // adjacent golden trees. Their fine forks show through the last leaves.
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
                i.info.z=-3.f;
                i.info.x=.368f;
            }
        }
        // The older willow on the north abutment sheds its long switches
        // at the same time as the curtain across the pond.
        for(auto& i:groups[Willow].instances) {
            vec2 p{i.posScale.x,i.posScale.z};
            if(i.info.z==0.f&&distance(p,vec2(-1675.601f,-892.797f))<.095f)i.info.z=-3.f;
        }
        auto& planted=groups[Cypress].instances;
        planted.erase(std::remove_if(planted.begin(),planted.end(),[&](Instance i) {
            vec2 p{i.posScale.x,i.posScale.z};
            bool bend=p.x> -1648&&p.x< -1641&&p.y> -859&&p.y< -852;
            bool spit=p.x> -1650&&p.x< -1626&&p.y> -861&&p.y< -834;
            bool west=p.x> -1744&&p.x< -1707&&p.y> -907&&p.y< -886;
            bool east=p.x> -1676&&p.x< -1654&&p.y> -903&&p.y< -886;
            bool grove=p.x> -1745&&p.x< -1711&&p.y> -932&&p.y<= -907;
            // K1A1558. Three remaining pointed cypresses on the west bank
            // use the same five copper meshes as their neighbours. Both
            // cultivars have the same registered height and trunk radius.
            bool outer=oldCypress(p);
            if(!spit&&!west&&!east&&!grove&&!outer)return false;
            CourtTree kind=bend?Curtain:outer||grove||(!spit&&i.posScale.w<.873f)?Copper:Laurel;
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
        wetTree(Forked,{-1777.f,-922.5f},1.238f,-2.814f,.233f);
        wetTree(Copper,{-1727.5f,-894.25f},1.044f,.432f,.394f);

        // The farther spires show through the shoulder of the pavilion.
        wetTree(Copper,{-1784.25f,-919.f},1.196f,-.541f,.436f);
        wetTree(Copper,{-1770.f,-915.25f},1.202f,-1.772f,.712f);
        wetTree(Copper,{-1767.5f,-916.25f},1.108f,1.57f,.253f);
        // Three old slender trees of the rear stand carry a secondary
        // leader. Their basal girth, root, turn and seasonal phase remain.
        wetTree(Forked,{-1724.25f,-899.75f},1.014f,2.823f,.323f);
        wetTree(Copper,{-1772.75f,-925.75f},1.103f,-1.719f,.244f);
        wetTree(Copper,{-1733.186f,-908.257f},1.362f,-2.916f,.93f);
        wetTree(Copper,{-1728.5f,-907.5f},1.197f,1.461f,.538f);
        wetTree(Copper,{-1726.23f,-909.f},1.214f,2.881f,.519f);
        wetTree(Forked,{-1720.f,-909.75f},1.143f,.39f,.331f);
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

#include "GardenEdge.inl"
    void lotusCrowns() {
        lotusLeaves();
        // Keep every trunk at its registered centre with unchanged collision
        // radius and local rotation. The paler and leaning spires break up
        // the symmetry of the row on the northern landing.
        auto& row=gallery[Copper].instances;
        row.erase(std::remove_if(row.begin(),row.end(),[&](const Instance& inst){
            if(inst.info.x>.493f)return false;
            gallery[Windward].instances.push_back(inst);
            return true;
        }),row.end());
        constexpr const char* keys[]={"spire","laurel","salix","honey","shelter","bronze","twin-spire"};
        static_assert(sizeof(keys)/sizeof(*keys)==CourtCount);
        constexpr float ranges[]={5.3f,14.f,31.f,119.f,1106.f};
        for(int k=0;k<CourtCount;++k) {
            auto& group=gallery[k];
            if(group.instances.empty())continue;
            Form type=reference(CourtTree(k));
            auto s=shapeOf(type);
            group.center=Y*(.5f*s.height);
            float r2=0;
            for(int lod=0;lod<5;++lod) {
                Mesh mesh=loadStudioMesh(world,std::string("botany/")+keys[k]+"-"+std::to_string(lod));
                for(auto& v:mesh.vertices) {
                    auto d=v.p-group.center;
                    r2=std::max(r2,dot(d,d));
                }
                group.levels.push_back({std::move(mesh),lod?ranges[lod-1]:0.f,ranges[lod],lod<4});
            }
            group.radius=std::sqrt(r2)+.84f;
            for(auto& i:group.instances) {
                // Preserve a positive whitewash band. -3 selects the local
                // autumn phenology, without changing wind or drift species.
                if(i.info.z==0.f)i.info.z=-3.f;
                auto p=i.posScale;
                bool evergreen=type==LakeCamphor||oldCypress({p.x,p.z});
                world.roots.emplace_back(p.x,p.z,p.w*s.trunk,p.w*s.radius*(evergreen?-1.f:1.f));
            }
            world.groups.push_back(std::move(group));
        }
        edgeLibrary();
    }
