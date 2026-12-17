// Compiled only for PortalCheck. Uses the real scene, resolve, picking,
// controls and presentation barrier. Bounded steps make the checks independent
// of GPU speed. Never use this executable for a movie or frame-time figures.
    void portalChecks(){
        if(!opt.hidden||opt.stills.empty()||place!=Place::Islet)
            throw std::runtime_error("PortalCheck requires --hidden --stills OUTPUT");
        fs::create_directories(opt.stills);
        std::ofstream report(opt.stills/"checks.txt");
        auto record=[&](const std::string& msg){
            std::cout<<msg<<std::endl;report<<msg<<std::endl;
        };
        auto require=[&](bool yes,const std::string& label){
            if(!yes)throw std::runtime_error("PortalCheck: "+label);
        };
        const int w=controls.width,h=controls.height;
        auto x=[&](double u){return u*controls.width;};
        auto y=[&](double v){return v*controls.height;};
        auto tapKey=[&](int k){key(k,GLFW_PRESS);key(k,GLFW_RELEASE);};
        auto line=[&](double u,double v){motion(x(u),y(v));};
        auto mouse=[&](int b,bool down,double u,double v){button(b,down?GLFW_PRESS:GLFW_RELEASE,x(u),y(v));};
        auto click=[&](double u,double v){mouse(0,true,u,v);mouse(0,false,u,v);};
        auto surface=[&](double u,double v){return renderer.pick(pixel(x(u),y(v)));};
        auto centre=[&](){return vec3(world().layout.stone.posScale)+vec3(0,1.55f,0);};
        auto equivalent=[](const CameraPose& a,const CameraPose& b){
            return a.eye==b.eye&&a.yaw==b.yaw&&a.pitch==b.pitch&&a.fov==b.fov;
        };
        auto snap=[&](const std::string& name="",double dt=.1){
            composeFrame(dt,20);
            auto r=renderer.draw(frame,world(),wind);
            resolveOrigin();
            display.selection=renderer.selectionMap();
            overlay.draw(frame,r,wind,world(),display);
            require((r.reflectW>0&&r.reflectH>0&&r.waterFaces>0&&r.reflected.draws>0)==(place==Place::Islet||place==Place::WestLake),
                    "unexpected mirror or lake");
            if(name=="tea-panel"||name=="lake-chart"){
                // Read inside the opaque title band, away from borders and
                // controls. A missing font can leave the coloured cards intact.
                auto canvas=lakeUI::canvas(frame.width,frame.height);
                bool chart=name=="lake-chart";
                vec4 area=chart?vec4(51,34,286,74):vec4(96,38,360,78);
                float k=frame.width/canvas.x;
                int ww=int((area.z-area.x)*k),hh=int((area.w-area.y)*k);
                std::vector<unsigned char> rgba(ww*hh*4u);
                glReadPixels(int(area.x*k),frame.height-int(area.w*k),ww,hh,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
                int bright=0,dark=0;
                for(size_t j=0;j<rgba.size();j+=4){
                    bright+=rgba[j]>134&&rgba[j+1]>134&&rgba[j+2]>116;
                    dark+=rgba[j]<80&&rgba[j+1]<107&&rgba[j+2]<118;
                }
                record(name+" title glyphs="+std::to_string(bright)+" dark="+std::to_string(dark));
                require(bright>ww*hh*.008f&&dark>ww*hh*.36f,"unreadable title "+name);
            }
            if(!name.empty())saveFrame(opt.stills/(name+".ppm"),frame.width,frame.height);
            require(glGetError()==GL_NO_ERROR,"OpenGL error at "+name);
            glfwSwapBuffers(window);presentedNow();
        };
        auto probe=[&](const std::string& name,bool hit,double u=.5,double v=.5){
            line(u,v);snap();snap(name);
            auto p=pixel(x(u),y(v));
            auto id=renderer.pick(p);
            auto state=renderer.selectionSample();
            auto depth=renderer.readDepth(p.x,p.y);
            float before=length(unproject(frame,p.x,p.y,depth)-frame.camera.eye);
            record(name+" id="+std::to_string(int(id))+" hover="+std::to_string(state.a)+
                   " depth_m="+std::to_string(before)+" stone_centre_m="+std::to_string(length(centre()-frame.camera.eye)));
            require((id==Pick::Stone)==hit&&bool(state.a>.5f)==hit,"GPU hover / press visibility at "+name);
            if(!hit){
                auto serial=crossing.serial;
                click(u,v);require(serial==crossing.serial&&!crossing.busy(),name+" triggered an entrance");
            }
            return before;
        };
        auto stable=[&](){
            require(!controls.right&&!controls.left&&!pointerLocked&&!pressCandidate.pending()&&
                    controls.dx==0&&controls.dy==0&&controls.scroll==0&&!controls.forward,"stale input");
        };
        auto aimed=[&](vec3 eye,vec3 target,float fov=52.f){
            boundary(true);invalidate();controls.mode=Controls::Mode::Flight;
            controls.camera.look(eye,target,fov);
        };
        auto pose=world().layout.stone;
        auto p=centre();
        vec3 lo(1.e4f),hi(-1.e4f);
        for(auto& v:stele.vertices){lo=min(lo,v.p);hi=max(hi,v.p);}
        auto local=[&](vec3 v){return vec3(pose.posScale)+rotationOf(pose)*(v*pose.posScale.w);};
        const double u=.375,v=.5;
        probe("islet",true,u,v);
        require(length(controls.camera.eye-p)>12,"missing distant approach");
        line(.85,.2);snap();snap();snap("islet-clear");
        require(renderer.selectionSample().r==0,"fade did not complete");
        line(u,v);snap();snap("islet-again");
        require(renderer.selectionSample().r>.99f,"re-entry transition missing");
        // Same physical frame, alternate logical dimensions.
        for(double scale:{1.,1.25,1.5,2.}){
            controls.width=int(frame.width/scale);controls.height=int(frame.height/scale);
            invalidate();require(!pixel(x(u),y(v)),"stale scaled hit");
            line(u,v);snap();
            require(surface(u,v)==Pick::Stone&&renderer.selectionSample().a>.5,"logical/framebuffer conversion");
        }
        controls.width=w;controls.height=h;invalidate();snap();
        record("PASS S01/S08 hover and simulated logical ratios 1/1.25/1.5/2");
        choose(5);probe("inscription",true);
        aimed(local({.745f,1.7f,2.4f}),local({hi.x-.02f,hi.y-.04f,.25f}),62);
        probe("corner-gap",false);
        for(int sign:{1,-1}){
            aimed(local({sign*2.55f,1.92f,-.48f}),p,77);
            probe(sign==1?"oblique-east":"oblique-west",true);
        }
        aimed(local({.16f,1.76f,-1.82f}),p,84);
        probe("reverse",true);
        // Aim at the *same world point inside the stone*, through real
        // foreground geometry. Check depth against the occluder distance.
        auto blocked=[&](std::string name,vec3 point,float offset,float tolerance){
            aimed(point+normalize(point-p)*offset,p,56);
            float d=probe(name,false);
            require(std::abs(d-offset)<tolerance&&d<distance(controls.camera.eye,p)-.7f,"depth of "+name);
        };
        // Post axis halfway between two bays on the lake side.
        blocked("pavilion-post",{.8f*1.68f,deck+1.35f,-4.3f-.6f*1.68f},1.2f,.19f);
        auto& tree=world().layout.trees.front();
        auto& wood=world().shapes[tree.model].wood[0].vertices;
        vec3 mean(0);float n=0;
        for(auto& vert:wood)if(vert.p.y>.27f&&vert.p.y<.66f){mean+=vert.p;++n;}
        require(n>0,"trunk slice");
        blocked("peach-trunk",vec3(tree.pose.posScale)+rotationOf(tree.pose)*(mean*tree.pose.posScale.w/n),1.35f,.56f);
        float best=-1.e6f;
        vec3 granite{};
        for(auto& vert:world().island->granite.vertices){
            float dir=dot(vert.n,normalize(vert.p-p));
            if(vert.p.y>1.f&&dir>.64f&&distance(vert.p,p)>2.2f&&vert.p.y>best){
                best=vert.p.y;granite=vert.p;
            }
        }
        require(best>1.f,"granite face");
        blocked("shore-rock",granite,1.2f,.46f);
        // Changing only the stone material at a frozen instant identifies
        // reflected pixels even on the distorted lake. Find a real changing
        // pixel whose final surface is water, then click it.
        auto sample=[&](bool colour){
            frame.pigment=colour;composeFrame(0,20);
            renderer.draw(frame,world(),wind);
            std::vector<unsigned char> rgb(std::size_t(frame.width)*frame.height*3);
            glPixelStorei(GL_PACK_ALIGNMENT,1);
            glReadPixels(0,0,frame.width,frame.height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
            return rgb;
        };
        inside=false;
        int delta=0;Pixel onWater{};
        for(vec3 eye: {vec3(-1,1.7f,20.f),vec3(6,.69f,17),vec3(-12,1.1f,19),vec3(14,2,17),vec3(-20,1,9),vec3(3,2.1f,22)}){
            aimed(eye,(p+vec3(0,.34f,0))*vec3(1,-1,1),34);
            auto a=sample(false),b=sample(true);
            for(int j=frame.height/4;j<frame.height*3/4;++j)for(int i=frame.width/3;i<frame.width*2/3;++i){
                int k=(j*frame.width+i)*3;
                int d=std::abs(int(a[k])-int(b[k]))+std::abs(int(a[k+1])-int(b[k+1]))+std::abs(int(a[k+2])-int(b[k+2]));
                if(d>std::max(delta,28)&&renderer.pick({i,j})==Pick::Lake){
                    delta=d;onWater={i,j};
                }
            }
            if(onWater)break;
        }
        require(bool(onWater),"no material change reflected in the water");
        auto uv=onWater.uv(frame.width,frame.height);
        record("mirror pixel "+std::to_string(onWater.x)+" "+std::to_string(onWater.y)+" RGB L1="+std::to_string(delta));
        probe("reflection",false,uv.x,1.-uv.y);
        require(surface(uv.x,1.-uv.y)==Pick::Lake,"reflected direction did not resolve as lake");
        wind.reset(world().layout.flowers);
        record("PASS S02 silhouette, side and rear, column, trunk, granite and mirror ray");

        choose(1);line(u,v);snap();snap();
        auto serial=crossing.serial;
        auto noPassage=[&](const char* text){
            require(crossing.serial==serial&&!crossing.busy()&&!pressCandidate.pending(),text);
        };
        mouse(0,true,u,v);line(.75,.55);line(u,v);mouse(0,false,u,v);
        noPassage("drag back to anchor");
        mouse(0,true,.88,.3);mouse(0,false,u,v);noPassage("sky to stone");
        mouse(0,true,u,v);pressCandidate.started-=.31;mouse(0,false,u,v);noPassage("long press");
        mouse(0,true,u,v);wheel(1);mouse(0,false,u,v);noPassage("zoom during candidate");
        auto previousRadius=controls.orbitRadius;
        controls.step(.02,world().field,.02,world().island.get());
        require(previousRadius!=controls.orbitRadius,"wheel ignored");
        choose(1);snap();
        key(GLFW_KEY_LEFT_SHIFT,GLFW_PRESS);tapKey(GLFW_KEY_SPACE);snap();
        click(u,v);noPassage("shift across pause");
        auto target=controls.orbitTarget;
        mouse(0,true,u,v);line(.43,.52);mouse(0,false,.43,.52);
        controls.step(.02,world().field,.02,world().island.get());
        require(target!=controls.orbitTarget,"pan did not move pivot");
        key(GLFW_KEY_LEFT_SHIFT,GLFW_RELEASE);
        tapKey(GLFW_KEY_SPACE);choose(1);snap();
        mouse(0,true,u,v);mouse(1,true,u,v);
        mouse(0,false,u,v);mouse(0,true,u,v);
        require(controls.right&&pointerLocked&&!controls.left,"missing right-hand priority");
        tapKey(GLFW_KEY_SPACE);snap();click(u,v);noPassage("right held across pause");
        mouse(1,false,u,v);tapKey(GLFW_KEY_SPACE);stable();
        mouse(0,true,u,v);tapKey(GLFW_KEY_F1);snap("help");
        mouse(0,false,u,v);tapKey(GLFW_KEY_F1);click(u,v);
        noPassage("through modal");snap();
        mouse(0,true,u,v);focusChanged(false);mouse(0,false,u,v);
        focusChanged(true);click(u,v);noPassage("focus stale sample");
        line(.6,.3);snap("focus-return",0);
        require(renderer.selectionSample().r==0,"stale focus highlight");
        line(u,v);snap();snap();
        require(surface(u,v)==Pick::Stone,"before static pointer turn");
        controls.camera.yaw+=.74f;
        require(!validImage(),"old pose still interactive");
        snap();require(renderer.selectionSample().a==0,"stationary cursor with moving camera");
        choose(17);line(.48,.73);snap();
        require(surface(.48,.73)==Pick::Lake,"visible water");
        require(wind.ripples().empty(),"test started with stale ripples");
        click(.48,.73);
        require(wind.ripples().size()==1,"single tap did not make exactly one ripple");
        noPassage("tap through water");
        record("PASS S03/S04 drag, return, duration, wheel, shift, simultaneous buttons, help, focus, tap");
        choose(1);line(u,v);snap();
        auto fromIsland=live.get();
        auto unready=std::move(rooms[unsigned(Place::Grove)]);
        renderer.failNextGroveStage();
        require(!preload(),"failed stage promoted to ready");
        bool rejected=false;
        try{renderer.activate(unready->world(),Place::Grove);}catch(const std::logic_error&){rejected=true;}
        require(rejected,"name without successful storage passed activation");
        click(u,v);
        require(!crossing.busy()&&place==Place::Islet&&live.get()==fromIsland&&!note.empty(),"failure lost the source");
        snap("retry");require(surface(u,v)==Pick::Stone,"failure left source unusable");
        require(preload(),"could not restage");
        unready.reset();
        record("PASS S10 injected post-upload preparation failure, rejected activation, retained source and retried");

        // Simulate the main loop one bounded step at a time, actually draw and
        // swap every phase. A pause freezes both simulations, never the passage.
        auto finish=[&](const std::string& path,bool interrupt=false){
            auto source=place;
            auto destination=crossing.destination;
            auto id=crossing.serial;
            auto original=epoch;
            int i=0,handoffs=0;
            require(crossing.busy(),"no passage "+path);
            while(crossing.busy()){
                require(++i<36,"passage stalled");
                auto before=place;
                if(interrupt&&i==6){
                    double started=crossing.time;
                    focusChanged(false);focusChanged(true);
                    advancePassage(Clock::timestep(28.,discontinuity));
                    require(crossing.time==started,"resume catch-up");
                    discontinuity=false;
                }
                // Extra offscreen renders at the same veil time isolate
                // leakage from motion. These are never used for frame timing.
                auto covered=[&](){
                    composeFrame(0,20);
                    frame.passage.x=float(Passage::transfer);
                    renderer.draw(frame,world(),wind);
                    std::vector<unsigned char> rgb(std::size_t(frame.width)*frame.height*3);
                    glPixelStorei(GL_PACK_ALIGNMENT,1);
                    glReadPixels(0,0,frame.width,frame.height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
                    return rgb;
                };
                bool handing=crossing.phase==Passage::Phase::Covered&&crossing.time+.1>=Passage::transfer;
                std::vector<unsigned char> prior;
                if(handing)prior=covered();
                advancePassage(.1);
                if(before!=place){
                    ++handoffs;
                    auto next=covered();
                    require(!prior.empty()&&prior==next,"leak at full veil");
                    record("PASS "+path+" full veil at 0.91 s, "+std::to_string(next.size()/3)+" equal RGB pixels");
                }
                std::string shot;
                if(before!=place)shot=path+"-target";
                else if(i==5)shot=path+"-cloud";
                else if(i==10)shot=path+"-cover";
                else if(i==17)shot=path+"-uncover";
                else if(!crossing.busy())shot=path+"-arrived";
                snap(shot);
                if(before!=place)require(frame.passage.x>=.76f&&frame.passage.x<1.06f,"exposed commit");
            }
            require(source!=destination&&place==destination&&id==crossing.serial&&handoffs==1&&epoch==original+1,
                    "unexpected scene commits");
            stable();
        };
        auto* grove=rooms[unsigned(Place::Grove)]->live.get();
        tapKey(GLFW_KEY_F7);seasons.advance(1.0);tapKey(GLFW_KEY_SPACE);
        line(u,v);snap();snap();
        const auto storedCamera=controls.camera;
        const auto seasonPart=seasons.transition;
        const auto savedWeights=seasons.weights;
        require(seasonPart>0&&seasonPart<1,"season must still be changing");
        click(u,v);auto id=crossing.serial;click(u,v);click(u,v);
        mouse(0,true,u,v);mouse(1,true,u,v);
        key(GLFW_KEY_W,GLFW_PRESS);wheel(5);
        const bool silence=audio.muted();
        tapKey(GLFW_KEY_M);require(audio.muted()!=silence,"mute locked");tapKey(GLFW_KEY_M);
        for(int k:{GLFW_KEY_K,GLFW_KEY_B,GLFW_KEY_F1,GLFW_KEY_X,GLFW_KEY_F3,GLFW_KEY_TAB,GLFW_KEY_SPACE})tapKey(k);
        require(controls.paused&&!savePhoto&&!qualityToggle&&!display.help&&requested<0&&
                !controls.forward&&!bloomPending&&controls.scroll==0&&seasons.destination==2&&crossing.serial==id,"unsafe during passage");
        finish("first",true);
        mouse(0,false,u,v);mouse(1,false,u,v);key(GLFW_KEY_W,GLFW_RELEASE);
        stable();
        require(controls.paused&&controls.mode==Controls::Mode::Walk&&clock.bloom<0&&world().layout.trees.size()==24&&
                live.get()==grove&&wind.ripples().empty(),"first arrival");
        probe("grove",true,.281,.522);
        line(.8,.4);snap();snap();snap("grove-clear");require(renderer.selectionSample().r==0,"grove fade");
        probe("grove-again",true,.281,.522);
        for(int k:{GLFW_KEY_I,GLFW_KEY_F,GLFW_KEY_J,GLFW_KEY_F4,GLFW_KEY_F9})tapKey(k);
        require(place==Place::Grove&&requested==-1&&!touring&&controls.mode==Controls::Mode::Walk,"implicit island entry");
        tapKey(GLFW_KEY_B);
        for(int t=0;t<154;t++){
            clock.advance(.1);
            WindInput gust{};
            if(t>=134){
                gust.active=true;gust.dx=double(w)*.13;gust.width=w;gust.height=h;
            }
            wind.update(.1,float(clock.time),float(clock.bloom),controls.camera.eye, gust,world().field,world().layout.flowers);
        }
        const auto released=wind.stats().released;
        const auto flight=wind.particles();
        const auto flowers=world().layout.flowers;
        const double bloomAt=clock.bloom;
        auto missing=std::count_if(flowers.begin(),flowers.end(),[](auto& a){return a.bloom.w!=0;});
        require(released>0&&!flight.empty()&&missing>0,"no actual detachments");
        tapKey(GLFW_KEY_SPACE);
        tapKey(GLFW_KEY_5);tapKey(GLFW_KEY_L);tapKey(GLFW_KEY_P);snap();tapKey(GLFW_KEY_C);
        probe("carving",true);
        const auto groveLens=controls.camera;
        const auto grooveFocus=focusPlane;
        auto retained=[&](){
            auto same=[](auto& a,auto& b){
                return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[](auto& l,auto& r){
                    return l.bloom==r.bloom&&l.misc==r.misc&&l.posScale==r.posScale&&l.rotation==r.rotation;
                });
            };
            require(live.get()==grove&&controls.paused&&clock.bloom==bloomAt&&wind.stats().released==released&&
                    same(flowers,world().layout.flowers)&&same(flight,wind.particles()),"changed dormant flowers or particles");
            require(equivalent(controls.camera,groveLens)&&!frame.pigment&&display.lighting==1&&focusOn&&focusPlane==grooveFocus,
                    "dormant camera, pigment, light, focus");
        };
        tapKey(GLFW_KEY_F3);resizeGrove();snap("range");
        require(place==Place::Stress&&world().layout.trees.size()==24,"not an independent range");
        tapKey(GLFW_KEY_HOME);tapKey(GLFW_KEY_B);tapKey(GLFW_KEY_R);tapKey(GLFW_KEY_SPACE);
        tapKey(GLFW_KEY_5);snap();require(surface(.5,.5)!=Pick::Stone,"stress has active portal");
        tapKey(GLFW_KEY_F3);resizeGrove();snap();
        require(world().layout.trees.size()==64,"scale 64");
        tapKey(GLFW_KEY_1);resizeGrove();snap();retained();
        record("PASS S11 range 24 -> 64 -> grove, Home/B/R isolated");
        click(.5,.5);finish("return");
        require(live.get()==fromIsland&&controls.mode==Controls::Mode::Orbit&&equivalent(controls.camera,storedCamera)&&
                controls.paused&&wind.ripples().size()==1&&seasons.transition==seasonPart&&seasons.weights==savedWeights&&
                seasons.destination==2&&frame.pigment&&display.lighting==0,"island restoration");
        tapKey(GLFW_KEY_SPACE);seasons.advance(.1);require(seasons.transition>seasonPart,"stuck season");
        tapKey(GLFW_KEY_B);tapKey(GLFW_KEY_SPACE);snap();
        require(bloomPending,"spring request dropped");
        click(u,v);finish("again");retained();
        record("PASS S05/S06/S07/S08/S09/S10 two directions, pause, focus loss, serial lock, exact restoration; "+
               std::to_string(flowers.size())+" flowers, "+std::to_string(missing)+" masks changed, "+
               std::to_string(released)+" released, "+std::to_string(flight.size())+" particles compared");
        // A much narrower viewport can move the saved island stone off-screen.
        // Use a real aspect change; the restored pose itself must not move.
        click(.5,.5);
        require(crossing.busy(),"no narrow trip");
        glfwSetWindowSize(window,std::max(108,w/5),h);
        glfwPollEvents();
        glfwGetWindowSize(window,&controls.width,&controls.height);
        glfwGetFramebufferSize(window,&frame.width,&frame.height);
        invalidate();recheckOrigin=true;
        finish("narrow");
        require(equivalent(controls.camera,storedCamera)&&crossing.origin==vec2(.5f)&&bloomPending,
                "offscreen fallback changed lens or lost pending bloom");
        record("PASS S07/S08 saved offscreen angle, centre reveal, narrower framebuffer "+
               std::to_string(frame.width)+"x"+std::to_string(frame.height));
        glfwSetWindowSize(window,w,h);glfwPollEvents();
        glfwGetWindowSize(window,&controls.width,&controls.height);
        glfwGetFramebufferSize(window,&frame.width,&frame.height);
        invalidate();
        #include "tea_gl.inl"
        tapKey(GLFW_KEY_F4);line(u,v);snap();snap();
        require(touring,"hover took over tour");
        click(u,v);require(!touring&&crossing.busy(),"click did not take over tour");
        advancePassage(.1);snap();
        tapKey(GLFW_KEY_ESCAPE);
        require(glfwWindowShouldClose(window)&&!pointerLocked,"escape ignored");
        record("PASS S07/S10 tour takeover, exit during closing veil; GL_errors=0");
        glfwSetWindowUserPointer(window,nullptr);
    }
