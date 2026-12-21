// Jingci follows the slight westward rotation of the surveyed temple axis.
// The bell chamber is open above its lower windows. No hidden roof cuts through the bell.
void skirt(Site& h,Frame a,float width,float depth,float w,float d,float y,float rise,
           RoofFinish finish){
    for(int j=0;j<4;j++){
        auto f=a.rotate(j*pi*.5f);
        float x=(j%2?depth:width)*.5f,z=(j%2?width:depth)*.5f;
        float sx=(j%2?d:w)*.5f,sz=(j%2?w:d)*.5f;
        auto point=[&](float u,float t){
            float level=y+rise*pitchProfile(t)+finish.curl*endRise(u)*sq(1-t);
            return f(u*(x+(sx-x)*t),level,z+(sz-z)*t);
        };
        tileFan(h,point,x*2,rise,z-sz,finish);
        roofRidge(h,[&](float t){return point(1,t);},.185f*finish.scale,finish,true);
        float overhang=z-sz;
        h.roof(f.move(0,z-.5f*overhang),x*2,overhang,y+rise*.354f);
    }
}
void piercedRoundel(Site& h,Frame a,float y,float radius){
    Paint outer(0x787875),inset(0x3f4340);
    auto center=at(a.p,y);
    tube(h.m,center,center+at(a.v)*.148f,radius,radius*.971f,22,outer,2);
    tube(h.m,center+at(a.v)*.134f,center+at(a.v)*.162f,radius*.816f,radius*.843f,22,inset,2);
    auto p=[&](float t,float r){return a(cosf(t)*r*radius,y+sinf(t)*r*radius,.186f);};
    for(int j=0;j<24;j++){
        cord(h.d,p(tau*j/24,.897f),p(tau*(j+1)/24,.897f),.027f,marble);
        if(j%2==1)cord(h.f,p(tau*j/24,.761f),p(tau*j/24,.976f),.022f,granite,5);
    }
    auto q=[&](float x,float z){return a(radius*x,y+radius*z,.216f);};
    beam(h.d,q(.131f,-.842f),q(-.102f,.816f),.079f,.077f,granite);
    for(float k:{-1.f,1.f})for(int i=-1;i<=1;i++){
        float dt=i*.413f;
        auto scroll=[&](float t){
            return q(k*(.324f+.242f*cosf(t)*(1-.12f*t)),dt+.196f*sinf(t)*(1-.09f*t));};
        for(int j=0;j<9;j++)cord(h.f,scroll(j*.772f),scroll((j+1)*.772f),.033f,ash);
        beam(h.d,q(0,dt-.207f),scroll(2.6f),.055f,.05f,marble);
    }
}

void bronzeBell(Site& h,Frame a){
    // P04. Separate casting, headstock, log and lashings. The handedness of
    // local E,N,Up is converted at cook time. Axis here is the temple datum.
    Site bronze(h.world),beam(h.world);
    const vec3 p=at(a.p,11.48f);
    appendStudio(h.world,bronze.m,"lakeside/bell-m",p,a.u);
    appendStudio(h.world,bronze.d,"lakeside/bell-d",p,a.u);
    appendStudio(h.world,bronze.f,"lakeside/bell-f",p,a.u);
    bronze.finish(0,436,59,24,"np.casting");
    appendStudio(h.world,beam.m,"lakeside/beam-m",p,a.u);
    appendStudio(h.world,beam.d,"lakeside/beam-d",p,a.u);
    beam.finish(0,115,42,0,"np.striker");
    h.wall(a.p,a.p,1.15f,10.35f,14.95f);
    // Include the entire drawn path and the rebound of the free end.
    h.wall(a(1.1f,0),a(3.65f,0),.166f,strikerHeight-.17f,strikerHeight+.20f);
}

