// Single source of truth for layout and hit-testing. Logical GLFW coordinates
// and GL pixels both map to this type space, including mixed Retina displays.
namespace lakeUI {
using namespace glm;
using Text=std::u32string;
constexpr const char32_t* titles[]={U"苏堤春晓",U"曲院风荷",U"平湖秋月",U"断桥残雪",U"柳浪闻莺",
    U"花港观鱼",U"雷峰夕照",U"双峰插云",U"南屏晚钟",U"三潭印月"};
struct Station {const char* id;const char32_t* name;};
constexpr Station stops[][8]={
    {{"sudi-walk",U"压堤桥"},{"sudi-arch",U"拱影"},{"landing-su",U"苏堤埠"},{"sudi",U"林荫"}},
    {{"quyuan-lotus",U"荷间"},{"quyuan-fir",U"杉岸"},{"yudai",U"玉带桥"},{"quyuan",U"迎薰阁"}},
    {{"pinghu-windows",U"倚窗"},{"pinghu-cat",U"狸花猫"},{"pinghu-maple",U"秋枝"},{"tea",U"茶席"},{"pinghu-rain",U"灯影"},{"pinghu-fret",U"花窗"},{"pinghu-portrait",U"狸花猫特写"},{"pinghu",U"临湖"}},
    {{"duanqiao-arch",U"桥下"},{"xiling",U"西泠桥"},{"skiff",U"摇橹"},{"duanqiao",U"断桥"}},
    {{"liulang-bird",U"听莺"},{"liulang-walk",U"园门"},{"liulang",U"柳径"}},
    {{"huagang-fish",U"观鱼"},{"huagang-maple",U"枫池"},{"huagang",U"花港"}},
    {{"leifeng-balcony",U"登塔"},{"leifeng-roof",U"飞檐"},{"leifeng-overview",U"塔顶"},{"leifeng-gallery",U"塔身"},{"leifeng",U"长桥"}},
    {{"shuangfeng-ridge",U"云峰"},{"shuangfeng-walk",U"碑亭"},{"shuangfeng",U"舟阵"}},
    {{"jingci-bell",U"钟楼"},{"jingci-strike",U"悬木"},{"jingci-hall",U"深院"},{"jingci-aerial",U"南屏山"},{"jingci-rain",U"山门听雨"},{"jingci",U"山门"}},
    {{"santan-pond",U"岛中池"},{"santan-circle",U"三潭"},{"santan-west",U"石塔"},{"canal",U"系舟"},{"santan",U"湖月"}}
};
inline Station nextStation(const wl::World& w){
    const auto& places=stops[w.site];
    for(unsigned i=0;i+1<std::size(places)&&places[i].id;i++)
        if(w.current==places[i].id&&places[i+1].id)return places[i+1];
    return places[0];
}
constexpr const char32_t* weather[]={U"晴",U"雨",U"雾",U"雪"};
constexpr const char32_t* timeName[]={U"正午",U"晚霞",U"星夜",U"晨曦"};
constexpr const char32_t* plant[]={U"春",U"夏",U"秋",U"冬"};
constexpr const char32_t* intent[]={U"春  晴  晨曦",U"夏  晴  正午",U"秋  晴  星夜",U"冬  雪  正午",U"春  晴  正午",
    U"秋  晴  正午",U"秋  晴  晚霞",U"春  雾  晨曦",U"秋  晴  晚霞",U"秋  晴  星夜"};
enum Code {
    Outside=-1,Background,Toggle,Walk,Detail,Poem,Fly,Boat,BoatPlay,Bell,Return,Teapot,Photo,Tour,Pause,
    DistanceUp,DistanceDown,Pitch,Quality,Map,Sound,Glide,EgretRide,
    FirstSite=30,Sky=40,Hour=50,Season=60,Extra=70
};
struct Item {
    vec4 box;
    int id=0;
    Text label;
    bool selected=false;
};
inline vec2 canvas(int width,int height){
    return vec2(width,height)*std::max(900.f/height,1280.f/width);
}
struct Panel {
    static constexpr float x=29,y=29,width=438,height=836;
    std::vector<Item> items;
    vec4 card{};
    explicit Panel(const wl::World& w,int season,bool paused,bool eco,bool mute){
        int i=w.site;
        const auto& sky=w.weather;
        auto add=[&](float left,float top,float size,float h,int action,Text name,bool selected=false){
            items.push_back({{left,top,size,h},action,std::move(name),selected});
        };
        if(!w.panel){
            card={x,y,215,55};
            add(x,y,215,55,Toggle,U"湖山    /    天候    +");
            return;
        }
        card={x,y,width,height};
        add(x+355,y+14,66,35,Toggle,U"收起");
        for(int j=0;j<10;++j)
            add(x+20+(j%2)*202,y+68+(j/2)*39,194,35,FirstSite+j,titles[j],i==j);
        add(x+20,y+273,62,37,Walk,U"步行");
        add(x+88,y+273,98,37,Detail,nextStation(w).name);
        add(x+192,y+273,62,37,Fly,U"飞行");
        add(x+260,y+273,64,37,EgretRide,w.wing<0?U"随鹭":U"接管",w.wing>=0);
        add(x+330,y+273,86,37,Map,U"游湖图");
        add(x+20,y+318,396,38,Poem,Text(U"应用意境      ")+intent[i]);
        for(int j=0;j<4;++j){
            float l=x+97+j*81;
            add(l,y+380,76,35,Sky+j,weather[j],j==sky.sky);
            add(l,y+423,76,35,Hour+j,timeName[j],j==sky.hour);
            add(l,y+466,76,35,Season+j,plant[j],j==season);
        }
        add(x+20,y+513,100,33,DistanceUp,U"雾更浓");
        add(x+128,y+513,100,33,DistanceDown,U"望更远");
        add(x+20,y+571,95,37,Extra,U"西泠桥");
        add(x+121,y+571,95,37,Extra+1,U"玉带桥");
        add(x+222,y+571,95,37,Extra+2,U"小瀛洲");
        add(x+323,y+571,93,37,Extra+3,U"三石塔");
        add(x+20,y+616,125,37,Boat,w.cruise.aboard?U"就近上岸":U"小舟入湖",w.cruise.aboard);
        add(x+155,y+616,125,37,BoatPlay,w.cruise.aboard?(w.cruise.automatic?U"停舟":w.cruise.docked()?U"返航":U"续航"):(w.current=="landing"?U"苏堤埠":U"岛上码头"),w.cruise.automatic);
        add(x+290,y+616,126,37,Bell,U"听晚钟");
        add(x+20,y+661,108,37,Tour,w.guided?U"接管镜头":U"十景导览",w.guided&&!w.oneShot);
        add(x+134,y+661,104,37,Glide,w.guided&&w.oneShot?U"接管":U"此景运镜",w.guided&&w.oneShot);
        add(x+244,y+661,82,37,Pause,paused?U"继续":U"暂停",paused);
        add(x+332,y+661,84,37,Photo,U"留影");
        add(x+20,y+706,125,37,Quality,eco?U"画质  均衡":U"画质  艺术");
        add(x+155,y+706,125,37,Sound,mute?U"开启声音":U"静音",mute);
        add(x+290,y+706,126,37,Pitch,U"操作说明");
        add(x+20,y+769,191,44,Teapot,U"回到茶席");
        add(x+219,y+769,197,44,Return,U"归桃花屿");
    }
    int at(vec2 p)const{
        auto in=[&](vec4 r){return p.x>=r.x&&p.y>=r.y&&p.x<r.x+r.z&&p.y<r.y+r.w;};
        if(!in(card))return Outside;
        for(const auto& item:items)if(in(item.box))return item.id;
        return Background;
    }
};
}
namespace lakeUI {
// The chart uses the live terrain and physical water, not a separate map
// texture. Label and hit centres share the camera projection at every DPI.
inline wl::CameraPose chartCamera(float aspect){
    wl::CameraPose c;c.eye={-1280,5050,107};
    c.yaw=0;c.pitch=-1.57078f;
    float span=std::max(5620.f,9380.f/std::max(.28f,aspect));
    c.fov=glm::degrees(2.f*std::atan(span/(2*c.eye.y)));
    return c;
}
struct Chart {
    vec2 size{};
    mat4 transform{};
    struct Pin { vec2 tip;vec4 label; };
    std::array<Pin,10> pins;
    vec4 back{};
    vec2 pixel(vec3 xyz)const{
        vec4 q=transform*vec4(xyz,1);
        return size*(.5f+vec2(q)*vec2(.5f,-.5f)/q.w);
    }
    vec2 position(vec2 p)const{return pixel(wl::at(p,std::max(0.f,wl::ground(p))));}
    explicit Chart(vec2 extent):size(extent){
        float aspect=size.x/size.y;
        transform=wl::lens(chartCamera(aspect),aspect);
        back=vec4(size.x-216,32,178,48);
        // Icons are identities, not camera coordinates. Twin Peaks is
        // indexed by the Hongchun monument; the mountains have their own pins.
        const char* ids[]={"yadi","quyuan","pinghu","duan","orioles","fishpond","leifeng","hongchun","bell","santan"};
        for(int i=0;i<10;++i)pins[i].tip=position(wl::anchor(ids[i]));
        // Labels are in latitude order on each bank. Leader lines keep
        // their target while the type retains a minimum readable separation.
        const int banks[2][5]={{1,7,0,5,-1},{3,2,4,9,6}};
        for(int side:{0,1}){
            float h=size.y/2;
            float scale=std::min(size.x/9380.f,size.y/5620.f);
            float x=size.x/2+(side?2900:-2230)*scale;
            float top=h+(side?-1910.f:-1450.f)*scale;
            for(int k=0;k<(side?6:4);++k){
                int i=k==5?8:banks[side][k];
                float height=std::max(top,pins[i].tip.y);
                if(!side&&i==1)height-=37;
                if(side&&i==9)height+=15;
                pins[i].label=vec4(x-(side?0:156),height-21,156,42);
                top=height+66;
            }
        }
    }
    int at(vec2 p)const{
        auto in=[&](vec4 r){return p.x>=r.x&&p.y>=r.y&&p.x<r.x+r.z&&p.y<r.y+r.w;};
        if(in(back))return Map;
        for(int i=0;i<10;i++)if(in(pins[i].label)||distance(pins[i].tip,p)<13.f)return FirstSite+i;
        return Background;
    }
};
}
