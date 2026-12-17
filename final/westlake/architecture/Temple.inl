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
    // 2.30 m mouth, ca 3.00 m cast shell, plus the suspension modeled separately.
    // Both skins turn into the undulating lip. Light can enter and leave through the mouth.
    constexpr float floor=10.35f,y=11.48f;
    const Paint shell(0x56615b,Bronze),lip(0x6e6b54,Bronze),stripe(0x414e45,Bronze),
        aged(0x817355,Bronze),interiorMetal(0x313b35,Bronze);
    constexpr int sides=64;
    auto pt=[&](float t,float r,float z,float wave=0.f){
        return a(r*sinf(t),y+z+wave*sinf(8*t+.25f),r*cosf(t));
    };
    auto band=[&](float lo,float hi,float radius0,float radius1,float wave0,float wave1,Paint color){
        auto first=std::uint32_t(h.d.vertices.size());
        for(int j=0;j<=sides;j++){
            float u=float(j)/sides,t=u*tau;
            auto p=pt(t,radius0,lo,wave0),q=pt(t,radius1,hi,wave1);
            auto normal=glm::normalize(glm::cross(pt(t+.006f,radius0,lo,wave0)-pt(t-.006f,radius0,lo,wave0),q-p));
            h.d.vertices.push_back({p,normal,{u,lo},color.c,color.k,color.t});
            h.d.vertices.push_back({q,normal,{u,hi},color.c,color.k,color.t});
            if(j>0){
                auto i=first+2*(j-1);
                h.d.indices.insert(h.d.indices.end(),{i,i+2,i+3,i,i+3,i+1});
            }
        }
    };
    band(.213f,.094f,1.017f,1.07f,.027f,.062f,interiorMetal);
    band(.094f,.022f,1.07f,1.112f,.062f,.071f,lip);
    band(.022f,.051f,1.112f,1.15f,.071f,.071f,aged);
    band(.051f,.136f,1.15f,1.142f,.071f,.057f,stripe);
    band(.136f,.252f,1.142f,1.103f,.057f,0,shell);
    band(.252f,.481f,1.103f,1.061f,0,0,shell);
    band(.481f,1.374f,1.061f,.994f,0,0,shell);
    band(1.374f,2.244f,.994f,.91f,0,0,shell);
    band(2.244f,2.44f,.91f,.881f,0,0,shell);
    band(2.44f,2.663f,.881f,.787f,0,0,shell);
    band(2.663f,2.849f,.787f,.627f,0,0,shell);
    band(2.849f,2.963f,.627f,.454f,0,0,shell);
    band(2.963f,3.001f,.454f,.227f,0,0,shell);
    band(3.001f,2.84f,.227f,.222f,0,0,stripe);
    band(2.84f,2.694f,.222f,.601f,0,0,interiorMetal);
    band(2.694f,2.301f,.601f,.791f,0,0,interiorMetal);
    band(2.301f,.213f,.791f,1.017f,0,.027f,interiorMetal);
    drum(h.d,a.p,y+2.832f,y+3.011f,.228f,.21f,24,stripe,3);
    auto radius=[&](float z){
        if(z<.481f)return 1.103f-(z-.252f)*.1834f;
        if(z<1.374f)return 1.061f-(z-.481f)*.07503f;
        if(z<2.244f)return .994f-(z-1.374f)*.09655f;
        return .91f-(z-2.244f)*.14796f;
    };
    for(float t:{.253f,.352f,.78f,1.31f,1.85f,2.293f,2.41f}){
        float r=radius(t);
        band(t-.016f,t-.003f,r+.006f,r+.019f,0,0,stripe);
        band(t-.003f,t+.005f,r+.019f,r+.018f,0,0,t<.354f?gold:aged);
        band(t+.005f,t+.018f,r+.018f,r,0,0,stripe);
    }
    // Continuous raised key-fret band above the eight scallops.
    for(int i=0;i<64;i++){
        auto corner=[&](float u,float z){return pt((i+u)*tau/64,radius(z)+.008f,z);};
        auto seg=[&](float u0,float z0,float u1,float z1){
            beam(h.f,corner(u0,z0),corner(u1,z1),.009f,.009f,brass,51);
        };
        seg(.002f,.28f,.527f,.28f);seg(.527f,.28f,.527f,.321f);seg(.527f,.321f,.25f,.321f);
        seg(.25f,.321f,.25f,.303f);seg(.75f,.28f,.75f,.328f);seg(.75f,.328f,.991f,.328f);
    }
    for(int j=0;j<8;j++){
        auto bay=a.rotate(j*pi*.25f+.17f);
        auto p=bay(0,y+.176f,1.121f),q=bay(0,y+.176f,1.146f);
        tube(h.d,p,q,.067f,.063f,14,aged,2);
        tube(h.f,q,q+at(bay.v)*.006f,.049f,.039f,10,stripe,2);
    }
    for(int i=0;i<4;i++){
        auto bay=a.rotate(pi*.5f*i).move(0,.948f);
        box(h.d,bay,y+2.062f,.369f,.382f,.046f,lip);
        inscription(h,bay,y+2.062f,.321f,.337f,29+i,shell,false,.031f);
    }
    // Irregular engraved strokes stand in for the much denser full historic sutra inscription.
    for(int j=0;j<128;j++){
        float angle=j*tau/128;
        for(int k=0;k<34;k++){
            float z=.403f+k*.0563f;
            if(z>1.836f&&fabsf(sinf(2*angle))<.45f)continue;
            if(fabsf(z-.78f)<.033f||fabsf(z-1.31f)<.034f||fabsf(z-1.85f)<.036f)continue;
            float r=radius(z)+.0036f;
            float delta=.006f+.008f*noise(k+154*j);
            float rise=.012f+.027f*noise(85*k+j);
            face(h.f,pt(angle-delta,r,z),pt(angle+.0005f,r,z),
                pt(angle+.0005f,r-.0004f,z+rise),pt(angle-delta,r-.0004f,z+rise),
                shell.shade(1.15f+.134f*noise(129*j+k)));
        }
    }
    // Dragon-shaped suspension loops and the striking beam suspended on two ropes.
    for(float side:{-1.f,1.f}){
        auto p=[&](float t){
            float theta=t*pi;
            return a(side*(.298f+.222f*cosf(theta)),y+2.934f+.368f*sinf(theta),.015f);
        };
        for(int j=0;j<10;j++)cord(h.d,p(j*.1f),p((j+1)*.1f),.086f,stripe,8);
        globe(h.d,a(side*.553f,.012f),y+2.976f,.137f,9,shell);
    }
    drum(h.m,a.p,y+2.981f,y+3.664f,.122f,.143f,10,stripe,2);
    box(h.m,a,y+3.62f,.346f,.341f,8.087f,beams);
    box(h.m,a,y+3.731f,7.961f,.384f,.367f,rouge);
    constexpr float impact=11.92f;
    tube(h.d,a(1.155f,impact,0),a(3.225f,impact,0),.138f,.142f,14,rouge,3);
    for(float x:{1.481f,2.976f}){
        tube(h.d,a(x-.052f,impact,0),a(x+.052f,impact,0),.15f,.15f,14,brass);
        for(float side:{-.146f,.146f})
            cord(h.d,a(x,impact,side),a(x-.096f,15.043f,side*.56f),.018f,brass,7);
    }
    cord(h.d,a(3.123f,impact,.027f),a(3.54f,11.711f,.227f),.024f,scarlet);
    h.wall(a.p,a.p,1.14f,floor,y+3.34f);
    h.wall(a(1.1f,0),a(3.24f,0),.156f,impact-.17f,impact+.17f);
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

