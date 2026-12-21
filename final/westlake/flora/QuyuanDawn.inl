// Replant the two shrubs embedded in the buttress and a handful of sedges.
// Preserve the original order, phenology, bank height offsets and root
// field. The bridge, the existing collision cylinder and path stay put.
void easeRootCollar(Model& model,vec2 root){
    for(auto& group:model.groups){
        if(group.levels.empty()||group.levels.front().mesh.vertices.empty())continue;
        float kind=group.levels.front().mesh.vertices.front().kind;
        if(kind!=32.f&&kind!=47.f)continue;
        for(auto& i:group.instances){
            auto& a=i.posScale;
            vec2 p{a.x,a.z};
            float r=distance(p,root);
            if(r>1.f)continue;
            vec2 to=p;
            float ratio=1.f;
            if(kind==32.f&&i.info.w==39.f){
                bool first=distance(p-root,vec2(-.103f,-.6324f))<.011f;
                if(!first&&distance(p-root,vec2(.3966f,-.7909f))>.011f)continue;
                to=root+(first?vec2(-.293f,-1.633f):vec2(.196f,-2.153f));
                ratio=first?.872f:.936f;
                for(auto& point:model.roots)if(distance(vec2(point),p)<.002f){
                    point=vec4(to,point.z*ratio,point.w*ratio);
                }
            }else if(kind==47.f&&i.info.w==40.f&&r<.62f){
                vec2 offset=p-root;
                to=root+(offset.y>.0f?vec2(.564f,.362f):
                         offset.y<-.32f?vec2(.573f,-.673f):vec2(.637f,-.108f));
                ratio=.744f;
            }else continue;
            a=vec4(to.x,ground(to)+(a.y-ground(p))*ratio,to.y,a.w*ratio);
        }
    }
}

// Tuck existing sedges and tufts into gaps between the exposed stone ledges.
// Coordinates are ground-plane offsets from the last trunk. Preserve the
// planted rotations, tint, phase, soil embedment and instance order.
void easeLeeStones(Model& model,vec2 root){
    struct Move {vec2 from,to;float ratio;};
    constexpr Move moves[]{
        {{-0.50391f,-0.79327f},{-1.30f,-1.73f},0.66f},
        {{-0.90259f,-1.81042f},{-1.04f,-2.05f},0.60f},
        {{-0.19922f,-0.59009f},{-1.45f,-1.91f},0.87f},
        {{-0.60547f,-1.04578f},{-2.05f,-3.14f},0.78f},
        {{0.10559f,-0.52429f},{-0.64f,-0.59f},0.52f},
        {{-0.20630f,-1.11725f},{-2.32f,-3.32f},0.88f},
        {{-0.08008f,-0.79559f},{-2.07f,-2.88f},0.77f},
        {{0.23474f,-0.38489f},{1.67f,1.51f},0.97f},
        {{-0.18396f,-0.48846f},{1.46f,1.66f},0.81f},
        {{0.73584f,0.16760f},{0.77f,0.55f},0.76f},
        {{0.60669f,0.02820f},{0.59f,0.79f},0.81f},
        {{0.64148f,0.70227f},{0.79f,0.80f},0.93f},
        {{0.39185f,0.43219f},{0.66f,1.02f},0.67f},
        {{0.75391f,0.51489f},{1.09f,1.04f},0.74f},
        {{1.11572f,0.50476f},{1.80f,1.86f},0.71f},
        {{0.59485f,0.32892f},{1.12f,1.46f},0.75f},
        {{1.57678f,1.15717f},{1.97f,1.99f},0.73f},
        {{1.44617f,1.18036f},{1.40f,1.24f},0.81f},
    };
    for(auto& group:model.groups){
        if(group.levels.empty())continue;
        const auto& mesh=group.levels.front().mesh;
        if(mesh.vertices.empty()||mesh.vertices.front().kind!=47.f)continue;
        for(auto& i:group.instances){
            auto& a=i.posScale;
            vec2 d=vec2(a.x,a.z)-root;
            if(i.info.w!=40.f||dot(d,d)>4.21f)continue;
            for(const auto& m:moves){
                if(distance(d,m.from)>.003f)continue;
                vec2 q=root+m.to;
                float y=ground(q)+(a.y-ground(vec2(a.x,a.z)))*m.ratio;
                a=vec4(q.x,y,q.y,a.w*m.ratio);
                break;
            }
        }
    }
}

