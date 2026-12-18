// Optional native graphics test. Reads back precisely the density field
// used in the running renderer, independently of the normal beauty pass.
#include "Renderer.hpp"
#include "Shader.h"
#include "West.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using namespace glm;
using namespace grove;
#include "../src/WindWaveTexture.inl"
#include "../src/PondFlux.inl"

using Path=std::filesystem::path;
using Samples=std::vector<vec4>;
void require(bool c,const char* message){if(!c)throw std::runtime_error(message);}
constexpr int width=PondFlux::span;
constexpr int pad=3,side=width-2*pad;
static_assert(side==wl::waveSide);
double rms(const Samples& a,const Samples& b){
    double sum=0;
    for(int y=pad;y<width-pad;y++)for(int x=pad;x<width-pad;x++){
        dvec3 d=dvec3(a[x+y*width])-dvec3(b[x+y*width]);
        sum+=dot(d,d);
    }
    return std::sqrt(sum/double(3*side*side));
}
void run(const Path& assets,const Path& out,GLuint vao){
    auto scene=wl::create(assets);
    WindWaveTexture waves;
    waves.begin(false);
    int calls=0;
    while(true){
        size_t budget=1240000;
        ++calls;
        if(waves.transfer(scene->waveNoise,budget))break;
        require(calls<180,"partial spectrum upload did not finish");
    }
    require(calls>1&&scene->waveNoise.empty(),"spectrum staging");
    PondFlux map;
    map.program=std::make_unique<Shader>(assets/"shaders/pondFlux.vert",assets/"shaders/pondFlux.frag");
    map.program->use();map.program->setInt("surfaceSpectrum",3);
    map.build();
    waves.bind();
    Work w;
    vec3 light=normalize(vec3(-.24f,.77f,.58f));
    auto draw=[&](float seconds,vec3 wind){
        unsigned old=w.draws;
        map.render(light,wind,0,1.5f,seconds,true,w,vao);
        require(w.draws==old+1,"caustic pass skipped");
        Samples rgb(width*width);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glReadPixels(0,0,width,width,GL_RGBA,GL_FLOAT,rgb.data());
        require(glGetError()==GL_NO_ERROR,"GL error in density field");
        return rgb;
    };
    std::ofstream csv(out/"density.csv");require(csv.good(),"density output");
    csv<<"heading,frame,seconds,band,mean,sd,minimum,maximum,guard_max,frame_rms\n";
    csv<<std::fixed<<std::setprecision(10);
    double seam=0,imbalance=0,peak=0,still=0;
    for(int profile=0;profile<4;profile++){
        vec3 gust=profile==0?vec3(0):profile==1?vec3(1.68f,0,.75f):
                  profile==2?vec3(-2.77f,0,4.81f):vec3(.11f,0,1.42f);
        if(profile==3)light=normalize(vec3(.88f,.286f,-.13f));
        const Samples first=draw(0,gust);
        Samples prev;
        double jump=rms(first,draw(7.25f,gust));
        double near=rms(first,draw(7.25f-.00012207f,gust));
        require(jump<.0001&&near<.021,"spectrum time loop");
        int frames=profile==0?3:profile==1?180:48;
        for(int j=0;j<frames;j++){
            float t=j/60.f;
            auto rgb=draw(t,gust);
            if(j==30&&profile==1){
                std::ofstream image(out/"density.rgba32f",std::ios::binary);
                require(bool(image.write(reinterpret_cast<const char*>(rgb.data()),rgb.size()*sizeof(vec4))),"field readback");
            }
            double delta=j==0?0:rms(rgb,prev);
            for(int k=0;k<3;k++){
                double sum=0,square=0,lo=1e12,hi=0;
                for(int y=0;y<width;y++)for(int x=0;x<width;x++){
                    double a=rgb[y*width+x][k];
                    require(a>=0&&std::isfinite(a),"non-finite or negative flux");
                    if(x>=pad&&x<width-pad&&y>=pad&&y<width-pad){
                        sum+=a;square+=a*a;
                        lo=std::min(a,lo);hi=std::max(a,hi);
                    }
                }
                // A driver may clip a point by its centre. The inward
                // guard, read by bilinear sampling, must still match.
                double nearEdge=0;
                for(int i=pad-1;i<=width-pad;i++)for(int offset:{pad-1,pad}){
                    auto error=[&](int p,int d){
                        nearEdge=std::max(nearEdge,std::abs(double(rgb[p][k])-rgb[p+d][k]));
                    };
                    error(i*width+offset,side);
                    error(offset*width+i,side*width);
                }
                double m=sum/(side*side);
                double sd=std::sqrt(std::max(0.,square/(side*side)-m*m));
                csv<<profile<<','<<j<<','<<t<<','<<k<<','<<m<<','<<sd<<','<<lo<<','<<hi<<','<<nearEdge<<','<<delta<<'\n';
                seam=std::max(seam,nearEdge);imbalance=std::max(imbalance,std::abs(m-1.));
                peak=std::max(peak,hi);
                if(!profile)still=std::max(still,sd);
            }
            prev=std::move(rgb);
        }
        std::cout<<"profile="<<profile<<" periodic_rms="<<jump<<" near_seam_rms="<<near<<" frames="<<frames<<"\n";
    }
    const unsigned n=w.draws;
    map.render(light,vec3(0),0,0,0,false,w,vao);
    map.render(light,vec3(0),1,0,0,true,w,vao);
    map.render(light,vec3(0),0,127,0,true,w,vao);
    map.render(vec3(0,.019f,1),vec3(0),0,0,0,true,w,vao);
    std::cout<<"draws="<<w.draws<<" mean_max_error="<<imbalance<<" guard_max="<<seam<<" peak="<<peak<<" still_sd="<<still<<"\n";
    require(w.draws==n&&map.energy==0,"disabled profiles");
    require(imbalance<.005&&still<.001,"energy mismatch");
    require(peak>1.2,"missing focusing");
    require(seam<.024,"nonperiodic projection");
}
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    if(!glfwInit())return 3;
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GLFW_TRUE);
    auto win=glfwCreateWindow(64,64,"Pool / GL test",nullptr,nullptr);
    if(!win){glfwTerminate();return 4;}
    glfwMakeContextCurrent(win);
    int status=0;
    try{
        require(gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))!=0,"GL loader");
        std::cout<<glGetString(GL_RENDERER)<<" "<<glGetString(GL_VERSION)<<"\n";
        std::filesystem::create_directories(argv[2]);
        GLuint vao=0;glGenVertexArrays(1,&vao);
        run(argv[1],argv[2],vao);
        glDeleteVertexArrays(1,&vao);
        require(glGetError()==GL_NO_ERROR,"release");
    }catch(const std::exception& e){std::cerr<<"caustic check: "<<e.what()<<'\n';status=1;}
    glfwDestroyWindow(win);glfwTerminate();
    return status;
}
