// The pavilion turns a few degrees relative to the long tea terrace.
// Both editable roots are in metres. Their local north points along -frame.v.
#include "TeaLanding.inl"

void lotusBuildings(Model& model){
    Site h(model);
    const auto a=lotusIslet(),p=lotusPavilion();
    constexpr float y=1.218f,stage=2.005f;
    auto elements=[&](Frame axis,float level,const std::string& prefix){
        auto base=axis(0,level,0);
        appendStudio(h.world,h.s,prefix+"-s",base,axis.u);
        appendStudio(h.world,h.m,prefix+"-m",base,axis.u);
        appendStudio(h.world,h.d,prefix+"-d",base,axis.u);
        appendStudio(h.world,h.f,prefix+"-f",base,axis.u);
    };
    elements(p,stage,"architecture/qy");
    elements(a,y,"architecture/quay");

    // Mirrors the wireframes in collection 80 of the two editable masters.
    // Local coordinates derive from the existing registration. Decimal
    // places below preserve alignment, not survey accuracy.
    // BEGIN QY coverage from quyuan.py
    // Pavilion / apron / west flights
    h.floor(p.move(0,0),6.936f,7.063f,2.005f);
    h.floor(p.move(-5.224f,-2.288f),3.511f,7.983f,1.218f);
    h.floor(p.move(-4.314f,0),1.692f,2.208f,1.6115f,0.46513f);
    h.wall(p(-5.16f,1.203f),p(-3.468f,1.203f),0.082f,1.218f,2.177f);
    h.wall(p(-3.325f,1.269f),p(-3.325f,3.407f),0.073f,2.005f,2.62f);
    h.wall(p(-5.16f,-1.203f),p(-3.468f,-1.203f),0.082f,1.218f,2.177f);
    h.wall(p(-3.325f,-1.269f),p(-3.325f,-3.407f),0.073f,2.005f,2.62f);
    h.floor(Frame(p(4.314f,0),-p.u),1.692f,2.208f,1.6115f,0.46513f);
    h.wall(p(5.16f,1.203f),p(3.468f,1.203f),0.082f,1.218f,2.177f);
    h.wall(p(3.325f,1.269f),p(3.325f,3.407f),0.073f,2.005f,2.62f);
    h.wall(p(5.16f,-1.203f),p(3.468f,-1.203f),0.082f,1.218f,2.177f);
    h.wall(p(3.325f,-1.269f),p(3.325f,-3.407f),0.073f,2.005f,2.62f);
    h.wall(p(-6.932f,1.628f),p(-3.486f,1.628f),0.072f,1.218f,1.832f);
    h.wall(p(-6.892f,1.627f),p(-6.892f,-1.456f),0.072f,1.218f,1.832f);
    h.wall(p(-2.994f,3.307f),p(-2.994f,3.307f),0.129f,2.005f,5.536f);
    h.wall(p(-2.923695f,3.172f),p(-1.375689f,3.172f),0.079f,2.005f,5.259f);
    h.wall(p(-1.305384f,3.307f),p(-1.305384f,3.307f),0.129f,2.005f,5.536f);
    h.wall(p(1.305384f,3.307f),p(1.305384f,3.307f),0.129f,2.005f,5.536f);
    h.wall(p(1.375689f,3.172f),p(2.923695f,3.172f),0.079f,2.005f,5.259f);
    h.wall(p(-3.381f,3.421f),p(3.381f,3.421f),0.082f,2.005f,2.622f);
    h.wall(p(-0.932f,2.985f),p(0.932f,2.985f),0.195f,2.005f,2.436f);
    h.wall(p(2.994f,3.307f),p(2.994f,3.307f),0.129f,2.005f,5.536f);
    h.wall(p(2.859f,3.236695f),p(2.859f,1.389798f),0.079f,2.005f,5.259f);
    h.wall(p(2.994f,1.319493f),p(2.994f,1.319493f),0.129f,2.005f,5.536f);
    h.wall(p(2.994f,-1.319493f),p(2.994f,-1.319493f),0.129f,2.005f,5.536f);
    h.wall(p(2.859f,-1.389798f),p(2.859f,-3.236695f),0.079f,2.005f,5.259f);
    h.wall(p(2.994f,-3.307f),p(2.994f,-3.307f),0.129f,2.005f,5.536f);
    h.wall(p(2.923695f,-3.172f),p(1.375689f,-3.172f),0.079f,2.005f,5.259f);
    h.wall(p(1.305384f,-3.307f),p(1.305384f,-3.307f),0.129f,2.005f,5.536f);
    h.wall(p(-1.305384f,-3.307f),p(-1.305384f,-3.307f),0.129f,2.005f,5.536f);
    h.wall(p(-1.375689f,-3.172f),p(-2.923695f,-3.172f),0.079f,2.005f,5.259f);
    h.wall(p(3.381f,-3.421f),p(-3.381f,-3.421f),0.082f,2.005f,2.622f);
    h.wall(p(-2.994f,-3.307f),p(-2.994f,-3.307f),0.129f,2.005f,5.536f);
    h.wall(p(-2.859f,-3.236695f),p(-2.859f,-2.313246f),0.079f,2.005f,5.259f);
    h.wall(p(-2.777f,-2.313246f),p(-1.916112f,-2.647355f),0.061f,2.005f,5.259f);
    h.wall(p(-2.994f,-1.319493f),p(-2.994f,-1.319493f),0.129f,2.005f,5.536f);
    h.wall(p(-2.994f,1.319493f),p(-2.994f,1.319493f),0.129f,2.005f,5.536f);
    h.wall(p(-2.859f,1.389798f),p(-2.859f,3.236695f),0.079f,2.005f,5.259f);
    h.roof(p.move(0,0),9.26f,10.484f,5.92892f);
    h.wall(p(-2.488f,2.596f),p(-2.488f,2.596f),0.106f,6.74f,8.716f);
    h.wall(p(-2.43023f,2.461f),p(-1.142538f,2.461f),0.079f,6.74f,8.491f);
    h.wall(p(-1.084768f,2.596f),p(-1.084768f,2.596f),0.106f,6.74f,8.716f);
    h.wall(p(-1.026998f,2.461f),p(1.026998f,2.461f),0.087f,6.74f,6.88f);
    h.wall(p(1.084768f,2.596f),p(1.084768f,2.596f),0.106f,6.74f,8.716f);
    h.wall(p(1.142538f,2.461f),p(2.43023f,2.461f),0.079f,6.74f,8.491f);
    h.wall(p(2.488f,2.596f),p(2.488f,2.596f),0.106f,6.74f,8.716f);
    h.wall(p(2.353f,2.53823f),p(2.353f,1.093574f),0.079f,6.74f,8.491f);
    h.wall(p(2.488f,1.035804f),p(2.488f,1.035804f),0.106f,6.74f,8.716f);
    h.wall(p(2.353f,0.978034f),p(2.353f,-0.978034f),0.087f,6.74f,6.88f);
    h.wall(p(2.488f,-1.035804f),p(2.488f,-1.035804f),0.106f,6.74f,8.716f);
    h.wall(p(2.353f,-1.093574f),p(2.353f,-2.53823f),0.079f,6.74f,8.491f);
    h.wall(p(2.488f,-2.596f),p(2.488f,-2.596f),0.106f,6.74f,8.716f);
    h.wall(p(2.43023f,-2.461f),p(1.142538f,-2.461f),0.079f,6.74f,8.491f);
    h.wall(p(1.084768f,-2.596f),p(1.084768f,-2.596f),0.106f,6.74f,8.716f);
    h.wall(p(1.026998f,-2.461f),p(-1.026998f,-2.461f),0.087f,6.74f,6.88f);
    h.wall(p(-1.084768f,-2.596f),p(-1.084768f,-2.596f),0.106f,6.74f,8.716f);
    h.wall(p(-1.142538f,-2.461f),p(-2.43023f,-2.461f),0.079f,6.74f,8.491f);
    h.wall(p(-2.488f,-2.596f),p(-2.488f,-2.596f),0.106f,6.74f,8.716f);
    h.wall(p(-2.353f,-2.53823f),p(-2.353f,-1.815902f),0.079f,6.74f,8.491f);
    h.wall(p(-2.271f,-1.815902f),p(-1.839865f,-2.395454f),0.061f,6.74f,8.491f);
    h.wall(p(-2.488f,-1.035804f),p(-2.488f,-1.035804f),0.106f,6.74f,8.716f);
    h.wall(p(-2.353f,-0.978034f),p(-2.353f,0.978034f),0.087f,6.74f,6.88f);
    h.wall(p(-2.488f,1.035804f),p(-2.488f,1.035804f),0.106f,6.74f,8.716f);
    h.wall(p(-2.353f,1.093574f),p(-2.353f,2.53823f),0.079f,6.74f,8.491f);
    h.roof(p.move(0,0),7.96f,8.57f,9.59608f);
    // Tea terrace / hall / garden wall
    h.floor(a.move(10.223f,-0.752f),14.994f,11.59f,1.218f);
    h.wall(a(2.855f,4.923f),a(17.674999f,4.923f),0.084f,1.218f,1.468f);
    h.wall(a(17.607f,0.789f),a(17.607f,4.839f),0.087f,1.218f,1.468f);
    h.wall(a(8.1805f,-0.755f),a(8.1805f,-0.755f),0.126f,1.218f,4.244f);
    h.wall(a(8.254001f,-0.882f),a(10.759334f,-0.882f),0.081f,1.218f,3.97f);
    h.wall(a(10.832834f,-0.755f),a(10.832834f,-0.755f),0.126f,1.218f,4.244f);
    h.wall(a(10.996334f,-0.882f),a(11.178333f,-1.342f),0.069f,1.218f,3.501f);
    h.wall(a(13.321667f,-0.882f),a(13.139668f,-1.342f),0.069f,1.218f,3.501f);
    h.wall(a(13.485167f,-0.755f),a(13.485167f,-0.755f),0.126f,1.218f,4.244f);
    h.wall(a(13.558667f,-0.882f),a(16.064001f,-0.882f),0.081f,1.218f,3.97f);
    h.wall(a(16.137501f,-0.755f),a(16.137501f,-0.755f),0.126f,1.218f,4.244f);
    h.wall(a(16.0105f,-0.8285f),a(16.0105f,-3.1025f),0.081f,1.218f,3.97f);
    h.wall(a(16.137501f,-3.176f),a(16.137501f,-3.176f),0.126f,1.218f,4.244f);
    h.wall(a(16.0105f,-3.2495f),a(16.0105f,-5.5235f),0.081f,1.218f,3.97f);
    h.wall(a(16.137501f,-5.597f),a(16.137501f,-5.597f),0.126f,1.218f,4.244f);
    h.wall(a(16.064001f,-5.47f),a(13.558667f,-5.47f),0.081f,1.218f,3.97f);
    h.wall(a(13.485167f,-5.597f),a(13.485167f,-5.597f),0.126f,1.218f,4.244f);
    h.wall(a(13.321667f,-5.47f),a(13.139668f,-5.01f),0.069f,1.218f,3.501f);
    h.wall(a(10.996334f,-5.47f),a(11.178333f,-5.01f),0.069f,1.218f,3.501f);
    h.wall(a(10.832834f,-5.597f),a(10.832834f,-5.597f),0.126f,1.218f,4.244f);
    h.wall(a(10.759334f,-5.47f),a(8.254001f,-5.47f),0.081f,1.218f,3.97f);
    h.wall(a(8.1805f,-5.597f),a(8.1805f,-5.597f),0.126f,1.218f,4.244f);
    h.wall(a(8.3075f,-5.5235f),a(8.3075f,-3.2495f),0.081f,1.218f,3.97f);
    h.wall(a(8.1805f,-3.176f),a(8.1805f,-3.176f),0.126f,1.218f,4.244f);
    h.wall(a(8.3075f,-3.1025f),a(8.3075f,-0.8285f),0.081f,1.218f,3.97f);
    h.wall(a(8.316f,-0.636f),a(10.746f,-0.636f),0.144f,1.218f,1.763f);
    h.wall(a(13.572001f,-0.636f),a(16.002001f,-0.636f),0.144f,1.218f,1.763f);
    h.roof(a.move(12.159f,-3.176f),9.612f,6.683f,4.892285f);
    h.wall(a(3.036f,-1.717f),a(4.964f,-1.717f),0.128f,0.718f,3.999f);
    h.wall(a(6.9375f,-1.717f),a(8.3265f,-1.717f),0.128f,0.718f,3.999f);
    h.roof(a.move(5.951f,-1.717f),2.226f,0.441f,3.958f);
    // END QY coverage from quyuan.py

    // Retain the existing east inscription and table settings.
    auto eastDoor=Frame(p.p,-p.v).move(0,2.994f+.356f);
    gardenBoard(h,eastDoor,stage+3.585f-.561f);
    teaLanding(h,a,y);
    const auto first=model.batches.size();
    h.finish(2050,433,215,47,"qy.terrace");
    for(auto i=first;i<model.batches.size();++i)
        model.batches[i].courtReceiver=true;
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