// Transplant an existing tree, without changing the measured spacing of
// this avenue or generating any new root field or collision cylinder.
Group landingCrown(Model& model,vec2 root,const char* name,const char* label){
    constexpr float cuts[]{7.5f,15.8f,39.f,119.f,1106.f};
    Group tree;
    tree.projected=true;
    tree.lodBlend=.106f;
    for(auto& group:model.groups){
        auto& trees=group.instances;
        auto it=std::find_if(trees.begin(),trees.end(),[&](const Instance& t){
            return t.info.w==38.f && distance(vec2(t.posScale.x,t.posScale.z),root)<.02f;
        });
        if(it==trees.end())continue;
        tree.center=group.center;
        tree.instances.push_back(*it);
        trees.erase(it);
    }
    if(tree.instances.size()!=1)throw std::runtime_error("Missing or duplicate dawn redwood root");
    float bound=0;
    for(int lod=0;lod<5;lod++){
        auto m=loadStudioMesh(model,std::string("botany/qy-")+name+"-"+std::to_string(lod));
        for(const auto& v:m.vertices){
            auto offset=v.p-tree.center;
            bound=std::max(bound,dot(offset,offset));
        }
        tree.levels.push_back({std::move(m),lod?cuts[lod-1]:0.f,cuts[lod],lod<4,{},0,label});
    }
    tree.radius=std::sqrt(bound)+.84f;
    return tree;
}

// Moving a tree to a separate draw group must not reshuffle all the
// unrelated leaves on the avenue. Keep the planted tree's original key.
void liftBough(Model& model,Group& from,size_t index,Group& tree){
    if(from.instances[index].info.w==34.f||from.instances[index].info.w==35.f){
        if(from.driftKeys.empty()){
            unsigned j=unsigned(&from-model.groups.data());
            std::vector<unsigned> ids;
            for(unsigned i=0;i<from.instances.size();++i)ids.push_back(from.driftKey(j,i));
            from.driftKeys=std::move(ids);
        }
        tree.driftKeys.push_back(from.driftKeys.at(index));
        from.driftKeys.erase(from.driftKeys.begin()+index);
    }
    tree.instances.push_back(from.instances[index]);
    from.instances.erase(from.instances.begin()+index);
}

// These two established broadleaves overhang the redwood from behind.
// A visitor can be beside the upper canopy and still over 13 m from its
// roots. Use its optical centre to determine projected resolution.
Group insideBough(Model& model,vec2 root,float family,const char* name,const char* label){
    for(auto& group:model.groups){
        auto it=std::find_if(group.instances.begin(),group.instances.end(),[&](const Instance& t){
            return t.info.w==family && distance(vec2(t.posScale.x,t.posScale.z),root)<.02f;
        });
        if(it==group.instances.end())continue;
        Group tree;
        liftBough(model,group,size_t(it-group.instances.begin()),tree);
        tree.center=group.center;
        tree.radius=group.radius;
        tree.projected=true;
        tree.lodBlend=.164f;
        // Same two authored volumes as the 'edits' in landing/skirts.py.
        // Convert Blender east/north/up to engine east/up/south, unscaled.
        tree.overhang=family==33.f ? vec4(3.32f,9.52f,-4.02f,1.567f)
                                   : vec4(2.36f,9.54f,1.29f,1.290f);
        constexpr float cuts[]{10.8f,17.4f,32.f,119.f,1106.f};
        if(group.levels.size()!=5)throw std::runtime_error("Invalid grove inventory");
        for(unsigned lod=0;lod<5;++lod){
            // Keep the projecting shoots registered for four rings.
            // qy-honey-3 belongs to the two shoreline trees in Waning.
            static constexpr const char* suffix[]{"","-1","-2","-tip-3"};
            bool revised=lod<std::size(suffix);
            Mesh shape=revised?loadStudioMesh(model,std::string("botany/qy-")+name+suffix[lod])
                              :group.levels[lod].mesh;
            if(revised)for(const auto& v:shape.vertices)
                tree.radius=std::max(tree.radius,length(v.p-tree.center)+.84f);
            tree.levels.push_back({std::move(shape),lod?cuts[lod-1]:0.f,cuts[lod],
                                   group.levels[lod].casts,{},0,label});
        }
        return tree;
    }
    throw std::runtime_error("Missing northern broadleaf");
}

