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
    void focus(){
        if(!drawn)return;
        int x=frame.width/2,y=frame.height/2;
        float z=renderer.readDepth(x,y);
        auto p=unproject(frame,x,y,z);
        focusPlane=clamp(dot(p-frame.camera.eye,frame.camera.forward()),.09f,220.f);
        focusOn=true;
    }
    bool touch(double x,double y){
        if(!drawn||!world().island||controls.paused||controls.width<1||controls.height<1)return false;
        int px=int(std::floor(x*frame.width/controls.width));
        int py=frame.height-1-int(std::floor(y*frame.height/controls.height));
        bool water=false;
        float depth=renderer.readDepth(px,py,&water);
        if(!water||depth>=1.f)return false;
        // The winning pixel's depth yields the nearest material on this exact ray.
        auto p=unproject(frame,px,py,depth);
        vec2 location(p.x,p.z);
        if(!std::isfinite(p.y)||distance(p,frame.camera.eye)>12.f||
            std::abs(p.y-lakeHeight(location,frame.seconds,frame.hand))>.024f||
            world().island->surface(p.x,p.z)>=p.y-.005f||
            !world().island->lineOfSight(frame.camera.eye,p))return false;
        if(!wind.touch(location))return false;
        event("tap "+std::to_string(p.x)+" "+std::to_string(p.z));
        return true;
    }
    void button(int b,int action,double x,double y){
        if(!controls.focused||display.help||(b!=GLFW_MOUSE_BUTTON_LEFT&&b!=GLFW_MOUSE_BUTTON_RIGHT))return;
        bool down=action==GLFW_PRESS, gust=b==GLFW_MOUSE_BUTTON_RIGHT;
        if(touring){if(!down)return;endTour();}
        if(gust){
            armed=false;
            if(down){cursor(true);glfwGetCursorPos(window,&x,&y);}
        }else if(down&&!controls.right){
            armed=!controls.shift;
            originX=x;originY=y;pressTime=glfwGetTime();
        }else if(!down&&armed){
            if(controls.left&&!controls.right&&glfwGetTime()-pressTime<=.28&&std::hypot(x-originX,y-originY)<=4.)
                touch(x,y);
            armed=false;
        }
        controls.button(gust,down,x,y);
        if(gust&&!down)cursor(false);
        event("button "+std::to_string(b)+" "+std::to_string(action));
    }
    void motion(double x,double y){
        if(touring||!controls.focused||display.help)return;
        if(firstRelative){
            if(std::abs(x-controls.x)>.18*controls.width||std::abs(y-controls.y)>.18*controls.height)controls.sampled=false;
            firstRelative=false;
        }
        // Don't rotate the view while testing a short water tap.
        if(armed){
            if(std::hypot(x-originX,y-originY)<=4.)return;
            armed=false;
        }
        controls.motion(x,y);
    }
    void wheel(double value){
        if(!controls.focused||display.help)return;
        if(touring)endTour();
        armed=false;controls.scroll+=value;event("wheel "+std::to_string(value));
    }
    void key(int code,int action){
        bool press=action==GLFW_PRESS;
        if(action==GLFW_REPEAT||!controls.focused)return;
        if(press)event("key "+std::to_string(code));
        if(press&&code==GLFW_KEY_ESCAPE){boundary();glfwSetWindowShouldClose(window,1);return;}
        if(press&&code==GLFW_KEY_F1){
            if(touring)endTour();
            boundary();display.clean=false;display.help=!display.help;
            display.statistics=false;return;
        }
        if(press&&(code==GLFW_KEY_M||code==GLFW_KEY_MINUS||code==GLFW_KEY_EQUAL||
                   code==GLFW_KEY_KP_SUBTRACT||code==GLFW_KEY_KP_ADD)){
            if(code==GLFW_KEY_M)audio.toggleMute();
            else audio.adjust(code==GLFW_KEY_MINUS||code==GLFW_KEY_KP_SUBTRACT?-.08f:.08f);
            notify(!audio.ready()?U"未连接音频设备":audio.muted()?U"环境音已静音":U"环境音量",1.6);
            return;
        }
        if(display.help)return;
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
            controls.shift=press||glfwGetKey(window,code==GLFW_KEY_LEFT_SHIFT?GLFW_KEY_RIGHT_SHIFT:GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS;
            break;
        }
        if(!press)return;
        if(code==GLFW_KEY_1&&(!world().island||requested>0)){
            requested=world().island?-1:0;display.statistics=false;
            if(world().island){choose(1);notify(U"一屿四时",1.25);}
        }
        else if(code>=GLFW_KEY_0&&code<=GLFW_KEY_9)choose(code-GLFW_KEY_0);
        else if(code==GLFW_KEY_COMMA||code==GLFW_KEY_PERIOD)choose(code==GLFW_KEY_COMMA?10:11);
        else if(code==GLFW_KEY_N&&world().island){choose(26);if(seasons.destination!=1)season(1);}
        else if(code==GLFW_KEY_I&&world().island){
            boundary();choose(13);controls.arrive(*world().island,false);
        }
        else if(code==GLFW_KEY_G||code==GLFW_KEY_J){
            if(!world().island){requested=0;return;}
            boundary();focusOn=false;controls.closeUp=false;
            controls.arrive(*world().island,code==GLFW_KEY_J);
            notify(U"沿径漫步    ·    左拖环顾   W 前行   V 飞行");
        }
        else if(code==GLFW_KEY_V&&world().island){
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
            focusPlane=clamp(focusPlane*(code==GLFW_KEY_LEFT_BRACKET?.88f:1.13636f),.09f,220.f);
        }
        else if(code==GLFW_KEY_F3){
            unsigned n=unsigned(world().layout.trees.size());
            requested=n<24?24:n<64?64:n<128?128:n<256?256:n<512?512:0;
            display.statistics=requested!=0;display.clean=false;
            notify(requested?U"林场压力测试    ·    1 返回小岛":U"一屿四时");
        }else if(code==GLFW_KEY_P)frame.pigment=!frame.pigment;
        else if(code==GLFW_KEY_T)frame.transmission=!frame.transmission;
        else if(code==GLFW_KEY_L)display.lighting=(display.lighting+1)%4;
    }
