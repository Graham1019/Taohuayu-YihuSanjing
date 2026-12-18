    // New stock is rooted below the 267 mm soil cap. All five levels share
    // the porcelain foot pivot and the same attachment points for the buds.
    struct RoseSite {
        vec2 p; float y,size,angle; int vessel;
    };
    std::vector<RoseSite> roseBeds;
    std::array<Group,4> climbingRoses;
    void repot(int index,vec2 p,float y,float size,float angle,float tint){
        // Two deep jade bowls still occupy positions 1 and 3. Their arching
        // branches face outwards, leaving the walking surface unobstructed.
        constexpr int vessel[]={0,1,2,1,3,2,0,3, 0, 2,0, 3,2,0,3,0, 2,0,3,2};
        constexpr int stock[]= {1,1,2,0,2,3,2,3, 2, 3,2, 2,3,2,2,3, 2,3,3,2};
        roseBeds.push_back({p,y,size,angle,vessel[index]});
        place(Rosebush,p,y,size,angle,tint,-5.f);
        auto& tmp=groups[Rosebush].instances;
        climbingRoses[stock[index]].instances.push_back(tmp.back());
        tmp.pop_back();
    }
    void roseLibrary(){
        constexpr const char* keys[]={"garland","carmin","tea","ivory"};
        constexpr float cuts[]={0,5.67f,11.8f,23.f,47.f,132.f};
        for(size_t j=0;j<climbingRoses.size();++j){
            auto& g=climbingRoses[j];
            if(g.instances.empty())continue;
            g.center=Y*.57f;g.lensReach=209.f;
            for(int lod=0;lod<5;++lod){
                auto mesh=loadStudioMesh(world,std::string("botany/")+keys[j]+"-"+std::to_string(lod));
                for(auto& v:mesh.vertices)
                    g.radius=std::max(g.radius,length(v.p-g.center)+.168f);
                g.levels.push_back({std::move(mesh),cuts[lod],cuts[lod+1],lod<4});
            }
            world.groups.push_back(std::move(g));
        }
    }
