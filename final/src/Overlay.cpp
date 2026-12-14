#include "Overlay.hpp"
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
const vec4 white(.99f,.98f,.95f,1),ink(.055f,.104f,.105f,.83f),pink(1,.72f,.78f,1),dim(.84f,.89f,.84f,1);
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
    explicit Impl(const std::filesystem::path& folder):
        shader(folder/"shaders/overlay.vert",folder/"shaders/overlay.frag"){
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
        glBindVertexArray(0);shader.use();shader.setInt("font",0);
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
    unsigned display(const Frame& f,const Work& w,const Wind& wind,const Garden& garden,const Display& ui) {
        if(ui.clean)return 0;
        stream.clear();
        screen=vec2(f.width,f.height)*std::max(900.f/f.height,1280.f/f.width);
        float x=28, y=screen.y-28;
        if(ui.help) {
            rect(28,28,496,476,ink);rect(28,28,4,476,pink);
            text(55,77,30,U"桃花源",pink);text(372,74,17,U"F1  关闭帮助",dim);
            struct Entry{Text key,description;};
            float line=126;
            for(const Entry& row:{
                Entry{U"B   /   R",U"依次开花   /   重置并重播"},
                Entry{U"右键按住滑动",U"控制风向和风速"},
                Entry{U"W A S D   /   E Q",U"前后左右   /   升降"},
                Entry{U"左键   /   Shift + 左键",U"环顾   /   平移"},
                Entry{U"滚轮   /   空格",U"推进拉远   /   暂停时间"},
                Entry{U"1   2   3   4   5   6",U"入口、树、花、叶、石、字"},
                Entry{U"7   8   9   0   ,   .",U"全景、花背、叶背、地面、侧面"},
                Entry{U"P   /   T   /   L",U"朱砂、透光、切换光向"},
                Entry{U"F2   /   F3   /   F4",U"统计、树量、实时导览"},
                Entry{U"H   /   Esc",U"隐藏提示   /   退出"}}){
                text(56,line,18,row.key,pink);text(237,line,17,row.description);line+=39;
            }
        } else if(!ui.title.empty()) {
            rect(x,y-99,635,99,ink);rect(x,y-99,4,99,pink);
            text(x+23,y-59,26,ui.title);text(x+24,y-22,19,ui.caption,dim);
        } else if(f.bloom<0||ui.initialHint){
            rect(x,y-56,452,56,ink);rect(x,y-56,4,56,pink);
            text(x+19,y-20,21,f.bloom<0?U"B  陆续开花":U"R  重播花期",pink);
            text(x+170,y-20,19,U"右键滑动起风     F1  操作说明");
        }
        if(ui.statistics) {
            float sx=screen.x-337;
            rect(sx,28,309,163,ink);
            text(sx+19,64,21,number(ui.frameMs,2)+U" ms    "+number(1000/std::max(.01f,ui.frameMs),1)+U" FPS",pink);
            text(sx+19,101,18,U"桃树  "+number(double(garden.layout.trees.size()))+U"    视锥内  "+number(w.visible));
            text(sx+19,134,18,U"绘制  "+number(w.draws)+U"    在空中  "+number(double(wind.stats().flying)));
            text(sx+19,167,17,number(f.width)+U" × "+number(f.height)+U"    着地  "+number(double(wind.stats().grounded)),dim);
        }
        if(ui.paused||!f.pigment||!f.transmission||ui.lighting!=0){
            float xx=screen.x-337,yy=ui.statistics?207.f:28.f;
            rect(xx,yy,309,48,ink);
            Text s=ui.paused?U"暂停   ":U"";
            if(!f.pigment)s+=U"无朱砂   ";
            if(!f.transmission)s+=U"透光关   ";
            if(ui.lighting)s+=ui.lighting==1?U"侧光":U"逆光";
            text(xx+17,yy+31,18,s);
        }
        float speed=length(f.hand);
        if(speed>.08f){
            float base=screen.x-300;
            rect(base,y-66,272,66,ink);
            auto r=f.camera.right();
            arrow({base+36,y-33},normalize(vec2(dot(f.hand,r),-dot(f.hand,cross(vec3(0,1,0),r)))));
            text(base+70,y-27,20,U"风   "+number(speed,2)+U"  m/s");
            rect(base+70,y-15,178,3,vec4(.45f,.48f,.46f,1));rect(base+70,y-15,178*speed/9,3,pink);
        }
        if(stream.empty())return 0;
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,atlas);
        shader.use();glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(stream.size()*sizeof(Point)),stream.data(),GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES,0,GLsizei(stream.size()));
        glBindVertexArray(0);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
        return unsigned(stream.size()/3);
    }
};
Overlay::Overlay(const std::filesystem::path& p):impl(std::make_unique<Impl>(p)){}
Overlay::~Overlay()=default;
unsigned Overlay::draw(const Frame& f,const Work& s,const Wind& w,const Garden& g,const Display& ui){return impl->display(f,s,w,g,ui);}
}
