// Optional reproducible demonstrations: only visitor inputs, never a direct
// change of world, time, wind, particle, camera or light. Wall-clock seconds,
// top-left normalized coordinates. Native callbacks use the same handlers.
struct InputTrack {
    struct Cue { double at; std::string action; double x,y; };
    std::vector<Cue> cues;
    std::size_t next=0;
    double lag=0;
    explicit InputTrack(const fs::path& path){
        if(path.empty())return;
        std::ifstream file(path);
        if(!file)throw std::runtime_error("Cannot open visitor input track");
        std::string row;
        while(std::getline(file,row)){
            if(row.empty()||row[0]=='#')continue;
            Cue c{};
            std::istringstream line(row);
            if(!(line>>c.at>>c.action>>c.x>>c.y)||!std::isfinite(c.at)||!std::isfinite(c.x)||
                !std::isfinite(c.y)||c.at<0||(!cues.empty()&&c.at<cues.back().at)||
                std::abs(c.x)>2000||std::abs(c.y)>2000||cues.size()>=120000)
                throw std::runtime_error("Bad visitor input track");
            if(c.action!="move"&&c.action!="button"&&c.action!="key"&&c.action!="wheel"&&
               c.action!="gust"&&c.action!="mark"&&c.action!="await")throw std::runtime_error("Unsupported visitor action");
            if(c.action=="button"&&((c.x!=0&&c.x!=1)||(c.y!=0&&c.y!=1)))
                throw std::runtime_error("Button track values must be 0 or 1");
            cues.push_back(c);
        }
    }
    template<class Visitor> void update(double t,Visitor& visitor){
        auto& c=visitor.controls;
        while(next<cues.size()&&cues[next].at+lag<=t){
            const auto& e=cues[next];
            // Optional synchronization barrier for software GL smoke tests.
            // Ordinary recordings use only absolute real-time visitor input.
            if(e.action=="await"){
                if(!visitor.validImage()||visitor.crossing.busy()||visitor.crossing.serial<e.x)return;
                lag=t-e.at;
                ++next;
                return;
            }
            ++next;
            if(e.action=="move")visitor.motion(e.x*c.width,e.y*c.height);
            else if(e.action=="key")visitor.key(int(e.x),e.y?GLFW_PRESS:GLFW_RELEASE);
            else if(e.action=="wheel")visitor.wheel(e.x);
            else if(e.action=="button"){
                if(e.x==1&&!visitor.opt.hidden)throw std::runtime_error("Replayed pointer capture requires --hidden");
                visitor.button(int(e.x),e.y?GLFW_PRESS:GLFW_RELEASE,visitor.pointerX,visitor.pointerY);
            }else if(e.action=="gust"&&c.right)visitor.motion(c.x+e.x*c.width,c.y+e.y*c.height);
            else if(e.action=="mark"){
                visitor.event("mark "+std::to_string(int(e.x)));
                visitor.mark=int(e.x);
                if(visitor.west&&std::getenv("WL_TRAIL_TRACE")){
                    const auto& path=visitor.west->trail;
                    const auto weight=path.stamps.empty()?0.f:path.stamps.back().pressure;
                    visitor.event("trail "+std::to_string(visitor.mark)+" "+std::to_string(path.serial)+
                        " "+std::to_string(path.stamps.size())+" "+std::to_string(weight));
                }
            }
        }
    }
};