void bellHall(Model& model){
    auto a=courttower();
    Site h(model);
    constexpr float base=5.446f,upper=10.35f;
    const auto red=Paint(0x732d21,Lacquer);
    const auto ribs=Paint(0x496b73,Timber);
    ledge(h,a,base,11.271f,12.333f,granite,.865f);
    stairs(h,a(8.179f,0),a(5.601f,0),5,base,4.5f);
    stairs(h,a(0,-7.44f),a(0,-6.111f),5,base,3.5f);
    openHall(h,a,base,9.37f,10.162f,4.144f,3,3,red,1.166f,true);
    for(int i=0;i<4;i++){
        auto side=a.rotate(i*pi*.5f);
        auto row=side.move(0,(i%2)?4.621f:5.053f);
        float width=(i%2)?10.07f:9.334f;
        bool open=i==2||i==3;
        for(float k:{-1.f,1.f}){
            float gap=open?1.842f:0;
            float w=.5f*width-gap;
            auto panel=row.move(k*(gap+.5f*w),0);
            box(h.s,panel,base+1.965f,w,3.972f,.261f,ocher);
            box(h.m,panel,base+.198f,w,.395f,.375f,marble);
            h.wall(panel(-.5f*w,0),panel(.5f*w,0),.146f,base,base+3.921f);
            piercedRoundel(h,panel.move(0,.139f),base+2.256f,.632f);
            if(open){
                box(h.m,row.move(k*1.888f,.079f),base+1.936f,.332f,3.823f,.43f,red);
                box(h.m,row.move(k*1.642f,-.147f),base+1.748f,.264f,3.523f,.252f,beams);
            }
        }
        if(open)box(h.m,row,base+3.635f,3.72f,.391f,.291f,red);
    }
    // The bronze bell occupies one tall room behind the two upper eaves.
    const RoofFinish styleBase{tile,ridge,beams,1.092f,1.094f,true};
    skirt(h,a,12.718f,13.439f,8.074f,8.30f,9.593f,1.148f,styleBase);
    ledge(h,a,upper,9.142f,9.381f,beams,.472f);
    openHall(h,a,upper,8.082f,8.525f,4.734f,3,3,red,1.046f,true);
    for(int i=0;i<4;i++){
        auto side=a.rotate(i*pi*.5f);
        auto row=side.move(0,(i%2)?4.02f:4.235f);
        float w=(i%2)?8.499f:8.055f;
        auto bay=row.move(0,.421f);
        for(int j=-1;j<=1;j++){
            auto p=row.move(j*w/3,0);
            if(j!=0||i!=0){
                screenWall(h,p,upper,w/3,2.535f,beams,paper,false,true,2);
                woodGuard(h,bay.move(j*w/3,0),upper,w/3,.661f,ribs,true);
            }else fret(h,p,upper+2.211f,w/3,.41f,beams);
        }
        box(h.m,row,upper+3.018f,w,.885f,.214f,ivory);
        box(h.m,row.move(0,.08f),upper+3.047f,w,.267f,.231f,red);
        for(float x:{-1.f,1.f}){
            box(h.m,bay.move(w*x*.384f,0),upper+.339f,.803f,.41f,.127f,ribs);
            box(h.d,bay.move(w*x*.384f,.051f),upper+.339f,.69f,.323f,.067f,patina);
        }
        auto attic=row.move(0,-.159f);
        fret(h,attic,upper+3.49f,w,1.176f,beams,1);
        if(i==2||i==3){
            auto plaque=row.move(0,1.621f);
            inscription(h,plaque,upper+3.798f,.692f,1.268f,27,rouge);
            for(float k:{-1.f,1.f})beam(h.d,plaque(k*.205f,upper+4.131f,0),
                row(k*.205f,upper+4.185f,.119f),.076f,.084f,cedar);
        }
    }
    skirt(h,a,11.203f,11.824f,7.666f,7.993f,13.221f,1.081f,{tile,ridge,beams,1.012f,1.008f,true});
    xieshan(h,a,15.243f,9.83f,10.162f,2.519f,{tile,ridge,beams,.976f,.981f,true},.713f,ivory);
    stairs(h,a(0,13.659f),a(0,4.48f),5.043f,upper,2.346f,oak);
    for(float k:{-1.f,1.f}){
        auto p=a(1.177f*k,5.043f,13.659f),q=a(1.177f*k,upper,4.48f);
        plank(h.m,p+.91f*up,q+.91f*up,.133f,.125f,beams);
        for(int i=0;i<=12;i++){
            auto v=glm::mix(p,q,i/12.f);
            box(h.m,Frame(xz(v),a.u),v.y+.467f,.106f,.987f,.115f,beams);
        }
        h.wall(xz(p),xz(q),.082f,5,upper+1);
    }
    // The upper floor is boarded around the bell. Narrow brass lines on the
    // darkened floor define the clear space for the suspended wooden striker.
    for(int j=-16;j<=16;j++)
        box(h.d,a.move(j*.264f,0),upper+.008f,.26f,.014f,8.53f,beams.shade(.81f+.271f*noise(j)),16);
    for(float r:{1.363f,1.429f}){
        for(int i=0;i<36;i++){
            auto p=at(a.p+r*unit(i*tau/36),upper+.017f);
            auto q=at(a.p+r*unit((i+1)*tau/36),upper+.017f);
            plank(h.d,p,q,.02f,.009f,brass,16);
        }
    }
    for(float k:{-1.f,1.f}){
        auto flight=a.move(0,14.781f);
        box(h.m,flight.move(k*1.561f,0),5.126f,.243f,.291f,2.613f,ash);
        for(float u:{-3.93f,3.93f})pendant(h,a(k*3.489f,u),14.514f,.725f,false);
    }
    ledge(h,a.move(0,14.84f),5.051f,3.268f,2.586f,slate,.268f);
    ledge(h,a.move(12.79f,0),5.057f,9.324f,4.767f,slate,.282f);
    bronzeBell(h,a);
    h.finish(3240,466,93,24);
}

