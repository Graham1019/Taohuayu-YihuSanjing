// Shared, editable stone and lamp. The axes and water datum live here,
// including the different alignment of the five bores at each site.
void moonStone(Model& model,Frame a){
    Site h(model);
    appendStudio(model,h.s,"lakeside/moon-s",at(a.p),a.u);
    appendStudio(model,h.m,"lakeside/moon-m",at(a.p),a.u);
    appendStudio(model,h.d,"lakeside/moon-d",at(a.p),a.u);
    h.finish(3700,2970,108,21);
}

// Circular portal. Radial jamb quads and backing wall share one edge around the opening.
#include "ImprintHall.inl"

void imprintMasonry(Site& hall,Frame f,float y){
    Site trim(hall.world);
    auto p=at(f.p,y);
    appendStudio(hall.world,trim.s,"lakeside/imprint-s",p,f.u);
    appendStudio(hall.world,trim.m,"lakeside/imprint-m",p,f.u);
    appendStudio(hall.world,trim.d,"lakeside/imprint-d",p,f.u);
    trim.finish(2100,487,91,34);
    auto portal=f.move(0,-2.764f);
    for(float sign:{-1.f,1.f})hall.wall(portal(.762f*sign,0),portal(3.764f*sign,0),.223f,y,y+4.221f);
    auto stone=f.move(0,4.279f);
    hall.wall(stone(-7.7695f,0),stone(7.7695f,0),.106f,y,y+.646f);
    for(float x:{-7.7695f,-5.064f,-2.81f,-1.01f,1.01f,2.81f,5.064f,7.7695f})
        hall.wall(stone(x-.027f,0),stone(x+.027f,0),.102f,y+.646f,y+.868f);
}
void heartPavilion(Model& model){
    auto f=imprint();
    float y=1.155f;
    Site h(model);
    quay(h,f.move(0,.106f),15.77f,8.626f,y,false,true);
    // Abut the new paving at -4.207 rather than laying the entrance
    // apron across the first row of slabs on the same plane.
    ledge(h,f.move(0,-4.86425f),y,6.361f,1.3145f,slate);
    float top=y+4.347f;
    imprintMasonry(h,f,y);
    // Central opening faces the southern stone. The narrower lateral bays frame the other two.
    constexpr float stations[]={-6.585f,-2.401f,2.401f,6.585f};
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,k*2.946f,k);
        bearing(h,row,top,13.513f,1.103f,beams);
        for(float t:stations){
            auto p=row.move(t,0);
            column(h,p,y,top+.088f,.193f,beams);
            bracket(h,p,top+.085f,.979f,beams);
        }
        for(int j=0;j<3;j++){
            float w=stations[j+1]-stations[j];
            auto p=row.move(.5f*(stations[j+1]+stations[j]),0);
            if(k>0){
                imprintFret(h,p,top-.955f,w-.298f,j-1);
                if(j!=1)imprintSeat(h,p,y,w-.282f);
            }else if(j!=1)
                fret(h,row.move(j==0?-5.088f:5.088f,0),top-.857f,2.705f,.559f,beams,2);
        }
    }
    for(float k:{-1.f,1.f}){
        auto flank=f.rotate(pi*.5f*k).move(0,6.565f);
        bearing(h,flank,top,6.228f,1.081f,beams);
        auto wing=f.move(k*9.368f,.988f).rotate(.292f*k);
        quay(h,wing,6.541f,4.707f,y+.019f,true);
        openHall(h,wing,y+.019f,5.671f,3.631f,2.958f,2,1,beams,.846f);
        imprintJoin(h,f,wing,k,y,top);
        woodGuard(h,wing.move(0,1.802f),y,5.623f,.826f,beams);
    }
    RoofFinish roof{tile,ridge,beams,1.028f,1.242f};
    roof.sealRidge=true;
    xieshan(h,f,top+.077f,15.778f,8.464f,2.526f,roof,.477f);
    for(int i=-5;i<=5;i++){
        auto a=f.move(1.072f*i,0);
        box(h.d,a,top-.137f,i%2?.067f:.123f,i%2?.041f:.113f,5.855f,dark,47);
    }
    for(int j=-1;j<=1;j++)
        box(h.m,f.move(0,1.973f*j),top-.198f,13.142f,.119f,.152f,beams.shade(.81f));
    h.finish(2100,445,113,34);
    Site southCourt(model);
    // The stele is 21 m north of the viewing pavilion. A short spur joins the three-bend bridge.
    auto st=Frame(f.p+vec2(8.58f,-19.17f),f.u);
    quay(southCourt,st,5.817f,5.771f,1.098f,true);
    walkway(southCourt,{{-463.94f,533.564f},{-458.05f,523.27f},{-449.46f,526.47f},{-441.945f,509.405f}},
        2.689f,1.098f,Rail::Rock);
    trestle(southCourt,{-453.756f,524.87f},st(0,-2.375f),2.145f,1.095f,1.098f,Rail::None);
    walkway(southCourt,{{-436.11f,497.43f},{-433.57f,488.97f},{-428.53f,480.551f}},
        2.676f,1.074f,Rail::Wood);
    southCourt.finish(1100,259,75,21);
    monument(model,st,9,1.098f);
}


