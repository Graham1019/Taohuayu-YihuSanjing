    // A second row on the landward side of the Su causeway, and the
    // lower garden in front of the villa's side windows. Work in the
    // same basis as the house, without touching the woodland seed.
    void yueGrove(){
        const vec2 o(-1346.018f,-906.991f),axis=unit(vec2(.22f,.9755f)),west=perp(axis);
        auto bank=[&](float x,float z){return o+x*axis+z*west;};
        // Keep this mooring tree at its original root but give it the
        // drooping crown of the local willow. The cylinder follows suit.
        auto& elders=groups[Elder].instances;
        for(auto it=elders.begin();it!=elders.end();++it){
            vec2 p(it->posScale.x,it->posScale.z);
            if(distance(p,bank(-9.85f,16.64f))>.58f)continue;
            auto q=angleAxis(-2.641f,Y);
            it->rotation={q.x,q.y,q.z,q.w};
            it->posScale.w=1.16f;
            it->info.x=.565f;
            it->info.w=WillowLeaf;
            for(auto& w:world.walls)if(w.a==p&&w.b==p){
                w.radius=1.05f*shapeOf(Willow).trunk*it->posScale.w;
                w.top=it->posScale.y+shapeOf(Willow).height*it->posScale.w*.72f;
            }
            groups[Willow].instances.push_back(*it);
            elders.erase(it);
            break;
        }
        auto specimen=[&](Form form,float x,float z,float scale,float angle,float hue){
            vec2 p=bank(x,z);
            float y=ground(p);
            if(y<.483f||pathDistance(p)<.73f||!room(p,2.32f)||occupied(p,.732f)
                ||!sight(p,y,scale*shapeOf(form).height*1.095f))return;
            place(form,p,y-.042f,scale,angle,hue);
        };
        specimen(Camphor,13.241f,1.084f,.691f,2.22f,.236f);
        specimen(LowMaple,18.97f,.576f,.724f,1.54f,.245f);
        specimen(Maple,22.51f,-.843f,.827f,2.124f,.313f);
        specimen(DamCamphor,19.148f,-5.136f,1.075f,1.786f,.739f);
        specimen(LakeCamphor,24.162f,-4.859f,.677f,2.095f,.751f);
        specimen(Willow,30.581f,-4.134f,1.312f,2.965f,.369f);
        specimen(Willow,34.293f,-7.731f,1.542f,1.255f,.786f);
        specimen(LakePlane,-72.543f,-19.219f,1.993f,.312f,.374f);
        specimen(LakePlane,-58.364f,-22.819f,1.862f,1.768f,.456f);
        specimen(LakePlane,-48.138f,-19.443f,1.747f,-1.161f,.378f);
        specimen(LakePlane,-39.513f,-20.241f,1.582f,.604f,.394f);
        specimen(LakePlane,-26.412f,-21.387f,1.524f,1.493f,.221f);
        specimen(LakePlane,-17.124f,-24.579f,1.318f,2.743f,.211f);
        specimen(LakeCamphor,-9.719f,-19.144f,1.544f,2.629f,.196f);
        specimen(LakeCamphor,-5.785f,-26.028f,1.566f,.327f,.236f);
        specimen(DamCamphor,3.312f,-23.976f,1.346f,2.921f,.237f);
        specimen(LakePlane,9.442f,-20.982f,1.376f,1.886f,.236f);
        specimen(LakePlane,20.748f,-21.85f,1.362f,2.876f,.389f);
        specimen(Willow,24.836f,-21.837f,1.537f,1.343f,.614f);
        specimen(LakePlane,30.422f,-23.58f,1.093f,2.463f,.48f);
        // Leave the arched opening and its boat route free.
        specimen(ShoreAlder,57.464f,-9.413f,.899f,-1.93f,.274f);
        // Single limewashed upright behind the outstretched bole.
        for(auto& inst:groups[ShoreAlder].instances)
            if(distance(vec2(inst.posScale.x,inst.posScale.z),bank(57.464f,-9.413f))<.12f)
                inst.info.z=3.078f;
        specimen(DamCamphor,60.311f,-6.353f,1.343f,1.475f,.674f);
        specimen(LakeCamphor,64.391f,-1.479f,1.403f,1.224f,.363f);
        specimen(DamCamphor,65.421f,-9.22f,1.268f,1.253f,.247f);
        copse(bank(17.542f,-.75f),axis,6.38f,1.48f,1.302f);
        copse(bank(26.323f,-3.67f),axis,6.491f,1.106f,2.086f);
        copse(bank(31.451f,-5.527f),axis,3.573f,1.435f,1.724f);
        copse(bank(60.39f,-5.677f),axis,3.292f,1.469f,1.745f);
        copse(bank(64.827f,.717f),axis,4.901f,1.872f,2.182f);
        copse(bank(-15.849f,13.406f),axis,4.121f,1.469f,2.003f);
    }

    // A prostrate trunk growing out over the south bank. The bole bends
    // towards the water, outside the line through the bridge opening.
    // Its crown is appended last so existing drift emitters keep their IDs.
    void yueBough(){
        vec2 axis=unit(vec2(.22f,.9755f)),west=perp(axis);
        vec2 p=vec2(-1346.018f,-906.991f)+58.621f*axis-7.461f*west;
        vec2 dir=unit(west-.562f*axis);
        float y=ground(p)-.039f;
        if(y<.17f||pathDistance(p)<1.11f||!room(p,1.64f)||occupied(p,.538f))return;
        Group tree;
        quat q=angleAxis(-yaw(dir),Y);
        tree.instances.push_back({{p.x,y,p.y,1},{q.x,q.y,q.z,q.w},{.364f,.412f,-9.f,Live}});
        world.roots.emplace_back(p.x,p.y,.241f,-3.71f);
        world.walls.push_back({p,p+1.168f*dir,.244f,y-.24f,y+.913f});
        // The long side of Arms follows the original yaw. The shader
        // distinguishes this low bole from a compacted shoreline root.
        // Vegetation spheres are translated and scaled, not yawed.
        // Keep the centre on the vertical axis to cover every heading.
        tree.center=Y*2.735f;
        tree.radius=0;
        constexpr float ranges[]={10.73f,31.6f,78.f,171.f,474.f};
        tree.lensReach=611.f;
        for(int lod=0;lod<5;++lod){
            auto mesh=loadStudioMesh(world,"botany/prostrate-"+std::to_string(lod));
            for(const auto& v:mesh.vertices)tree.radius=std::max(tree.radius,length(v.p-tree.center)+.92f);
            tree.levels.push_back({std::move(mesh),lod?ranges[lod-1]:0.f,ranges[lod],true});
        }
        world.groups.push_back(std::move(tree));
    }