#include "Threshold.inl"
#include "Guardian.inl"

// A pair of ochre wings frame the north entrance and the sight line to Nanping.
void mountainGate(Model& model){
    Site h(model);
    auto f=courtyard();
    constexpr float high=6.536f;
    const Paint cinnabarWood(0x953331,Lacquer);
    ledge(h,f.move(0,.26f),high,27.681f,21.992f,granite,1.717f);
    thresholdFlight(h,f,-15.151f,-10.617f,5.437f,high,8.321f,true);
    stairs(h,f(0,15.592f),f(0,11.203f),5.034f,high,10.416f,ash);
    // Transfer the four intermediate studs over the windows. The sill,
    // lintel and their short supporting jambs are part of JingciGate.
    framedHall(h,f,high,25.69f,19.141f,5.38f,5,3,beams,1.43f,true,[&](Frame p,int face,int bay){
        constexpr float radius=.146f*1.43f;
        if(face%2==0&&(bay==1||bay==4)){
            column(h,p,high,high+1.382f,radius,beams,false,true,false);
            drum(h.s,p.p,high+3.778f,high+5.38f,radius*.919f,radius*.883f,10,beams);
        }else column(h,p,high,high+5.38f,radius,beams,false,true);
    });
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,9.614f*k,k);
        for(float side:{-1.f,1.f}){
            auto p=row.move(3.14f*side,.159f);
            column(h,p,high,high+4.966f,.217f,rouge);
        }
        bearing(h,row,high+4.544f,6.631f,1.461f,cinnabarWood,true);
        box(h.m,row.move(0,-.096f),high+4.754f,6.531f,.596f,.316f,cinnabarWood);
        for(int j=-8;j<=8;j++){
            float x=1.511f*j;
            if(k<0){
                if(std::abs(j)==3||std::abs(j)==7)pendant(h,row(x,.341f),high+4.762f,.533f);
            }else if(fabsf(x)>2.14f)pendant(h,row(x,.574f),high+4.821f,.657f);
        }
        if(k<0)gateJoinery(h,row,high);
        else inscription(h,row.move(0,.387f),high+4.531f,3.697f,.832f,18,ink);
        for(float side:{-1.f,1.f}){
            auto interiorPost=f.move(k*5.389f,side*3.207f);
            column(h,interiorPost,high,high+5.04f,.278f,cinnabarWood);
            box(h.m,interiorPost.move(k*2.33f,0),high+4.867f,5.233f,.346f,.375f,rouge);
        }
    }
    northHall(h,f,high);
    gateCrest(h,f,high+5.37f+4.134f);
    // The original posts, plaque, swinging grille and detached ridge
    // ornaments remain in their measured frames. Apertures cut the walls
    // all the way through to the standing structure.
    Site gate(model);
    appendStudio(model,gate.s,"architecture/np-gate-s",f(0,high,0),f.u);
    appendStudio(model,gate.m,"architecture/np-gate-m",f(0,high,0),f.u);
    appendStudio(model,gate.d,"architecture/np-gate-d",f(0,high,0),f.u);
    appendStudio(model,gate.f,"architecture/np-gate-f",f(0,high,0),f.u);
    gate.finish(2890,578,127,36,"np.gate");
    // BEGIN JingciGate proxies from jingci.py
    h.wall(f(12.941f,-9.466001f),f(3.297f,-9.466001f),0.231f,6.536f,11.917f);
    h.wall(f(1.633382f,-8.342921f),f(1.761632f,-9.733018f),0.092f,6.567f,10.431f);
    h.wall(f(3.284f,-9.498f),f(1.9f,-9.498f),0.172f,6.536f,11.266f);
    h.wall(f(-3.297f,-9.466001f),f(-12.941f,-9.466001f),0.231f,6.536f,11.917f);
    h.wall(f(-1.761632f,-9.733018f),f(-1.633382f,-8.342921f),0.092f,6.567f,10.431f);
    h.wall(f(-1.9f,-9.498f),f(-3.284f,-9.498f),0.172f,6.536f,11.266f);
    h.wall(f(12.904f,9.59f),f(12.904f,-9.59f),0.193f,6.536f,11.754f);
    h.wall(f(-12.941f,9.466001f),f(-3.297f,9.466001f),0.231f,6.536f,11.917f);
    h.wall(f(-3.284f,9.498f),f(-1.9f,9.498f),0.172f,6.536f,11.266f);
    h.wall(f(3.297f,9.466001f),f(12.941f,9.466001f),0.231f,6.536f,11.917f);
    h.wall(f(1.9f,9.498f),f(3.284f,9.498f),0.172f,6.536f,11.266f);
    h.wall(f(-12.904f,-9.59f),f(-12.904f,9.59f),0.193f,6.536f,11.754f);
    h.roof(f.move(0,0),30.391f,22.48f,13.37357f);
    // END JingciGate proxies
    for(float k:{-1.f,1.f}){
        auto p=f.move(k*5.427f,-12.37f);
        box(h.s,p,5.451f,1.396f,.88f,1.401f,ash);
        box(h.d,p,5.884f,1.474f,.132f,1.483f,granite);
        gateGuardian(h,p.face(0,0,-1),6.041f,k);
        h.wall(p.p,p.p,.737f,5,7.8f);
        auto wing=f.move(k*(k<0?25.04f:20.147f),-3.692f);
        float width=k<0?23.069f:13.278f;
        ledge(h,wing,5.399f,width,10.894f,ash,.729f);
        watersideHall(h,wing,5.4f,width,10.464f,7.302f,beams,false,true);
        gardenWall(h,f.move(k*(k<0?25.148f:20.558f),-9.72f),5.263f,width,3.991f,ocher);
    }
    // Stone paths continue to the gate behind a shallow four-step forecourt. Low
    // copings and planted bronze bowls lead towards the lions on the landing.
    ledge(h,f.move(0,-21.297f),5.458f,4.635f,12.392f,slate,.612f);
    ledge(h,f.move(0,-18.846f),5.437f,20.583f,7.504f,slate,.613f);
    ledge(h,f.move(0,-25.241f),5.436f,9.641f,5.041f,slate,.51f);
    // The two lateral landings stop 122 mm apart at the change of width.
    // An inset sill carries walkers over this joint in both directions.
    ledge(h,f.move(0,-22.66f),5.435f,9.637f,.174f,ash,.511f,true,false);
    thresholdFlight(h,f,-29.287f,-27.448f,4.973f,5.458f,9.548f,false);
    for(float side:{-1.f,1.f}){
        auto p=f.move(side*4.74f,-19.49f);
        lathe(h.m,p.p,5.454f,1,12,Paint(0x665849),{{0,.494f},{.142f,.521f},{.261f,.396f},
            {.47f,.412f},{.583f,.83f},{.938f,1.012f},{.965f,.879f}},2,pi/12,false);
        drum(h.m,p.p,6.392f,6.438f,.931f,.917f,16,bronze,2);
        drum(h.m,p.p,6.441f,6.449f,.856f,.841f,16,Paint(0x473626),2);
        h.wall(p.p,p.p,.917f,5.41f,6.445f);
        lathe(h.d,p.p,5.454f,1,12,brass,{{.186f,.486f},{.216f,.464f},
            {.232f,.451f}},3,pi/12,false);
        lathe(h.d,p.p,5.454f,1,12,bronze,{{.579f,.827f},{.604f,.858f},
            {.641f,.872f}},3,pi/12,false);
        lathe(h.d,p.p,5.454f,1,12,brass,{{.893f,1.006f},{.944f,1.028f},
            {.961f,.96f}},3,pi/12,false);
        auto hedge=f.move(8.851f*side,-20.112f);
        stoneRail(h,hedge,5.437f,2.178f,.702f,true,true,ash);
        auto west=f.rotate(side*pi*.5f).move(-side*24.671f,4.762f);
        box(h.m,west,5.459f,6.292f,.346f,.232f,ash);
        stairs(h,f(7.5f*side,-23.754f),f(7.5f*side,-22.476f),5,5.437f,5.378f,ash);
    }
    // O09, on the observer's right. Position and reverse face are an
    // interpretation of the west shelter. No unreadable text is supplied.
    // The original east monument remains a separate, unchanged site below.
    auto west=f.move(-17.f,-18.42f);
    Site shrine(model);
    appendStudio(model,shrine.s,"architecture/np-west-s",west(0,5.273f,0),west.u);
    appendStudio(model,shrine.m,"architecture/np-west-m",west(0,5.273f,0),west.u);
    appendStudio(model,shrine.d,"architecture/np-west-d",west(0,5.273f,0),west.u);
    appendStudio(model,shrine.f,"architecture/np-west-f",west(0,5.273f,0),west.u);
    shrine.finish(1180,258,71,23,"np.west");
    stairs(h,west(0,-4.176f),west(0,-3.01f),5.f,5.273f,3.12f,ash,false);
    // BEGIN JingciShelter proxies from jingci.py
    h.floor(west.move(0,0),6.06f,6.06f,5.273f);
    h.wall(west(1.93f,0.516f),west(-1.93f,0.516f),0.289f,5.273f,9.599f);
    h.wall(west(0.702f,-0.06f),west(-0.702f,-0.06f),0.247f,5.273f,5.723f);
    h.wall(west(0.533f,0.11f),west(-0.533f,0.11f),0.132f,5.273f,8.354f);
    h.wall(west(-1.968f,-1.985f),west(-1.968f,0.375f),0.151f,5.273f,9.514f);
    h.wall(west(1.968f,0.375f),west(1.968f,-1.985f),0.151f,5.273f,9.514f);
    h.wall(west(2.016f,2.016f),west(2.016f,2.016f),0.164f,5.273f,9.59f);
    h.wall(west(2.016f,-2.016f),west(2.016f,-2.016f),0.164f,5.273f,9.59f);
    h.wall(west(-2.016f,-2.016f),west(-2.016f,-2.016f),0.164f,5.273f,9.59f);
    h.wall(west(-2.016f,2.016f),west(-2.016f,2.016f),0.164f,5.273f,9.59f);
    h.roof(west.move(0,0),6.034f,6.034f,10.15728f);
    // END JingciShelter proxies
    forecourt(model,f);
    h.finish(2890,578,127,36);
    auto marker=f.face(17.7f,-18.42f,-1);
    auto markerBase=baseHeight(marker.p);
    Site terrace(model);
    ledge(terrace,marker,markerBase+.273f,6.821f,6.436f,granite,.48f);
    stairs(terrace,marker(0,4.108f),marker(0,3.145f),markerBase,markerBase+.273f,3.124f,ash);
    terrace.finish(1090,244,55,20);
    monument(model,marker,8,markerBase+.273f);
}

