// Optional native GL test. Capture the actual deformed water grid, a
// just-landed leaf and a wind-blown fragment at many positions. Find
// the containing triangle on the CPU using the captured positions,
// independent of how GLSL locates the non-uniform grid cell.
#include "Shader.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
using namespace glm;
using Path=std::filesystem::path;
using Points=std::vector<vec3>;
constexpr int cells=176,side=cells+1;
void require(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
std::string source(const Path& path,int depth=0){
    std::ifstream f(path);std::string line,result;
    require(bool(f)&&depth<8,"GLSL input");
    while(std::getline(f,line)){
        if(line.rfind("#include \"",0)==0)
            result+=source(path.parent_path()/line.substr(10,line.find('"',10)-10),depth+1);
        else result+=line+'\n';
    }
    return result;
}
// Link the same vertex shader with transform feedback as the sole output.
struct Capture {
    GLuint program;
    explicit Capture(const Path& file){
        auto text=source(file);
        const char* str=text.c_str();
        GLuint vertex=glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex,1,&str,nullptr);
        glCompileShader(vertex);
        GLint ok=0;glGetShaderiv(vertex,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char log[4096]={};
            glGetShaderInfoLog(vertex,4096,nullptr,log);
            throw std::runtime_error(log);
        }
        program=glCreateProgram();
        glAttachShader(program,vertex);
        const char* output="world";
        glTransformFeedbackVaryings(program,1,&output,GL_INTERLEAVED_ATTRIBS);
        glLinkProgram(program);
        glDeleteShader(vertex);
        glGetProgramiv(program,GL_LINK_STATUS,&ok);
        require(ok,"transform feedback link");
    }
    ~Capture(){glDeleteProgram(program);}
    GLint loc(const char* name)const{return glGetUniformLocation(program,name);}
    void run(Points& positions,vec3 eye,float seconds,float gust,bool mirror=false)const{
        glUseProgram(program);
        glUniform3f(loc("eye"),eye.x,mirror?-eye.y:eye.y,eye.z);
        glUniform3fv(loc("lakeViewer"),1,&eye.x);
        glUniform3f(loc("wind"),gust,0,.31f*gust);
        glUniform3f(loc("drift"),.085f*seconds,.167f*seconds,0);
        glUniform4f(loc("season"),0,0,1,0);
        glUniform4f(loc("climate"),0,gust<1.f?.875f:0,0,0);
        glUniform4f(loc("hull"),eye.x+.3f,eye.z+.2f,.6f,.8f);
        glUniform1f(loc("speed"),4.5f);
        glUniform1i(loc("rippleCount"),2);
        glUniform4f(loc("ripples[0]"),eye.x-1.f,eye.z,seconds*.171f,.5f);
        glUniform4f(loc("ripples[1]"),eye.x+2.1f,eye.z-2.f,.591f,.81f);
        glUniform1i(loc("cells"),cells);
        glUniform1f(loc("seconds"),seconds);
        glUniform1i(loc("instanced"),1);
        glBeginTransformFeedback(GL_POINTS);
        glDrawArrays(GL_POINTS,0,GLsizei(positions.size()));
        glEndTransformFeedback();
        glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER,0,GLsizeiptr(positions.size()*3*sizeof(float)),positions.data());
        require(glGetError()==GL_NO_ERROR,"capture vertices");
    }
};
double sample(const Points& grid,vec3 p){
    int x=0,z=0;
    while(x<cells-1&&grid[x+1].x<p.x)++x;
    while(z<cells-1&&grid[(z+1)*side].z<p.z)++z;
    const int k=x+z*side;
    dvec3 a=grid[k],b=grid[k+1],c=grid[k+side+1],d=grid[k+side];
    double u=(p.x-a.x)/(b.x-a.x),v=(p.z-a.z)/(d.z-a.z);
    require(u>=0&&u<=1&&v>=0&&v<=1,"coverage of contact");
    if(u>=v)return a.y*(1-u)+b.y*(u-v)+c.y*v;
    return a.y*(1-v)+d.y*(v-u)+c.y*u;
}
void run(const Path& dir,const Path& out,GLuint vao){
    static_assert(sizeof(vec3)==12,"point layout");
    Capture surface(dir/"westLake.vert"),drift(dir/"west.vert"),floating(dir/"plant.vert");
    GLuint buffers[2]{};glGenBuffers(2,buffers);
    // Keep the dormant, snow-only roof sampler complete during the test.
    GLuint roof=0;glGenTextures(1,&roof);glBindTexture(GL_TEXTURE_2D,roof);
    float clear=1.f;
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,1,1,0,GL_DEPTH_COMPONENT,GL_FLOAT,&clear);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,buffers[0]);
    glVertexAttribPointer(5,4,GL_FLOAT,GL_FALSE,sizeof(vec4),nullptr);
    glVertexAttrib4f(0,0,0,0,1);
    glVertexAttrib4f(1,0,1,0,1);
    glVertexAttrib4f(6,0,0,0,1);
    glVertexAttrib4f(7,1,0,1,-1);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER,buffers[1]);
    glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER,side*side*3*sizeof(float),nullptr,GL_STREAM_READ);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,buffers[1]);
    glEnable(GL_RASTERIZER_DISCARD);
    constexpr int m=4096;
    std::vector<vec4> input(m);
    Points lake(side*side),world(m),reflected(m);
    std::ofstream log(out/"waterline.csv");
    log<<"x,y,z,time_s,wind_x,source,samples,crest_mm,trough_mm,max_gap_error_mm,mean_abs_mm,mirror_max_mm\n";
    std::mt19937 seed(0x99713045);
    auto offset=[&](){return float(seed()%200001)/100000.f-1.f;};
    double minHeight=0,maxHeight=0,largest=0,pair=0;
    int samples=0;
    for(vec3 eye:{vec3(-1403.2f,2.36f,-916.18f),vec3(-901.f,1.5f,1361.f),
                  vec3(-461.47f,1.58f,573.5f),vec3(41.65f,35.f,-64.86f)})
    for(float gust:{.41f,3.24f,9.7f})for(float t:{.153f,3.73f,14.912f,62.11f,328.882f}){
        glDisableVertexAttribArray(5);
        surface.run(lake,eye,t,gust);
        glEnableVertexAttribArray(5);
        for(int j=0;j<m;++j){
            float span=j%3==0?3.1f:j%3==1?17.24f:38.16f;
            input[j]=vec4(eye.x+span*offset(),.007f,eye.z+span*offset(),1);
        }
        glBufferData(GL_ARRAY_BUFFER,m*sizeof(vec4),input.data(),GL_STREAM_DRAW);
        // Isolate the centre of each floating object. Species 65–67
        // are curled leaves and 68 is a much thinner seed hull.
        for(int pick:{22,49,65,66,67,68}){
            glVertexAttrib4f(4,float(pick>=65?49:pick),.161f,0,1);
            if(pick>=65)glVertexAttrib4f(7,1,.258f,.3f,float(pick));
            else glVertexAttrib4f(7,1,0,1,-1);
            const auto& cap=pick==22?drift:floating;
            cap.run(world,eye,t,gust);
            cap.run(reflected,eye,t,gust,true);
            double high=0,low=0,worst=0,sum=0,repeat=0;
            for(int j=0;j<m;++j){
                auto p=world[j];
                double h=sample(lake,p);
                double expected=pick==22?.007:pick==49?.0019+.0015-.081*.024:
                    pick==68?.00091:.00153;
                double delta=std::abs(double(p.y)-h-expected);
                require(std::isfinite(delta)&&std::isfinite(reflected[j].y),"nonfinite contact");
                high=std::max(high,h);low=std::min(low,h);
                worst=std::max(worst,delta);sum+=delta;
                repeat=std::max(repeat,double(length(p-reflected[j])));
            }
            samples+=m;
            minHeight=std::min(minHeight,low);maxHeight=std::max(maxHeight,high);
            largest=std::max(largest,worst);pair=std::max(pair,repeat);
            log<<eye.x<<','<<eye.y<<','<<eye.z<<','<<t<<','<<gust<<','<<pick<<','<<m<<','
               <<high*1000<<','<<low*1000<<','<<worst*1000<<','<<sum*1000/m<<','<<repeat*1000<<'\n';
        }
    }
    log.close();
    std::cout<<std::setprecision(8)<<"waterline samples="<<samples<<" crest_mm="<<maxHeight*1000
        <<" trough_mm="<<minHeight*1000<<" max_error_mm="<<largest*1000
        <<" mirror_delta_mm="<<pair*1000<<'\n';
    require(minHeight<-.011&&maxHeight>.011&&largest<.000125&&pair<.00001,"waterline agreement");
    glDisable(GL_RASTERIZER_DISCARD);
    glUseProgram(0);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER,0,0);
    glDeleteBuffers(2,buffers);
    glDeleteTextures(1,&roof);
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
    auto win=glfwCreateWindow(64,64,"Waterline / GL test",nullptr,nullptr);
    if(!win){glfwTerminate();return 4;}
    glfwMakeContextCurrent(win);
    int status=0;
    try{
        require(gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))!=0,"GL loader");
        std::cout<<glGetString(GL_RENDERER)<<" "<<glGetString(GL_VERSION)<<"\n";
        std::filesystem::create_directories(argv[2]);
        GLuint vao=0;glGenVertexArrays(1,&vao);
        run(Path(argv[1])/"shaders",argv[2],vao);
        glDeleteVertexArrays(1,&vao);
        require(glGetError()==GL_NO_ERROR,"release");
    }catch(const std::exception& e){std::cerr<<"waterline check: "<<e.what()<<'\n';status=1;}
    glfwDestroyWindow(win);glfwTerminate();
    return status;
}
