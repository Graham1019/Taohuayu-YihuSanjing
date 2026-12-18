// Read only the bounded numeric fields emitted by postcard(). Camera profiles
// contain no file references and can never select code, shaders or resources.
namespace {
struct Negative {
    std::string source;
    [[noreturn]] static void bad(const std::string& message){
        throw std::invalid_argument("Unsupported West Lake photo profile: "+message);
    }
    explicit Negative(const fs::path& path){
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        auto count=file.tellg();
        if(count<100||count>131072)bad("file size");
        source.resize(std::size_t(count));
        if(!file.seekg(0).read(source.data(),count))bad("read");
        if(field("place")!="\"westlake\""||field("west_lake_seed")!=std::to_string(wl::seed)
           ||(field("profile_version")!="1"&&field("profile_version")!="2"&&field("profile_version")!="3"&&field("profile_version")!="4"&&field("profile_version")!="5"&&field("profile_version")!="6"&&field("profile_version")!="7"&&field("profile_version")!="8"))bad("scene or version");
    }
    // Our writer uses one property per line, including for nested arrays.
    std::string field(const std::string& key) const {
        auto needle="\""+key+"\": ";
        auto first=source.find(needle);
        if(first==std::string::npos)bad(key);
        first+=needle.size();
        auto last=source.find_first_of("\r\n",first);
        if(last==std::string::npos||last<=first)bad(key);
        if(source[last-1]==',')--last;
        return source.substr(first,last-first);
    }
    std::vector<float> values(const std::string& key,int count)const{
        std::string text=field(key);
        for(auto& ch:text)if(ch=='['||ch==']'||ch==',')ch=' ';
        std::istringstream stream(text);
        std::vector<float> result;
        for(;;){
            stream>>std::ws;
            if(stream.eof())break;
            // Float extraction may report ERANGE and set failbit for a
            // perfectly valid subnormal left by a long weather transition.
            double x=0;
            if(!(stream>>x)||!std::isfinite(x)||std::abs(x)>1000000||result.size()>=1024)bad(key);
            result.push_back(static_cast<float>(x));
        }
        if(count>=0&&int(result.size())!=count)bad(key);
        return result;
    }
    float number(const std::string& key,float low,float high)const{
        auto v=values(key,1)[0];
        if(v<low||v>high)bad(key);
        return v;
    }
    int axis(const std::string& key)const{
        auto v=number(key,0,3);if(v!=std::floor(v))bad(key);return int(v);
    }
    bool flag(const std::string& key)const{
        auto v=field(key);
        if(v=="true")return true;
        if(v=="false")return false;
        bad(key);
    }
    glm::vec3 triple(const std::string& key)const{
        auto v=values(key,3);
        return {v[0],v[1],v[2]};
    }
    glm::vec4 weights(const std::string& key)const{
        auto v=values(key,4);float sum=0;
        for(auto x:v){if(x<-.0001f||x>1.0001f)bad(key);sum+=x;}
        if(std::abs(sum-1.f)>.002f)bad(key);
        return {v[0],v[1],v[2],v[3]};
    }
};
}
void photoWindow(Options& o){
    Negative p(o.restore);
    auto s=p.values("size",2);
    for(float v:s)if(v<1||v>8192||v!=std::floor(v))p.bad("size");
    o.width=int(s[0]);o.height=int(s[1]);o.msaa=int(p.number("samples",0,4));o.eco=p.flag("eco");
}
void recoverLake(const fs::path& file,Frame& frame,Controls& controls,Clock& clock,Seasons& seasons,Wind& wind){
    Negative p(file);
    auto& w=*frame.west;auto& a=w.weather;auto& b=w.cruise;
    const auto version=p.field("profile_version")[0]-'0';
    w.visitors=version>=6&&p.flag("bridge_visitors");
    auto id=p.field("last_bookmark");
    if(id.size()<3||id.size()>80||id.front()!='"'||id.back()!='"')p.bad("bookmark");
    w.setView(id.substr(1,id.size()-2),controls);
    auto& view=controls.camera;
    view.eye=p.triple("eye_m");
    if(glm::length(view.eye)>12000||view.eye.y<.05f)p.bad("camera");
    auto lens=p.values("lens_radians",2);
    view.yaw=lens[0];view.pitch=lens[1];view.fov=p.number("vertical_fov_degrees",1,170);
    if(version>=7&&wl::plateIndex(w.current)>=0)view.fov=p.number("plate_fov_degrees",1,118);
    else if(view.fov>118)p.bad("vertical_fov_degrees");
    if(std::abs(view.pitch)>1.571f)p.bad("pitch");
    frame.focus=p.number("focus_m",0,30000);frame.aperture=p.number("aperture",0,9);
    frame.exposure=p.number("exposure",.05f,8);
    frame.pigment=p.flag("pigment");frame.transmission=p.flag("transmission");w.grey=p.flag("grey");
    controls.paused=true;
    controls.mode=p.flag("walking")?Controls::Mode::Walk:Controls::Mode::Flight;
    controls.approach=p.number("foot_height",-100,4500);
    seasons.destination=p.axis("season_target");
    seasons.transition=p.number("season_progress",0,1);
    seasons.weights=p.weights("season_weights");seasons.before=p.weights("season_from");
    clock.time=p.number("time_s",0,1000000);clock.bloom=p.number("bloom_s",-1,1000000);
    a.sky=p.axis("sky_id");a.hour=p.axis("time_of_day_id");
    a.clearing=version>=7&&p.flag("snow_clearing");
    if(a.clearing&&a.sky!=3)p.bad("snow_clearing");
    a.twilight=version>=6?p.number("evening_target",-1,1):-1.f;
    if(a.twilight<0&&a.twilight!=-1)p.bad("evening_target");
    a.cover=p.weights("weather_weights");a.light=p.weights("light_weights");
    a.wet=p.number("wetness",0,1.001f);a.snow=p.number("snowpack",0,1.001f);
    a.windSpeed=p.number("mean_wind_m_s",0,50);a.visibility=p.number("extinction_scale",.01f,20);
    if(version>=2){
        auto travel=p.triple("advection_m");a.gust=glm::dvec2(travel);a.fetch=travel.z;
    }else a.fetch=a.windSpeed*clock.time;
    wind.restoreGust(p.triple("wind_m_s"));
    b.distance=p.number("vessel_m",0,b.metres.back()+.01f);
    b.paddle=p.number("paddle_phase",0,1000000);b.speed=p.number("vessel_speed",-9,9);
    b.aboard=p.flag("aboard");
    auto route=p.values("voyage",4);
    b.yawOffset=route[0];b.elapsed=route[1];b.direction=route[2];b.automatic=route[3]>0;
    if(std::abs(b.direction)!=1.f||b.elapsed<0)p.bad("voyage");
    if(version>=3){
        auto seat=p.triple("seat");
        b.facing=seat.x;b.turn=seat.y;b.previousDrive=seat.z;
        if(std::abs(b.facing)!=1.f||b.turn<0||b.turn>3.142f||std::abs(b.previousDrive)>1)p.bad("seat");
    }else{
        b.facing=std::cos(b.yawOffset)<0?-1.f:1.f;
        b.turn=b.facing<0?3.14159265f:0;b.yawOffset-=b.turn;
    }
    b.sample();
    w.catAge=version>=4?p.number("cat_age_s",0,13):12;
    w.bellAge=p.number("bell_age_s",0,1000000);
    w.trail={};
    if(version>=8){
        w.trail.phase=std::min(.999999999,double(p.number("gait_phase",0,1)));
        w.trail.right=p.flag("right_print");
        auto prints=p.values("footprints_xyz_toe_side_snow_wet",-1);
        if(prints.size()>8*wl::Trail::capacity||prints.size()%8)p.bad("footprint count");
        for(size_t i=0;i<prints.size();i+=8){
            const auto* q=prints.data()+i;
            wl::Footfall mark{{q[0],q[1],q[2]},{q[3],q[4]},q[5],q[6],q[7]};
            if(std::abs(q[0])>10000||q[1]<-1||q[1]>4800||std::abs(q[2])>10000||
               std::abs(glm::length(mark.axis)-1.f)>.002f||std::abs(q[5])!=1||
               q[6]<0||q[6]>1||q[7]<0||q[7]>1)p.bad("footprint");
            w.trail.stamps.push_back(mark);
        }
    }
    auto taps=p.values("ripples_x_z_age_strength",-1);
    if(taps.size()>4*8||taps.size()%4)p.bad("rings");
    w.rings.clear();
    for(std::size_t i=0;i<taps.size();i+=4){
        if(taps[i+2]<0||taps[i+2]>4||std::abs(taps[i+3])>2)p.bad("ripple");
        w.rings.emplace_back(taps[i],taps[i+1],taps[i+2],taps[i+3]);
    }
    w.finMarks.clear();
    if(version>=5){
        auto contacts=p.values("dorsal_x_z_age_strength",-1);
        if(contacts.size()>40||contacts.size()%4)p.bad("dorsal ripple count");
        for(size_t i=0;i<contacts.size();i+=4){
            if(contacts[i+2]<0||contacts[i+2]>2.5f||contacts[i+3]<0||contacts[i+3]>1)p.bad("dorsal ripple");
            w.finMarks.emplace_back(contacts[i],contacts[i+1],contacts[i+2],contacts[i+3]);
        }
    }
    auto state=p.values("shoal_x_z_vx_vz_length_depth_phase",int(7*w.fish.size()));
    for(std::size_t j=0;j<w.fish.size();++j){
        const float* v=&state[j*7];
        auto& fish=w.fish[j];
        fish={{v[0],v[1]},{v[2],v[3]},v[4],v[5],v[6]};
        if(glm::distance(w.shoal,fish.p)>10||fish.length<=0||fish.length>2||glm::length(fish.v)>8)p.bad("fish");
    }
    auto alarm=p.triple("startle");w.disturbance=glm::vec2(alarm);w.scare=alarm.z;
    w.animate(float(clock.time));
}
