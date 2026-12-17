// Single source of truth for layout and hit-testing. Logical GLFW coordinates
// and GL pixels both map to this type space, including mixed Retina displays.
namespace lakeUI {
using namespace glm;
using Text=std::u32string;
constexpr const char32_t* titles[]={U"苏堤春晓",U"曲院风荷",U"平湖秋月",U"断桥残雪",U"柳浪闻莺",
    U"花港观鱼",U"雷峰夕照",U"双峰插云",U"南屏晚钟",U"三潭印月"};
constexpr const char32_t* detail[]={U"压堤桥",U"荷间",U"倚窗",U"桥下",U"听莺",U"观鱼",U"登塔",U"湖上",U"钟楼",U"岛中池"};
constexpr const char* stops[]={"sudi-walk","quyuan-lotus","pinghu-windows","duanqiao-arch","liulang-bird",
    "huagang-fish","leifeng-balcony","shuangfeng","jingci-bell","santan-pond"};
constexpr const char32_t* weather[]={U"晴",U"雨",U"雾",U"雪"};
constexpr const char32_t* timeName[]={U"正午",U"晚霞",U"星夜",U"晨曦"};
constexpr const char32_t* plant[]={U"春",U"夏",U"秋",U"冬"};
constexpr const char32_t* intent[]={U"春  晴  晨曦",U"夏  晴  正午",U"秋  晴  星夜",U"冬  雪  正午",U"春  晴  正午",
    U"秋  晴  正午",U"秋  晴  晚霞",U"春  雾  晨曦",U"秋  晴  晚霞",U"秋  晴  星夜"};
enum Code {
    Outside=-1,Background,Toggle,Walk,Detail,Poem,Fly,Boat,BoatPlay,Bell,Return,Teapot,Photo,Tour,Pause,
    DistanceUp,DistanceDown,Pitch,Quality,Map,Sound,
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
        add(x+20,y+273,92,37,Walk,U"步行");
        add(x+120,y+273,92,37,Detail,detail[i]);
        add(x+220,y+273,92,37,Fly,U"飞行");
        add(x+320,y+273,96,37,Map,U"俯瞰");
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
        add(x+155,y+616,125,37,BoatPlay,w.cruise.aboard?(w.cruise.automatic?U"停舟":U"续航"):U"码头",w.cruise.automatic);
        add(x+290,y+616,126,37,Bell,U"听晚钟");
        add(x+20,y+661,125,37,Tour,w.guided?U"接管镜头":U"十景导览",w.guided);
        add(x+155,y+661,125,37,Pause,paused?U"继续":U"暂停",paused);
        add(x+290,y+661,126,37,Photo,U"留影");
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