void censer(Site& h,Frame a,float y,float s){
    // Three curved legs carry a wide cast bronze bowl under a pierced pavilion lid.
    for(int i=0;i<3;i++){
        vec2 d=unit(i*tau/3);
        auto p=at(a.p+.58f*s*d,y);
        auto q=at(a.p+.418f*s*d,y+.69f*s);
        tube(h.m,p,q,.069f*s,.118f*s,7,bronze,2);
        globe(h.d,xz(p),y+.061f*s,.114f*s,7,patina);
    }
    lathe(h.m,a.p,y,s,18,bronze,{{.5f,.412f},{.646f,.812f},{.885f,1.027f},{1.06f,.988f},
        {1.129f,.817f},{1.27f,.79f},{1.314f,1.007f},{1.422f,1.007f}},3);
    for(int i=0;i<6;i++){
        auto p=Frame(a.p,unit(i*pi/3)).move(0,s*.767f);
        box(h.m,p,y+1.948f*s,.071f*s,1.14f*s,.073f*s,bronze);
    }
    radialRoof(h,a,6,y+2.467f*s,s*1.067f,0,s*.517f,{patina,bronze,bronze,.187f*s,.466f*s,false,false});
    finial(h,a.p,y+2.942f*s,.431f*s,brass);
    h.wall(a.p,a.p,s,y,y+2.67f*s);
}
void mainTemple(Model& model){
    Site h(model);
    auto f=courtyard();
    Frame hall({-58.4f,1559.72f},f.u);
    const Paint glazed(0xba7735,Tile),tileEdge(0xd09049,Tile),templeRed(0x9e3827,Lacquer);
    constexpr float y=10.894f;
    ledge(h,f.move(0,31.418f),5.093f,40.531f,35.196f,slate,.318f);
    // The survey slope changes at 49 and 58 metres up the main axis. Keep every
    // tread above the grade, including the cheeks and the short landing at the top.
    auto flight=f.move(2.634f,58);
    stairs(h,flight(0,-10.545f),flight(0,.354f),5.18f,y,19.84f,ash);
    ledge(h,flight.move(0,1.382f),y,26.693f,2.159f,granite,1.201f);
    for(float x:{-9.74f,-2.423f,2.423f,9.74f}){
        auto p=flight(x,5.18f,-10.545f),q=flight(x,y,.354f);
        plank(h.s,p+up*.217f,q+.217f*up,.491f,.524f,granite);
        plank(h.m,p+.784f*up,q+.784f*up,.217f,.144f,marble);
        h.wall(xz(p),xz(q),.204f,5.085f,y+.851f);
        for(int j=0;j<8;j++){
            auto post=glm::mix(p,q,float(j)/7);
            drum(h.m,xz(post),post.y+.296f,post.y+.843f,.118f,.095f,8,granite);
            if(j%7==0){
                box(h.m,Frame(xz(post),f.u),post.y+.582f,.379f,.971f,.401f,granite);
                lion(h,Frame(xz(post),-f.u),post.y+1.049f,1.147f,ash);
            }
        }
    }
    for(float k:{-1.f,1.f}){
        auto side=flight.move(k*14.861f,0);
        for(int j=0;j<4;j++){
            auto a=side.move(0,-8.135f+j*2.4245f);
            float h1=5.431f+(j+1)*1.411f;
            ledge(h,a,h1,9.573f,2.425f,ash,2.167f,false);
            box(h.m,a,h1+.117f,9.726f,.237f,2.541f,granite,31);
            box(h.m,a,h1+.196f,8.842f,.181f,1.787f,moss,31);
            h.wall(a(-4.787f,-1.21f),a(4.787f,-1.21f),.131f,h1-2.44f,h1+.285f);
        }
    }
    censer(h,f.move(-6.629f,37.236f),5.111f,1.303f);
    censer(h,f.move(6.629f,37.236f),5.111f,1.303f);
    ledge(h,hall,y,41.477f,30.962f,granite,1.422f);
    openHall(h,hall,y,38.297f,26.448f,6.163f,7,5,templeRed,1.807f,true);
    auto top=y+6.221f;
    skirt(h,hall,43.251f,32.405f,35.742f,24.335f,top,2.154f,
        {glazed,tileEdge,templeRed,1.372f,1.775f,true});
    box(h.s,hall,top+2.073f,36.268f,4.147f,25.861f,templeRed,15);
    for(float k:{-1.f,1.f}){
        auto row=hall.face(0,k*12.88f,k);
        for(int j=-3;j<=3;j++){
            auto bay=row.move(j*5.149f,0);
            if(j||k>0)screenWall(h,bay,y,5.111f,5.883f,rouge,glass,true,false,0);
            else fret(h,bay,y+4.301f,4.982f,1.441f,rouge,2);
            box(h.m,bay.move(0,.118f),top+2.834f,4.925f,1.624f,.319f,glass);
            for(int i=-3;i<=3;i++)box(h.m,bay.move(.641f*i,.255f),top+2.857f,
                .097f,1.731f,.155f,templeRed,15);
        }
        auto flank=hall.rotate(pi*.5f*k).move(0,18.051f);
        box(h.s,flank,y+2.938f,25.664f,6.097f,.423f,ocher);
        h.wall(flank(-12.831f,0),flank(12.831f,0),.165f,y,top);
        inscription(h,row.move(0,.749f),y+5.214f,5.845f,1.626f,28,rouge);
    }
    for(int j=0;j<3;j++){
        auto p=hall.move((j-1)*5.384f,2.231f);
        box(h.s,p,y+.606f,4.97f,1.221f,3.435f,rouge);
        box(h.m,p,y+1.292f,5.151f,.21f,3.67f,gold);
        for(float side:{-1.f,1.f})pendant(h,p(1.923f*side,-1.331f),y+4.63f,1.437f);
        // A raised, gilt lotus on the altar. The public interior ends at the altar rail.
        lathe(h.m,p.p,y+1.408f,1,13,brass,{{0,1.314f},{.316f,1.012f},{.62f,1.384f},{.771f,1.247f}});
        for(int i=0;i<14;i++){
            auto rim=p.rotate(i*tau/14);
            auto bud=rim(0,1.118f);
            tube(h.d,at(bud,y+1.805f),rim(0,y+2.779f,1.48f),.287f,.022f,7,gold,2);
        }
    }
    woodGuard(h,hall.move(0,-2.281f),y,21.687f,1.164f,rouge,true);
    xieshan(h,hall,top+4.011f,41.349f,29.107f,5.478f,
        {glazed,tileEdge,beams,1.171f,1.883f,true},.534f,ocher);
    h.finish(4358,538,69,24);

    struct Plan{ vec2 p;float width,depth,height;bool upper; };
    constexpr Plan plans[]={
        {{-28.62f,1517.15f},33.747f,14.431f,8.43f,false},
        {{-94.53f,1559.2f},18.65f,13.688f,8.187f,false},
        {{-92.5f,1581.09f},17.315f,15.377f,8.578f,false},
        {{-15.61f,1546.47f},39.118f,14.674f,8.496f,false},
        {{-14.12f,1570.18f},34.529f,13.192f,8.321f,false},
        {{-50.88f,1611.48f},21.739f,18.114f,11.416f,true},
        {{-126.81f,1536.38f},22.876f,19.285f,9.6f,false},
        {{-147.85f,1513.46f},30.85f,9.538f,7.649f,false}};
    for(auto& v:plans){
        Site wing(model);
        auto p=Frame(v.p,f.u);
        if(v.p.x==-28.62f||v.p.x==-147.85f)p=p.rotate(pi*.5f);
        float level=std::max({ground(p.p),ground(p(0,v.depth*.48f)),ground(p(0,-v.depth*.48f))})+.236f;
        float bottom=std::min({ground(p.p),ground(p(0,v.depth*.48f)),ground(p(0,-v.depth*.48f))})-1.436f;
        ledge(wing,p,level,v.width+.32f,v.depth+.549f,ash,level-bottom);
        watersideHall(wing,p,level,v.width,v.depth,v.height,v.upper?templeRed:beams,false,true);
        if(v.upper){
            auto half=level+v.height*.322f;
            skirt(wing,p,v.width+1.913f,v.depth+1.661f,v.width-.786f,v.depth-.941f,
                half,.886f,{tile,ridge,beams,.616f,1.348f,false,false});
        }
        wing.finish(v.upper?4340:1582,264,64,18);
    }
}