// The two golden crowns directly in front of the pavilion keep the
// established five projection ranges. Change only their third reduction.
void splitWaningCrown(Model& model){
    constexpr vec2 west{-1669.579f,-888.981f},east{-1659.671f,-888.613f};
    auto chosen=[&](const Instance& x){
        vec2 p{x.posScale.x,x.posScale.z};
        return x.info.w==34.f&&(distance(p,west)<.02f||distance(p,east)<.02f);
    };
    for(auto& grove:model.groups){
        auto& planted=grove.instances;
        if(!std::any_of(planted.begin(),planted.end(),chosen))continue;
        if(grove.levels.size()!=5||std::count_if(planted.begin(),planted.end(),chosen)!=2)
            throw std::runtime_error("Unexpected Quyuan golden crown inventory");
        // Their cuts are independent in motion. Each unit owns one pair
        // of complementary masks, just like the redwoods beside them.
        auto first=grove;
        first.instances.clear();
        first.driftKeys.clear();
        auto& bank=first.levels[3];
        bank.mesh=loadStudioMesh(model,"botany/qy-honey-3");
        first.lodBlend=.112f;
        for(const auto& v:bank.mesh.vertices)
            if(length(v.p-first.center)>first.radius)
                throw std::runtime_error("Quyuan golden crown exceeds original envelope");
        auto second=first;
        for(size_t i=0;i<planted.size();){
            if(chosen(planted[i]))liftBough(model,grove,i,first.instances.empty()?first:second);
            else ++i;
        }
        for(auto& b:first.levels)b.label="qy.waning-a";
        for(auto& b:second.levels)b.label="qy.waning-b";
        model.groups.push_back(std::move(first));
        model.groups.push_back(std::move(second));
        return;
    }
    throw std::runtime_error("Missing Quyuan golden crowns");
}

// A tree can appear in front of a bright gap, or shade it from outside
// the frame. Keep the original planting, including its wind phase.
// The inlet and quay broadleaves have replacements for all five levels.
void splitWalkCrown(Model& model,vec2 position,float family,const char* label,
                    float width,const float (&cuts)[5],const char* replacement=nullptr){
    for(auto& grove:model.groups){
        auto& unit=grove.instances;
        auto it=std::find_if(unit.begin(),unit.end(),[&](const Instance& x){
            return x.info.w==family&&distance(vec2(x.posScale.x,x.posScale.z),position)<.01f;
        });
        if(it==unit.end())continue;
        if(grove.levels.size()!=std::size(cuts))throw std::runtime_error("Unexpected path crown inventory");
        Group tree;
        tree.center=grove.center;
        tree.radius=grove.radius;
        tree.lensReach=grove.lensReach;
        tree.projected=true;
        tree.shelter=grove.shelter;
        tree.lodBlend=width;
        liftBough(model,grove,size_t(it-unit.begin()),tree);
        if(replacement){
            float bound=0;
            for(unsigned i=0;i<std::size(cuts);++i){
                auto mesh=loadStudioMesh(model,std::string(replacement)+std::to_string(i));
                for(const auto& v:mesh.vertices)bound=std::max(bound,length(v.p-tree.center));
                tree.levels.push_back({std::move(mesh),0,0,grove.levels[i].casts});
            }
            tree.radius=bound+.84f;
        }else tree.levels=grove.levels;
        for(unsigned i=0;i<tree.levels.size();++i){
            auto& b=tree.levels[i];
            b.near=i?cuts[i-1]:0.f;
            b.far=cuts[i];
            b.label=label;
        }
        model.groups.push_back(std::move(tree));
        return;
    }
    throw std::runtime_error("Missing Quyuan path crown");
}

