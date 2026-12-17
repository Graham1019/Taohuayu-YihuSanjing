        // Exercise the second portal with real rasterised geometry. In this
        // block the simulation remains paused, including during a round trip.
        {
            auto project=[&](vec3 point){
                auto vp=place==Place::WestLake?wl::lens(controls.camera,aspect()):controls.camera.matrix(aspect());
                vec4 clip=vp*vec4(point,1);
                require(clip.w>0,"sample behind lens");
                auto uv=vec2(.5f)+vec2(.5f,-.5f)*vec2(clip)/clip.w;
                require(uv.x>0&&uv.y>0&&uv.x<1&&uv.y<1,"outside tea lens");
                return uv;
            };
            auto inspect=[&](std::string name,vec3 point,bool teapot){
                vec2 at=project(point);
                line(at.x,at.y);snap();snap(name);
                Pick kind=surface(at.x,at.y);auto probe=renderer.selectionSample();
                record(name+" uv="+std::to_string(at.x)+","+std::to_string(at.y)+" cpu="+
                       std::to_string(int(kind))+" hover="+std::to_string(probe.a));
                require((kind==Pick::Teapot)==teapot&&probe.a==(teapot?2:0),"tea probe "+name);
                if(!teapot){click(at.x,at.y);require(!crossing.busy(),"unexpected tea passage: "+name);}
                return at;
            };
            // The same exact lighted teapot is a separate set of triangles.
            const vec3 pot=potCenter(),east(.8f,0,-.6f),out(.6f,0,.8f),up(0,1,0);
            // Find a real unobstructed sight line through two bays, without
            // modifying either mesh. Simultaneous visibility is not a pick.
            bool paired=false;
            vec3 along=normalize(pot-p),right=normalize(cross(along,up));
            // The same stone-only image must survive re-entry from paired
            // coverage. This view points away from the actual pavilion.
            auto single=[&](){
                auto left=local({-2.55f,1.92f,-.48f}),rightSide=local({2.55f,1.92f,-.48f});
                aimed(distance(left,pot)<distance(rightSide,pot)?left:rightSide,p,39);
                line(.5,.5);snap();snap("solo-identity");
                record("solo test dual "+std::to_string(renderer.dualCoverage())+" hit "+std::to_string(int(surface(.5,.5)))+" hover "+std::to_string(renderer.selectionSample().a));
                require(!renderer.dualCoverage()&&surface(.5,.5)==Pick::Stone&&renderer.selectionSample().a==1,
                        "solo stone coverage");
                auto mask=renderer.identities();
                require(std::none_of(mask.begin(),mask.end(),[](auto v){return v.g!=0;}),"stale porcelain in solo coverage");
                return mask;
            };
            auto compareEdges=[&](){
                renderer.forceDualTest(false);
                snap();
                const auto cpu=surface(.5,.5);
                bool alreadyDual=renderer.dualCoverage();
                auto candidate=renderer.identities();
                renderer.forceDualTest(true);
                snap();
                auto reference=renderer.identities();
                size_t different=0,wrong=0,potVisible=0;
                int error=0;
                for(size_t i=0;i<reference.size();++i){
                    const auto a=candidate[i],b=reference[i];
                    different+=a!=b;
                    error=std::max(error,std::abs(int(a.r)-int(b.r)));
                    wrong+=(a.r>=128)!=(b.r>=128)||a.g!=b.g;
                    potVisible+=b.g>0;
                }
                record("same view dual="+std::to_string(alreadyDual)+" centre="+std::to_string(int(cpu))+
                    " reference="+std::to_string(int(surface(.5,.5)))+" porcelain="+std::to_string(potVisible)+
                    " coverage delta="+std::to_string(different)+" max="+std::to_string(error)+
                    " differing hits="+std::to_string(wrong));
                require(surface(.5,.5)==cpu&&error<=1&&wrong==0,"solo versus dual raster coverage");
                renderer.forceDualTest(false);
            };
            aimed(p+along*2.7f,p,39);line(.5,.5);snap("axial");compareEdges();
            auto initialMask=single();
            compareEdges();
            int sampleNumber=0;
            for(float offset:{.38f,-.38f,.76f,-.76f,.2f,-.2f,1.36f,-1.36f,2.117f,-2.117f,2.87f,-2.87f})
              for(float rise:{.46f,.96f,1.35f,1.94f})for(float reach:{.84f,1.28f,2.35f}){
                if(paired)continue;
                vec3 eye=pot+along*reach+right*offset+up*rise;
                vec3 bearing=normalize(pot-eye)+normalize(p-eye);
                aimed(eye,eye+bearing,64);
                snap(sampleNumber++%28==0?"pair"+std::to_string(sampleNumber):"");
                auto mask=renderer.identities();
                auto opaque=[&](int channel){
                    vec2 result(-1);
                    int total=0;
                    for(int j=2;j<frame.height-2;j++)for(int i=2;i<frame.width-2;i++){
                        int k=j*frame.width+i;
                        if(mask[k][channel]<254||mask[k+1][channel]<254||mask[k-1][channel]<254||
                           mask[k+frame.width][channel]<254||mask[k-frame.width][channel]<254)continue;
                        ++total;
                        if(total==9||total==25||total==54)
                            result=vec2((i+.5f)/frame.width,1.f-(j+.5f)/frame.height);
                    }
                    return result;
                };
                auto a=opaque(1),b=opaque(0);
                if(a.x<0||b.x<0)continue;
                require(renderer.dualCoverage(),"porcelain bounds rejected in-frustum triangles");
                require(surface(a.x,a.y)==Pick::Teapot&&surface(b.x,b.y)==Pick::Stone,"mixed pixel identity");
                // No hover probe in the last rendered frame. The next
                // discrete input must see that frame, even at a new pixel.
                composeFrame(.0,20);frame.pointer={};
                renderer.draw(frame,world(),wind);
                require(renderer.pendingCoverage(),"eager coverage with no pointer");
                require(surface(a.x,a.y)==Pick::Teapot&&!renderer.pendingCoverage()&&
                        surface(b.x,b.y)==Pick::Stone,"deferred identity resolve");
                record("paired offset "+std::to_string(offset)+" rise "+std::to_string(rise)+" reach "+std::to_string(reach));
                line(a.x,a.y);snap();snap("both-pot");
                require(renderer.selectionSample().g==2&&renderer.selectionSample().a==2,"paired tea hover");
                line(b.x,b.y);snap();snap("both-stone");
                require(renderer.selectionSample().g==1&&renderer.selectionSample().a==1,"paired stone hover");
                record("PASS T00 independent IDs on one image, separation "+
                       std::to_string(distance(a,b))+" UV");
                paired=true;
            }
            require(paired,"no common viewing angle found");
            require(single()==initialMask,"identity mask changed on returning to solo view");
            record("PASS T08 solo stone, paired IDs, late press and identical solo mask after switching");
            tapKey(GLFW_KEY_Y);
            inspect("handle-gap",pot+east*.087f,false);
            inspect("cup-near",teaCenter()-east*.132f-out*.045f+up*.052f,false);
            inspect("cup-far",teaCenter()-east*.054f+out*.045f+up*.052f,false);
            inspect("tea-tray",teaCenter()+east*.198f+out*.089f+up*.031f,false);
            inspect("spout-gap",pot-east*.098f-up*.023f,false);
            auto at=inspect("glaze",pot,true);
            auto attempt=crossing.serial;
            auto down=[&](){mouse(0,true,at.x,at.y);};
            auto release=[&](){mouse(0,false,at.x,at.y);};
            down();line(at.x+.053,at.y);line(at.x,at.y);release();
            down();pressCandidate.started-=.32;release();
            down();wheel(.73);release();boundary();snap();
            down();focusChanged(false);focusChanged(true);release();snap();
            down();mouse(1,true,at.x,at.y);release();mouse(1,false,at.x,at.y);snap();
            down();tapKey(GLFW_KEY_F1);release();tapKey(GLFW_KEY_F1);snap();
            down();tapKey(GLFW_KEY_5);release();
            require(!crossing.busy()&&crossing.serial==attempt,"tea gestures escaped arbitration");
            record("PASS T01 real pot, handle opening, cups, spout gap, drag, hold, wheel, focus, gust, help and stale release");
            // Declare a missing asset directory only in the test driver.
            tapKey(GLFW_KEY_Y);snap();
            auto originalRoot=assetRoot;assetRoot/="deliberately-missing-directory";
            click(at.x,at.y);
            require(crossing.busy()&&incoming.valid(),"no cold preparation");
            pumpLake(true);assetRoot=originalRoot;
            require(lakeError&&!west&&!crossing.busy()&&place==Place::Islet,"failed destination published");
            snap("tea-retry");require(surface(at.x,at.y)==Pick::Teapot,"source unusable");
            record("PASS T02 absent destination asset rejected, source operable");
            const auto saved=controls.camera;const auto islandSeason=seasons.weights;
            const auto oldVolume=audio.volume();const bool paused=controls.paused;
            click(at.x,at.y);
            auto serial=crossing.serial;
            click(at.x,at.y);tapKey(GLFW_KEY_F3);tapKey(GLFW_KEY_K);
            require(crossing.serial==serial&&crossing.object==Pick::Teapot&&requested<0&&!qualityToggle,"double click guard");
            // Keep a requested transition covered while the target has no
            // buffers. Time must stop before any destination can be exposed.
            for(int i=0;i<14;++i){advancePassage(.1);snap();}
            require(!lakeReady&&place==Place::Islet&&crossing.phase==Passage::Phase::Covered,"premature lake commit");
            auto held=crossing.time;advancePassage(.1);
            require(crossing.time==held,"unready target advanced through cover");
            while(!lakeReady&&!lakeError)pumpLake(true);
            require(lakeReady&&west&&!lakeError,"unable to retry");
            finish("teapot",true);
            require(place==Place::WestLake&&west->current=="tea"&&seasons.destination==2&&
                    controls.paused==paused&&audio.volume()==oldVolume,"first landing");
            at=inspect("tea-landing",west->tea,true);
            record("PASS T03 cold hold, preserved global pause and volume, landed with colour and depth");
            auto teaLens=controls.camera;
            // Aim at the centre of the rendered binding independent of aspect ratio.
            auto book=project(vec3(-334.782f,1.938f,-1031.932f)+
                .411f*normalize(vec3(-1,0,1))+.027f*normalize(vec3(1,0,1)));
            line(book.x,book.y);snap();snap("atlas-hover");
            require(surface(book.x,book.y)==Pick::Book&&renderer.selectionSample().a==1,"book hover");
            auto beforeBook=crossing.serial;
            click(book.x,book.y);snap("lake-chart");
            require(!crossing.busy()&&crossing.serial==beforeBook,"book routed as stone");
            record("PASS T03b physical book selected and unfolded with no passage");
            require(west->chart&&!renderer.selectionMap(),"chart did not take portal focus");
            tapKey(GLFW_KEY_U);snap();
            require(!west->chart&&equivalent(controls.camera,teaLens),"chart altered camera");
            // Compare two actual frames across the rain batch boundary.
            // Snow and all cameras stay on the same clock. A change of the
            // random stream here would move most visible snowflakes.
            {
                const auto original=west->weather;
                auto& climate=west->weather;
                climate.set(3,0,true);
                const auto pixels=size_t(frame.width)*frame.height;
                auto flakes=[&](float rain,float drift,const char* label){
                    climate.cover={0,rain,0,1-rain};
                    composeFrame(.0,20);
                    frame.pointer={};frame.seconds+=drift;
                    auto r=renderer.draw(frame,world(),wind);
                    std::vector<glm::u8vec4> raster(pixels);
                    glReadPixels(0,0,frame.width,frame.height,GL_RGBA,GL_UNSIGNED_BYTE,raster.data());
                    saveFrame(opt.stills/(std::string(label)+".ppm"),frame.width,frame.height);
                    return std::make_pair(std::move(raster),r.flakes);
                };
                auto before=flakes(.0009999f,0,"snow-alone");
                auto after=flakes(.0010001f,0,"snow-and-rain");
                auto later=flakes(.0010001f,.29f,"snow-in-motion");
                auto count=[&](const auto& b){
                    size_t n=0;
                    for(size_t i=0;i<pixels;++i){
                        auto d=glm::abs(glm::ivec3(before.first[i])-glm::ivec3(b.first[i]));
                        if(std::max({d.r,d.g,d.b})>=12)++n;
                    }
                    return n;
                };
                size_t instant=count(after),moving=count(later);
                record("Snow fade "+std::to_string(before.second)+" -> "+std::to_string(after.second)+
                       " particles, changed pixels "+std::to_string(instant)+" vs "+std::to_string(moving));
                require(before.second>10000&&after.second>before.second&&moving>pixels/5000&&
                        instant<pixels/3000+6&&instant<moving/8+8,
                        "snow jumped when enabling rain");
                climate.set(0,0,true);climate.wet=.6f;
                composeFrame(.0,20);frame.pointer={};
                auto wet=renderer.draw(frame,world(),wind);
                climate.wet=.04f;
                auto dry=renderer.draw(frame,world(),wind);
                require(wet.flakes==0&&wet.eaveDrops>0&&dry.eaveDrops==0,"wet eave retirement");
                climate=original;
                snap();
                record("PASS T07 mixed precipitation continuity and dripping after rain");
            }
            // The return pot has a finer turned profile. Project the true
            // negative spaces and the walls of the loop to catch regressions
            // in either its mesh or the mixed-resolution selection target.
            tapKey(GLFW_KEY_Y);snap();
            const vec3 handle=normalize(vec3(-1,0,1)),forward=normalize(vec3(1,0,1));
            auto localTea=[&](std::string name,float x,float y,float z,bool active){
                return inspect("return-"+name,west->tea+x*handle+y*up+z*forward,active);
            };
            localTea("handle-gap",.087f,-.005f,0,false);
            localTea("cup-near",-.138f,-.027f,-.045f,false);
            localTea("cup-far",-.216f,-.027f,.045f,false);
            localTea("spout-gap",-.098f,-.027f,0,false);
            localTea("tray",.101f,-.053f,-.092f,false);
            localTea("handle-rim",.104f,-.004f,0,true);
            localTea("spout-wall",-.092f,.014f,0,true);
            localTea("pot",0,0,0,true);
            require(crossing.serial==beforeBook&&!crossing.busy(),"unintended return");
            record("PASS T03d lake handle, spout and vessel, five inert locations in the return service");
            // The depth of the water is well beyond the island lens at
            // this elevation. Refocus and restore it through the range.
            travel("lake");snap();
            tapKey(GLFW_KEY_C);snap("aerial-focus");
            require(focusOn&&focusPlane>450.f&&focusPlane<5500.f,"aerial focus clipped to islet bounds");
            auto deepFocus=focusPlane;tapKey(GLFW_KEY_RIGHT_BRACKET);snap();
            require(focusPlane>deepFocus*1.13f,"long focus adjustment");
            deepFocus=focusPlane;
            tapKey(GLFW_KEY_X);tapKey(GLFW_KEY_F3);resizeGrove();
            require(savePhoto&&requested==24&&place==Place::WestLake,"photo routed to stress");
            savePhoto=false; // Simulate successful readback at the end of this frame.
            resizeGrove();snap();
            tapKey(GLFW_KEY_1);resizeGrove();snap();
            require(focusOn&&focusPlane==deepFocus&&frame.focus==deepFocus,"range lost long lens");
            travel("tea");snap();
            require(!focusOn&&equivalent(controls.camera,teaLens),"tea after aerial focus");
            record("PASS T03c distant water focus, manual lens and stress return");
            // Direct press and release through a menu must use UI input only.
            tapKey(GLFW_KEY_Z);snap("tea-panel");auto panelSerial=crossing.serial;
            auto panelTap=[&](float a,float b){
                vec2 p=vec2(a,b)/lakeUI::canvas(frame.width,frame.height);
                line(p.x,p.y);snap();require(!renderer.selectionMap(),"menu hover fell through");
                click(p.x,p.y);
            };
            panelTap(323,114);panelTap(231,427);panelTap(326,468);
            require(west->site==1&&west->weather.sky==1&&west->weather.hour==2&&
                    crossing.serial==panelSerial&&!crossing.busy(),"panel actions");
            tapKey(GLFW_KEY_Z);snap("rain-target");
            west->weather.step(.1,seasons.weights);west->weather.step(.1,seasons.weights);
            tapKey(GLFW_KEY_O);west->cruise.pilot(controls,.08f);west->animate(.08f);
            snap("boat-pause");auto boatLens=controls.camera;
            auto boatDistance=west->cruise.distance;auto cover=west->weather.cover;
            tapKey(GLFW_KEY_U);snap();
            require(west->chart,"aboard chart did not open");
            tapKey(GLFW_KEY_F3);tapKey(GLFW_KEY_F4);tapKey(GLFW_KEY_3);
            require(!west->guided&&west->cruise.aboard,"pending range modified parked boat");
            resizeGrove();snap("from-boat-stress");
            require(place==Place::Stress&&!frame.west&&rangeOrigin==Place::WestLake,"range ownership");
            tapKey(GLFW_KEY_H);
            tapKey(GLFW_KEY_1);resizeGrove();snap("back-aboard");
            require(!west->chart&&display.clean&&equivalent(frame.camera,boatLens),
                    "range left the map camera with no markers or controls");
            require(place==Place::WestLake&&west->cruise.aboard&&west->cruise.distance==boatDistance&&
                    equivalent(controls.camera,boatLens)&&west->weather.cover==cover&&west->weather.sky==1&&
                    west->weather.hour==2&&controls.paused==paused,"F3 did not restore boat and weather");
            tapKey(GLFW_KEY_Z);snap();panelTap(338,819);finish("menu-return");
            require(place==Place::Islet&&equivalent(controls.camera,saved)&&seasons.weights==islandSeason&&bloomPending,
                    "island state after menu return");
            at=project(pot);click(at.x,at.y);finish("revisit");
            require(equivalent(controls.camera,boatLens)&&west->weather.cover==cover&&west->cruise.aboard,"revisit lost position");
            record("PASS T04 menu priority, two weather axes, F3 / 1 and portal return preserved boat and wet sky");
            lakeAction(lakeUI::Teapot);snap();
            require(equivalent(controls.camera,teaLens),"tea bookmark drift");
            unsigned vaos=0,blocks=0;
            for(int j=0;j<4;j++){
                auto spot=project(west->tea);click(spot.x,spot.y);finish("tea-back");
                require(place==Place::Islet&&equivalent(controls.camera,saved),"saved tea lens");
                at=project(pot);click(at.x,at.y);finish("tea-forward");
                require(place==Place::WestLake&&equivalent(controls.camera,teaLens),"repeat tea lens");
                if(j==0){vaos=renderer.meshArrays();blocks=renderer.residentBlocks();}
                require(renderer.meshArrays()==vaos&&renderer.residentBlocks()==blocks,"repeated trips grew GL inventory");
            }
            record("PASS T05 four more round trips, mesh arrays "+std::to_string(vaos)+", forest blocks "+std::to_string(blocks));
            at=project(west->tea);click(at.x,at.y);finish("tea-back-final");
            // From the actual seated mode, turn back toward the tray and
            // enter without Y. The pose and the seating mode must both survive.
            tapKey(GLFW_KEY_I);tapKey(GLFW_KEY_F);
            require(controls.mode==Controls::Mode::Rest,"rest mode not reached");
            controls.camera.look(controls.camera.eye,pot,41);
            auto seated=controls.camera;
            at=inspect("seated-tea",pot,true);
            click(at.x,at.y);finish("seated-in");at=project(west->tea);
            click(at.x,at.y);finish("seated-out");
            require(controls.mode==Controls::Mode::Rest&&equivalent(controls.camera,seated),"seated look lost");
            record("PASS T06 pavilion seating and exact turned-back lens restored");
            choose(1);snap();
        }
