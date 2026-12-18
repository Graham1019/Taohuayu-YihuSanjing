// The timber pavilion turns a few degrees relative to the long waterside
// paving. The western landing and the eastern tea terrace meet it at the
// same two flights on the measured through axis.
void teaHouse(Site& h,Frame a,float y){
    const Paint teaWood(0x59392b,Timber),panel(0x594534,Window);
    auto house=a.move(12.159f,-3.176f);
    openHall(h,house,y,7.957f,4.842f,3.026f,3,2,teaWood,.864f);
    for(int j=0;j<4;j++){
        auto f=house.rotate(j*pi*.5f).move(0,j%2?3.8385f:2.297f);
        int n=j%2?2:3;
        float step=(j%2?4.594f:7.677f)/n;
        for(int i=0;i<n;i++){
            auto bay=f.move((i+.5f-.5f*n)*step,0);
            if(n==3&&i==1){
                fret(h,bay,y+2.31f,step,.485f,teaWood,2);
                for(float k:{-1.f,1.f}){
                    auto leaf=bay.move(k*step*.415f,-.249f).rotate(.655f*k);
                    screenWall(h,leaf,y,.562f,2.279f,teaWood,panel,true);
                }
            }else screenWall(h,bay,y,step-.057f,2.896f,teaWood,panel,n==3);
            box(h.m,bay.move(-.5f*step,0),y+1.448f,.137f,2.896f,.136f,teaWood,15);
        }
    }
    xieshan(h,house,y+3.047f,9.612f,6.683f,1.767f,
        {tile,ridge,teaWood,.496f,.787f,false,true,false,true},.548f);
    for(float k:{-1.f,1.f}){
        auto wing=house.move(k*2.628f,2.54f);
        box(h.m,wing,y+.237f,2.483f,.456f,.231f,ivory);
        box(h.m,wing,y+.498f,2.542f,.099f,.31f,teaWood);
        h.wall(wing(-1.215f,0),wing(1.215f,0),.144f,y,y+.545f);
    }
    // A tiled, whitewashed screen with an open doorway onto the north path.
    auto wall=a.move(5.951f,-1.717f);
    gardenWall(h,wall.move(-1.951f,0),y,1.928f,2.781f,ivory);
    gardenWall(h,wall.move(1.681f,0),y,1.389f,2.781f,ivory);
    box(h.m,wall,y+2.569f,1.984f,.418f,.264f,ivory,51);
    box(h.m,wall,y+2.764f,2.04f,.126f,.385f,ridge,51);
    box(h.s,wall,y+2.852f,2.046f,.122f,.486f,tile,51);
    for(int i=-4;i<=4;i++)
        cord(h.d,wall(i*.221f,y+2.914f,-.275f),wall(i*.221f,y+2.914f,.275f),.048f,ridge,5);
    box(h.m,wall,y+2.36f,2.071f,.154f,.318f,teaWood);
    for(float k:{-1.f,1.f}){
        auto side=wall.move(k*.949f,0);
        box(h.m,side,y+1.169f,.124f,2.339f,.308f,teaWood,15);
        box(h.m,side,y+.133f,.162f,.281f,.351f,ash);
    }
    h.roof(wall,2.226f,.441f,y+2.74f);
}

