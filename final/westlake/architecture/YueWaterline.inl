// West lake service float. These five original survey breaks (w975869928)
// govern the approach, both mitres, the walking grade and the hardware.
constexpr vec2 hinges[]={{-1454.37f,-747.58f},{-1449.63f,-748.97f},
    {-1436.76f,-721.32f},{-1408.69f,-726.57f},{-1383.24f,-637.81f}};

struct ServiceRow {
    Frame f;
    int count;
    float pitch;
    int rack;
    float rise=0,scale=1;
};
std::array<ServiceRow,3> stageRails(){
    Frame west(hinges[1],hinges[2]-hinges[1]);
    Frame north(hinges[3],hinges[2]-hinges[3]);
    // A foreground grate hid the immediate reflections in P1604. Six
    // apertures and five reads on the tray edge constrain height and pitch
    // but not the hidden stringers. Preserve both existing walk axes.
    return {{{west.move(2.37f,.636f),27,.968f*.912f,0,.242f,.912f},
             {north.move(1.63f,.664f),21,1.216f,1},
             {north.move(-48*1.216f-1.34f,.664f),48,1.216f,1}}};
}
void mountHeads(Model& world){
    // The two Blender edit trays display the alternatives side by side.
    // Undo only that spacing. Local heights, the metre scale and live
    // curves are evaluated on export. +S in WL1 faces the audience.
    constexpr float cuts[]={0,6,23,98,410},tray[]={0,8,29,410};
    std::array<Group,5> stock;
    for(int i=0;i<5;++i){
        const bool head=i<3;
        const int k=head?i:i-3;
        Group& g=stock[i];
        g.center=head?vec3(0,.493f,0):vec3(0,.256f,-.078f);
        g.radius=head?.61f:.84f;
        g.shelter=true;
        g.lensReach=630;
        const auto* rings=head?cuts:tray;
        std::string id=std::string("lakeside/")+(head?"fixture-":"rack-")+std::to_string(k)+"-";
        for(int j=0;j<(head?4:3);++j){
            Mesh m;
            appendStudio(world,m,id+std::to_string(j),{head?.91f*(1-k):1.412f*(.5f-k),0,0});
            g.levels.push_back({std::move(m),rings[j],rings[j+1],true,{},0,
                                head?"yue.light":"yue.rack"});
        }
    }
    int row=0;
    for(auto r:stageRails()){
        float a=-.5f*atan2f(r.f.u.y,r.f.u.x);
        const vec4 q(0,sinf(a),0,cosf(a));
        for(int j=0;j<r.count;j++){
            const Instance t{vec4(r.f((j+.5f)*r.pitch,r.rise,0),r.scale),q,vec4(0)};
            int variant=int(noise(135+j+row*71)*2.999f);
            stock.at(variant).instances.push_back(t);
            stock.at(3+r.rack).instances.push_back(t);
        }
        row++;
    }
    for(auto& g:stock)world.groups.push_back(std::move(g));
}
void yueService(Site& h){
    const Paint iron(0x293336,Bronze),rim(0x445358,Bronze),
        galvanised(0x6a7470,Bronze,231),lead(0x424a49,Bronze,231),solder(0x979684,Bronze);
    constexpr float level=.106f;
    auto& p=hinges;
    const auto rails=stageRails();
    vec2 t[4],jointDir[5];
    for(int i=0;i<4;++i)t[i]=glm::normalize(p[i+1]-p[i]);
    jointDir[0]=turn(t[0]);jointDir[4]=turn(t[3]);
    for(int i=1;i<4;++i)jointDir[i]=turn(t[i-1]+t[i])/(1.f+glm::dot(t[i-1],t[i]));
    constexpr float half=1.0665f;
    // The raster shore drops steeply within the last half metre of
    // w975869927. Seat the inboard lip on dry ground along the approach,
    // retaining the survey hinge for the ramp into w975869928.
    {
        Frame toe(p[0],t[0]);
        constexpr float lap=1.49f,high=.736f;
        plank(h.s,toe(-lap,high-.052f,0),toe(0,.53f,0),2*half,.104f,galvanised);
        h.floor(toe.move(-lap*.5f,0),lap+.006f,2*half,(high+.582f)*.5f,(.582f-high)/lap);
        for(float k:{-1.f,1.f}){
            plank(h.m,toe(-lap,high-.071f,k*half),toe(0,.511f,k*half),.062f,.157f,iron);
            for(int i=0;i<4;++i){
                float x=-lap*(i+.5f)/4,h0=.582f-x*(high-.582f)/lap;
                drum(h.d,toe(x,k*.977f),h0,h0+.009f,.021f,.018f,6,solder,2);
            }
        }
    }
    for(int i=0;i<4;++i){
        float len=glm::distance(p[i],p[i+1]);
        Frame run(p[i],t[i]);
        float ramp=i?0.f:len-1.44f;
        if(!i)h.floor(run.move(.5f*ramp,0),ramp,half*2,.344f,-.476f/ramp);
        // Mitred joins. Set the grade to zero before the first elbow,
        // so both inner and outer handoffs are watertight.
        vec2 b=i?jointDir[i]:run.v;
        auto start=[&](float v){return at(run(ramp,0)+b*v,level);};
        auto stop=[&](float v){return at(p[i+1]+jointDir[i+1]*v,level);};
        if(!i){
            face(h.s,run(0,.582f,half),start(half),start(-half),run(0,.582f,-half),galvanised);
            for(float k:{-half,half})
                plank(h.m,run(0,.538f,k),start(k)-up*.044f,.054f,.101f,rim);
        }
        // On the equipment runs the walking surface is a grated lane.
        // Keep the full mitres. The middle is deliberately not filled by
        // an occluding polygon. Gaps are smaller than a landing sample.
        const bool grate=i==1||i==2;
        float lo=0,hi=0;
        if(grate){
            const auto& row=rails[i-1];
            float a=glm::dot(row.f.p-p[i],run.u);
            float b=a+glm::dot(row.f.u,run.u)*row.pitch*row.count;
            lo=std::min(a,b);hi=std::max(a,b);
            face(h.s,start(half),run(lo,level,half),run(lo,level,-half),start(-half),lead);
            face(h.s,run(hi,level,half),stop(half),stop(-half),run(hi,level,-half),lead);
            float inner=i==1?-half+.006f:-.205f,outer=i==1?.212f:half-.006f;
            if(i==1){
                // Open sides between uprights leave an actual waterline.
                for(float v:{.263f,.889f}){
                    box(h.s,run.move((lo+hi)*.5f,v),.238f,hi-lo,.071f,.062f,iron);
                    for(int k=0;k<=row.count;++k){
                        float x=lo+row.pitch*k;
                        box(h.m,run.move(x,v),.127f,.048f,.206f,.049f,rim);
                        if(k<row.count&&k%2==0)
                            plank(h.d,run(x,.026f,v),run(x+.286f,.222f,v),.023f,.032f,iron);
                    }
                }
            }
            int n=row.count*(i==1?12:15);
            float pitch=(hi-lo)/n;
            for(int j=0;j<n;++j){
                float x=lo+pitch*(j+.5f);
                auto paint=(j%5==0?rim:lead).shade(.87f+.177f*noise(j+235));
                box(h.m,run.move(x,(inner+outer)*.5f),.086f,.021f,.04f,
                    outer-inner,paint);
            }
            for(int j=0;j<=4;++j){
                float v=inner+(outer-inner)*(j/4.f);
                box(h.s,run.move((lo+hi)*.5f,v),.046f,hi-lo,.052f,.029f,iron);
            }
            // Every grating and both frames bear on the same cross ties.
            // The two principal side girders sit above the survey piles.
            for(int j=0;j<=row.count;++j){
                float x=lo+row.pitch*j;
                box(h.s,run.move(x,i==1?-.059f:0.f),.014f,.071f,.044f,2*half-(i==1?.138f:.018f),iron);
                for(float v:{inner+.013f,outer-.028f})
                    drum(h.d,run(x,v),.033f,.095f,.012f,.011f,6,solder,2);
            }
        }else face(h.s,start(half),stop(half),stop(-half),start(-half),lead);
        for(float k:{-half,half}){
            auto cap=[&](vec3 a,vec3 b){
                plank(h.s,a-up*.084f,b-up*.084f,.043f,.184f,iron);
                plank(h.d,a+up*.006f,b+up*.006f,.063f,.017f,galvanised,19);
            };
            if(i==1&&k>0){
                cap(start(k),run(lo,level,k));
                cap(run(lo,level,.212f),run(hi,level,.212f));
                cap(run(hi,level,k),stop(k));
            }else cap(start(k),stop(k));
        }
        for(int j=0;j<24;++j){
            float v=half*((j+.5f)/12.f-1.f);
            float from=glm::dot(xz(start(v))-p[i],run.u);
            float to=glm::dot(xz(stop(v))-p[i],run.u);
            // Do not land on an empty opening under the moving heads.
            if(grate&&(i==1?v>.212f:v<-.205f)){
                h.floor(run.move((from+lo)*.5f,v),lo-from+.014f,half/12+.002f,level);
                h.floor(run.move((hi+to)*.5f,v),to-hi+.014f,half/12+.002f,level);
            }else h.floor(run.move((from+to)*.5f,v),to-from+.014f,half/12+.002f,level);
        }
        int plates=int(std::round((len-ramp)/1.55f));
        for(int j=1;j<plates&&!grate;++j){
            float f=float(j)/plates;
            auto loc=[&](float v){return mix(start(v),stop(v),f)+up*.003f;};
            plank(h.d,loc(-half),loc(half),.018f,.008f,iron,19);
            for(float v:{-.976f,-.407f,.407f,.976f})
                drum(h.f,xz(loc(v)),.113f,.12f,.017f,.013f,6,solder,2);
        }
        for(int j=0;j<plates;j+=3){
            auto mid=xz(mix(start(0),stop(0),(j+.37f)/plates));
            Frame f(mid,t[i]);
            box(h.m,f,-.063f,.23f,.223f,half*2,iron);
            for(float k:{-.81f,.81f})drum(h.d,f(0,k),-2.81f,-.101f,.087f,.087f,6,iron);
        }
    }
    for(const auto& row:rails)
        h.wall(row.f(.06f,-.061f*row.scale),row.f(row.pitch*row.count-.06f,-.061f*row.scale),
               .39f*row.scale,.1f,row.rise+.979f*row.scale);
    // Lost decking between the supports is intentional here. A non-
    // walkable extension only carries a rack and its underwater props.
    const auto& ext=rails.back();
    const Frame& extra=ext.f;
    float step=ext.pitch;
    for(int j=0;j<=ext.count;j+=3){
        for(float k:{-.312f,.263f})
            drum(h.m,extra(j*step,k),-2.99f,.022f,.052f,.052f,6,iron);
        box(h.s,extra.move(j*step,-.079f),.006f,.077f,.076f,.79f,rim);
    }

    // Submersible service deck. Estimated orientation and envelope from
    // imagery; daytime -0.80 / raised -0.03 m from the engineering account.
    // The upper assembly lifts as a unit. No navigation surface or actors.
    const Paint plate(0x374849,Bronze,233),lift(0x29393b,Bronze,234);
    const Paint edge(0xd8b685,Lantern,-233);
    Frame stage({-1402.1f,-812.0f},{.8787f,.4773f});
    for(int i=0;i<18;++i){
        auto r=stage.move((i-8.5f)*3.f,0);
        for(int j=0;j<14;++j){
            Frame square=r.move(0,(j-6.5f)*3.96f);
            box(h.s,square,-.859f,2.966f,.118f,3.932f,plate.shade(.89f+.145f*noise(i*135+j)),31);
            if((!i||i==17||!j||j==13)&&(i+j)%2==1)
                drum(h.m,square.p,-.808f,-.795f,.026f,.025f,8,edge,2);
        }
        box(h.m,r,-1.018f,.216f,.203f,55.44f,lift,47);
        if(i%3==1){
            for(int j=0;j<7;++j){
                auto base=r(0,(j-3.f)*7.92f);
                drum(h.m,base,-3.31f,-1.19f,.176f,.168f,8,iron,2);
                drum(h.m,base,-2.12f,-1.078f,.119f,.119f,8,lift);
            }
        }
    }
    for(int j=0;j<=14;++j)
        box(h.m,stage.move(0,(j-7.f)*3.96f),-.956f,53.97f,.084f,.197f,lift);
}
