// Methods of Session. The active Visit and each parked Visit uniquely own a
// stable Garden and Wind. Raw pointers into a field never change addresses.
    float aspect()const{return float(frame.width)/std::max(1,frame.height);}
    CameraPose previewCamera()const{
        auto c=controls.camera;
        if(place==Place::WestLake&&west&&!west->chart)
            c.fov=lakeUI::previewFov(c.fov,wl::plateIndex(west->current),aspect());
        return c;
    }
    ivec4 previewArea()const{
        if(place!=Place::WestLake||!west||display.clean||display.help||display.statistics||
           previewDisabled||crossing.busy()||!opt.record.empty())return ivec4(0);
        return lakeUI::previewBox(*west,frame.width,frame.height);
    }
    bool validImage()const{
        const auto& from=presented.camera;
        const auto now=previewCamera();
        return drawn&&presented.sceneEpoch==epoch&&presented.place==place&&
            frame.width==presented.width&&frame.height==presented.height&&
            logicalWidth==controls.width&&logicalHeight==controls.height&&presented.printBox==previewArea()&&
            from.eye==now.eye&&from.yaw==now.yaw&&from.pitch==now.pitch&&from.fov==now.fov;
    }
    Pixel pixel(double x,double y)const {
        return validImage()?lakeUI::mapped(presented,x,y,logicalWidth,logicalHeight):Pixel{};
    }
    void invalidate(){
        drawn=false;pressCandidate.cancel();frame.pointer={};
    }
    void point(double x,double y){
        if(pointerLocked)return;
        pointerX=x;pointerY=y;
        inside=x>=0&&y>=0&&x<controls.width&&y<controls.height;
    }
    void enterView(){
        controls.camera=groveEntrance(world(),aspect());
        controls.mode=Controls::Mode::Walk;controls.approach=1.57f;controls.closeUp=false;
    }
    void requestLake(){
        if(lakeReady||incoming.valid()||west)return;
        lakeError=false;lakeStart=glfwGetTime();event("preparing westlake");
        incoming=std::async(std::launch::async,[](const fs::path& root){
            auto w=wl::create(root);
            // Decode on the scenery worker. Ownership crosses threads with
            // the world itself; GL has not seen the incomplete world yet.
            auto unpack=[&](const char* file,int columns,int rows,std::vector<unsigned char>& level){
                int width=0,height=0,channels=0;
                auto path=root/file;
                std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> pixels(
                    stbi_load(path.u8string().c_str(),&width,&height,&channels,1),stbi_image_free);
                if(!pixels||width!=columns||height!=rows)
                    throw std::runtime_error(std::string("Invalid West Lake texture ")+file);
                level.assign(pixels.get(),pixels.get()+width*height);
            };
            unpack("plaques.png",1024,3072,w->epigraphy);
            unpack("lroc_color_2k.jpg",2048,1024,w->lunar);
            return w;
        },assetRoot);
    }
    void pumpLake(bool immediate=false){
        try{
            if(!west){
                if(!incoming.valid())return;
                if(!immediate&&incoming.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
                west=incoming.get();
                event("westlake cpu ready "+std::to_string(glfwGetTime()-lakeStart));
            }
            // Keep approach frames cheap. Once fully veiled the dormant lake
            // can use several small uploads per frame. One slow driver call
            // ends the slice; never spin through the whole model on a click.
            const bool covered=crossing.phase==Passage::Phase::Covered&&
                               crossing.destination==Place::WestLake;
            const auto begin=Timer::now();
            const unsigned pieces=covered&&!immediate?8u:1u;
            for(unsigned i=0;;++i){
                if(renderer.stageWest(*west,immediate?(64u<<20):(4u<<20)))break;
                if(i+1==pieces||Timer::now()-begin>=std::chrono::milliseconds(3))return;
            }
            prepare(Place::WestLake);
            auto& next=*rooms[unsigned(Place::WestLake)];
            next.seasons.set(2,true);next.frame.west=west.get();next.frame.place=Place::WestLake;
            west->setView("tea",next.controls);
            next.frame.width=frame.width;next.frame.height=frame.height;
            next.frame.season=next.seasons.weights;
            next.frame.camera=next.controls.camera;
            next.frame.sun=west->weather.sun(next.frame.season);
            // Submit a real incoming image while still parked. It is never
            // swapped; the live visit draws the presented backbuffer next.
            renderer.draw(next.frame,next.world(),next.wind);
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Invalid lake opening frame");
            lakeReady=true;
            event("westlake warm "+std::to_string(glfwGetTime()-lakeStart));
        }catch(const std::exception& ex){
            lakeError=true;event(std::string("westlake failed ")+ex.what());std::cerr<<ex.what()<<std::endl;
            renderer.cancelWest();rooms[unsigned(Place::WestLake)].reset();west.reset();
            if(crossing.busy()&&crossing.destination==Place::WestLake)cannotEnter();
        }
    }
    void prepare(Place target,unsigned count=0){
        auto& slot=rooms[unsigned(target)];
        if(slot)return;
        auto start=Timer::now();
        auto next=std::make_unique<Visit>(target,count,stele);
        auto ready=Timer::now();
        renderer.prepareWorld(next->world(),target);
        auto uploaded=Timer::now();
        auto ms=[](auto t){return std::chrono::duration<double,std::milli>(t).count();};
        auto msg=std::string("prepare ")+placeName(target)+" cpu_ms "+std::to_string(ms(ready-start))+
            " upload_submit_ms "+std::to_string(ms(uploaded-ready));
        event(msg);std::cout<<msg<<std::endl;
        slot=std::move(next);
    }
    bool preload(){
        try{
            prepare(Place::Grove);
            return true;
        }catch(const std::exception& ex){
            event("prepare failed");std::cerr<<ex.what()<<'\n';
            return false;
        }
    }
    // Commit only after the complete destination and its GPU terrain exist.
    // Restore local lens, time, inventory and inspection state together.
    void activate(Place target){
        const auto from=place;
        if(target==from)return;
        auto& next=rooms[unsigned(target)];
        if(!next||!next->live||next->place!=target)throw std::logic_error("Destination not ready");
        const auto width=controls.width,height=controls.height;
        const bool focused=controls.focused,paused=controls.paused;
        const int fw=frame.width,fh=frame.height;
        boundary(true);
        invalidate();
        renderer.activate(next->world(),target);
        storedLight=display.lighting;
        std::swap(static_cast<Visit&>(*this),*next);
        if(from==Place::Stress)next.reset();
        else rooms[unsigned(from)]=std::move(next);
        ++epoch;
        controls.width=width;controls.height=height;controls.focused=focused;controls.paused=paused;
        controls.cancelAll();wind.clearGesture(true);
        frame.width=fw;frame.height=fh;
        note.clear();display.lighting=storedLight;
        if(firstVisit){
            if(place==Place::Grove)enterView();
            else if(place==Place::WestLake)west->setView("tea",controls);
            else if(place==Place::Islet){controls.camera=viewFor(1,world(),0,{});controls.setOrbit();}
            firstVisit=false;
        }
        if(!std::isfinite(dot(controls.camera.eye,controls.camera.eye))||
            !std::isfinite(controls.camera.yaw+controls.camera.pitch+controls.camera.fov)||
            controls.camera.fov<=0||controls.camera.fov>=179){
            choose(1);event("return lens invalid: restored entrance");
        }
        if(focusOn&&(!std::isfinite(focusPlane)||focusPlane<.09f||focusPlane>focusLimit()))focusOn=false;
        event(std::string("activate ")+placeName(target)+" epoch "+std::to_string(epoch));
    }
    glm::vec2 arrival()const{
        // At a saved lens, preserve the angle of the last visible stone hit
        // across a viewport change. A first visit uses the transformed shell.
        if(hasAnchor)return {anchor.x/aspect()+.5f,anchor.y};
        if(crossing.object==Pick::Teapot){
            auto lens=place==Place::WestLake?wl::lens(previewCamera(),aspect()):controls.camera.matrix(aspect());
            auto v=lens*vec4(place==Place::WestLake?west->tea:potCenter(),1);
            return v.w>0?.5f+.5f*vec2(v)/v.w:vec2(-1);
        }
        const auto& a=world().layout.stone;
        auto p=vec3(a.posScale)+rotationOf(a)*(vec3(0,1.56f,.26f)*a.posScale.w);
        auto q=controls.camera.matrix(aspect())*vec4(p,1);
        if(q.w<=0)return {-1,-1};
        return .5f+.5f*vec2(q)/q.w;
    }
    void cannotEnter(){
        crossing.cancel();boundary(true);invalidate();note.clear();
        display.clean=false;notify(U"新景未就绪    ·    已留在原处");
        event("passage failed: source retained");
    }
    void requestPassage(Pixel hit,Pick by=Pick::Stone){
        if(!hit||place==Place::Stress||crossing.busy()||requested>=0||qualityToggle||savePhoto||savePlate>=0)return;
        if(!crossing.accepted(place,hit.uv(frame.width,frame.height),by))return;
        event("passage "+std::to_string(crossing.serial)+" accepted from "+placeName(place));
        auto& next=rooms[unsigned(crossing.destination)];
        if(crossing.destination==Place::WestLake)requestLake();
        else if(!next||!next->live){cannotEnter();return;}
        if(place==Place::WestLake){west->guided=false;west->oneShot=false;west->wing=-1;west->panel=false;}
        if(touring)endTour();
        anchor={(crossing.origin.x-.5f)*aspect(),crossing.origin.y};hasAnchor=true;
        // No camera interpolation. Freeze the last presented simulation and
        // all local clocks on the outgoing side before the first response.
        boundary(true);invalidate();display.title.clear();display.caption.clear();note.clear();
        transitionStart=true;
        responsePending=true;
    }
    void advancePassage(double dt){
        if(!crossing.busy())return;
        if(transitionStart){transitionStart=false;return;}
        if(crossing.destination==Place::WestLake&&!lakeReady&&crossing.phase==Passage::Phase::Covered){
            if(lakeError)cannotEnter();
            return;
        }
        if(crossing.advance(dt)){
            auto begin=Timer::now();
            try{
                activate(crossing.destination);
                crossing.origin=arrival();
                recheckOrigin=true;
                event("passage "+std::to_string(crossing.serial)+" commit_ms "+
                    std::to_string(std::chrono::duration<double,std::milli>(Timer::now()-begin).count()));
            }catch(const std::exception& ex){
                std::cerr<<ex.what()<<'\n';cannotEnter();
            }
        }else if(!crossing.busy()){
            controls.cancelAll();pressCandidate.cancel();wind.clearGesture(true);
            event("passage "+std::to_string(crossing.serial)+" settled");
        }
    }
    void resolveOrigin(){
        // Once per arrival, while fully veiled. No stale or reflected ID.
        if(!recheckOrigin||!crossing.busy())return;
        auto uv=arrival();
        auto at=mapCursor(double(uv.x)*frame.width,(1.-double(uv.y))*frame.height,
                          frame.width,frame.height,frame.width,frame.height);
        const bool visible=at&&renderer.pick(at)==crossing.object;
        crossing.origin=visible?uv:vec2(.5f);
        if(place==crossing.destination)event(visible?(crossing.object==Pick::Teapot?"reveal teapot":"reveal stone"):"reveal centre");
        recheckOrigin=false;
    }
    // F3 has its own short-lived range and returns to the exact art visit
    // that launched it. CLI sweeps may start directly in the range.
    void resizeGrove(){
        // An accepted photo belongs to the current world even if X and
        // F3 arrived together. Change worlds after the readback completes.
        if(requested<0||crossing.busy()||savePhoto||savePlate>=0)return;
        auto begin=Timer::now();
        int n=std::exchange(requested,-1);
        bool open=clock.bloom>=world().layout.lastBloom;
        if(n>0){
            if(place!=Place::Stress){
                rangeOrigin=place;
                prepare(Place::Stress,unsigned(n));activate(Place::Stress);
            }else{
                boundary();invalidate();world().plant(unsigned(n));
                renderer.prepareWorld(world(),Place::Stress);
                renderer.activate(world(),Place::Stress);
                wind.reset(world().layout.flowers);++epoch;
            }
            if(open)clock.bloom=world().layout.lastBloom+1;
            frame.pigment=true;frame.transmission=true;display.lighting=0;
            choose(7);
        }else if(place==Place::Stress){
            prepare(rangeOrigin);activate(rangeOrigin);
            if(place==Place::Islet){preload();event("restored preserved island");}
            notify(place==Place::WestLake?U"西湖":place==Place::Grove?U"桃花林":U"桃花屿",1.25);
        }
        lastSwitch=std::chrono::duration<double,std::milli>(Timer::now()-begin).count();
        event("scale "+std::to_string(n)+" cpu_ms "+std::to_string(lastSwitch));
    }