void southernHall(Model& model){
    Site center(model);
    Frame a(anchor("nanshu"),{.898f,.441f});
    auto y=baseHeight(a.p)+.141f;
    ledge(center,a,y,6.786f,6.651f,granite,.721f);
    openHall(center,a,y,4.941f,4.841f,3.231f,1,1,beams,1.039f,false,true);
    xieshan(center,a,y+3.271f,7.361f,7.184f,2.004f,{tile,ridge,beams,.759f,.968f},.719f);
    center.finish(1242,285,79,23);

    // Eastern side of the centre island. Keep the north-south road on the western side open.
    Site wing(model);
    auto p=Frame({-398.028f,451.81f},{-.471f,.882f});
    y=1.222f;
    quay(wing,p,20.91f,11.638f,y,true);
    watersideHall(wing,p,y,19.886f,10.677f,6.234f,cedar,true,false);
    auto end=Frame({-416.937f,472.23f},a.u);
    quay(wing,end,12.934f,12.11f,y,true);
    belvedere(wing,end,y,4.843f,6,3.599f,1.172f,2.479f,beams);
    trestle(wing,{-403.78f,460.633f},{-413.27f,468.803f},3.26f,y,y,Rail::Wood);
    wing.finish(1463,292,59,21);
}
void northPavilions(Model& model){
    Site paths(model);
    float level=1.077f;
    // W30086286 / 87 / 88. The middle of the crossing is itself a small pavilion island.
    walkway(paths,{{-401.051f,424.774f},{-391.05f,401.42f}},2.293f,level,Rail::Rock);
    walkway(paths,{{-387.66f,393.75f},{-379.997f,383.656f}},2.282f,level,Rail::Rock);
    auto middle=Frame({-389.087f,397.523f},{.919f,.396f});
    quay(paths,middle,8.811f,9.344f,level+.029f,true);
    belvedere(paths,middle,level+.029f,2.481f,4,3.662f,.948f,2.161f,pine,true);
    for(float k:{-1.f,1.f})stoneRail(paths,middle.rotate(pi*.5f*k).move(0,4.238f),level,9.089f,.721f);
    paths.finish(1139,276,81,23);

    Site zigzag(model);
    // Each point is a break in the deck centreline from W89568414.
    walkway(zigzag,{{-369.55f,358.62f},{-367.03f,352.04f},{-372.79f,349.42f},
        {-370.19f,343.55f},{-380.19f,337.67f},{-379.14f,335.59f},{-384.09f,332.87f},
        {-385.02f,335.13f},{-388.94f,333.37f},{-387.51f,330.3f},{-390.48f,329.06f},
        {-393.44f,327.44f},{-394.67f,330.65f},{-398.61f,328.56f},{-397.68f,325.62f},
        {-404.41f,322.36f},{-401.52f,316.8f},{-404.37f,315.11f},{-402.03f,310.08f},
        {-404.53f,309.24f},{-400.99f,301.7f},{-397.07f,303.31f},{-393.787f,298.247f}},
        1.961f,level,Rail::Low);
    trestle(zigzag,{-390.48f,329.06f},{-385.93f,319.7f},2.485f,level,level,Rail::Rock);
    auto pavilion=Frame(anchor("kaiwang"),{.884f,.468f});
    quay(zigzag,pavilion,6.792f,6.977f,level+.044f,true);
    belvedere(zigzag,pavilion,level+.044f,2.448f,6,3.293f,1.198f,2.326f,beams);
    auto wan=Frame(anchor("wan"),{.916f,.401f});
    ledge(zigzag,wan,level+.095f,8.492f,8.478f,granite,.586f);
    openHall(zigzag,wan,level+.095f,3.68f,3.68f,3.354f,1,1,beams);
    radialRoof(zigzag,wan,4,level+3.46f,2.893f,0,1.769f,{tile,ridge,beams,.634f,.712f});
    for(int j=0;j<4;j++){
        auto p=wan.rotate(j*pi*.5f).move(1.051f,2.961f);
        box(zigzag.m,p,level+2.698f,4.07f,.18f,1.811f,beams);
        box(zigzag.s,p,level+2.84f,4.43f,.18f,2.133f,tile);
        column(zigzag,p.move(1.27f,.474f),level+.095f,level+2.647f,.127f,beams);
    }
    zigzag.finish(1110,272,68,21);
    Site shrine(model);
    auto entrance=Frame({-386.28f,316.39f},wan.u);
    auto sanctuary=Frame({-371.69f,284.92f},wan.u);
    quay(shrine,entrance,13.136f,12.28f,level+.04f,true);
    openHall(shrine,entrance,level+.04f,10.393f,8.312f,3.616f,3,2,pine,1.044f);
    xieshan(shrine,entrance,level+3.654f,12.712f,10.734f,2.418f);
    ledge(shrine,sanctuary,1.282f,16.854f,14.975f,ash,.821f);
    watersideHall(shrine,sanctuary,1.282f,15.75f,13.281f,7.225f,beams);
    shrine.finish(1345,354,72,19);
    Site dock(model);
    // Preserve the eastern crossing and the pier approaches. The separate southwest ferry is
    // supplied by the boat scene and remains free of railings.
    trestle(dock,{-338.72f,460.9f},{-320.73f,464.624f},2.791f,level,level,Rail::Rock);
    for(auto pair:std::initializer_list<std::pair<vec2,vec2>>{
        {{-265.83f,432.14f},{-279.98f,438.93f}},{{-257.21f,450.62f},{-274.33f,452.23f}},
        {{-264.63f,441.76f},{-275.09f,447.21f}},{{-305.54f,291.82f},{-312.47f,305.97f}}})
        trestle(dock,pair.first,pair.second,3.488f,level,level,Rail::None);
    walkway(dock,{{-285.52f,371.58f},{-284.99f,340.64f},{-287.08f,337.29f}},3.129f,level,Rail::None);
    dock.finish(1291,258,47,22);
}

void islands(Model& model){
    moonStone(model,Frame(anchor("west"),{-.31f,.95f}));
    moonStone(model,Frame(anchor("third"),{.743f,-.669f}));
    moonStone(model,Frame(anchor("east"),{.984f,.173f}));
    heartPavilion(model);
    southernHall(model);
    northPavilions(model);
    // The other two lake islands remain distinct. A low double eave identifies Huxinting.
    Site mid(model);
    auto a=Frame({-513.671f,-397.61f},{.978f,-.209f});
    float y=baseHeight(a.p)+.157f;
    ledge(mid,a,y,17.163f,13.889f,ash,.643f);
    openHall(mid,a,y,14.237f,10.711f,3.834f,3,2,beams,1.124f);
    skirt(mid,a,16.674f,13.746f,10.583f,8.743f,y+3.838f,1.934f,
        {tile,ridge,beams,.967f,1.158f});
    box(mid.s,a,y+6.033f,10.784f,3.325f,8.881f,beams);
    for(float k:{-1.f,1.f})screenWall(mid,a.face(0,4.535f*k,k),y+5.56f,10.643f,2.398f,cedar,glass);
    xieshan(mid,a,y+7.839f,13.462f,11.224f,3.127f);
    mid.finish(2364,341,77,24);
}
