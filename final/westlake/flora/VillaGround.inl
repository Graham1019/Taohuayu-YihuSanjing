    // A rejected causeway tree also skips a run of random draws for its
    // verge. Complete those original rows before admitting the residence.
    // Test the new decks, walls and roofs exactly as Garden does at entry.
    void villaGround(size_t firstTrunk){
        const auto deck=world.decks.size(),roof=world.roofs.size(),wall=world.walls.size();
        villaArchitecture(world);
        decltype(buildings) prior;
        prior.swap(buildings);
        vec2 lo(1.e6f),hi(-1.e6f);
        auto add=[&](vec2 p,vec2 u,vec2 half,float pad){
            vec2 range=abs(u)*half.x+abs(perp(u))*half.y+pad+.12f;
            lo=min(lo,p-range);
            hi=max(hi,p+range);
            block(p,u,half,pad);
        };
        for(size_t i=deck;i<world.decks.size();++i){
            auto& d=world.decks[i];
            add(d.center,d.u,d.halfSize,2.55f);
        }
        for(size_t i=roof;i<world.roofs.size();++i){
            auto& r=world.roofs[i];
            add(r.center,r.u,r.halfSize,2.55f);
        }
        for(size_t i=wall;i<world.walls.size();++i){
            auto& w=world.walls[i];
            float len=distance(w.b,w.a);
            add(.5f*(w.b+w.a),unit(w.b-w.a),{.5f*len+w.radius,w.radius},.85f);
        }
        auto inside=[&](vec2 p,float pad=-1.f){
            return p.x>lo.x&&p.x<hi.x&&p.y>lo.y&&p.y<hi.y&&occupied(p,pad);
        };
        for(int i=0;i<FormCount;++i){
            auto& row=groups[i].instances;
            float pad=woody(Form(i))? -1.f:.17f;
            row.erase(std::remove_if(row.begin(),row.end(),[&](const Instance& plant){
                return inside({plant.posScale.x,plant.posScale.z},pad);
            }),row.end());
        }
        // Only trunks placed by this garden can be removed. Both indices
        // are captured before any of the new building's walls are added.
        auto& walls=world.walls;
        auto first=walls.begin()+firstTrunk,last=walls.begin()+wall;
        walls.erase(std::remove_if(first,last,[&](const WallSegment& w){
            return w.a==w.b&&inside(w.a);
        }),last);
        for(auto& pair:buildings){
            auto found=trees.find(pair.first);
            if(found!=trees.end()){
                auto& row=found->second;
                row.erase(std::remove_if(row.begin(),row.end(),[&](vec2 p){return inside(p);}),row.end());
            }
            auto& old=prior[pair.first];
            old.insert(old.end(),pair.second.begin(),pair.second.end());
        }
        prior.swap(buildings);
    }