void lotusPlinth(Site& h,Frame a,Frame p,float y,float stage){
    const Paint white(0xe4dfd5,Wall),elm(0x785135,Timber);
    // The white apron overhangs two pairs of feet. Water and daylight remain
    // visible under the centre of the south front, as in O02 and 1566.
    ledge(h,p,stage,6.936f,7.063f,white,.945f);
    box(h.m,p,stage-.032f,6.983f,.072f,7.121f,elm,15);
    box(h.s,p,stage-.009f,6.923f,.021f,7.062f,elm.shade(.495f),16);
    for(int i=0;i<17;i++){
        auto plank=p.move(0,(i-8)*.411f);
        box(h.m,plank,stage-.026f,6.903f,.063f,.405f,
            elm.shade(.889f+.182f*noise(i+27)),16);
    }
    for(float side:{-1.f,1.f}){
        for(float x:{-3.036f,-1.987f,1.987f,3.036f}){
            auto foot=p.move(x,side*3.27f);
            box(h.s,foot,.18f,.411f,1.858f,.411f,white,15);
            box(h.d,foot,.021f,.419f,.263f,.419f,Paint(0x8b9381));
            box(h.d,foot,.986f,.442f,.144f,.442f,white,15);
        }
    }
    // Lower platform, slightly raked in plan relative to the timber frame.
    quay(h,a.move(10.223f,-.752f),14.994f,11.59f,y,true);
    auto west=p.move(-5.224f,-2.288f);
    quay(h,west,3.511f,7.983f,y,true);
    for(float k:{-1.f,1.f}){
        const float low=5.16f,high=3.468f;
        stairs(h,p(k*low,0),p(k*high,0),y,stage,2.208f,granite,true);
        for(float s:{-1.f,1.f}){
            float edge=s*1.203f;
            auto top=p(k*high,edge),base=p(k*low,edge);
            h.wall(top,base,.082f,y,stage+.172f);
            Frame guard(p(k*3.325f,s*2.34f),p.v);
            woodGuard(h,guard,stage,2.151f,.599f,elm,false);
        }
    }
    woodGuard(h,p.move(-5.217f,1.627f),y,3.482f,.587f,elm);
    woodGuard(h,Frame(p(-6.892f,.084f),p.v),y,3.127f,.586f,elm);
    // An edging at the water side of the tea tables, low enough to leave a
    // clear view of both the stone parapet and the terrace opposite.
    auto edge=a.move(10.265f,4.923f);
    box(h.m,edge,y+.089f,14.817f,.171f,.196f,ash);
    box(h.d,edge,y+.184f,14.863f,.046f,.227f,granite);
    h.wall(edge(-7.41f,0),edge(7.41f,0),.084f,y,y+.25f);
    box(h.m,a.move(17.607f,2.817f),y+.089f,.19f,.171f,4.052f,ash);
    h.wall(a(17.607f,.789f),a(17.607f,4.839f),.087f,y,y+.25f);
    // Two continuous binders under the overhanging portion.
    for(float x:{6.36f,14.83f})box(h.m,a.move(x,3.247f),y-.293f,.308f,.252f,3.247f,ash);
}

#include "TeaLanding.inl"

void lotusBuildings(Model& model){
    Site h(model);
    const auto a=lotusIslet(),p=lotusPavilion();
    constexpr float y=1.218f,stage=2.005f;
    lotusPlinth(h,a,p,y,stage);
    yingxun(h,Frame(p.p,-p.v),stage);
    teaHouse(h,a,y);
    teaLanding(h,a,y);
    h.finish(2050,433,215,47,"qy.terrace");
}

#include "LotusBridge.inl"
#include "NineTurns.inl"

void lotusCrossings(Model& model){
    constexpr float y=1.078f;
    Site path(model);
    lotusStoneBridge(path,lotusFront(),20.677f,19.858f,true);
    path.finish(1712,346,91,31,"qy.east");
    Site western(model);
    lotusStoneBridge(western,lotusRear(),5.236f,13.331f,false);
    trestle(western,{-1659.71f,-931.18f},{-1665.82f,-915.79f},2.219f,y,y,Rail::Rock);
    trestle(western,{-1755.37f,-794.46f},{-1751.29f,-814.86f},2.23f,y,y,Rail::Wood);
    walkway(western,{{-1755.22f,-897.84f},{-1747.41f,-897.92f},{-1747.26f,-904.04f},
        {-1741.57f,-903.89f},{-1741.58f,-901.01f},{-1730.98f,-900.96f}},1.712f,y,Rail::Low);
    joinBridgeDetail(western);
    western.finish(1012,285,74,24,"qy.west");
}
