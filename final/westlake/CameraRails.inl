// Short camera tracks in metres relative to the surveyed view. The opening
// frame is always the bookmark, and no geometry is adjusted to suit a lens.
// right / rise / forward / end focal angle ratio / pan in frame widths.
namespace {
struct RailShot {
    const char* id;
    float side,up,ahead,lens,pan;
};
constexpr RailShot tracks[]={
    {"sudi",-.47f,.31f,6.72f,.919f,.013f},
    {"sudi-arch",-3.5f,-.45f,2.4f,.91f,.025f},
    {"sudi-walk",.31f,.295f,3.02f,.87f,.008f},
    {"quyuan",-5.73f,.83f,2.8f,.93f,.021f},
    {"quyuan-lotus",.691f,.21f,.621f,1.027f,-.015f},
    {"quyuan-fir",3.24f,.55f,2.21f,.94f,-.036f},
    {"pinghu",4.31f,-.62f,2.45f,.935f,-.027f},
    {"pinghu-windows",.19f,-.02f,.37f,.897f,.027f},
    {"pinghu-fret",.045f,-.08f,.348f,.951f,.014f},
    {"pinghu-rain",.71f,.146f,.49f,1.025f,.012f},
    {"jingci-strike",-.66f,.175f,.311f,.966f,.044f},
    {"jingci-rain",-1.88f,.64f,1.83f,.962f,.023f},
    {"pinghu-cat",.106f,-.093f,.026f,1.046f,-.012f},
    {"pinghu-portrait",-.061f,.041f,-.082f,1.01f,-.005f},
    {"pinghu-maple",.41f,.117f,.21f,.917f,-.036f},
    {"duanqiao",-.28f,.68f,.57f,.853f,.032f},
    {"duanqiao-arch",1.05f,-.37f,.55f,.964f,-.016f},
    {"duanqiao-walk",.13f,-.15f,1.61f,.895f,.056f},
    {"xiling",-1.36f,-.32f,2.13f,.911f,-.013f},
    {"skiff",-1.61f,.36f,-.512f,.966f,.033f},
    {"liulang",.35f,-.156f,5.17f,.91f,-.004f},
    {"liulang-bird",.31f,.247f,.317f,.773f,-.028f},
    {"huagang",.22f,-.401f,1.18f,.952f,.006f},
    {"huagang-fish",.37f,.44f,.421f,1.08f,.027f},
    {"huagang-maple",-.9975f,.4575f,1.095f,.95f,-.034f},
    {"leifeng",-1.33f,.69f,1.07f,.957f,-.039f},
    {"leifeng-roof",17.7f,8.57f,-4.53f,1.026f,-.01f},
    {"leifeng-overview",-22.6f,12.17f,-15.2f,.971f,.044f},
    {"leifeng-gallery",2.86f,3.26f,-1.9f,1.024f,-.038f},
    {"shuangfeng",.92f,.379f,1.19f,1.f,.035f},
    {"shuangfeng-ridge",-4.76f,.719f,2.437f,.93f,.054f},
    {"jingci",-2.77f,.188f,3.792f,.901f,.057f},
    {"jingci-aerial",22.6f,17.7f,7.34f,.932f,-.011f},
    {"jingci-bell",-.41f,.216f,.051f,.969f,.023f},
    {"jingci-hall",1.f,.68f,1.68f,.952f,.013f},
    {"santan",.632f,.221f,-.137f,.914f,.012f},
    {"santan-pond",.71f,.46f,1.04f,.933f,.032f},
    {"santan-west",-.811f,.391f,-.524f,.96f,.044f},
    {"santan-circle",.083f,-.023f,.62f,.926f,-.017f},
    {"tea",.069f,-.081f,.081f,.96f,-.015f},
    {"teacup",-.042f,.036f,-.064f,.951f,.009f},
    {"canal",2.36f,-.421f,.734f,1.044f,-.042f},
    {"yudai",1.71f,.175f,.86f,.938f,-.023f},
    {"lake",-57.f,23.f,165.f,.906f,.018f}
};
}
CameraPose glide(const View& v,float phase){
    auto shot=RailShot{"",0,0,0,.89f,.026f};
    for(auto& s:tracks)if(v.id==s.id){shot=s;break;}
    CameraPose c;
    c.look(v.eye,v.target,v.fov);
    float f=smoothstep(0.f,1.f,phase);
    if(f==0)return c;
    float eased=f*(1-f)*4;
    vec3 up(0,1,0),right=c.right(),forward=cross(up,right);
    vec3 offset=f*(shot.ahead*forward+shot.side*right+up*shot.up);
    // A shallow arc reveals parallax. Do not change the look-at point based
    // on terrain height or model bounds, which would cause camera judder.
    offset+=forward*(eased*.027f*std::abs(shot.side));
    c.look(v.eye+offset,v.target,v.fov*mix(1.f,shot.lens,f));
    c.yaw+=shot.pan*f*radians(v.fov);
    return c;
}