// A pair of ochre wings frame the north entrance and the sight line to Nanping.
void mountainGate(Model& model){
    Site h(model);
    auto f=courtyard();
    constexpr float high=6.536f;
    const Paint cinnabarWood(0x953331,Lacquer);
    ledge(h,f.move(0,.26f),high,27.681f,21.992f,granite,1.717f);
    stairs(h,f(0,-15.151f),f(0,-10.617f),5.437f,high,8.321f,ash);
    plank(h.m,f(0,5.528f,-15.13f),f(0,high+.085f,-10.667f),1.966f,.23f,granite);
    stairs(h,f(0,15.592f),f(0,11.203f),5.034f,high,10.416f,ash);
    openHall(h,f,high,25.69f,19.141f,5.38f,5,3,beams,1.43f,true);
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,9.614f*k,k);
        for(float side:{-1.f,1.f}){
            auto wall=row.move(8.119f*side,-.148f);
            box(h.s,wall,high+2.49f,9.655f,5.141f,.463f,ocher);
            box(h.m,wall,high+.139f,9.755f,.339f,.64f,granite);
            h.wall(wall(-4.822f,0),wall(4.822f,0),.231f,high,high+5.381f);
            piercedRoundel(h,wall.move(0,.235f),high+2.582f,1.136f);
            auto door=row.move(side*2.592f,-.116f);
            box(h.s,door,high+2.416f,1.336f,4.833f,.311f,cinnabarWood);
            box(h.m,door.move(0,.163f),high+2.251f,1.105f,4.214f,.143f,rouge);
            for(int n=0;n<6;n++)for(float j:{-1.f,1.f}){
                auto stud=door(j*.383f,high+.54f+n*.708f,.244f);
                tube(h.d,stud,stud+at(door.v)*.05f,.049f,.03f,7,brass,2);
            }
            h.wall(door(-.692f,0),door(.692f,0),.172f,high,high+4.73f);
            auto p=row.move(3.14f*side,.159f);
            column(h,p,high,high+4.966f,.217f,rouge);
            if(k<0){
                box(h.m,row.move(side*1.606f,-.542f),high+1.946f,.179f,3.91f,1.396f,rouge);
                auto v=row(side*1.606f,high+1.743f,.119f);
                tube(h.d,v,v+at(row.v)*.075f,.226f,.203f,12,brass,2);
            }
        }
        bearing(h,row,high+4.544f,6.631f,1.461f,cinnabarWood,true);
        box(h.m,row.move(0,-.096f),high+4.754f,6.531f,.596f,.316f,cinnabarWood);
        for(int j=-8;j<=8;j++){
            float x=1.511f*j;
            if(fabsf(x)<(k>0?2.14f:1.351f))continue;
            pendant(h,row(x,.574f),high+4.821f,.657f);
        }
        if(k<0)inscription(h,row.move(0,.674f),high+4.139f,1.133f,2.127f,35,ink);
        else inscription(h,row.move(0,.387f),high+4.531f,3.697f,.832f,18,ink);
        auto flank=f.rotate(pi*.5f*k).move(0,12.904f);
        box(h.s,flank,high+2.478f,19.276f,5.196f,.426f,ocher);
        h.wall(flank(-9.59f,0),flank(9.59f,0),.193f,high,high+5.218f);
        for(float side:{-1.f,1.f}){
            auto interiorPost=f.move(k*5.389f,side*3.207f);
            column(h,interiorPost,high,high+5.04f,.278f,cinnabarWood);
            box(h.m,interiorPost.move(k*2.33f,0),high+4.867f,5.233f,.346f,.375f,rouge);
        }
    }
    xieshan(h,f,high+5.37f,30.391f,22.48f,4.134f,{tile,ridge,beams,1.37f,1.781f},.54f,ivory);
    for(float k:{-1.f,1.f}){
        auto p=f.move(k*5.427f,-12.37f);
        box(h.s,p,5.451f,1.396f,.88f,1.401f,ash);
        box(h.d,p,5.884f,1.474f,.132f,1.483f,granite);
        lion(h,p.face(0,0,-1),6.041f,3.923f,granite);
        h.wall(p.p,p.p,.737f,5,7.8f);
        auto wing=f.move(k*(k<0?25.04f:20.147f),-3.692f);
        float width=k<0?23.069f:13.278f;
        ledge(h,wing,5.399f,width,10.894f,ash,.729f);
        watersideHall(h,wing,5.4f,width,10.464f,7.302f,beams,false,true);
        gardenWall(h,f.move(k*(k<0?25.148f:20.558f),-9.72f),5.263f,width,3.991f,ocher);
    }
    // Stone paths continue to the gate behind a shallow two-step forecourt. Low
    // copings and planted bronze bowls lead towards the lions on the landing.
    ledge(h,f.move(0,-21.297f),5.458f,4.635f,12.392f,slate,.612f);
    ledge(h,f.move(0,-18.846f),5.437f,20.583f,7.504f,slate,.613f);
    ledge(h,f.move(0,-25.241f),5.436f,9.641f,5.041f,slate,.51f);
    stairs(h,f(0,-29.287f),f(0,-27.448f),4.973f,5.458f,9.548f,ash);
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
    for(int i=0;i<=10;i++){
        float z=-26.913f+i*1.091f;
        box(h.d,f.move(0,z),5.463f,2.011f,.024f,1.074f,ash.shade(.928f+.18f*noise(i)),31);
    }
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