void inletCrowns(Model& model){
    constexpr float outline[]{42.f,69.f,103.f,210.f,6480.f};
    splitWalkCrown(model,{-1641.21118f,-846.68842f},33.f,"qy.inlet",.117f,outline,"botany/qy-inlet-");

    // The two camphors on the near shore share the five authored
    // reductions but cross them at different projected distances.
    constexpr vec2 split{-1632.52893f,-833.07947f},fan{-1634.37854f,-827.72900f};
    constexpr float quay[]{8.f,21.f,46.f,126.f,6480.f};
    splitWalkCrown(model,split,33.f,nullptr,0.f,quay,"botany/qy-quay-");
    auto& pair=model.groups.back();
    for(auto& grove:model.groups){
        if(&grove==&pair)continue;
        auto& trees=grove.instances;
        auto it=std::find_if(trees.begin(),trees.end(),[&](const Instance& x){
            return x.info.w==33.f&&distance(vec2(x.posScale.x,x.posScale.z),fan)<.012f;
        });
        if(it==trees.end())continue;
        if(distance(grove.center,pair.center)>.001f)throw std::runtime_error("Mismatched quay tree");
        liftBough(model,grove,size_t(it-trees.begin()),pair);
        break;
    }
    if(pair.instances.size()!=2)throw std::runtime_error("Missing quay tree");
    constexpr std::array<float,4> ranges{quay[0],quay[1],quay[2],quay[3]};
    model.crownRanges.push_back({model.groups.size()-1,0,ranges,.100f,"qy.quay-split"});
    model.crownRanges.push_back({model.groups.size()-1,1,ranges,.100f,"qy.quay-fan"});

    // Keep the original instances in their groves. Only the silhouettes
    // bracketing the inlet, their overlaps and their direct casters have
    // their own projection limits. Resolve after all transplants.
    using Ranges=std::array<float,4>;
    constexpr Ranges green{5.9f,24.f,121.f,210.f},copper{5.9f,24.f,149.f,242.f};
    constexpr Ranges bay{7.f,15.f,31.f,121.f},avenue{7.2f,22.f,89.f,226.f};
    struct Plant {vec2 root;float family;const char* name;Ranges cuts;float overlap;};
    constexpr Plant planting[]{
        // Silhouettes, close overlapped branches and their shadow casters.
        {{-1739.09753f,-824.20752f},33.f,"qy.inlet-back",green,.122f},
        {{-1721.08496f,-845.03339f},38.f,"qy.inlet-copper",copper,.122f},
        {{-1662.00232f,-828.86249f},33.f,"qy.inlet-fork",green,.122f},
        {{-1802.08459f,-849.74011f},33.f,"qy.inlet-shadow",green,.122f},
        {{-1626.53430f,-811.44519f},33.f,"qy.inlet-close",green,.122f},
        {{-1756.01318f,-839.30524f},33.f,"qy.inlet-east",green,.122f},
        {{-1744.95923f,-819.61737f},33.f,"qy.inlet-east-back",green,.122f},
        {{-1643.65979f,-787.98450f},38.f,"qy.inlet-west",copper,.110f},
        {{-1626.06921f,-797.96503f},38.f,"qy.inlet-lean",copper,.110f},
        {{-1623.31238f,-807.70654f},33.f,"qy.inlet-bank",green,.110f},
        {{-1620.97925f,-802.92419f},33.f,"qy.inlet-arch",green,.110f},
        {{-1612.28015f,-798.16009f},38.f,"qy.inlet-spire",copper,.110f},
        {{-1591.23242f,-790.53821f},38.f,"qy.inlet-crest",copper,.110f},
        {{-1596.95203f,-792.26837f},34.f,"qy.inlet-gold",green,.110f},
        {{-1782.75562f,-892.41412f},33.f,"qy.inlet-curtain",green,.114f},
        {{-1630.74890f,-914.94171f},33.f,"qy.inlet-gap",green,.114f},
        {{-1639.57617f,-919.21051f},33.f,"qy.inlet-tip",green,.114f},
        {{-1651.27332f,-840.10095f},33.f,"qy.inlet-veil",green,.114f},
        {{-1641.27844f,-819.01367f},33.f,"qy.inlet-rise",green,.114f},
        {{-1639.58521f,-822.91907f},33.f,"qy.inlet-outcrop",green,.114f},
        // The lower tip of the avenue and the rows beside the pavilion.
        {{-1671.88000f,-894.41998f},33.f,"qy.inlet-nearside",bay,.102f},
        {{-1677.81006f,-891.37000f},33.f,"qy.inlet-farther",bay,.102f},
        {{-1643.95996f,-919.55798f},33.f,"qy.inlet-porch",bay,.102f},
        {{-1638.32202f,-916.40997f},38.f,"qy.inlet-north",bay,.102f},
        {{-1624.45850f,-913.71851f},38.f,"qy.inlet-distant",avenue,.102f},
        {{-1709.06006f,-894.27002f},33.f,"qy.inlet-cover",bay,.102f},
        {{-1671.50195f,-921.43903f},33.f,"qy.inlet-shade",bay,.102f},
        {{-1720.00000f,-909.75000f},38.f,"qy.inlet-sun",bay,.102f},
        // Secondary gaps, the sunny shore and the trees reflected below them.
        {{-1785.30969f,-806.56616f},38.f,"qy.inlet-canal-shadow",copper,.105f},
        {{-1613.11414f,-908.04303f},38.f,"qy.inlet-alcove",avenue,.105f},
        {{-1598.17712f,-938.50525f},34.f,"qy.inlet-water-side",green,.105f},
        {{-1656.46899f,-855.69489f},33.f,"qy.inlet-arch-gap",green,.105f},
        {{-1646.47644f,-824.22528f},33.f,"qy.inlet-leaf-gap",green,.105f},
        {{-1635.98022f,-955.19464f},33.f,"qy.inlet-recess",green,.105f},
        {{-1633.25891f,-923.86023f},33.f,"qy.inlet-rear-cut",green,.105f},
        {{-1605.37585f,-927.53223f},33.f,"qy.inlet-far-cut",green,.105f},
        {{-1789.20544f,-888.13532f},33.f,"qy.inlet-gallery-shadow",green,.105f},
        {{-1793.40955f,-883.37994f},34.f,"qy.inlet-gallery-dapple",green,.105f},
        {{-1635.01660f,-965.56018f},33.f,"qy.inlet-bend",green,.105f},
        {{-1677.99927f,-979.27429f},38.f,"qy.inlet-bend-back",copper,.105f},
        {{-1681.16016f,-946.33905f},33.f,"qy.inlet-bend-inner",green,.105f},
        {{-1667.89319f,-948.57971f},34.f,"qy.land-gold",green,.115f},
    };
    // The legacy groups are shared with other shores. Match the recorded
    // pivot, not the index, which can move as neighbouring trees are lifted.
    // Resolve once, in planting order so both projections see the same ties.
    constexpr float tolerance=.012f;
    vec2 lo=planting[0].root,hi=lo;
    for(const auto& p:planting){
        lo=glm::min(lo,p.root-tolerance);
        hi=glm::max(hi,p.root+tolerance);
    }
    std::array<CrownRange,std::size(planting)> rangesByTree{};
    for(size_t j=0;j<model.groups.size();++j){
        const auto& g=model.groups[j];
        if(g.levels.size()!=5||g.projected||g.shelter)continue;
        for(unsigned k=0;k<g.instances.size();++k){
            const auto& tree=g.instances[k];
            vec2 root{tree.posScale.x,tree.posScale.z};
            if(any(lessThan(root,lo))||any(greaterThan(root,hi)))continue;
            for(size_t n=0;n<rangesByTree.size();++n){
                const auto& p=planting[n];
                if(tree.info.w!=p.family||distance(root,p.root)>=tolerance)continue;
                if(rangesByTree[n].label)throw std::runtime_error("Ambiguous inlet planting");
                rangesByTree[n]={j,k,p.cuts,p.overlap,p.name};
            }
        }
    }
    for(size_t n=0;n<rangesByTree.size();++n){
        const auto& rule=rangesByTree[n];
        if(!rule.label)throw std::runtime_error(std::string("Missing planted crown ")+planting[n].name);
        for(const auto& prev:model.crownRanges)
            if(rule.group==prev.group&&rule.instance==prev.instance)
                throw std::runtime_error("Repeated canopy range");
        model.crownRanges.push_back(rule);
    }

    // The clipped hedge at the east end is still more than 20 pixels
    // tall when the shared 156 m cut removes it in the pullback. Keep
    // its four original meshes and phase. Fade the last spray to zero
    // before the outside metre cap. No change to the rest of the grove.
    Group hedge;
    constexpr vec2 foot{-1574.97546f,-895.27399f};
    for(auto& g:model.groups){
        if(g.levels.size()!=4||g.projected||g.shelter)continue;
        auto it=std::find_if(g.instances.begin(),g.instances.end(),[&](const Instance& t){
            return t.info.w==39.f&&distance(vec2(t.posScale.x,t.posScale.z),foot)<.012f;
        });
        if(it==g.instances.end())continue;
        liftBough(model,g,size_t(it-g.instances.begin()),hedge);
        hedge.radius=g.radius;
        hedge.center=g.center;
        hedge.levels=g.levels;
    }
    if(hedge.instances.size()!=1)throw std::runtime_error("Missing or duplicate inlet hedge");
    hedge.projected=true;
    hedge.lodBlend=.117f;
    for(auto& b:hedge.levels)b.label="qy.east-hedge";
    hedge.levels.back().far=214.f;
    hedge.levels.push_back({{},214.f,482.f,false,{},0,"qy.east-hedge"});
    model.groups.push_back(std::move(hedge));
}