// The last footprint occupies a 21 m change in grade. A flight between low return
// buildings leads to the red upper storey, so the crest still follows the surveyed
// centre and no rectangular foundation spans the full height of the hillside.
void upperTemple(Model& model){
    auto a=Frame({-47.04f,1671.64f},courtyard().u);
    auto b=a.move(0,9.492f);
    Site h(model);
    const Paint ruby(0x9b3023,Lacquer),cream(0xbd863e,Wall),eave(0x3e4143,Tile);
    constexpr float low=44.642f,high=52.978f;
    ledge(h,b,low,28.448f,20.531f,ash,3.684f);
    ledge(h,b,high,28.479f,20.437f,marble,.738f);
    box(h.s,b,.5f*(high+low),26.741f,high-low,19.836f,cream);
    h.solid(b,26.759f,19.858f,low,high);
    auto front=b.face(0,-9.947f,-1.f);
    for(int i=-2;i<=2;i++){
        auto door=front.move(i*4.315f,0);
        screenWall(h,door,low+.195f,4.279f,6.173f,ruby,glass,true,false,0);
        column(h,door.move(-2.137f,.288f),low,high-.516f,.189f,ruby);
        pendant(h,door(0,.492f),high-1.394f,.961f);
    }
    skirt(h,b,29.761f,22.281f,26.592f,19.188f,high-1.363f,1.319f,
          {eave,ridge,ruby,.986f,1.286f,false,false});
    auto top=b.move(0,.504f);
    watersideHall(h,top,high,23.487f,17.315f,14.479f,ruby,false,true);
    skirt(h,top,26.491f,20.179f,22.651f,16.708f,high+3.904f,1.748f,
          {eave,ridge,ruby,.883f,1.173f,false,false});
    for(float k:{-1.f,1.f}){
        auto row=top.face(0,k*8.858f,k);
        for(int i=-3;i<=3;i++){
            auto p=row.move(i*3.355f,0);
            column(h,p,high,high+8.849f,.183f,ruby);
            bracket(h,p,high+8.897f,1.263f,ruby);
            box(h.s,p.move(0,-.112f),high+2.131f,3.371f,3.896f,.345f,ruby);
            box(h.m,p.move(0,.172f),high+2.326f,2.823f,2.691f,.114f,glass);
            for(int j=-3;j<=3;j++)
                box(h.d,p.move(j*.411f,.232f),high+2.326f,.096f,2.786f,.107f,ruby);
        }
        woodGuard(h,row.move(0,.557f),high,24.554f,1.036f,ruby);
    }
    auto court=a.move(0,-15.661f);
    constexpr float base=35.86f;
    ledge(h,court,base,27.432f,8.177f,slate,4.534f);
    stairs(h,a(0,-34.318f),a(0,-19.712f),ground(a(0,-34.318f))+.017f,base,5.645f,ash);
    stairs(h,a(0,-15.27f),a(0,-.599f),base,low,7.037f,granite);
    for(float k:{-1.f,1.f}){
        auto side=a.move(k*8.961f,-6.874f);
        for(int j=0;j<3;j++){
            auto p=side.move(0,-5.517f+5.398f*j);
            float level=39.216f+2.876f*j;
            ledge(h,p,level,10.711f,5.396f,ash,4.852f);
            box(h.m,p,level-.145f,10.943f,.358f,5.662f,granite);
            if(j==1)watersideHall(h,p,level,9.676f,5.141f,5.231f,ruby,false,true);
            else stoneRail(h,p.move(0,-2.447f),level,10.423f,.86f,false,true,granite);
        }
        auto p=a(3.471f*k,base,-15.27f),q=a(3.471f*k,low,-.599f);
        plank(h.m,p+.824f*up,q+.824f*up,.211f,.191f,granite);
        for(int j=0;j<=9;j++){
            auto v=glm::mix(p,q,j/9.f);
            box(h.m,Frame(xz(v),a.u),v.y+.49f,.253f,1.067f,.259f,granite);
        }
        h.wall(xz(p),xz(q),.119f,base,low+.851f);
    }
    h.finish(4520,542,62,23);
}

void monastery(Model& model){
    mountainGate(model);
    bellHall(model);
    mainTemple(model);
    upperTemple(model);
}
