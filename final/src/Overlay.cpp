#include "Overlay.hpp"
#include "West.hpp"
#include "LakePanel.inl"
#include "Shader.h"
#include <stb_image.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>
namespace grove {
namespace {
using namespace glm;
using Text=std::u32string;
struct Point { vec2 pos,uv; vec4 color; };
struct Glyph {float x,y,advance;};
const vec4 white(.99f,.98f,.95f,1),ink(.055f,.104f,.105f,.83f),pink(1,.801f,.663f,1),dim(.84f,.89f,.84f,1);
Text number(double value,int decimals=0) {
    std::ostringstream out;out<<std::fixed<<std::setprecision(decimals)<<value;
    auto s=out.str();return Text(s.begin(),s.end());
}
}
struct Overlay::Impl {
    Shader shader;
    GLuint vao=0,vbo=0,atlas=0;
    std::unordered_map<char32_t,Glyph> glyphs;
    std::vector<Point> stream;
    vec2 texSize{},screen{};
    vec3 lo{1e6f},hi{-1e6f};
    Impl(const std::filesystem::path& folder,const Mesh& stone):
        shader(folder/"shaders/overlay.vert",folder/"shaders/overlay.frag"){
        for(auto& v:stone.vertices){lo=min(lo,v.p);hi=max(hi,v.p);}
        std::ifstream f(folder/"type.txt");
        unsigned c; Glyph glyph{};
        while(f>>c>>glyph.x>>glyph.y>>glyph.advance)glyphs.emplace(c,glyph);
        int w=0,h=0,b=0;
        auto* pixels=stbi_load((folder/"type.png").u8string().c_str(),&w,&h,&b,1);
        if(!pixels||glyphs.empty()) throw std::runtime_error("Missing interface type atlas");
        texSize={w,h};
        glGenTextures(1,&atlas);glBindTexture(GL_TEXTURE_2D,atlas);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,w,h,0,GL_RED,GL_UNSIGNED_BYTE,pixels);
        stbi_image_free(pixels);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        for(int i=0;i<3;++i) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==2?4:2,GL_FLOAT,GL_FALSE,sizeof(Point),reinterpret_cast<void*>(sizeof(vec2)*i));
        }
        glBindVertexArray(0);shader.use();shader.setInt("font",0);shader.setInt("selection",1);
    }
    ~Impl(){glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteTextures(1,&atlas);}
    void point(vec2 p,vec2 uv,vec4 color){
        stream.push_back({p/screen*vec2(2,-2)+vec2(-1,1),uv,color});
    }
    void rect(float x,float y,float w,float h,vec4 color,vec2 st=vec2(-10),vec2 span=vec2(0)) {
        for(auto p: {vec2(0,0),vec2(1,0),vec2(0,1),vec2(1,0),vec2(1,1),vec2(0,1)})
            point(vec2(x,y)+p*vec2(w,h),st+p*span,color);
    }
    float text(float x,float y,float size,const Text& line,vec4 color=white){
        float scale=size/52.f;
        for(char32_t c:line) {
            auto it=glyphs.find(c);
            Glyph a=it==glyphs.end()?glyphs.at('?'):it->second;
            if(c!=U' ')rect(x-6*scale,y-47*scale,72*scale,72*scale,color,vec2(a.x,a.y)/texSize,vec2(72)/texSize);
            x+=a.advance*scale;
        }
        return x;
    }
    void arrow(vec2 c,vec2 v){
        vec2 n=vec2(v.y,-v.x);
        for(vec2 p:{c+v*17.f,c-v*12.f+n*10.f,c-v*6.f,c+v*17.f,c-v*6.f,c-v*12.f-n*10.f})
            point(p,vec2(-1),pink);
    }
    // Only for placing the destination caption clear of the carving.
    // Hit testing and label visibility both use the resolved object ID.
    vec2 caption(const Frame& f,const Inst& stone,float width)const {
        const auto vp=f.camera.matrix(float(f.width)/f.height);
        vec2 a=screen,b(0);
        for(int i=0;i<8;i++) {
            vec3 corner(i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z);
            vec3 world=vec3(stone.posScale)+rotationOf(stone)*(corner*stone.posScale.w);
            vec4 q=vp*vec4(world,1);
            if(q.w<=.01f){a=vec2(0);b=screen;break;}
            vec2 p=screen*(.5f+vec2(q)*vec2(.5f,-.5f)/q.w);
            a=min(a,p);b=max(b,p);
        }
        const float right=b.x+17,left=a.x-17-width;
        float x=right,y=mix(a.y,b.y,.32f)-25;
        if(right+width+18>screen.x){
            if(left>=18)x=left;
            else{x=screen.x-width-34;y=screen.y*.17f;}
        }
        return round(clamp(vec2(x,y),vec2(14),screen-vec2(width+14,66)));
    }
    unsigned display(const Frame& f,const Work& w,const Wind& wind,const Garden& garden,Display& ui) {
        ui.batches=0;
        if(ui.clean||f.passage.x>=0.f)return 0;
        stream.clear();
        screen=vec2(f.width,f.height)*std::max(900.f/f.height,1280.f/f.width);
        const float x=42, y=screen.y-40;
        const vec4 jade(.71f,.883f,.809f,1),seal(.75f,.19f,.145f,.94f);
        auto inkText=[&](float a,float b,float size,const Text& s,vec4 color=white){
            text(a+1,b+2,size,s,vec4(.012f,.042f,.059f,.75f));
            text(a,b,size,s,color);
        };
        auto width=[&](float size,const Text& s){
            float n=0;
            for(auto cp:s)n+=glyphs.at(cp).advance*size/52.f;
            return n;
        };
        auto chip=[&](float a,float b,const Text& s){
            rect(a,b-37,width(20,s)+38,52,ink);text(a+19,b,20,s);
        };
        const Text seasons[]={U"春",U"夏",U"秋",U"冬"};
        if(ui.help){
            float left=screen.x*.5f-540,top=screen.y*.5f-333;
            rect(left,top,1080,666,vec4(.035f,.098f,.115f,.948f));
            rect(left+38,top+34,44,44,seal);text(left+47,top+66,26,seasons[ui.season]);
            text(left+101,top+67,33,U"桃花源   ·   壶中西湖");
            text(left+864,top+64,20,U"F1    收起    /    继续",jade);
            rect(left+38,top+104,1004,1,vec4(jade.r,jade.g,jade.b,.42f));
            struct Row{const char32_t* key;Text info;};
            auto group=[&](float a,float b,const Text& name,std::initializer_list<Row> lines){
                text(a,b,22,name,jade);
                b+=41;
                for(auto row:lines){text(a,b,19,row.key,pink);text(a+187,b,19,row.info);b+=36;}
            };
            if(f.west){
#include "LakeHelp.inl"
            }else{
            group(left+42,top+145,U"登岛    /    观景",{
                {U"1    ·    左键拖动",U"本景全景    Shift 加拖动平移"},
                {U"G    /    J    /    I",U"步行    桃花屿阶前与亭内"},
                {U"W A S D    ·    Shift",U"移动    按住加速"},
                {U"V    ·    E    /    Q",U"自由飞行    上升或下降"},
                {U"左拖    /    滚轮",U"转向    推近或拉远"},
                {U"F    ·    移动",U"亭中坐观    起身"}});
            group(left+557,top+145,U"风物    /    四时",{
                {U"B    /    R",U"归春唤花    重播花期"},
                {U"右键长按滑动",U"方向与速度控制风"},
                {U"左键轻点近水",U"泛起涟漪    扰动浮花"},
                {U"Tab    /    F5 – F8",U"下一季    春 夏 秋 冬"},
                {U"M    /    −    +",U"静音    音量  "+number(ui.volume*100)+U" %"},
                {U"Home   /   空格",U"重置为春初    暂停时间"}});
            group(left+42,top+415,U"留影    /    导览",{
                {U"C    /    [    ]",U"中心对焦开关    调整焦平面"},
                {U"X    /    H",U"留影与机位    显隐界面"},
                {U"F4    /    F9",U"屿上导览    沿岸散步    可接管"},
                {U"F2    /    F3    /    1",U"统计    林场规模    返回原景"},
                {U"K    /    Esc",U"切换画质    退出作品"},
                {U"悬停题石    ·    单击",U"桃花屿与桃花林之间往返"}});
            group(left+557,top+415,U"近观    /    课程检查",{
                {U"0    2    7    N",U"近水   桃林   岛背   莲池"},
                {U"3    8    ,",U"花朵正面    反面    侧面"},
                {U"4    9    .",U"叶片正面    反面    侧面"},
                {U"5    6    P",U"石碑    刻槽    朱砂与石纹"},
                {U"L    /    T",U"轮换光向    花瓣透光"},
                {U"Y    ·    单击茶壶",U"亭内茶席    往返西湖"}});
            }
        }else if(f.west&&f.west->chart){
#include "LakeChart.inl"
        }else if(f.west){
#include "LakeOverlay.inl"
        }else if(!ui.title.empty()){
            float n=std::max(width(28,ui.title),width(19,ui.caption));
            if(!ui.caption.empty()){
                rect(x,y-86,n+46,96,ink);rect(x,y-86,4,96,seal);
                text(x+22,y-47,28,ui.title);text(x+22,y-11,19,ui.caption,dim);
            }else{
                rect(x,y-36,32,32,seal);text(x+6,y-12,20,seasons[ui.season]);
                inkText(x+48,y-10,27,ui.title);
            }
        }else if(!ui.touring){
            if(ui.initialHint&&garden.island&&ui.mode==Controls::Mode::Orbit&&!ui.statistics){
                float b=79;
                for(auto cp:Text(U"壶中西湖")){
                    inkText(x,b,39,Text(1,cp));b+=47;
                }
                rect(x+5,b-23,30,30,seal);text(x+11,b-1,18,seasons[ui.season]);
            }
            if(!ui.notice.empty()){
                auto phrase=ui.notice;
                if(phrase==U"环境音量")phrase+=U"    "+number(ui.volume*100)+U" %";
                chip(x,y,phrase);
            }else if(ui.canRest){
                chip(x,y,ui.mode==Controls::Mode::Rest?U"F   起身    ·    Y   茶席":U"F   驻亭听风    ·    Y   茶席");
            }else if(ui.initialHint&&garden.island&&ui.mode==Controls::Mode::Orbit){
                chip(x,y,U"Y   亭内茶壶    ·    入西湖       单击题石   入桃花林       B   唤花       F1   操作");
            }else if(f.place==Place::Stress)chip(x,y,U"规模测试      F3   切换树量       1   返回原景");
            else if(f.place==Place::Grove&&!ui.statistics)
                chip(x,y,f.bloom<0?U"桃花林    ·    B   唤花     W   入林     单击题石   归屿":U"桃花林    ·    1   林口     F1   操作");
            else if(f.bloom<0&&ui.season==0&&!ui.statistics)inkText(x,y,19,U"B   唤花      F1   操作");
        }
        const bool chartOpen=f.west&&f.west->chart;
        if(ui.statistics&&!ui.help&&!chartOpen){
            float sx=screen.x-382;
            rect(sx,30,347,254,ink);rect(sx,30,4,254,jade);
            text(sx+20,70,22,number(ui.frameMs,2)+U" ms    "+number(1000/std::max(.01f,ui.frameMs),1)+U" FPS",pink);
            text(sx+20,108,18,number(f.width)+U" × "+number(f.height)+(ui.eco?U"    均衡档":U"    艺术档"));
            if(f.west)text(sx+20,142,18,U"可见实例  "+number(w.visible)+U"   雨雪  "+number(w.flakes));
            else text(sx+20,142,18,U"桃树  "+number(double(garden.layout.trees.size()))+U"    视锥内  "+number(w.visible));
            text(sx+20,176,18,U"绘制  "+number(w.draws)+U"    三角形  "+number(w.triangles/1e6,2)+U" M");
            auto& q=wind.stats();
            if(f.west)text(sx+20,210,18,U"湿润  "+number(f.west->weather.wet,2)+U"    积雪  "+number(f.west->weather.snow,2));
            else text(sx+20,210,18,U"空中 "+number(q.flying)+U"   漂浮 "+number(q.floating)+U"   着地 "+number(q.grounded));
            text(sx+20,247,18,U"涟漪 "+number(f.west?f.west->rings.size():q.ripples)+U"   "+(ui.device?(ui.muted?Text(U"静音"):U"音量 "+number(ui.volume*100)+U" %"):Text(U"音频设备未连接")),dim);
        }
        if(!ui.help&&!chartOpen&&(ui.paused||!f.pigment||!f.transmission||ui.lighting!=0||ui.pickedFocus)){
            Text s=ui.paused?U"暂停   ":U"";
            if(!f.pigment)s+=U"无朱砂   ";
            if(!f.transmission)s+=U"透光关   ";
            if(ui.lighting)s+=ui.lighting==1?U"侧光   ":U"逆光   ";
            if(ui.pickedFocus)s+=U"焦平面  "+number(f.focus,2)+U" m";
            chip(screen.x-77-width(20,s),ui.statistics?340.f:67.f,s);
        }
        float speed=length(f.hand);
        if(speed>.08f&&!ui.help&&!chartOpen&&(!ui.touring||!ui.caption.empty())){
            float base=screen.x-302;
            rect(base,y-51,260,64,ink);
            auto r=f.camera.right();
            arrow({base+36,y-19},normalize(vec2(dot(f.hand,r),-dot(f.hand,cross(vec3(0,1,0),r)))));
            text(base+70,y-14,20,U"风   "+number(speed,2)+U"  m/s");
            rect(base+70,y-2,173,3,vec4(.45f,.48f,.46f,1));rect(base+70,y-2,173*speed/9,3,pink);
        }
        if(ui.pointer.x>=0){
            vec2 origin=ui.pointer*screen;
            auto pointer=[&](vec2 offset,float size,vec4 color){
                const vec2 points[]={{0,0},{0,22},{5,17},{9,27},{13,25},{9,15},{17,15}};
                for(auto i:{0,1,2, 0,2,5, 0,5,6, 2,3,4, 2,4,5})
                    point(origin+offset+points[i]*size,vec2(-1),color);
            };
            float scale=ui.pressing?.85f:1.f;
            pointer({-1.8f,-3.4f},scale*1.29f,vec4(.025f,.046f,.058f,.9f));
            pointer({0,0},scale,ui.pressing?pink:white);
        }
        const auto startHint=stream.size();
        if(ui.selection&&!ui.help&&f.place!=Place::WestLake){
            // The vertex shader fades the label without a CPU readback.
            const Text destination=f.place==Place::Islet?U"入桃花林":U"归桃花屿";
            const float extent=width(23,destination)+56;
            const vec2 at=caption(f,garden.layout.stone,extent);
            rect(at.x,at.y+2,extent,48,vec4(.036f,.099f,.10f,.84f));
            rect(at.x,at.y+2,2,48,vec4(.966f,.765f,.485f,.98f));
            vec2 c=at+vec2(21,26);
            for(vec2 p:{vec2(0,-8),vec2(6,0),vec2(0,8),vec2(0,8),vec2(-6,0),vec2(0,-8)})
                point(c+p,vec2(-1),vec4(.974f,.787f,.503f,1.f));
            text(at.x+36,at.y+35,23,destination,vec4(1.f,.942f,.803f,1.f));
        }
        auto nearCursor=[&](const Text& label){
            const float span=width(22,label)+51;
            vec2 p=vec2(f.pointer.uv(f.width,f.height))*screen;
            p.y=screen.y-p.y;
            if(p.x+span+90>screen.x)p.x-=span+55;else p.x+=45;
            p.y=clamp(p.y-57,22.f,screen.y-75);
            rect(p.x,p.y,span,46,ink);rect(p.x,p.y,3,46,jade);
            text(p.x+25,p.y+31,22,label,vec4(1,.953,.819,1));
        };
        if(ui.selection&&!ui.help&&f.place==Place::WestLake)nearCursor(U"展开游湖图");
        const auto startTea=stream.size();
        if(ui.selection&&!ui.help&&(f.place==Place::WestLake||f.place==Place::Islet))
            nearCursor(f.place==Place::WestLake?U"归桃花屿":U"壶中西湖");
        if(stream.empty())return 0;
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,atlas);
        shader.use();glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(stream.size()*sizeof(Point)),stream.data(),GL_STREAM_DRAW);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,ui.selection?ui.selection:atlas);
        shader.setInt("hint",0);
        if(startHint){glDrawArrays(GL_TRIANGLES,0,GLsizei(startHint));++ui.batches;}
        if(startTea>startHint){
            ++ui.batches;shader.setInt("hint",1);
            glDrawArrays(GL_TRIANGLES,GLint(startHint),GLsizei(startTea-startHint));
        }
        if(stream.size()>startTea){
            ++ui.batches;shader.setInt("hint",2);
            glDrawArrays(GL_TRIANGLES,GLint(startTea),GLsizei(stream.size()-startTea));
        }
        glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(0);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
        return unsigned(stream.size()/3);
    }
};
Overlay::Overlay(const std::filesystem::path& p,const Mesh& stone):impl(std::make_unique<Impl>(p,stone)){}
Overlay::~Overlay()=default;
unsigned Overlay::draw(const Frame& f,const Work& s,const Wind& w,const Garden& g,Display& ui){return impl->display(f,s,w,g,ui);}
}