// Five shrubs read as large fans when looking through the landing roots.
// Keep their surveyed footprints, yaw, scale, tint and wind phase. Align
// the wind at every node by sharing the understory's woody bend mode.
void landingPrivet(Model& model,vec2 root){
    struct Stool {vec2 offset;const char* name;const char* label;};
    constexpr Stool stools[]{
        {{-.293f,-1.633f},"privet","qy.privet"},
        {{.196f,-2.153f},"privet-low","qy.privet-low"},
        {{-.4023f,-2.945f},"privet-side","qy.privet-side"},
        {{1.1096f,4.689f},"privet-pier","qy.privet-pier"},
        {{-1.349f,-3.6892f},"privet-bank","qy.privet-bank"}
    };
    constexpr float cuts[]{2.83f,7.63f,24.f,67.f,238.f};
    for(auto& stock:stools){
        Group shrub;
        for(auto& g:model.groups){
            auto it=std::find_if(g.instances.begin(),g.instances.end(),[&](const Instance& i){
                return i.info.w==39.f&&distance(vec2(i.posScale.x,i.posScale.z),root+stock.offset)<.015f;
            });
            if(it!=g.instances.end())liftBough(model,g,size_t(it-g.instances.begin()),shrub);
        }
        if(shrub.instances.size()!=1)throw std::runtime_error("Missing or duplicate landing privet");
        shrub.instances.front().info.z=-6.f;
        shrub.center={0,.38f,0};
        shrub.projected=true;
        shrub.lodBlend=.13f;
        float r=0;
        for(unsigned j=0;j<std::size(cuts);++j){
            auto mesh=loadStudioMesh(model,std::string("botany/qy-")+stock.name+"-"+std::to_string(j));
            for(auto& v:mesh.vertices)r=std::max(r,length(v.p-shrub.center));
            shrub.levels.push_back({std::move(mesh),j?cuts[j-1]:0.f,cuts[j],j<4,{},0,stock.label});
        }
        shrub.radius=r+.136f;
        model.groups.push_back(std::move(shrub));
    }
}


