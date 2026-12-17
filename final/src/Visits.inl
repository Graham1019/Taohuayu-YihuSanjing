// Methods of Session. The active Visit and each parked Visit uniquely own a
// stable Garden and Wind. Raw pointers into a field never change addresses.
    float aspect()const{return float(frame.width)/std::max(1,frame.height);}
    bool validImage()const{
        const auto& from=presented.camera;
        const auto& now=controls.camera;
        return drawn&&presented.sceneEpoch==epoch&&presented.place==place&&
            frame.width==presented.width&&frame.height==presented.height&&
            logicalWidth==controls.width&&logicalHeight==controls.height&&
            from.eye==now.eye&&from.yaw==now.yaw&&from.pitch==now.pitch&&from.fov==now.fov;
    }
    Pixel pixel(double x,double y)const {
        return validImage()?mapCursor(x,y,logicalWidth,logicalHeight,presented.width,presented.height):Pixel{};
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
            else if(place==Place::Islet){controls.camera=viewFor(1,world(),0,{});controls.setOrbit();}
            firstVisit=false;
        }
        if(!std::isfinite(dot(controls.camera.eye,controls.camera.eye))||
            !std::isfinite(controls.camera.yaw+controls.camera.pitch+controls.camera.fov)||
            controls.camera.fov<=0||controls.camera.fov>=179){
            choose(1);event("return lens invalid: restored entrance");
        }
        if(focusOn&&(!std::isfinite(focusPlane)||focusPlane<.09f||focusPlane>220.f))focusOn=false;
        event(std::string("activate ")+placeName(target)+" epoch "+std::to_string(epoch));
    }
    glm::vec2 arrival()const{
        // At a saved lens, preserve the angle of the last visible stone hit
        // across a viewport change. A first visit uses the transformed shell.
        if(hasAnchor)return {anchor.x/aspect()+.5f,anchor.y};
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
    void requestPassage(Pixel hit){
        if(!hit||place==Place::Stress||crossing.busy()||requested>=0||qualityToggle||savePhoto)return;
        if(!crossing.accepted(place,hit.uv(frame.width,frame.height)))return;
        event("passage "+std::to_string(crossing.serial)+" accepted from "+placeName(place));
        auto& next=rooms[unsigned(crossing.destination)];
        if(!next||!next->live){cannotEnter();return;}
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
        const bool visible=at&&renderer.pick(at)==Pick::Stone;
        crossing.origin=visible?uv:vec2(.5f);
        if(place==crossing.destination)event(visible?"reveal stone":"reveal centre");
        recheckOrigin=false;
    }
    // F3 has its own short-lived range and returns to the exact art visit
    // that launched it. CLI sweeps may start directly in the range.
    void resizeGrove(){
        if(requested<0||crossing.busy())return;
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
            notify(place==Place::Grove?U"桃花林":U"桃花屿",1.25);
        }
        lastSwitch=std::chrono::duration<double,std::milli>(Timer::now()-begin).count();
        event("scale "+std::to_string(n)+" cpu_ms "+std::to_string(lastSwitch));
    }
