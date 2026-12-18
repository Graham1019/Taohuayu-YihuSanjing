#include "Experiment.hpp"
#include "West.hpp"
#include <glad/glad.h>
#include <algorithm>
#include <array>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace grove {
glm::vec3 unproject(const Frame& f,int x,int y,float depth){
    if(f.west)return wl::unproject(f.camera,f.width,f.height,float(x),float(y),depth);
    glm::vec4 ndc{(x+.5f)*2.f/f.width-1.f,(y+.5f)*2.f/f.height-1.f,depth*2.f-1.f,1.f};
    auto p=glm::inverse(f.camera.matrix(float(f.width)/f.height))*ndc;
    return glm::vec3(p)/p.w;
}
namespace {
using Bytes=std::vector<std::uint8_t>;
void big(Bytes& b,std::uint32_t v){
    for(int i=24;i>=0;i-=8)b.push_back(std::uint8_t(v>>i));
}
void chunk(std::ofstream& os,const char* tag,const Bytes& data){
    static const auto table=[] {
        std::array<std::uint32_t,256> t{};
        for(std::uint32_t i=0;i<256;i++){
            auto v=i;
            for(int k=0;k<8;k++)v=(v>>1)^((v&1)?0xedb88320u:0);
            t[i]=v;
        }
        return t;
    }();
    std::uint32_t crc=~0u;
    auto feed=[&](unsigned x){crc=(crc>>8)^table[(crc^x)&255];};
    for(int i=0;i<4;i++)feed(unsigned(tag[i]));
    for(auto x:data)feed(x);
    Bytes b;big(b,std::uint32_t(data.size()));big(b,~crc);
    os.write(reinterpret_cast<const char*>(b.data()),4);
    os.write(tag,4);
    if(!data.empty())os.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
    os.write(reinterpret_cast<const char*>(b.data()+4),4);
}
// PNG with stored DEFLATE blocks keeps this optional feature self contained.
// Row order changes here. All RGB bytes come from the same final shader.
void png(const fs::path& name,int w,int h,GLuint target){
    const std::size_t stride=std::size_t(w)*3;
    if(w<=0||h<=0||stride+1>65535)throw std::runtime_error("Photo dimensions out of range");
    Bytes rgb(stride*h);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,target);
    glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    std::ofstream os(name,std::ios::binary);
    os.exceptions(std::ios::badbit|std::ios::failbit);
    os.write("\211PNG\r\n\032\n",8);
    Bytes hdr;big(hdr,w);big(hdr,h);
    hdr.insert(hdr.end(),{8,2,0,0,0});
    chunk(os,"IHDR",hdr);
    chunk(os,"sRGB",{0});
    Bytes block{0x78,0x01};block.reserve(65548);
    std::uint32_t a=1,b=0;
    for(int y=h-1;y>=0;y--){
        unsigned n=unsigned(stride+1);
        block.insert(block.end(),{std::uint8_t(y==0),std::uint8_t(n),std::uint8_t(n>>8),
                                  std::uint8_t(~n),std::uint8_t((~n)>>8),0});
        b=(b+a)%65521u;
        const auto* row=rgb.data()+stride*y;
        for(std::size_t i=0;i<stride;++i){
            a+=row[i];if(a>=65521u)a-=65521u;
            b+=a;if(b>=65521u)b-=65521u;
        }
        block.insert(block.end(),row,row+stride);
        if(y==0)big(block,b<<16|a);
        if(block.size()>=32768||y==0){chunk(os,"IDAT",block);block.clear();}
    }
    chunk(os,"IEND",{});os.close();
}
fs::path pictures(){
#ifdef _WIN32
    const auto* home=_wgetenv(L"USERPROFILE");
#else
    const auto* home=std::getenv("HOME");
#endif
    if(!home)throw std::runtime_error("No home folder");
    return fs::path(home)/"Pictures"/fs::u8path(u8"壶中西湖");
}
}
#include "Restore.inl"
fs::path postcard(const fs::path& album,const Frame& f,const Renderer& renderer,bool eco,const Controls& controls,const Seasons& seasons){
    auto dir=album.empty()?pictures():album;
    fs::create_directories(dir);
    std::time_t stamp=std::time(nullptr);
    std::tm now{};
#ifdef _WIN32
    localtime_s(&now,&stamp);
#else
    localtime_r(&stamp,&now);
#endif
    std::ostringstream stem;stem<<(f.place==Place::Islet?"Island-":f.place==Place::Grove?"Grove-":f.west?"WestLake-":"Range-")<<std::put_time(&now,"%Y%m%d-%H%M%S");
    auto path=dir/stem.str();
    for(unsigned i=2;fs::exists(fs::path(path)+=".png")||fs::exists(fs::path(path)+=".json");++i)
        path=dir/(stem.str()+"-"+std::to_string(i));
    auto photo=path;photo+=".png";
    png(photo,f.width,f.height,f.deliver);
    std::ofstream os(fs::path(path)+=".json");
    os.exceptions(std::ios::badbit|std::ios::failbit);
    auto tuple=[&](auto p){
        os<<'[';
        for(int i=0;i<p.length();++i){if(i)os<<", ";os<<p[i];}
        os<<']';
    };
    os<<std::setprecision(9)<<std::boolalpha<<"{\n  \"revision\": \""<<WESTLAKE_SOURCE_ID<<"\",\n  \"place\": \""<<placeName(f.place)<<"\",\n  \"size\": ["<<f.width<<", "<<f.height<<"],\n  \"eye_m\": ";
    tuple(f.camera.eye);os<<",\n  \"forward\": ";tuple(f.camera.forward());
    os<<",\n  \"vertical_fov_degrees\": "<<f.camera.fov<<",\n  \"focus_m\": "<<f.focus<<",\n  \"aperture\": "<<f.aperture
      <<",\n  \"season_weights\": ";tuple(f.season);os<<",\n  \"sun\": ";tuple(f.sun);os<<",\n  \"wind_m_s\": ";tuple(f.hand);
    os<<",\n  \"time_s\": "<<f.seconds<<",\n  \"bloom_s\": "<<f.bloom<<",\n  \"pigment\": "<<f.pigment
      <<",\n  \"transmission\": "<<f.transmission<<",\n  \"eco\": "<<eco<<",\n  \"samples\": "<<renderer.samples()
      <<",\n  \"exposure\": "<<f.exposure*(f.west?1.f:daylight(f.season).exposure);
    if(f.west){
        auto& w=*f.west;auto& a=w.weather;
        os<<",\n  \"profile_version\": 8,\n  \"bridge_visitors\": "<<w.visitors<<",\n  \"walking\": "<<(controls.mode==Controls::Mode::Walk)
          <<",\n  \"foot_height\": "<<controls.approach<<",\n  \"grey\": "<<w.grey
          <<",\n  \"season_target\": "<<seasons.destination<<",\n  \"season_progress\": "<<seasons.transition
          <<",\n  \"season_from\": ";tuple(seasons.before);
        os<<",\n  \"west_lake_seed\": "<<wl::seed<<",\n  \"last_bookmark\": \""<<w.current<<"\""
          <<",\n  \"WGS84_lon_lat\": ";tuple(wl::toWGS(wl::xz(f.camera.eye)));
        os<<",\n  \"sky_id\": "<<a.sky<<",\n  \"time_of_day_id\": "<<a.hour;
        os<<",\n  \"evening_target\": "<<a.twilight;
        os<<",\n  \"snow_clearing\": "<<a.clearing<<",\n  \"plate_fov_degrees\": "<<controls.camera.fov
          <<",\n  \"plate_capture\": "<<(f.deliver!=0&&f.printBox.z==0);
        os<<",\n  \"weather_weights\": ";tuple(a.cover);
        os<<",\n  \"light_weights\": ";tuple(a.light);
        os<<",\n  \"wetness\": "<<a.wet<<",\n  \"snowpack\": "<<a.snow<<",\n  \"extinction_scale\": "<<a.visibility;
        os<<",\n  \"advection_m\": ";tuple(glm::dvec3(a.gust,a.fetch));
        os<<",\n  \"mean_wind_m_s\": "<<a.windSpeed<<",\n  \"vessel_m\": "<<w.cruise.distance
          <<",\n  \"paddle_phase\": "<<w.cruise.paddle<<",\n  \"vessel_speed\": "<<w.cruise.speed
          <<",\n  \"aboard\": "<<w.cruise.aboard<<",\n  \"bell_age_s\": "<<w.bellAge<<",\n  \"cat_age_s\": "<<w.catAge
          <<",\n  \"lens_radians\": ";tuple(glm::vec2(f.camera.yaw,f.camera.pitch));
        os<<",\n  \"voyage\": ";tuple(glm::vec4(w.cruise.yawOffset,w.cruise.elapsed,w.cruise.direction,w.cruise.automatic?1:0));
        os<<",\n  \"seat\": ";tuple(glm::vec3(w.cruise.facing,w.cruise.turn,w.cruise.previousDrive));
        os<<",\n  \"gait_phase\": "<<w.trail.phase<<",\n  \"right_print\": "<<w.trail.right;
        os<<",\n  \"footprints_xyz_toe_side_snow_wet\": [";
        for(size_t j=0;j<w.trail.stamps.size();++j){
            auto& m=w.trail.stamps[j];if(j)os<<", ";
            os<<'['<<m.p.x<<','<<m.p.y<<','<<m.p.z<<','<<m.axis.x<<','<<m.axis.y<<','<<m.side<<','<<m.pressure<<','<<m.moisture<<']';
        }
        os<<"],\n  \"ripples_x_z_age_strength\": [";
        for(size_t j=0;j<w.rings.size();++j){if(j)os<<", ";tuple(w.rings[j]);}
        os<<"],\n  \"dorsal_x_z_age_strength\": [";
        for(size_t j=0;j<w.finMarks.size();++j){if(j)os<<", ";tuple(w.finMarks[j]);}
        os<<"],\n  \"shoal_x_z_vx_vz_length_depth_phase\": [";
        for(size_t j=0;j<w.fish.size();++j){
            const auto& a=w.fish[j];if(j)os<<", ";
            os<<'['<<a.p.x<<','<<a.p.y<<','<<a.v.x<<','<<a.v.y<<','<<a.length<<','<<a.depth<<','<<a.phase<<']';
        }
        os<<"],\n  \"startle\": ";tuple(glm::vec3(w.disturbance,w.scare));
    }
    os<<"\n}\n";
    os.close();
    return photo;
}
}