// Low lobes fitted against the planted L0 collar and the walk surface at
// 1 cm intervals. World::clear adds the visitor's own .195 m radius. Keep
// the existing tall cylinder, the flat path, and the bridge rail untouched.
void fitLandingRoots(Model& model,vec2 root){
    auto fit=[&](vec2 centre,float top,std::initializer_list<vec3> lobes){
        for(auto lobe:lobes){
            vec2 p=centre+vec2(lobe);
            model.walls.push_back({p,p,lobe.z,-.16f,top});
        }
    };
    fit(root,1.12f,{
        {.249f,-.473f,.425f},{-.433f,-.306f,.425f},{.415f,.309f,.425f},
        {-.688f,-.076f,.145f},{.092f,.445f,.345f},{-.063f,-.640f,.145f},
        {.475f,-.216f,.235f},{-.185f,.437f,.145f}});
    fit({-1657.32f,-898.72f},1.12f,{
        {.519f,.140f,.065f},{-.327f,.411f,.065f},{.131f,.489f,.065f},
        {.413f,-.249f,.065f},{.134f,-.441f,.065f},{-.351f,-.232f,.065f},
        {.189f,-.375f,.065f},{-.015f,-.419f,.065f}});
    fit({-1657.643f,-907.021f},1.02f,{
        {.121f,-.406f,.425f},{-.259f,-.546f,.145f},{.252f,.290f,.345f},
        {.492f,-.311f,.145f}});
    fit({-1661.23f,-911.77f},0.87f,{
        {-.271f,-.512f,.065f},{.388f,.400f,.065f},{-.058f,-.509f,.065f},
        {.468f,.075f,.065f}});
    // West stand. Include the wood projecting above 90 mm, leaving
    // the paving outside the three-sided tree bed open to pedestrians.
    fit({-1696.761f,-903.77f},1.38f,{
        {-.248f,-.581f,.065f},{-.448f,.418f,.065f},{-.601f,-.080f,.065f},
        {.102f,.545f,.065f},{.422f,.139f,.065f},{.320f,-.296f,.065f},
        {-.356f,-.160f,.065f},{-.042f,.385f,.065f},{-.380f,.062f,.065f}});
    fit({-1733.186f,-908.257f},.96f,{
        {-.234f,-.191f,.425f},{-.441f,.426f,.065f},{-.032f,-.180f,.425f},
        {.323f,-.401f,.065f},{.159f,.482f,.065f},{-.193f,.338f,.065f},
        {.382f,.065f,.065f}});
    fit({-1728.5f,-907.5f},1.35f,{
        {-.174f,-.029f,.345f},{-.422f,.158f,.065f},{.409f,.171f,.065f},
        {-.374f,.211f,.065f},{.321f,-.272f,.065f},{.045f,.402f,.065f},
        {-.077f,-.335f,.065f}});
    fit({-1726.23f,-909.f},1.36f,{
        {.408f,.359f,.065f},{-.123f,.519f,.065f},{-.105f,-.323f,.235f},
        {.087f,-.464f,.065f},{-.417f,.099f,.065f},{.398f,-.098f,.065f}});
}

