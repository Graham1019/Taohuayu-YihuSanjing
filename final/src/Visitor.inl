    // Input ownership is decided before the camera or wind consumes deltas.
    void season(int i){
        if(!world().island)return;
        seasons.set(i);controls.paused=false;if(i!=0)bloomPending=false;
        display.lighting=0;
        const char32_t* names[]={U"春   /   桃风",U"夏   /   听荷",U"秋   /   暮照",U"冬   /   初雪"};
        notify(names[i],3.24);event("season "+std::to_string(i));
    }
    void blossom(bool restart){
        controls.paused=false;
        if(world().island&&(seasons.destination!=0||seasons.transition<1)){
            if(!bloomPending){
                seasons.set(0);bloomPending=true;
                clock.bloom=-1;wind.reset(world().layout.flowers);
                notify(U"正值归春    ·    随后花开",3.24);event("bloom queued");
            }
        }else if(restart){
            replay();notify(U"重放花期");
        }else{
            if(clock.bloom<0)notify(U"从岸边，开到林深处");
            else if(clock.bloom>=world().layout.lastBloom)notify(U"已至盛花    ·    R 重播");
            clock.start();event("bloom");
        }
    }
    float focusLimit()const{return place==Place::WestLake?wl::farClip:220.f;}
    void focus(){
        if(!validImage())return;
        int x=frame.width/2,y=frame.height/2;
        float z=renderer.readDepth(x,y);
        auto p=unproject(frame,x,y,z);
        focusPlane=clamp(dot(p-frame.camera.eye,frame.camera.forward()),.09f,focusLimit());
        focusOn=true;
    }
    bool touch(double x,double y){
        if(!drawn||(!world().island&&place!=Place::WestLake)||controls.paused||crossing.busy())return false;
        // Guided taps refer to the previous swap, ordinary taps also require
        // an unchanged lens (validated on both edges by pixel()).
        auto at=mapCursor(x,y,controls.width,controls.height,frame.width,frame.height);
        if(!at)return false;
        int px=at.x,py=at.y;
        bool water=false;
        float depth=renderer.readDepth(px,py,&water);
        if(!water||depth>=1.f)return false;
        // The winning pixel's depth yields the nearest material on this exact ray.
        auto p=unproject(frame,px,py,depth);
        vec2 location(p.x,p.z);
        if(place==Place::WestLake){
            if(!std::isfinite(p.y)||abs(p.y)>.064f||distance(p,frame.camera.eye)>54.f)return false;
            event("westlake tap "+std::to_string(p.x)+" "+std::to_string(p.z));
            return west->water(location);
        }
        if(!std::isfinite(p.y)||distance(p,frame.camera.eye)>12.f||
            std::abs(p.y-lakeHeight(location,frame.seconds,frame.hand))>.024f||
            world().island->surface(p.x,p.z)>=p.y-.005f||
            !world().island->lineOfSight(frame.camera.eye,p))return false;
        if(!wind.touch(location))return false;
        event("tap "+std::to_string(p.x)+" "+std::to_string(p.z));
        return true;
    }
    void button(int b,int action,double x,double y,bool shiftModifier=false){
        if(b!=GLFW_MOUSE_BUTTON_LEFT&&b!=GLFW_MOUSE_BUTTON_RIGHT)return;
        const bool down=action==GLFW_PRESS,gust=b==GLFW_MOUSE_BUTTON_RIGHT;
        if(gust)heldRight=down;
        if(!pointerLocked)point(x,y);
        if(menuInput(b,down,x,y))return;
        if(down)endLakeTour();
        if(!gust&&heldRight){
            pressCandidate.cancel();controls.left=false;
            return;
        }
        if(!controls.focused||display.help||crossing.busy()){
            pressCandidate.cancel();
            if(!down){
                if(gust){controls.right=false;cursor(false);}
                else controls.left=false;
            }
            return;
        }
        if(touring){if(!down)return;endTour();}
        if(gust){
            pressCandidate.cancel();
            if(down){
                cursor(true);nativePointer(x,y);
            }
        }else if(down&&!controls.right){
            if(controls.left)return;
            pressCandidate.cancel();
            if(shiftModifier||heldShift)controls.shift=true;
            if(!controls.shift&&requested<0&&place!=Place::Stress){
                Pixel at=pixel(x,y);
                if(at){
                    double start=glfwGetTime();
                    event("press probe");
                    auto kind=renderer.pick(at);
                    pressCandidate.begin(kind,epoch,start,x,y);
                    event("press hit "+std::to_string(int(kind))+" px "+std::to_string(at.x)+" "+std::to_string(at.y));
                }
            }
        }else if(!down&&pressCandidate.pending()){
            double now=glfwGetTime();
            Pixel at=pixel(x,y);
            if(at&&controls.left&&!controls.right&&!controls.shift&&!shiftModifier&&!heldShift&&requested<0&&
                    pressCandidate.eligible(epoch,now,x,y)){
                event("release probe");
                auto hit=pressCandidate.finish(renderer.pick(at),epoch,now,x,y);
                if(hit==Pick::Stone||hit==Pick::Teapot)requestPassage(at,hit);
                else if(hit==Pick::Book&&place==Place::WestLake){event("book opened");lakeAction(lakeUI::Map);}
                else if(hit==Pick::Lake)touch(x,y);
                else if(hit==Pick::Sky&&place==Place::WestLake&&distance(west->cat,controls.camera.eye)<4.2f){
                    auto p=unproject(frame,at.x,at.y,renderer.readDepth(at.x,at.y));
                    if(distance(p,west->cat)<.097f||(distance(wl::xz(p),wl::xz(west->cat))<.274f&&
                        p.y>west->cat.y-.262f&&p.y<west->cat.y+.061f))greetCat();
                }
                else if(hit==Pick::Sky&&place==Place::WestLake&&distance(west->bell,controls.camera.eye)<34.f){
                    auto p=unproject(frame,at.x,at.y,renderer.readDepth(at.x,at.y));
                    if(distance(wl::xz(p),wl::xz(west->bell))<1.22f&&abs(p.y-west->bell.y)<1.82f)
                        lakeAction(lakeUI::Bell);
                }
            }
            pressCandidate.cancel();
        }
        if(!crossing.busy())controls.button(gust,down,x,y);
        if(gust&&!down){
            cursor(false);
            if(!opt.hidden){nativePointer(x,y);point(x,y);}
        }
        event("button "+std::to_string(b)+" "+std::to_string(action));
    }
    void motion(double x,double y){
        point(x,y);
        if(menuButton>=0){
            if(distance(menuStart,vec2(x,y))>ShortPress::radius)menuHeld=-1;
            return;
        }
        if(touring||!controls.focused||display.help||crossing.busy())return;
        if(firstRelative){
            if(std::abs(x-controls.x)>.18*controls.width||std::abs(y-controls.y)>.18*controls.height)controls.sampled=false;
            firstRelative=false;
        }
        if(pressCandidate.within(x,y))return;
        controls.motion(x,y);
    }
    void wheel(double value){
        if(!controls.focused||display.help||crossing.busy())return;
        if(menuHit(pointerX,pointerY)>=0)return;
        endLakeTour();
        if(touring)endTour();
        pressCandidate.cancel();controls.scroll+=value;event("wheel "+std::to_string(value));
    }

    void key(int code,int action){
        bool press=action==GLFW_PRESS;
        if(action==GLFW_REPEAT||!controls.focused)return;
        if(code==GLFW_KEY_LEFT_SHIFT||code==GLFW_KEY_RIGHT_SHIFT){
            const unsigned bit=code==GLFW_KEY_LEFT_SHIFT?1u:2u;
            heldShift=press?heldShift|bit:heldShift&~bit;
        }
        if(press)event("key "+std::to_string(code));
        if(press&&code==GLFW_KEY_ESCAPE){boundary();glfwSetWindowShouldClose(window,1);return;}
        if(press&&(code==GLFW_KEY_M||code==GLFW_KEY_MINUS||code==GLFW_KEY_EQUAL||
                   code==GLFW_KEY_KP_SUBTRACT||code==GLFW_KEY_KP_ADD)){
            if(code==GLFW_KEY_M)audio.toggleMute();
            else audio.adjust(code==GLFW_KEY_MINUS||code==GLFW_KEY_KP_SUBTRACT?-.08f:.08f);
            notify(!audio.ready()?U"未连接音频设备":audio.muted()?U"环境音已静音":U"环境音量",1.6);
            return;
        }
        if(crossing.busy()){
            if(!press)controls.cancelAll();
            return;
        }
        if(press)pressCandidate.cancel();
        if(press&&code==GLFW_KEY_F1){
            if(touring)endTour();
            boundary();invalidate();display.clean=false;display.help=!display.help;
            display.statistics=false;return;
        }
        if(display.help)return;
        if(press&&lakeKey(code))return;
        if(press&&(code==GLFW_KEY_F4||code==GLFW_KEY_F9)){
            if(touring)endTour();else startTour(code==GLFW_KEY_F9);
            return;
        }
        if(press&&code==GLFW_KEY_K){qualityToggle=!qualityToggle;return;}
        if(press&&code==GLFW_KEY_H){display.clean=!display.clean;return;}
        if(press&&code==GLFW_KEY_X){savePhoto=true;return;}
        if(press&&code==GLFW_KEY_F2){display.clean=false;display.statistics=!display.statistics;return;}
        if(touring){if(!press)return;endTour();}
        switch(code){
        case GLFW_KEY_W:controls.forward=press;break;
        case GLFW_KEY_S:controls.back=press;break;
        case GLFW_KEY_A:controls.west=press;break;
        case GLFW_KEY_D:controls.east=press;break;
        case GLFW_KEY_E:controls.lift=press;break;
        case GLFW_KEY_Q:controls.lower=press;break;
        case GLFW_KEY_LEFT_SHIFT:case GLFW_KEY_RIGHT_SHIFT:
            controls.shift=heldShift!=0;
            break;
        }
        if(!press)return;
        if(code==GLFW_KEY_1){
            requested=place==Place::Stress?0:-1;display.statistics=false;
            if(place!=Place::Stress){choose(1);notify(place==Place::Grove?U"桃花林":U"桃花屿",1.25);}
        }
        else if(code>=GLFW_KEY_0&&code<=GLFW_KEY_9)choose(code-GLFW_KEY_0);
        else if(code==GLFW_KEY_COMMA||code==GLFW_KEY_PERIOD)choose(code==GLFW_KEY_COMMA?10:11);
        else if(code==GLFW_KEY_Y&&place==Place::Islet){
            boundary();choose(23);
            auto target=potCenter();
            controls.camera.look(target+vec3(.294f,.273f,.385f),target+vec3(-.026f,.008f,.023f),41.f);
            controls.closeUp=true;notify(U"轻点青瓷壶    ·    入西湖");
        }
        else if(code==GLFW_KEY_N&&world().island){choose(26);if(seasons.destination!=1)season(1);}
        else if(code==GLFW_KEY_I&&world().island){
            boundary();choose(13);controls.arrive(*world().island,false);
        }
        else if((code==GLFW_KEY_G||code==GLFW_KEY_J)&&place!=Place::Stress){
            if(place==Place::Grove&&code==GLFW_KEY_J)return;
            boundary();invalidate();focusOn=false;controls.closeUp=false;
            if(place==Place::Grove)controls.arriveGrove(world());
            else controls.arrive(*world().island,code==GLFW_KEY_J);
            notify(U"沿径漫步    ·    左拖环顾   W 前行   V 飞行");
        }
        else if(code==GLFW_KEY_V&&place!=Place::Stress){
            boundary();controls.mode=Controls::Mode::Flight;controls.closeUp=false;
            notify(U"自由飞行    ·    E 升   Q 降   G 落地");
        }
        else if(code==GLFW_KEY_F&&world().island&&canRest()){
            boundary();focusOn=false;
            if(controls.mode==Controls::Mode::Rest)controls.stand();
            else{controls.rest(*world().island);notify(U"檐下听风");}
        }
        else if(code==GLFW_KEY_B||code==GLFW_KEY_R)blossom(code==GLFW_KEY_R);
        else if(code==GLFW_KEY_TAB)season((seasons.destination+1)%4);
        else if(code>=GLFW_KEY_F5&&code<=GLFW_KEY_F8)season(code-GLFW_KEY_F5);
        else if(code==GLFW_KEY_HOME){
            boundary();controls.paused=false;wind.reset(world().layout.flowers);
            clock={};seasons.set(0,true);bloomPending=false;
            frame.pigment=frame.transmission=true;display.lighting=0;notify(U"春初    ·    B 唤花");
        }
        else if(code==GLFW_KEY_SPACE){controls.paused=!controls.paused;boundary(true);}
        else if(code==GLFW_KEY_C){
            if(focusOn)focusOn=false;
            else focus();
        }
        else if(code==GLFW_KEY_LEFT_BRACKET||code==GLFW_KEY_RIGHT_BRACKET){
            if(!focusOn)focus();
            focusPlane=clamp(focusPlane*(code==GLFW_KEY_LEFT_BRACKET?.88f:1.13636f),.09f,focusLimit());
        }
        else if(code==GLFW_KEY_F3){
            unsigned n=place==Place::Stress?unsigned(world().layout.trees.size()):0u;
            requested=n<24?24:n<64?64:n<128?128:n<256?256:n<512?512:0;
            display.statistics=requested!=0;display.clean=false;
            notify(requested?U"林场压力测试    ·    1 返回原景":U"返回原景");
        }else if(code==GLFW_KEY_P)frame.pigment=!frame.pigment;
        else if(code==GLFW_KEY_T)frame.transmission=!frame.transmission;
        else if(code==GLFW_KEY_L)display.lighting=(display.lighting+1)%4;
    }
