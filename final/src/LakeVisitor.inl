    // The mouse panel and key commands share the same visitor actions.
    int menuHeld=-1,menuButton=-1;
    vec2 menuStart{};
    vec2 menuPoint(double x,double y)const{
        auto extent=lakeUI::canvas(frame.width,frame.height);
        return vec2(x/controls.width,y/controls.height)*extent/lakeUI::panelScale(*west,extent);
    }
    int menuHit(double x,double y)const{
        if(place!=Place::WestLake||!west||display.clean||display.help||crossing.busy()||
           controls.width<=0||controls.height<=0||frame.width<=0||frame.height<=0)return lakeUI::Outside;
        if(west->chart){
            auto extent=lakeUI::canvas(frame.width,frame.height);
            return lakeUI::Chart(extent).at(vec2(x/controls.width,y/controls.height)*extent);
        }
        vec2 p=menuPoint(x,y);
        if(!west->panel&&(p.x>248||p.y>88))return lakeUI::Outside;
        int id=lakeUI::Panel(*west,seasons.destination,controls.paused,opt.eco,audio.muted()).at(p);
        if(id<0){
            auto box=previewArea();
            if(box.z>0){
                auto at=mapCursor(x,y,controls.width,controls.height,frame.width,frame.height);
                int top=frame.height-1-at.y;
                if(!at||at.x<box.x||at.x>=box.x+box.z||top<box.y||top>=box.y+box.w)return lakeUI::Background;
            }
        }
        return id;
    }
    void endLakeTour(){
        if(place!=Place::WestLake||!west->guided)return;
        west->guided=west->oneShot=false;west->wing=-1;display.title.clear();display.caption.clear();
        controls.clearPointer();event("westlake tour takeover");
    }
    void travel(const std::string& id,bool walkMode=false){
        endLakeTour();boundary();invalidate();focusOn=false;
        west->chart=false;
        west->setView(id,controls,walkMode);
        event("travel "+id);
    }
    void lakeAction(int id){
        using namespace lakeUI;
        if(place!=Place::WestLake||id<1||crossing.busy()||requested>=0)return;
        event("panel "+std::to_string(id));
        auto& w=*west;
        auto& sky=w.weather;
        auto& boat=w.cruise;
        if(id==Map){
            endLakeTour();boundary();invalidate();
            w.chart=!w.chart;w.panel=false;
            display.clean=false;display.statistics=false;
            event(w.chart?"chart open":"chart close");
            return;
        }
        if(w.chart){w.chart=false;boundary();invalidate();}
        if(id==Viewbook){
            w.quyuanPage=!w.quyuanPage;
            return;
        }
        if(id==Toggle||id==Studio){
            if(id==Toggle){w.panel=!w.panel;w.studio=false;}
            else{
                w.studio=!(w.panel&&w.studio);w.panel=true;
                if(w.studio)w.quyuanPage=wl::quyuanIndex(w.current)>=0;
            }
            display.clean=false;
            controls.clearPointer();pressCandidate.cancel();
            return;
        }
        if(id==Lines){w.frameLines=!w.frameLines;return;}
        if(id==Reprint){
            int index=wl::plateIndex(w.current);
            if(index>=0)savePlate=index;
            else{
                w.panel=w.studio=true;w.quyuanPage=false;display.clean=false;
                notify(U"先选一幅，再按 Enter 原幅留影");
            }
            return;
        }
        if(id>=FirstPlate&&id<FirstPlate+int(wl::plates.size())){
            int index=id-FirstPlate;
            travel(wl::plates[index].view.id);
            notify(Text(plateName[index])+U"    ·    保留当前时令",1.68);
            return;
        }
        if(id>=FirstClose&&id<FirstClose+int(wl::quyuanViews.size())){
            int index=id-FirstClose;
            travel(wl::quyuanViews[index].id);
            w.quyuanPage=true;
            notify(Text(U"曲院近观    ·    ")+closeName[index],1.68);
            return;
        }
        if(id>=Dusk&&id<=Dusk+Panel::ticks){
            endLakeTour();sky.evening(Panel::railLight(id));
            event("evening "+std::to_string(sky.twilight));
            return;
        }
        if(id==EgretRide){
            if(w.wing>=0){endLakeTour();return;}
            int flock=(w.site==0||w.site==1||w.site==7)?1:(w.site==9||w.site==5||w.site==6||w.site==8)?2:0;
            travel(flock==0?"pinghu":flock==1?"shuangfeng":"santan");
            w.wing=flock;w.guided=true;w.oneShot=false;w.tourTime=0;w.panel=false;
            controls.paused=false;display.statistics=false;
            controls.camera=w.followBird(float(clock.time),0);
            event("egret track "+std::to_string(flock));
            return;
        }
        if(id==lakeUI::Tour||id==Glide){
            if(w.guided)endLakeTour();
            else{
                if(id==Glide){
                    if(boat.aboard){notify(U"舟中按 F 停舟或续航");return;}
                    auto target=w.current;
                    if(!w.views.count(target)||target=="boat")target=wl::sites[w.site];
                    travel(target);
                }
                w.wing=-1;w.oneShot=id==Glide;
                w.guided=true;w.tourTime=0;w.panel=false;display.statistics=false;
                controls.paused=false;focusOn=false;boundary();invalidate();
                event(w.oneShot?"lens track "+w.current:"westlake tour start");
            }
            return;
        }
        if(id!=Photo&&id!=Pause&&id!=Sound&&id!=Quality&&id!=People)endLakeTour();
        if(id>=FirstSite&&id<FirstSite+10){
            int i=id-FirstSite;travel(wl::sites[i]);
            notify(titles[i],1.92);
        }else if(id>=Sky&&id<Sky+4){
            sky.set(id-Sky,-1);event("weather "+std::to_string(sky.sky));
        }else if(id>=Hour&&id<Hour+4){
            sky.set(-1,id-Hour);event("hour "+std::to_string(sky.hour));
        }else if(id>=Season&&id<Season+4){
            seasons.set(id-Season);event("phenology "+std::to_string(id-Season));
        }else if(id>=Extra&&id<Extra+4){
            static const char* ids[]={"xiling","yudai","santan-walk","santan-west"};
            travel(ids[id-Extra],id==Extra+2);
        }else switch(id){
        case Walk:
            travel(std::string(wl::sites[w.site])+"-walk",true);
            notify(controls.mode==Controls::Mode::Walk?U"左拖环顾   ·   W 前行   V 飞行":U"此处尚无安全落点");
            break;
        case Detail:{
            auto next=nextStation(w);
            travel(next.id,std::string(next.id).rfind("landing",0)==0);
            notify(Text(next.name)+U"    ·    N 看"+nextStation(w).name,1.86);
            break;
        }
        case Poem:w.effect(w.site,seasons);notify(Text(titles[w.site])+U"    ·    "+intent[w.site]);break;
        case PlateMood:{
            int index=wl::plateIndex(w.current);
            if(index>=0){
                w.applyPlate(index,seasons);
                event("plate atmosphere "+w.current);
                notify(controls.paused?U"时光暂停中   ·   空格继续":U"正在变换时令",1.5);
            }
            break;
        }
        case Flurries:
            if(sky.clearing)sky.set(3,-1);
            else sky.flurries();
            event(sky.clearing?"snow easing":"snow falling");
            break;
        case Fly:
            boundary();boat.aboard=boat.automatic=false;boat.speed=0;w.animate(float(clock.time));
            controls.mode=Controls::Mode::Flight;notify(U"自由飞行    ·    E 升   Q 降   G 落地");
            break;
        case Teapot:travel("tea");w.panel=false;notify(U"轻点茶壶    ·    归桃花屿");break;
        case Return:requestPassage({frame.width/2,frame.height/2},Pick::Teapot);break;
        case Boat:
            boundary();invalidate();focusOn=false;
            if(boat.aboard){w.disembark(controls);notify(U"已上岸    ·    W 前行");}
            else{
                boat.board(controls);w.current="boat";w.site=9;w.panel=false;w.animate(float(clock.time));
                notify(U"小瀛洲    ·    三潭    ·    苏堤      F 停舟    W S 接管    G 上岸",4.7);
            }
            break;
        case BoatPlay:
            if(!boat.aboard){
                bool su=w.current=="landing";
                travel(su?"landing-su":"landing",true);
                notify(su?U"苏堤埠    ·    F 上船":U"小瀛洲南埠    ·    F 上船");
            }
            else{
                boat.toggle();w.animate(float(clock.time));
                notify(boat.automatic?U"继续行舟":U"已停舟    ·    W S 接管    F 续航");
            }
            break;
        case Bell:
            if(distance(controls.camera.eye,w.bell)>34.f)travel("jingci-bell");
            w.panel=false;
            if(controls.paused)notify(U"时光暂停中   ·   空格继续");
            else if(w.ring(controls.camera.eye)){notify(U"南屏晚钟",3);event("bell "+std::to_string(w.bellSerial));}
            else notify(U"余音未尽",1.3);
            break;
        case People:
            if(!w.visitorsShown(!w.visitors,controls)){
                notify(U"此处正有游人    ·    请先挪步");break;
            }
            event(w.visitors?"visitors on":"visitors off");
            invalidate();notify(w.visitors?U"桥上有人":U"空桥留影");
            break;
        case Photo:savePhoto=true;break;
        case Pause:controls.paused=!controls.paused;boundary(true);break;
        case Quality:qualityToggle=true;break;
        case Sound:audio.toggleMute();break;
        case Pitch:display.help=true;boundary();invalidate();break;
        case DistanceUp:sky.visibility=std::min(2.6f,sky.visibility*1.25f);break;
        case DistanceDown:sky.visibility=std::max(.22f,sky.visibility*.8f);break;
        default:break;
        }
    }
    void greetCat(){
        if(controls.paused)notify(U"时光暂停中   ·   空格继续");
        else if(west->greet(controls.camera.eye))event("greet cat "+std::to_string(west->catSerial));
    }
    bool lakeKey(int code){
        using namespace lakeUI;
        if(place!=Place::WestLake)return false;
        // An F3 already accepted in this event batch owns the transition.
        // Do not let a later F4 (or bookmark) move the parked visitor.
        if(requested>=0)return true;
        auto& w=*west;
        if(code==GLFW_KEY_U||(w.chart&&code==GLFW_KEY_BACKSPACE)){lakeAction(Map);return true;}
        // Leave the chart before a stress visit. H in the range can hide
        // overlays, including all the controls needed to leave the chart.
        if(w.chart&&code!=GLFW_KEY_SPACE&&code!=GLFW_KEY_K){w.chart=false;boundary();invalidate();}
        if(code==GLFW_KEY_F10){lakeAction(EgretRide);return true;}
        if(code==GLFW_KEY_Z){lakeAction(Toggle);return true;}
        if(code==GLFW_KEY_P){lakeAction(w.panel&&w.studio?Toggle:Studio);return true;}
        if(code==GLFW_KEY_SEMICOLON||code==GLFW_KEY_APOSTROPHE){
            int i=wl::quyuanIndex(w.current),count=int(wl::quyuanViews.size());
            bool next=code==GLFW_KEY_APOSTROPHE;
            if(i<0)i=next?-1:0;
            lakeAction(FirstClose+(i+count+(next?1:-1))%count);
            return true;
        }
        if(code==GLFW_KEY_BACKSPACE&&w.panel&&w.studio){lakeAction(Studio);return true;}
        if(code==GLFW_KEY_ENTER||code==GLFW_KEY_KP_ENTER){lakeAction(Reprint);return true;}
        if(code==GLFW_KEY_F4||code==GLFW_KEY_F9){lakeAction(code==GLFW_KEY_F9?Glide:lakeUI::Tour);return true;}
        if(code==GLFW_KEY_H||code==GLFW_KEY_X||code==GLFW_KEY_K||code==GLFW_KEY_F2||code==GLFW_KEY_SPACE)return false;
        endLakeTour();
        auto stop=[&](int id){lakeAction(id);return true;};
        if(code>=GLFW_KEY_0&&code<=GLFW_KEY_9)return stop(FirstSite+(code==GLFW_KEY_0?9:code-GLFW_KEY_1));
        if(code==GLFW_KEY_Y){travel("teacup");notify(U"轻点茶壶    ·    归桃花屿");return true;}
        if(code==GLFW_KEY_V)return stop(Fly);
        if(code==GLFW_KEY_N)return stop(Detail);
        if(code==GLFW_KEY_I)return stop(Poem);
        if(code==GLFW_KEY_J)return stop(Walk);
        if(code==GLFW_KEY_O)return stop(Boat);
        if(code==GLFW_KEY_G){
            if(w.cruise.aboard)return stop(Boat);
            boundary();invalidate();focusOn=false;
            notify(w.land(controls,wl::xz(controls.camera.eye))?U"沿径漫步    ·    V 飞行":U"近处无落点    ·    J 到景区步道");
            return true;
        }
        if(code==GLFW_KEY_F){
            if(w.cruise.aboard)return stop(BoatPlay);
            if(distance(controls.camera.eye,w.bell)<34.f)return stop(Bell);
            if(distance(controls.camera.eye,w.cruise.dock[0])<10||distance(controls.camera.eye,w.cruise.dock[1])<10)return stop(Boat);
            if(distance(controls.camera.eye,w.cat)<4.2f){greetCat();return true;}
            if(distance(controls.camera.eye,w.tea)<4)return stop(Teapot);
            return stop(Detail);
        }
        if(code==GLFW_KEY_COMMA||code==GLFW_KEY_PERIOD)return stop(FirstSite+(w.site+(code==GLFW_KEY_COMMA?9:1))%10);
        if(code==GLFW_KEY_B||code==GLFW_KEY_R)return stop(Season);
        if(code==GLFW_KEY_TAB)return stop(Season+(seasons.destination+1)%4);
        if(code>=GLFW_KEY_F5&&code<=GLFW_KEY_F8)return stop(Season+code-GLFW_KEY_F5);
        if(code==GLFW_KEY_HOME)return stop(Teapot);
        if(code==GLFW_KEY_T||code==GLFW_KEY_L)return true;
        return false;
    }
    void menuDrag(double x,double y){
        if(menuHeld<lakeUI::Dusk||menuButton!=GLFW_MOUSE_BUTTON_LEFT){
            if(distance(menuStart,vec2(x,y))>ShortPress::radius)menuHeld=-1;
            return;
        }
        // Pointer capture belongs to the track, even over the lake. The
        // release is consumed here and cannot turn into a tap on the water.
        if(place!=Place::WestLake||!west||!west->panel||!west->studio||west->chart||
           heldRight||!controls.focused||display.clean||display.help||crossing.busy()||requested>=0){
            menuHeld=-1;
            return;
        }
        int id=lakeUI::Panel::railHit(menuPoint(x,y).x);
        if(id!=menuHeld){menuHeld=id;lakeAction(id);}
    }
    bool menuInput(int b,bool down,double x,double y){
        if(place!=Place::WestLake||!controls.focused||crossing.busy())return false;
        if(display.help){
            if(!down&&b==GLFW_MOUSE_BUTTON_LEFT){display.help=false;boundary();invalidate();}
            return true;
        }
        if(down&&menuButton>=0){
            // A simultaneous wind gesture cancels a pending menu click.
            if(b!=menuButton)menuHeld=-1;
            return true;
        }
        if(down&&!pointerLocked&&!controls.left&&!controls.right){
            int hit=menuHit(x,y);
            if(hit>=0){
                menuHeld=hit;menuButton=b;menuStart={float(x),float(y)};
                controls.clearPointer();pressCandidate.cancel();
                if(b==GLFW_MOUSE_BUTTON_LEFT){
                    if(heldRight)menuHeld=-1;
                    else if(hit>=lakeUI::Dusk)lakeAction(hit);
                }
                return true;
            }
        }
        if(menuButton<0)return false;
        if(!down&&b==menuButton){
            if(menuHeld>=lakeUI::Dusk)menuDrag(x,y);
            int id=menuHeld;
            menuHeld=menuButton=-1;
            if(id>0&&id<lakeUI::Dusk&&id==menuHit(x,y)&&b==GLFW_MOUSE_BUTTON_LEFT&&
                distance(menuStart,vec2(x,y))<=ShortPress::radius)lakeAction(id);
        }
        return true;
    }