// Register the buried sedges and overlapping ledges in the
// adjacent root gaps. These small stones have no walking proxies. Preserve scale,
// turn, colour, wind phase, group order and the original soil embedment.
void fitRidgeStone(Model& model){
    struct BedMove {float kind;vec2 from,to;};
    const BedMove shifts[]{
        {15,{-.82739f,-.66486f},{-.814f,-.799f}},
        {47,{-.50842f,-1.57312f},{.169f,-1.409f}},
        {15,{-.42199f,-.04114f},{-.637f,.993f}},
        {47,{-.34619f,.42487f},{.113f,.826f}},
        {47,{-.53442f,.33649f},{-.166f,1.291f}},
    };
    vec2 centre{-1733.186f,-908.257f};
    for(auto& g:model.groups){
        if(g.levels.empty()||g.levels.front().mesh.vertices.empty())continue;
        float kind=g.levels.front().mesh.vertices.front().kind;
        if(kind!=15.f&&kind!=47.f)continue;
        for(auto& instance:g.instances){
            auto& a=instance.posScale;
            vec2 p{a.x,a.z};
            if(instance.info.w!=40.f||distance(p,centre)>1.69f)continue;
            for(auto shift:shifts){
                if(kind!=shift.kind||distance(p-centre,shift.from)>.003f)continue;
                vec2 q=centre+shift.to;
                a=vec4(q.x,ground(q)+(a.y-ground(p)),q.y,a.w);
                break;
            }
        }
    }
}

