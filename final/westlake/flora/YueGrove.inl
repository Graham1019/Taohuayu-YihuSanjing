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
        specimen(DamCamphor,19.148f,-5.136f,1.407f,.832f,.137f);
        specimen(LakeCamphor,24.162f,-4.859f,1.117f,2.392f,.364f);
        specimen(Willow,30.581f,-4.134f,1.312f,2.965f,.369f);
        specimen(Camphor,34.293f,-7.731f,.789f,2.492f,.206f);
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
        specimen(DamCamphor,30.422f,-23.58f,1.318f,3.143f,.32f);
        // Leave the arched opening and its boat route free.
        specimen(ShoreAlder,57.464f,-9.413f,.899f,-1.93f,.274f);
        specimen(DamCamphor,60.311f,-6.353f,1.649f,3.791f,.132f);
        specimen(LakeCamphor,64.391f,-1.479f,1.551f,2.701f,.244f);
        specimen(DamCamphor,65.421f,-9.22f,1.428f,2.953f,.151f);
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
        vec2 dir=unit(west-.463f*axis);
        float y=ground(p)-.039f;
        if(y<.17f||pathDistance(p)<1.11f||!room(p,1.64f)||occupied(p,.538f))return;
        Group tree;
        quat q=angleAxis(-yaw(dir),Y);
        tree.instances.push_back({{p.x,y,p.y,1},{q.x,q.y,q.z,q.w},{.137f,.412f,0,Live}});
        world.roots.emplace_back(p.x,p.y,.241f,-3.71f);
        world.walls.push_back({p,p+1.168f*dir,.244f,y-.24f,y+.913f});
        const std::array<vec3,9> bole{{{0,-.314f,0},{.282f,.281f,0},{1.096f,.431f,-.29f},
            {2.727f,.264f,-.218f},{4.312f,.314f,.163f},{6.215f,.379f,.313f},
            {7.973f,.666f,.419f},{9.136f,1.23f,.476f},{9.83f,1.878f,.129f}}};
        struct Fork{int start;vec3 end;};
        constexpr Fork limbs[]={{2,{3.663f,5.439f,.293f}},{3,{5.28f,4.783f,-2.741f}},
            {3,{4.272f,3.861f,1.643f}},{4,{7.384f,5.872f,-.28f}},
            {5,{6.712f,4.989f,1.791f}},{6,{9.837f,4.11f,-1.558f}},
            {6,{8.59f,4.136f,.822f}},{7,{11.213f,3.524f,-.814f}}};
        vec3 bark(.241f,.212f,.172f);
        tree.center={5.218f,2.173f,0};
        tree.radius=8.43f;
        constexpr float ranges[]={37,123,492};
        for(int lod=0;lod<3;++lod){
            Pen m;
            m.branch(Pen::smoothPath(bole),.249f,.029f,lod?6:10,bark,Trunk,-1,true);
            int arm=0;
            for(auto limb:limbs){
                Seed sprout(50383+arm++*717);
                auto a=bole[limb.start],d=limb.end;
                std::array<vec3,5> b{{a,mix(a,d,.218f)+vec3(.213f,-.129f,.096f),
                    mix(a,d,.468f)+vec3(-.095f,.137f,-.159f),
                    mix(a,d,.748f)+vec3(.149f,-.02f,-.126f),d}};
                m.branch(Pen::smoothPath(b),.113f,.012f,lod==2?4:7,bark);
                for(int j=0;j<17;++j){
                    auto root=mix(b[1+j%3],b[2+j%3],sprout());
                    auto line=direction(j*phyllo+arm*1.782f);
                    auto tip=root+line*sprout(.536f,1.931f)+sprout(.288f,1.634f)*Y;
                    auto bit=mix(root,tip,.475f)+vec3(.043f,.215f,-.08f);
                    if(lod<2)m.branch(std::array<vec3,3>{root,bit,tip},.037f,.009f,lod?3:5,bark);
                    else m.stem(root,tip,.038f,.009f,bark);
                    Seed leaves(sprout.next());
                    for(int k=0;k<(lod==2?5:12);++k){
                        vec3 base=mix(bit,tip,leaves(.15f,1.f));
                        vec3 ray=unit(direction(k*phyllo+j)+.611f*line+leaves(-.61f,.731f)*Y);
                        float span=lod==2?1.284f:.89f;
                        vec3 normal=unit(ray+Y);
                        vec3 tint=vec3(.843f,.858f,.946f)*leaves(.441f,.832f);
                        m.spray(base,base+ray*span,cross(Y,ray)*span,.047f*Y,normal,tint,
                                Live,k%3?8:9,leaves(),lod==0?2:1,lod==0?2:1);
                    }
                }
            }
            tree.levels.push_back({std::move(m.mesh),lod?ranges[lod-1]:0.f,ranges[lod],true});
        }
        world.groups.push_back(std::move(tree));
    }
