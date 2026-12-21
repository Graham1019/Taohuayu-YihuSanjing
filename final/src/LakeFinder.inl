// The plate gate stays centred in a full window. When the studio card is
// open, put the same gate on a dark mount beside it (or below on portrait).
// Neither overlay enters the negative, the full-window photo, or a survey.
if(activePlate>=0&&lake.frameLines&&!lake.guided){
    const auto& plate=wl::plates[activePlate];
    vec2 span(plate.width,plate.height);
    span*=std::min(screen.x/span.x,screen.y/span.y);
    vec2 rim=(screen-span)*.5f;
    bool inset=f.printBox.z>0;
    if(inset){
        vec2 scale=screen/vec2(f.width,f.height);
        span=vec2(f.printBox.z,f.printBox.w)*scale;
        rim=vec2(f.printBox)*scale;
    }
    const vec4 shade=inset?vec4(.012f,.038f,.046f,1.f):vec4(.008f,.025f,.029f,.562f);
    vec2 farEdge=rim+span;
    rect(0,0,rim.x,screen.y,shade);
    rect(farEdge.x,0,screen.x-farEdge.x,screen.y,shade);
    rect(rim.x,0,span.x,rim.y,shade);
    rect(rim.x,farEdge.y,span.x,screen.y-farEdge.y,shade);
    float line=2.f*std::max(1.f,screen.x/f.width);
    float arm=std::min(26.f,.044f*std::min(span.x,span.y));
    if(inset){
        auto idText=plate.view.id.substr(7);
        Text titleText=Text(idText.begin(),idText.end())+U"     /     "+lakeUI::plateName[activePlate];
        if(span.x>400)titleText+=U"     ·     原幅预览";
        text(rim.x,rim.y-18,19,titleText,jade);
        rect(rim.x,rim.y-9,std::min(span.x,width(19,titleText)),1.5f,vec4(.614f,.757f,.753f,.44f));
    }
    for(int a:{0,1})for(int b:{0,1}){
        vec2 corner=rim+span*vec2(a,b);
        rect(corner.x+(a?-arm:0.f),corner.y-(b?line:0.f),arm,line,brass);
        rect(corner.x-(a?line:0.f),corner.y+(b?-arm:0.f),line,arm,brass);
    }
}
