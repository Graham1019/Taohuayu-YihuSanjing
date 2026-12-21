    // Reproducible off-screen lens sheets. This uses the public renderer,
    // actual full-size back buffer and exactly the same materials as live play.
    // It is intentionally separate from every FPS or live demonstration run.
    void survey(){
        fs::create_directories(opt.survey);
        std::ofstream csv(opt.survey/"stations.csv");
        csv.exceptions(std::ios::badbit|std::ios::failbit);
        csv<<"frame,bookmark,seed,spring,summer,autumn,winter,weather,hour,study,sim_s,width,height,msaa,quality,eye_x,eye_y,eye_z,longitude,latitude,dir_x,dir_y,dir_z,fov_y,near,far,draws,instances,triangles,shadow_size,reflection_width,reflection_height,hour_from,light_elapsed_s,light_noon,light_sunset,light_night,light_dawn,focus_m,aperture,bridge_visitors,evening_target,snow_clearing,extinction_scale,sun_x,sun_y,sun_z\n";
        csv<<std::setprecision(11);
        auto& w=*west;
        struct Shot {std::string name,id;int season=-1,sky=-1,hour=-1,study=0,toHour=-1,toWeather=-1;float skyTime=0,time=3.125f,track=0,lightTime=0,focus=0,evening=-1,haze=-1;bool visitors=true,clearing=false;wl::View custom;};
        std::vector<Shot> frames;
        if(!opt.slate.empty()){
            std::ifstream file(opt.slate);
            if(!file)throw std::invalid_argument("Missing lake survey list");
            std::string row;
            while(std::getline(file,row)){
                if(row.empty()||row[0]=='#')continue;
                std::istringstream line(row);Shot s;
                if(!(line>>s.name>>s.id>>s.season>>s.sky>>s.hour>>s.study>>s.time)||
                    s.name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos||
                    s.time<0||s.time>100000||s.season>3||s.sky>3||s.hour>3||s.study<0||s.study>1)
                    throw std::invalid_argument("Invalid survey row "+row);
                if(s.id=="@"){
                    auto& v=s.custom;v.id=s.name;
                    if(!(line>>v.eye.x>>v.eye.y>>v.eye.z>>v.target.x>>v.target.y>>v.target.z>>v.fov)||
                        v.fov<1||v.fov>130||distance(v.eye,v.target)<.01f)
                        throw std::invalid_argument("Invalid optical station");
                }
                std::string cue;
                bool tracked=false;
                while(line>>cue){
                    if(cue=="track"&&!tracked&&line>>s.track&&s.track>=0&&s.track<=1){
                        tracked=true;
                    }else if(cue=="focus"&&s.focus==0&&line>>s.focus&&s.focus>=.09f&&s.focus<=focusLimit()){
                        // Use the same lens as the C key; reset on every new still.
                    }else if(cue=="empty"&&s.visitors){
                        s.visitors=false;
                    }else if(cue=="clearing"&&!s.clearing&&s.sky==3){
                        s.clearing=true;
                    }else if(cue=="haze"&&s.haze<0&&line>>s.haze&&s.haze>=.22f&&s.haze<=2.6f){
                        // Independent optical depth, matching the observer's fog buttons.
                    }else if(cue=="evening"&&s.evening<0&&s.toHour<0&&line>>s.evening&&s.evening>=0&&s.evening<=1){
                        // A stationary hour still permits the wind and boats to move.
                    }else if(cue=="weather-to"&&s.toHour<0&&s.sky>=0&&s.toWeather<0&&line>>s.toWeather>>s.skyTime&&
                             s.toWeather>=0&&s.toWeather<=3&&s.skyTime>=0&&s.skyTime<=180&&s.skyTime<=s.time){
                        // Integrate the real precipitation and wetness reservoirs.
                    }else if(cue=="hour-to"&&s.toWeather<0&&s.evening<0&&s.hour>=0&&s.toHour<0&&line>>s.toHour>>s.lightTime&&
                             s.toHour>=0&&s.toHour<=3&&s.lightTime>=0&&s.lightTime<=10&&s.lightTime<=s.time){
                        // Pre-roll light with the same relaxation as a live key change.
                    }else throw std::invalid_argument("Invalid lens or time transition: "+row);
                }
                frames.push_back(s);
            }
        }else{
            for(const auto& v:w.model.views){
                Shot s;s.id=s.name=v.id;s.study=opt.grey;
                s.season=opt.seasonSet?opt.season:-1;
                s.sky=opt.weather;s.hour=opt.hour;
                frames.push_back(s);
            }
        }
        const auto initialFish=w.fish;
        const auto initialBoat=w.cruise;
        std::ofstream weatherData;
        for(auto& shot:frames){
            glfwPollEvents();
            if(glfwWindowShouldClose(window))break;
            w.fish=initialFish;w.finMarks.clear();w.cruise=initialBoat;w.site=2;
            if(shot.id=="@"){
                w.cruise.aboard=w.cruise.automatic=false;
                w.current.clear();
                auto v=shot.custom;controls.camera.look(v.eye,v.target,v.fov);
            }else w.setView(shot.id,controls,false);
            if(shot.track>0)controls.camera=wl::glide(shot.id=="@"?shot.custom:w.views.at(shot.id),shot.track);
            seasons.set(2,true);w.weather.set(0,0,true);
            w.weather.visibility=1.f;
            if((opt.intent||!opt.slate.empty())&&shot.id!="@"){
                int i=wl::plateIndex(shot.id);
                if(i>=0)w.applyPlate(i,seasons,true);
                else w.effect(w.site,seasons,true);
            }
            if(shot.season>=0)seasons.set(shot.season,true);
            w.weather.set(shot.sky,shot.hour,true);
            const int from=w.weather.hour;
            w.visitors=shot.visitors;
            if(shot.clearing)w.weather.flurries(true);
            if(shot.haze>=0)w.weather.visibility=shot.haze;
            if(shot.evening>=0)w.weather.evening(shot.evening,true);
            w.weather.fetch=(shot.time-shot.lightTime-shot.skyTime)*w.weather.windSpeed;
            if(shot.toWeather>=0){
                w.weather.set(shot.toWeather,-1);
                int ticks=std::max(1,int(std::ceil(shot.skyTime*60)));
                for(int j=0;j<ticks;++j)w.weather.step(double(shot.skyTime)/ticks,seasons.weights);
                if(!weatherData.is_open()){
                    weatherData.exceptions(std::ios::badbit|std::ios::failbit);
                    weatherData.open(opt.survey/"climate.csv");
                    weatherData<<"frame,from,to,elapsed,clear,rain,mist,falling,pack,wet\n"<<std::setprecision(9);
                }
                weatherData<<shot.name<<','<<shot.sky<<','<<shot.toWeather<<','<<shot.skyTime;
                for(int j=0;j<4;++j)weatherData<<','<<w.weather.cover[j];
                weatherData<<','<<w.weather.snow<<','<<w.weather.wet<<'\n';
            }
            if(shot.toHour>=0){
                w.weather.set(-1,shot.toHour);
                int ticks=std::max(1,int(std::ceil(shot.lightTime*60)));
                for(int j=0;j<ticks;++j)w.weather.step(double(shot.lightTime)/ticks,seasons.weights);
            }
            // Advance the live shoal with bounded timesteps; other subjects
            // have analytic poses. Cap very late stills at a 30 s pre-roll.
            float span=std::min(shot.time,30.f);
            int n=std::max(1,int(std::ceil(span*60)));
            for(int j=1;j<=n;++j)w.stepFish(span/n,shot.time-span+span*j/n);
            w.grey=shot.study;clock.time=shot.time;w.animate(shot.time);
            focusOn=shot.focus>0;focusPlane=shot.focus;
            composeFrame(0,0);frame.pointer={};frame.hideSelection=true;
            auto stat=renderer.draw(frame,world(),wind);
            auto& e=frame.camera.eye;vec3 d=frame.camera.forward();auto gps=wl::toWGS(wl::xz(e));
            csv<<shot.name<<','<<shot.id<<','<<wl::seed<<',';
            for(int i=0;i<4;i++)csv<<seasons.weights[i]<<',';
            csv<<w.weather.sky<<','<<w.weather.hour<<','<<w.grey<<','<<frame.seconds<<','<<frame.width<<','<<frame.height<<','
                <<stat.samples<<','<<(opt.eco?"balanced":"art")<<','<<e.x<<','<<e.y<<','<<e.z<<','<<gps.x<<','<<gps.y<<','
                <<d.x<<','<<d.y<<','<<d.z<<','<<frame.camera.fov<<','<<wl::nearClip(e.y)<<','<<wl::farClip<<','
                <<stat.draws<<','<<stat.mainPass.instances<<','<<stat.triangles<<','<<stat.shadowSize<<','
                <<stat.reflectW<<','<<stat.reflectH<<','<<from<<','<<shot.lightTime;
            for(int i=0;i<4;++i)csv<<','<<w.weather.light[i];
            csv<<','<<frame.focus<<','<<frame.aperture<<','<<w.visitors<<','<<w.weather.twilight<<','<<w.weather.clearing<<','<<w.weather.visibility
                <<','<<frame.sun.x<<','<<frame.sun.y<<','<<frame.sun.z<<'\n';
            saveFrame(opt.survey/(shot.name+".ppm"),frame.width,frame.height);
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Lake survey failed "+shot.name);
            glfwSwapBuffers(window);
        }
        std::cout<<"West Lake optical stations "<<frames.size()<<" GL_errors=0"<<std::endl;
    }
