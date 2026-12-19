// A reference index at left, a miniature horizontal or vertical gate at
// right. The proportion of each gate comes straight from the source plate.
using Ruler=lakeUI::Panel;
for(float rule:{57.f,450.f,542.f,649.f})
    rect(left+20,top+rule,396,1,vec4(.68f,.82f,.765f,.36f));
auto flushRight=[&](float base,float size,const Text& captionText,vec4 tint){
    text(left+414-width(size,captionText),top+base,size,captionText,tint);
};
text(left+22,top+83,19,lake.quyuanPage?U"曲院近观   /   杉岸":U"十景同幅",brass);
text(left+22,top+286,19,lake.quyuanPage?U"迎薰阁":U"借景与旅拍",brass);
flushRight(286,16,lake.quyuanPage?U"点选只换机位与镜头":U"两处借景    /    六帧旅照",dim);
if(activePlate>=0){
    const auto& lens=wl::plates[activePlate];
    text(left+22,top+480,19,lakeUI::plateName[activePlate],white);
    flushRight(480,18,number(lens.width*lakeUI::plateScale)+U" × "+number(lens.height*lakeUI::plateScale),dim);
}else if(lake.quyuanPage){
    int close=wl::quyuanIndex(lake.current);
    Text subject=close<0?U"选择上方机位":lakeUI::closeName[close];
    text(left+22,top+480,19,subject,white);
    flushRight(480,17,U";    上一处       '    下一处",brass);
    text(left+22,top+517,17,U"按 P 收起   /   保留当前时令，可飞行近看",dim);
}else{
    text(left+22,top+483,19,U"选择上方机位，按原图比例取景",white);
    text(left+22,top+517,17,U"可再选时令，调整物候、天候、时辰与雾量",dim);
}
text(left+22,top+570,19,U"晚霞入夜    /    拖动天色",brass);
if(sky.twilight>=0)flushRight(570,17,lakeUI::timeLabel(sky.hour,sky.twilight)+U"   "+number(100*sky.twilight,1)+U" %",white);
else flushRight(570,17,lakeUI::timeName[sky.hour],dim);
const vec3 hue[]={vec3(.952f,.606f,.295f),vec3(.982f,.459f,.335f),vec3(.792f,.495f,.65f),
                  vec3(.417f,.495f,.819f),vec3(.194f,.286f,.537f)};
for(int i=0;i<4;++i)for(int j=0;j<18;++j){
    float pixel=Ruler::railLeft+(i*18+j)*5.f;
    rect(pixel,Ruler::railY-4,5,8,vec4(mix(hue[i],hue[i+1],(j+.5f)/18.f),1));
}
for(int i=0;i<5;++i){
    float middle=Ruler::railPosition(Ruler::stopsDusk[i]);
    rect(middle-1,Ruler::railY-6,2,12,vec4(white.r,white.g,white.b,.78f));
    text(middle-17,top+631,17,lakeUI::sunsetLabel[i],dim);
}
if(sky.twilight>=0||sky.hour==1||sky.hour==2){
    float target=sky.twilight>=0?sky.twilight:sky.hour==2?1.f:0.f;
    float dial=Ruler::railPosition(target);
    rect(dial-6,Ruler::railY-12,12,24,ink);
    rect(dial-4,Ruler::railY-10,8,20,ui.panelHover>=lakeUI::Dusk?brass:white);
}
Text now=Text(lakeUI::plant[ui.season])+U"    "+lakeUI::weatherLabel(sky.sky,sky.clearing)+U"    "+
         lakeUI::timeLabel(sky.hour,sky.twilight)+U"    雾量 × "+number(sky.visibility,2);
text(left+22,top+680,18,now,jade);
if(changing)flushRight(680,17,ui.paused?U"继续后渐变":U"渐变中",brass);
text(left+22,top+819,16,U"Shift + 滚轮变焦      C 对焦      H 隐藏界面",dim);
