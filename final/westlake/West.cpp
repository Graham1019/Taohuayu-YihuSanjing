#include "West.hpp"
#include "flora/Flora.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <fstream>
namespace wl {
void winterTender(Model&);
using namespace glm;
namespace {
vec4 axis(int i){vec4 v(0);v[i]=1;return v;}
float follow(double dt,double seconds){return float(-std::expm1(-dt/seconds));}
float sq(vec2 v){return dot(v,v);}
vec2 local(vec2 d,vec2 u){return {dot(d,u),u.x*d.y-u.y*d.x};}
std::vector<unsigned char> paperTexture(){
    // Tileable five-octave value noise, plus short-wave slopes. No external texture.
    constexpr int N=512;
    std::vector<unsigned char> pixels(N*N*4);
    auto noise=[](float x,float y,int size,unsigned salt){
        auto at=[&](int i,int j){
            unsigned n=((i&(size-1))+size*(j&(size-1)))^salt;
            n=(n^(n>>16))*0x7feb352du;n=(n^(n>>15))*0x846ca68bu;
            return float((n^(n>>16))&65535u)*(1.f/65535);
        };
        int i=int(std::floor(x)),j=int(std::floor(y));
        float r=smoothstep(0.f,1.f,x-i),s=smoothstep(0.f,1.f,y-j);
        return mix(mix(at(i,j),at(i+1,j),r),mix(at(i,j+1),at(i+1,j+1),r),s);
    };
    auto slope=[&](float x,float y){
        return noise(x*.125f,y*.125f,64,157)+.56f*noise(x*.25f,y*.25f,128,629)+
            .22f*noise(x*.5f,y*.5f,256,916);
    };
    for(int y=0;y<N;++y)for(int x=0;x<N;++x){
        float f=0,amp=.49f;
        for(int s=8;s<=256;s*=2){
            f+=amp*(noise(x*float(s)/N,y*float(s)/N,s,s+315)-.5f);
            amp*=.536f;
        }
        auto put=[&](int index,float a){pixels[(y*N+x)*4+index]=static_cast<unsigned char>(clamp(a,0.f,1.f)*255+.5f);};
        put(0,.5f+f);put(1,noise(x,y,512,511));
        put(2,.5f+1.48f*(slope(x+1,y)-slope(x-1,y)));
        put(3,.5f+1.48f*(slope(x,y+1)-slope(x,y-1)));
    }
    return pixels;
}
#include "CloudField.inl"
int cell(float x){return int(std::floor(x/16));}
int hashCell(int x,int z){return z*2048+x;}
}
mat4 lens(const CameraPose& c,float aspect){
    return perspective(radians(c.fov),aspect,nearClip(c.eye.y),farClip)*
        lookAt(vec3(0),c.forward(),vec3(0,1,0))*translate(mat4(1),-c.eye);
}
vec3 unproject(const CameraPose& c,int w,int h,float x,float y,float z){
    // Reconstruct relative to the eye. Inverting a translated float matrix
    // loses centimetres at the western ridge even for nearby subjects.
    const double n=nearClip(c.eye.y),d=n*farClip/(farClip-double(z)*(farClip-n));
    auto f=c.forward(), r=c.right();
    float sy=tan(radians(c.fov)*.5f);
    return c.eye+float(d)*(f+(r*(2*x+1-w)+cross(r,f)*(2*y+1-h))*(sy/h));
}
vec4 Weather::target()const{
    return twilight<0?axis(hour):vec4(0,1-twilight,twilight,0);
}
void Weather::evening(float proportion,bool snap){
    twilight=std::clamp(proportion,0.f,1.f);
    hour=twilight<.5f?1:2;
    if(snap)light=target();
}
vec4 Weather::coverTarget()const{
    return clearing?vec4(.053f,0,.832f,.115f):axis(sky);
}
void Weather::flurries(bool snap){
    sky=3;clearing=true;set(-1,-1,snap);
}
void Weather::set(int w,int h,bool snap){
    if(w>=0&&w<4){sky=w;clearing=false;}
    if(h>=0&&h<4){hour=h;twilight=-1;}
    if(snap){
        cover=coverTarget();light=target();fetch=0;gust=glm::dvec2(0);
        wet=sky==1?.91f:sky==3?.52f:0;
        snow=sky==3?.92f:0;
        windSpeed=dot(cover,vec4(1.28f,4.55f,.62f,2.55f));
    }
}
void Weather::step(double seconds,vec4 season){
    double dt=std::clamp(seconds,0.,.1);
    auto blend=[&](vec4 value,vec4 destination,double span){
        value=mix(value,destination,follow(dt,span));
        for(int k=0;k<4;++k)if(value[k]<1.e-7f)value[k]=0;
        return value/dot(value,vec4(1));
    };
    if(dt==0)return;
    cover=blend(cover,coverTarget(),.86);
    light=blend(light,target(),1.04);
    windSpeed=mix(windSpeed,dot(cover,vec4(1.28f,4.55f,.62f,2.55f)),follow(dt,1.25));
    fetch+=dt*windSpeed;
    // Analytical gain/loss on [0,1]. Rates are presentation seconds, not weather forecasts.
    auto store=[&](float& level,float gain,float loss){
        float rate=gain+loss;
        if(rate>0)level=mix(level,gain/rate,follow(dt,1./rate));
        if(level<1.e-7f&&gain==0)level=0;
    };
    float warmth=(.14f+.4f*light.x+.16f*light.y+.12f*light.w+.21f*season.y)*(1-.72f*season.w);
    float thaw=(1-cover.w)*(.011f+.074f*warmth+.17f*cover.y);
    store(snow,cover.w*(.31f+.09f*season.w),thaw);
    store(wet,cover.y*.91f+.106f*cover.w+.89f*snow*thaw,(.014f+.084f*warmth)*cover.x+.009f);
}
// The two emitters stay on their own bearings as light crosses the lake.
// Only the shadow projection rotates, while the direct term is zero.
static vec3 sourceAxis(float yaw,float alt){
    return vec3(sin(yaw)*cos(alt),sin(alt),cos(yaw)*cos(alt));
}
vec3 Weather::dayAxis(vec4 season)const{
    // Representative days 95, 190, 339, 22 (non-leap year), 12:40 UTC+8.
    // NOAA solar declination and hour angle for 120.145 E. The location
    // of the high sun is physical. Visitors can retime the evening arc.
    constexpr float lat=radians(30.245f);
    const float delta=dot(season,vec4(.10100025f,.39209932f,-.38882552f,-.34660948f));
    const float noon=dot(season,vec4(.16345805f,.15552884f,.21713029f,.12952118f));
    float sd=sin(delta),cd=cos(delta),sl=sin(lat),cl=cos(lat);
    auto angle=[&](float elevation){
        return acos(clamp((sin(elevation)-sl*sd)/(cl*cd),-1.f,1.f));
    };
    const float phase=(noon*light.x+angle(.121f)*light.y-angle(.137f)*light.w)
                        /std::max(.0001f,light.x+light.y+light.w);
    // Hour angle west-positive. World axes are east, up, south.
    float meridian=cd*cos(phase);
    vec3 axis{-cd*sin(phase),sl*sd+cl*meridian,sl*meridian-cl*sd};
    if(light.z<=.009f)return axis;
    // The disc sinks behind the actual distant skyline. Hold the bearing
    // through the remaining authored twilight to avoid a rotating glint.
    float high=asin(clamp(axis.y,-1.f,1.f));
    return sourceAxis(atan2(axis.x,axis.z),mix(high,.0258f,smoothstep(.009f,.214f,light.z)));
}
vec3 Weather::moonAxis()const{
    return sourceAxis(.81f,mix(.133f,.19f,smoothstep(.63f,.989f,light.z)));
}
vec3 Weather::sun(vec4 season)const{
    float shift=smoothstep(.302f,.722f,light.z);
    return normalize(mix(dayAxis(season),moonAxis(),shift));
}
vec3 Weather::wind(vec3 gust)const{return windSpeed*vec3(.91f,0,.42f)+gust;}

void SkyVolume::load(const std::filesystem::path& dir){
    std::ifstream f(dir/"Skylight.bin",std::ios::binary);
    uint32_t h[5]{};
    if(!f.read(reinterpret_cast<char*>(h),sizeof h)||h[0]!=version||h[1]<1||h[1]>cap||
       h[2]!=brick||h[3]!=cells||h[4]<4||h[4]>4096)
        throw std::runtime_error("Invalid West Lake sky probes");
    entries=int(h[1]);planes=(slab(entries-1)+1)*side;
    grid.assign(count,0);
    data.resize(size_t(plane)*plane*planes*4);
    std::array<unsigned char,bytes> buffer;
    for(int k=0;k<entries;++k){
        uint32_t index=0;
        if(!f.read(reinterpret_cast<char*>(&index),sizeof index)||index>=count||grid[index]||
           !f.read(reinterpret_cast<char*>(buffer.data()),bytes))
            throw std::runtime_error("Invalid West Lake sky brick");
        grid[index]=uint16_t(k+1);
        for(int z=0;z<side;z++)for(int y=0;y<side;y++)
            std::copy_n(buffer.data()+rowBytes*(y+z*side),rowBytes,data.data()+offset(k,y,z));
    }
    if(f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected sky payload");
}
std::unique_ptr<World> create(const std::filesystem::path& dir){
    auto w=std::make_unique<World>();
    w->build(dir);
    return w;
}
void World::build(const std::filesystem::path& dir){
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    auto stats=[&](const char* name){
        size_t tri=0,inst=0,mb=0;
        auto count=[&](const Batch& b){const auto& m=b.mesh;
            tri+=m.indices.size()/3;mb+=m.vertices.size()*sizeof(Vertex)+m.indices.size()*sizeof(unsigned);};
        for(auto& b:model.batches)count(b);
        for(auto& g:model.groups){inst+=g.instances.size();for(auto& b:g.levels)count(b);}
        std::cout<<"West Lake through "<<name<<" after "<<std::chrono::duration<double>(Clock::now()-start).count()
            <<" s | "<<model.batches.size()<<" static | "<<model.groups.size()<<" groups | "<<inst<<" instances | "
            <<tri<<" source triangles | "<<(mb>>20)<<" MiB"<<std::endl;
    };
    geography(model,dir);relief.sample();stats("terrain");
    architecture(model);stats("architecture");
    for(const auto& v:model.views)views[v.id]=v;
    cruise.build(model);
    assemble();
    flora(model);
    // Reserve plant indices first. Windfall emitters use them as seeds.
    assembleStageEquipment(model);
    prepareDrift();
    hangShades();winterTender(model);
    shoreLamps(model);lamplight(model);leaves=leafAtlas();noise=paperTexture();stats("garden");
    loadDaylight(model);
    // Optional, external inspection fixture. Never substitute a production
    // asset and never put the calibration geometry into the scene cache.
    if(const char* path=std::getenv("WL_MATERIAL_RIG_DIR");path&&*path&&std::getenv("WL_INSPECT")){
        Model card;
        card.studioRoot=std::filesystem::u8path(path);
        Mesh proof;
        appendStudio(card,proof,"verify/tiles",vec3(0,64,0));
        model.add(std::move(proof),0,20,false,0,"calibration");
        std::cout<<"West Lake inspection card attached"<<std::endl;
    }
    swatches=loadSwatches(model.studioRoot);
    dawnPixels=loadShoots(model.studioRoot);stats("materials");
    skyVolume.load(dir);stats("probes");
    cloudNoise=cloudVolume();stats("cloud");
    {
        std::ifstream waves(dir/"WindWaves.bin",std::ios::binary);
        uint32_t header[3]{};
        float sizes[2]{};
        waveNoise.resize(waveFrames*waveSide*waveSide*2);
        if(!waves.read(reinterpret_cast<char*>(header),sizeof header)||header[0]!=0x31574c57u||
            header[1]!=waveSide||header[2]!=waveFrames||
            !waves.read(reinterpret_cast<char*>(sizes),sizeof sizes)||sizes[0]!=9.6f||sizes[1]!=7.25f||
            !waves.read(reinterpret_cast<char*>(waveNoise.data()),waveNoise.size())||waves.peek()!=EOF)
            throw std::runtime_error("Invalid lake wind spectrum");
    }
    for(const auto& v:model.views)views[v.id]=v;
    for(const auto& p:plates)
        if(!views.emplace(p.view.id,p.view).second)throw std::logic_error("Duplicate plate");
    for(const auto& v:quyuanViews)
        if(!views.emplace(v.id,v).second)throw std::logic_error("Duplicate Quyuan viewpoint");
    for(auto id:sites)if(!views.count(id))throw std::runtime_error(std::string("Missing landscape viewpoint ")+id);
    for(unsigned i=0;i<model.walls.size();++i){
        const auto& w=model.walls[i];
        vec2 lo=min(w.a,w.b)-(w.radius+.32f),hi=max(w.a,w.b)+(w.radius+.32f);
        for(int j=cell(lo.y);j<=cell(hi.y);++j)
            for(int k=cell(lo.x);k<=cell(hi.x);++k)solidGrid[hashCell(k,j)].push_back(i);
    }
    for(unsigned i=0;i<model.decks.size();++i){
        const auto& d=model.decks[i];
        vec2 extent=abs(d.u)*d.halfSize.x+abs(vec2(-d.u.y,d.u.x))*d.halfSize.y+vec2(.02f);
        vec2 lo=d.center-extent,hi=d.center+extent;
        for(int z=cell(lo.y);z<=cell(hi.y);++z)
            for(int x=cell(lo.x);x<=cell(hi.x);++x)deckGrid[hashCell(x,z)].push_back(i);
    }
    animate(0);
}
float World::surface(vec2 p,float limit)const{
    float y=ground(p);
    auto tile=deckGrid.find(hashCell(cell(p.x),cell(p.y)));
    if(tile==deckGrid.end())return y;
    for(unsigned mark:tile->second){
        const auto& b=model.decks[mark];
        vec2 d=local(p-b.center,b.u);
        if(abs(d.x)>b.halfSize.x+.009f||abs(d.y)>b.halfSize.y+.009f)continue;
        float h=b.y+d.x*b.slope;
        if(h<=limit)y=std::max(y,h);
    }
    return y;
}
bool World::shelter(vec3 p)const{
    for(const auto& b:model.roofs)if(p.y<b.height&&all(lessThan(abs(local(xz(p)-b.center,b.u)),b.halfSize)))return true;
    return false;
}
float World::obstruction(vec3 source,vec3 listener)const{
    // The direct path is evaluated on the viewer thread. Only a scalar reaches
    // the mixer. Crossing a roof, a solid wall or the terrain absorbs treble.
    vec3 step=listener-source;float reach=length(step);
    if(reach<1.2f)return 0;
    if(reach>215.f)return .84f;
    float opacity=0;
    if(std::abs(step.y)>.001f)for(const auto& b:model.roofs){
        float t=(b.height-source.y)/step.y;
        if(t<=0||t>=1)continue;
        vec2 q=local(xz(source+step*t)-b.center,b.u);
        if(all(lessThan(abs(q),b.halfSize)))opacity+=.91f;
    }
    int steps=std::max(2,int(std::ceil(reach/.236f)));
    for(int i=2;i<steps-1&&opacity<3.5f;++i){
        vec3 r=source+step*(float(i)/steps);vec2 p=xz(r);
        if(i%4==0&&ground(p)>r.y){opacity+=2.2f;continue;}
        auto tile=solidGrid.find(hashCell(cell(p.x),cell(p.y)));
        if(tile==solidGrid.end())continue;
        for(unsigned j:tile->second){
            const auto& w=model.walls[j];
            if(r.y<w.bottom||r.y>w.top)continue;
            vec2 a=p-w.a,d=w.b-w.a;
            float r2=sq(a-d*clamp(dot(a,d)/std::max(.000001f,sq(d)),0.f,1.f));
            float reachWall=w.radius+.102f;
            if(r2<reachWall*reachWall){
                opacity+=(sq(d)<.001f?.19f:.73f)*(1.f-r2/(reachWall*reachWall));
                break;
            }
        }
    }
    return 1.f-std::exp(-opacity);
}
bool World::observerSpace(vec2 p,float floor)const{
    // Use the same instances as colour, shadow and mirror passes. The
    // parasol reaches a little farther at head height than a bare head.
    if(!observerBase)return true;
    for(unsigned i=0;observerBase+i<windowGroup;i++){
        for(const auto& actor:model.groups[observerBase+i].instances){
            const auto& a=actor.posScale;
            if(a.y>floor+1.77f||a.y+1.76f*a.w<floor+.09f)continue;
            if(observerBase+i==coachGroup){
                auto r=actor.rotation;
                vec3 v=inverse(glm::quat(r.w,r.x,r.y,r.z))*(at(p,floor+.811f)-vec3(a));
                vec2 q=max(abs(xz(v))-vec2(4.104f,1.09f),vec2(0));
                if(v.y>-.894f&&v.y<3.877f&&sq(q)<.284f*.284f)return false;
                continue;
            }
            if(i>=observerKinds){
                float y=actor.rotation.y;
                vec2 dir(1-2*y*y,-2*y*actor.rotation.w);
                vec2 v=p-vec2(a.x,a.z);
                // Tyres and bars form two different envelopes.
                float t=dot(v,dir);
                if(sq(v-dir*clamp(t,-.756f,.744f))<.358f*.358f||
                   sq(v-.44f*dir)<.482f*.482f)return false;
                continue;
            }
            float r=.195f+a.w*(i==2?.435f:i==3?.453f:i==4?.398f:.243f);
            if(sq(p-vec2(a.x,a.z))<r*r)return false;
        }
    }
    return true;
}
bool World::visitorsShown(bool value,Controls& c){
    if(value&&!visitors&&c.mode==Controls::Mode::Walk&&!observerSpace(xz(c.camera.eye),c.approach))return false;
    visitors=value;
    return true;
}
bool World::clear(vec2 p,float floor)const{
    if(visitors&&!observerSpace(p,floor))return false;
    if(!(floor>.045f)||abs(p.x)>6800||abs(p.y)>5360)return false;
    auto it=solidGrid.find(hashCell(cell(p.x),cell(p.y)));
    if(it==solidGrid.end())return true;
    for(unsigned i:it->second){
        const auto& w=model.walls[i];
        if(w.top<floor+.11f||w.bottom>floor+1.75f)continue;
        vec2 a=p-w.a,d=w.b-w.a;
        float r=.195f+w.radius;
        if(sq(a-d*clamp(dot(a,d)/std::max(.000001f,sq(d)),0.f,1.f))<r*r)return false;
    }
    return true;
}
vec2 World::walk(vec2 start,vec2 step,float& feet)const{
    if(dot(step,step)<1.e-10f)return start;
    int n=std::max(1,int(std::ceil(length(step)/.085f)));
    step/=float(n);
    auto tryAt=[&](vec2 v){
        float h=surface(v,feet+.365f);
        if(h>feet+.365f||h<feet-.42f||!clear(v,h))return false;
        start=v;feet=h;
        return true;
    };
    for(int i=0;i<n;i++){
        if(tryAt(start+step))continue;
        tryAt(start+vec2(step.x,0));tryAt(start+vec2(0,step.y));
    }
    return start;
}
bool World::land(Controls& c,vec2 request){
    for(int i=0;i<=54;++i){
        float r=i<=14?i*.25f:3.5f+float(i-14)*1.6f;
        int n=1+i*3;
        for(int j=0;j<n;j++){
            float a=6.2831853f*j/n;
            vec2 p=request+r*vec2(cos(a),sin(a));
            float y=surface(p);
            if(!clear(p,y))continue;
            c.camera.eye=at(p,y+1.57f);c.approach=y;
            c.mode=Controls::Mode::Walk;c.camera.fov=58;
            c.camera.pitch=clamp(c.camera.pitch,-.39f,.33f);
            return true;
        }
    }
    return false;
}
int World::district(vec2 p)const{
    int region=-1;float best=360*360;
    for(int i=0;i<10;i++){
        auto it=views.find(std::string(sites[i])+"-walk");
        float d=sq(p-xz(views.at(sites[i]).eye));
        if(it!=views.end())d=std::min(d,sq(p-xz(it->second.eye)));
        if(d<best){region=i;best=d;}
    }
    if(region<0)for(const auto& b:spans)if(distance(p,b.center)<170)return &b-&spans[0]<6?0:3;
    return region;
}
void World::setView(const std::string& id,Controls& c,bool walkMode){
    auto it=views.find(id);
    if(it==views.end())throw std::invalid_argument("Unknown West Lake view: "+id);
    auto& v=it->second;
    current=id;
    for(int i=0;i<10;i++)if(id.rfind(sites[i],0)==0)site=i;
    if(id=="tea"||id=="teacup")site=2;
    if(id=="boat"||id=="canal"||id=="landing")site=9;
    if(id=="landing-su")site=0;
    if(id=="xiling"||id=="skiff")site=3;
    if(id=="yudai")site=1;
    int plate=plateIndex(id);
    if(plate>=0)site=plates[plate].site;
    c.cancelAll();c.closeUp=false;
    c.mode=Controls::Mode::Flight;cruise.aboard=cruise.automatic=false;
    c.camera.look(v.eye,v.target,v.fov);
    if(walkMode)land(c,xz(v.eye));
    cruise.speed=0;
    if(id=="landing"||id=="landing-su"||id=="canal"){
        cruise.distance=id=="landing-su"?cruise.metres.back():0;
        cruise.sample();
    }
    if(id=="boat")cruise.board(c);
    animate(poseTime);
}
void World::effect(int i,Seasons& season,bool snap){
    static const int intent[10][3]={{0,0,3},{1,0,0},{2,0,2},{3,3,0},{0,0,0},
        {2,0,0},{2,0,1},{0,2,3},{2,0,1},{2,0,2}};
    auto a=intent[i];season.set(a[0],snap);weather.set(a[1],a[2],snap);
}
void World::applyPlate(int index,Seasons& season,bool snap){
    const auto& pose=plates.at(index);
    season.set(pose.season,snap);
    weather.visibility=pose.visibility;
    weather.set(pose.sky,pose.hour,snap);
    if(pose.twilight>=0)weather.evening(pose.twilight,snap);
    if(pose.clearing)weather.flurries(snap);
}
#include "CameraRails.inl"
void World::tour(Controls& c,Seasons& season,float seconds){
    if(wing>=0){tourTime+=seconds;return;}
    if(oneShot){
        tourTime+=seconds;
        c.camera=glide(views.at(current),tourTime/12.f);
        if(tourTime>=12){guided=oneShot=false;}
        return;
    }
    int before=int(tourTime/9);
    tourTime+=seconds;
    int i=int(tourTime/9);
    if(i>=10){guided=false;return;}
    if(before!=i||tourTime<=seconds){setView(sites[i],c);effect(i,season);}
    c.camera=glide(views.at(sites[i]),(tourTime-9*i)/9.f);
}
void Trail::settle(const Weather& w,float dt){
    if(dt<=0||stamps.empty())return;
    const float snowLoss=.014f+.107f*w.cover.w+.42f*w.cover.y+.193f*(1-w.snow);
    const float waterLoss=.159f+.527f*w.cover.y+.209f*w.light.x+.539f*(1-w.wet);
    const float cover=std::exp(-snowLoss*dt),evaporate=std::exp(-waterLoss*dt);
    for(auto& s:stamps){
        s.pressure=std::min(s.pressure*cover,w.snow*1.8f);
        s.moisture=std::min(s.moisture*evaporate,w.wet*1.7f);
    }
    stamps.erase(std::remove_if(stamps.begin(),stamps.end(),[](const auto& s){
        return std::max(s.pressure,s.moisture)<.008f;
    }),stamps.end());
}
void World::leaveTrail(vec2 a,vec2 b,float oldFloor,float newFloor,vec2 facing,bool fast){
    auto step=b-a;
    float meters=length(step);
    if(meters<.00001f||meters>2.1f)return;
    vec2 travel=step/meters;
    double used=0;
    // A partial step carries across render ticks. Measure the travelled
    // length, including slide along a wall but excluding blocked motion.
    while(used<meters){
        double stride=(fast?1.161:.696)*(trail.right?1.021:.979);
        double span=stride*(1.-trail.phase);
        if(used+span>meters){
            trail.phase=std::min(.999999999,(trail.phase+(meters-used)/stride));
            break;
        }
        used+=span;
        trail.phase=0;
        trail.right=!trail.right;
        float t=float(used/meters),side=trail.right?1.f:-1.f;
        vec2 toe=normalize(facing+.171f*travel);
        vec2 across(-toe.y,toe.x);
        vec2 p=mix(a,b,t)+across*(side*(fast?.084f:.095f));
        float base=mix(oldFloor,newFloor,t);
        float y=surface(p,base+.217f);
        if(y<base-.197f||!clear(p,y)){
            p=mix(a,b,t);
            y=surface(p,base+.217f);
            if(std::abs(y-base)>.21f)continue;
        }
        auto point=at(p,y);
        ++trail.serial;
        trail.last=point;
        trail.stone=pathDistance(p)<.2f||y>ground(p)+.07f;
        trail.sheltered=shelter(point+vec3(0,.7f,0));
        if(trail.sheltered)continue;
        float press=smoothstep(.08f,.67f,weather.snow);
        float wet=smoothstep(.07f,.63f,weather.wet)*(1.f-.73f*press);
        if(std::max(press,wet)<.008f)continue;
        auto direction=normalize(toe+across*(side*.112f));
        if(trail.stamps.size()>=Trail::capacity)trail.stamps.erase(trail.stamps.begin());
        trail.stamps.push_back({point,direction,side,press,wet});
    }
}
WindInput World::control(Controls& c,float dt,double gestureSeconds){
    auto& a=c.camera;
    if(!c.focused){c.cancelAll();return {};}
    if(guided)return {};
    float zoom=std::clamp(float(c.scroll),-5.f,5.f);
    float front=float(c.forward)-float(c.back),right=float(c.east)-float(c.west);
    float yaw=float(c.dx/c.width)*3.3f*clamp(a.fov/52,.18f,1.2f);
    if(!c.right){
        if(c.shift&&c.mode==Controls::Mode::Flight&&!cruise.aboard)
            a.eye+=float(4+.4f*a.eye.y)*(-float(c.dx/c.height)*a.right()+float(c.dy/c.height)*cross(a.right(),a.forward()));
        else{
            if(cruise.aboard)cruise.yawOffset+=yaw;
            a.yaw=std::remainder(a.yaw+yaw,6.2831853f);
            a.pitch=clamp(a.pitch-float(c.dy/c.height)*2.1f*clamp(a.fov/52,.18f,1.2f),-1.56f,1.56f);
        }
    }
    if(cruise.aboard){
        if(zoom!=0)a.fov=clamp(a.fov*exp(-zoom*.076f),12.f,79.f);
        cruise.pilot(c,c.paused?0:dt);
    }else if(c.mode==Controls::Mode::Walk){
        vec2 f(sin(a.yaw),-cos(a.yaw));
        vec2 delta=f*front+xz(a.right())*right;
        delta/=max(1.f,length(delta));
        // A photograph on the stairs can catch the eye midway through
        // a step. Keep the exact exposure until the user walks or resumes.
        auto move=delta*dt*(c.shift?4.8f:1.78f)+zoom*.25f*f;
        if(!c.paused||sq(move)>0){
            float oldFloor=c.approach;
            auto p=walk(xz(a.eye),move,c.approach);
            leaveTrail(xz(a.eye),p,oldFloor,c.approach,f,c.shift);
            float y=c.approach+1.57f;
            a.eye=at(p,clamp(mix(a.eye.y,y,follow(dt,.058)),y-.15f,y+.14f));
        }
    }else{
        vec3 delta=a.forward()*front+a.right()*right+vec3(0,float(c.lift)-float(c.lower),0);
        float speed=clamp(2.3f+.38f*a.eye.y,2.3f,170.f)*(c.shift?6.5f:1.f);
        a.eye+=delta/max(1.f,length(delta))*speed*dt;
        if(c.shift&&zoom!=0)a.fov=clamp(a.fov*exp(-zoom*.083f),2.5f,110.f);
        else a.eye+=a.forward()*(zoom*clamp(.16f*a.eye.y,.11f,70.f));
        a.eye=clamp(a.eye,vec3(-6780,.16f,-4750),vec3(3650,5500,4800));
        a.eye.y=max(a.eye.y,ground(xz(a.eye))+.14f);
    }
    double ratio=gestureSeconds>dt?dt/gestureSeconds:1.;
    WindInput input{!c.paused&&(c.right||c.windX!=0||c.windY!=0),c.windX*ratio,c.windY*ratio,c.width,c.height,a.forward(),a.right()};
    c.dx=c.dy=c.windX=c.windY=c.scroll=0;
    return input;
}
bool World::water(vec2 p){
    if(rings.size()>=8)rings.erase(rings.begin());
    ++tapSerial;rings.emplace_back(p,0,1);
    if(distance(p,shoal)<34){disturbance=p;scare=1.8f;}
    return true;
}
bool World::greet(vec3 listener){
    if(catAge<2.5f||distance(listener,cat)>4.2f)return false;
    ++catSerial;catAge=0;
    return true;
}
Strike strike(float age){
    // Two equal pendulums keep the log level. The pole is drawn 412 mm
    // before release. The low bronze ring is 51 mm from the striking face.
    constexpr float pull=.34f,draw=.412f,travel=.051f,len=suspension-strikerHeight;
    static const float omega=std::sqrt(9.80665f/len);
    static const float hit=pull+std::acos(-travel/draw)/omega;
    float phase=age-hit;
    if(phase>9)return {{0,0,0},phase};
    float shift=0;
    if(age<pull)shift=draw*smoothstep(0.f,pull,age);
    else if(phase<0)shift=draw*std::cos((age-pull)*omega);
    else{
        constexpr float damping=.765f, bounce=.46f;
        static const float free=std::sqrt(omega*omega-damping*damping);
        static const float speed=omega*std::sqrt(draw*draw-travel*travel)*bounce;
        shift=std::exp(-phase*damping)*(-travel*std::cos(phase*free)+
            ((speed-damping*travel)/free)*std::sin(phase*free));
    }
    return {at(normalize(templeEast)*shift,len-std::sqrt(len*len-shift*shift)),phase};
}
bool World::ring(vec3 p){
    if(bellAge<9||distance(p,bell)>34)return false;
    ++bellSerial;bellAge=0;
    return true;
}
void World::update(Controls& c,float dt,float time,vec4 season){
    weather.step(dt,season);
    trail.settle(weather,dt);
    bellAge+=dt;
    catAge=std::min(12.f,catAge+dt);
    for(auto& r:rings)r.z+=dt;
    rings.erase(std::remove_if(rings.begin(),rings.end(),[](vec4 r){return r.z>3.6f;}),rings.end());
    int n=std::max(1,int(ceil(dt*45)));
    for(int i=0;dt>0&&i<n;++i)stepFish(dt/n,time-dt+dt*(i+1)/n);
    animate(time);
    if(guided&&wing>=0)c.camera=followBird(time,tourTime);
}
}
