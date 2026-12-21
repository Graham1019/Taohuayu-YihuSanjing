    // Only replace stock along the red-fish terraces, the lower avenue
    // gardens and the temple paths. The rest of the seasonal plantings
    // retain their original distance bands. Keep seed, roots and slope.
    void westernCourt(){
        const vec2 east=unit(vec2(.992f,-.126f));
        // The stock scatter originally hid the white stele completely
        // behind one trunk. The central camphor outside the temple is a
        // separate specimen and remains fixed. Only transfer this western
        // secondary stem if the adjacent bed is still available.
        for(auto& inst:groups[Elder].instances){
            vec2 p=flat(vec3(inst.posScale));
            if(std::abs(p.x+87.50195f)>.02f||std::abs(p.y-1460.661f)>.02f)continue;
            const vec2 q=p-1.88f*east;
            float y=ground(q);
            if(y<.46f||std::abs(y-ground(p))>.112f||pathDistance(q)<1.2f||accessLane(q)||
               occupied(q,.527f)||!room(q,1.84f)||!sight(q,y,shapeOf(Elder).height*inst.posScale.w))continue;
            for(auto& wall:world.walls) {
                if(wall.a!=p||wall.b!=p)continue;
                float change=y-.035f-inst.posScale.y;
                wall.a=wall.b=q;
                wall.bottom+=change;
                wall.top+=change;
                inst.posScale=vec4(q.x,y-.035f,q.y,inst.posScale.w);
                auto& old=trees[key(cell(p.x),cell(p.y))];
                old.erase(std::remove(old.begin(),old.end(),p),old.end());
                trees[key(cell(q.x),cell(q.y))].push_back(q);
                break;
            }
        }
    }
    void pavilionMargin(){
        // New side pavilion at the Jingci gate. Clip low plants to the
        // actual square and the three north steps, preserving mature trees.
        // Subtracting after seeding avoids rerolling any other bed.
        const vec2 east=unit(vec2(.992f,-.126f)),south=perp(east);
        const vec2 corner=vec2(-70.55f,1484.96f)-17.f*east-18.42f*south;
        for(Form herb:{Hedge,BankShrub,Sward,Tussock,Litter,MossRock}){
            auto& list=groups[herb].instances;
            list.erase(std::remove_if(list.begin(),list.end(),[&](const Instance& a){
                vec2 p=flat(vec3(a.posScale))-corner;
                if(dot(p,p)>54.f)return false;
                float x=std::abs(dot(p,east)),z=dot(p,south);
                float radius=a.posScale.w*((herb==Hedge||herb==BankShrub)?.981f:.31f);
                float block=length(max(vec2(x,std::abs(z))-vec2(3.03f),vec2(0.f)));
                float stair=length(max(vec2(x,std::abs(z+3.593f))-vec2(1.56f,.583f),vec2(0.f)));
                return std::min(block,stair)<radius+.061f;
            }),list.end());
        }
    }
    void understory(){
        std::array<Group,2> stock;
        auto focus=[](vec2 p){
            auto near=[&](float x,float z,float rx,float rz){
                vec2 d=(p-vec2(x,z))/vec2(rx,rz);
                return dot(d,d)<1.f;
            };
            return near(-810.f,2462.f,31.f,41.f)||near(-1270.f,-616.f,32.f,18.f)||near(-875.f,1363.f,57.f,54.f)
                ||near(-1329.f,-862.f,10.f,19.f)
                ||near(558.f,358.f,59.f,56.f)
                ||near(810.f,355.f,36.f,37.f)||near(-76.f,1472.f,42.f,55.f)
                ||near(-2589.f,-546.f,34.f,31.f)||near(-1103.f,-106.f,42.f,133.f);
        };
        for(Form herb:{Hedge,BankShrub}){
            auto& all=groups[herb].instances;
            all.erase(std::remove_if(all.begin(),all.end(),[&](Instance a){
                vec2 p(a.posScale.x,a.posScale.z);
                if(!focus(p))return false;
                a.info.z=-6.f;
                stock[salt(p,535169u)%2].instances.push_back(a);
                return true;
            }),all.end());
        }
        constexpr const char* names[]={"hedge-wide","hedge-round"};
        constexpr float distance[]={0,5.12f,12.8f,32.f,72.f,157.f};
        for(unsigned j=0;j<stock.size();++j){
            auto& g=stock[j];
            if(g.instances.empty())continue;
            g.center=Y*.372f;g.lensReach=238.f;
            for(int lod=0;lod<5;++lod){
                auto mesh=loadStudioMesh(world,std::string("botany/")+names[j]+"-"+std::to_string(lod));
                for(auto& v:mesh.vertices)
                    g.radius=std::max(g.radius,length(v.p-g.center)+.223f);
                g.levels.push_back({std::move(mesh),distance[lod],distance[lod+1],lod<4});
            }
            world.groups.push_back(std::move(g));
        }
    }