void northLanding(Model& model){
    constexpr vec2 root{-1655.48f,-892.718f};
    easeRootCollar(model,root);
    easeLeeStones(model,{-1661.23f,-911.77f});
    auto tree=landingCrown(model,root,"dawn","qy.dawn");
    auto narrow=landingCrown(model,{-1657.32f,-898.72f},"reed","qy.reed");
    auto broad=landingCrown(model,{-1657.643f,-907.021f},"flare","qy.flare");
    auto lee=landingCrown(model,{-1661.23f,-911.77f},"lee","qy.lee");
    // The low bough is close to a visitor while the centre of the crown is
    // still high above them. Its meshes are in the original bind frame, so
    // the instance rotation, growth, season mask and wind phase stay shared.
    Group ends;ends.projected=true;
    ends.instances=tree.instances;
    ends.center={-.1492f,2.7509f,-1.8924f};
    ends.contactRadius=.847f;
    constexpr float range[]{2.8f,5.4f,14.f,1106.f};
    float limit=0;
    for(int lod=0;lod<4;++lod){
        auto m=loadStudioMesh(model,"botany/qy-dawn-tips-"+std::to_string(lod));
        for(auto&v:m.vertices)limit=std::max(limit,length(v.p-ends.center));
        ends.levels.push_back({std::move(m),lod?range[lod-1]:0.f,range[lod],lod<3,{},0,"qy.frond"});
    }
    ends.radius=limit+.39f;
    model.groups.push_back(std::move(tree));
    model.groups.push_back(std::move(ends));
    model.groups.push_back(std::move(narrow));
    model.groups.push_back(std::move(broad));
    model.groups.push_back(std::move(lee));
    // The fitted patch is in surveyed world metres, not in the scale or
    // azimuth of its parent. Distant levels retain the same shoreline.
    auto placeBed=[&](vec2 origin,const char* name,const char* label){
        Group bed;
        bed.projected=true;
        bed.center={-.13f,.668f,-.07f};
        bed.instances.push_back({{origin.x,0,origin.y,1},{0,0,0,1},{.326f,.734f,0,59}});
        constexpr float reach[]{5.6f,14.f,38.f};
        float envelope=0;
        for(int lod=0;lod<3;++lod){
            auto m=loadStudioMesh(model,std::string("botany/qy-")+name+"-"+std::to_string(lod));
            for(auto& v:m.vertices)envelope=std::max(envelope,length(v.p-bed.center));
            bed.levels.push_back({std::move(m),lod?reach[lod-1]:0.f,reach[lod],lod==0,{},0,label});
        }
        bed.radius=envelope+.122f;
        model.groups.push_back(std::move(bed));
    };
    placeBed(root,"bed","qy.bed");
    placeBed({-1657.32f,-898.72f},"reed-soil","qy.reed-soil");
    placeBed({-1657.643f,-907.021f},"flare-soil","qy.flare-soil");
    placeBed({-1661.23f,-911.77f},"lip","qy.lee-bed");
    model.groups.push_back(insideBough(model,{-1663.1f,-903.672f},33.f,"laurel","qy.laurel"));
    model.groups.push_back(insideBough(model,{-1656.466f,-895.433f},34.f,"honey","qy.honey"));
    splitWaningCrown(model);
    constexpr float path[]{32.f,60.f,119.f,310.f,6480.f};
    splitWalkCrown(model,{-1661.6857f,-892.13025f},35.f,"qy.walk-crown",.138f,path);
    landingPrivet(model,root);
    fitLandingRoots(model,root);

    // Retain the pitch and orientation of all four photographed silhouettes.
    // The flares are registered to the ground in world metres. The rest of
    // the tree is authored in the local coordinates of the old planting.
    constexpr vec2 arch{-1696.761f,-903.77f},ridge{-1733.186f,-908.257f};
    constexpr vec2 hollow{-1728.5f,-907.5f},brink{-1726.23f,-909.f};
    model.groups.push_back(landingCrown(model,arch,"arch","qy.arch"));
    model.groups.push_back(landingCrown(model,ridge,"ridge","qy.ridge"));
    model.groups.push_back(landingCrown(model,hollow,"hollow","qy.hollow"));
    model.groups.push_back(landingCrown(model,brink,"brink","qy.brink"));
    placeBed(arch,"arch-soil","qy.arch-soil");
    placeBed(ridge,"ridge-soil","qy.ridge-soil");
    placeBed(hollow,"hollow-soil","qy.hollow-soil");
    placeBed(brink,"brink-soil","qy.brink-soil");
    fitRidgeStone(model);

    // These four established neighbours cross the same field of view
    // as the skyline above the hall. Keep the two broadleaf prototypes.
    // The other two share a stem with hollow and arch respectively.
    constexpr float foreground[]{5.95f,14.6f,39.f,119.f,1106.f};
    model.groups.push_back(landingCrown(model,{-1713.38403f,-900.39148f},"hollow","qy.inner-spire"));
    splitWalkCrown(model,{-1720.24f,-894.75f},33.f,"qy.inner-shelter",.092f,foreground);
    model.groups.push_back(landingCrown(model,{-1774.62024f,-910.5863f},"arch","qy.outer-spire"));
    splitWalkCrown(model,{-1715.75f,-898.75f},33.f,"qy.inner-laurel",.092f,foreground);
    // A shorter stem directly in front of the split top. Keep its
    // original height and orientation in the understorey.
    model.groups.push_back(landingCrown(model,{-1728.14661f,-904.93268f},"hollow","qy.inner-low"));
    // The forked skyline above the hall and its lower, shaded neighbour
    // retain the two surveyed Grove stems and separate wind phases.
    model.groups.push_back(landingCrown(model,{-1724.25f,-899.75f},"fork","qy.inner-crook"));
    model.groups.push_back(landingCrown(model,{-1727.5f,-894.25f},"bent","qy.inner-bent"));
    // The arch frames a single willow. Keep its original root, yaw and
    // season/wind instance data, and exchange all five levels together.
    constexpr float fan[]{10.82f,23.6f,54.35f,136.f,1106.f};
    splitWalkCrown(model,{-1644.16174f,-855.81018f},36.f,"qy.inlet-willow",.119f,fan,"botany/qy-drape-");
    inletCrowns(model);
}
