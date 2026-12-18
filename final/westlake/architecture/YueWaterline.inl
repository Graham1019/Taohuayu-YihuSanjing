// West bank service float on Yue Lake. Keep the two photographed runs of
// moving heads separate from the lifting deck under the water. Only the
// five breaks of the service walk are survey points (OSM w975869928).
void yueService(Site& h){
    const Paint iron(0x293336,Bronze),rubber(0x1a2021,Bronze),rim(0x445358,Bronze),
        galvanised(0x6a7470,Bronze,231),lead(0x424a49,Bronze,231),
        barrel(0x283436,Bronze),gasket(0x151b1c,Bronze),visor(0x475757,Bronze),
        lens(0xefe2c8,Lantern,232),solder(0x979684,Bronze);
    constexpr float level=.106f;
    auto fixture=[&](Frame f,int seed,float pitch,float spacing){
        // Positive v faces the audience. Ring, lens and cooling barrel
        // turn on the same spindle between the two cheeks of the yoke.
        box(h.s,f,.166f,.419f,.119f,.333f,iron,31);
        box(h.d,f,.231f,.352f,.042f,.286f,rubber,31);
        for(float k:{-1.f,1.f}){
            Frame a=f.move(k*.153f,0);
            box(h.s,a,.421f,.054f,.384f,.138f,iron,31);
            beam(h.m,a(0,.241f,-.12f),a(0,.538f,-.031f),.051f,.074f,barrel,15);
            tube(h.d,a(0,.577f,0),a(k*.04f,.577f,0),.065f,.054f,10,rim,2);
            tube(h.f,a(k*.04f,.577f,0),a(k*.044f,.577f,0),.016f,.014f,6,solder,2);
            box(h.d,f.move(k*.124f,.168f),.169f,.092f,.047f,.012f,gasket);
        }
        vec3 axle=f(0,.577f,0),dir=at(f.v*cosf(pitch),sinf(pitch));
        auto tip=[&](float d){return axle+dir*d;};
        tube(h.s,tip(-.181f),tip(.158f),.126f,.102f,7,barrel,1);
        tube(h.m,tip(.156f),tip(.202f),.108f,.086f,9,iron,0);
        tube(h.d,tip(.201f),tip(.211f),.089f,.088f,14,gasket);
        tube(h.m,tip(.205f),tip(.214f),.072f,.069f,9,lens,2);
        for(int j=0;j<4;++j){
            float t=j*.012f;
            tube(h.f,tip(-.122f+t),tip(-.116f+t),.131f,.13f,12,visor,3);
        }
        drum(h.f,f.p,.251f,.271f,.11f,.094f,10,rim);
        // Sloped kicker, short linear wash lights, individual diodes.
        float w=spacing*.976f;
        plank(h.m,f(-w*.5f,.261f,-.31f),f(w*.5f,.261f,-.31f),.228f,.052f,rim,19);
        box(h.m,f.move(0,-.422f),.302f,w*.954f,.069f,.037f,gasket,19);
        for(int j=-4;j<=4;++j)
            tube(h.f,f(j*.1f*w,.303f,-.41f),f(j*.1f*w,.309f,-.387f),.017f,.016f,6,solder,2);
        // A little slack in each lead, lying on the wet deck.
        auto leadAt=[&](float t){
            float a=t*tau;
            return f((t-.5f)*spacing+.104f*sinf(a),.125f+.012f*cosf(a),
                .192f+(.061f+.039f*noise(seed))*sinf(a)+.027f*sin(2*a));
        };
        for(int j=0;j<11;++j)
            tube(h.d,leadAt(j/11.f),leadAt((j+1)/11.f),.011f,.011f,5,rubber);
    };
    const vec2 p[]={{-1454.37f,-747.58f},{-1449.63f,-748.97f},
        {-1436.76f,-721.32f},{-1408.69f,-726.57f},{-1383.24f,-637.81f}};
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
        face(h.s,start(half),stop(half),stop(-half),start(-half),lead);
        for(float k:{-half,half}){
            plank(h.s,start(k)-up*.084f,stop(k)-up*.084f,.043f,.184f,iron);
            plank(h.d,start(k)+up*.006f,stop(k)+up*.006f,.063f,.017f,galvanised,19);
        }
        for(int j=0;j<24;++j){
            float v=half*((j+.5f)/12.f-1.f);
            float width=glm::distance(start(v),stop(v))+.014f;
            h.floor(Frame(xz((start(v)+stop(v))*.5f),t[i]),width,half/12+.002f,level);
        }
        int plates=int(std::round((len-ramp)/1.55f));
        for(int j=1;j<plates;++j){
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
    auto line=[&](Frame a,int n,float pitch,float spacing){
        for(int i=0;i<n;++i)
            fixture(a.move((i+.5f)*spacing,0),135+i,pitch+.033f*(noise(i)-.5f),spacing);
        h.wall(a(.06f,-.071f),a(spacing*n-.06f,-.071f),.382f,.102f,.818f);
    };
    Frame west(p[1],t[1]);
    line(west.move(1.788f,-.562f),27,.737f,1.017f);
    // Along the northern edge of the crosspiece and its lighter,
    // non-walkable extension. A clear centreline reaches the last run.
    Frame north(p[3],-t[2]);
    float step=1.216f;
    line(north.move(1.63f,.664f),21,.673f,step);
    constexpr int count=48;
    float len=count*step;
    Frame extra=north.move(-len-1.34f,.664f);
    box(h.s,extra.move(.5f*len,0),.037f,len,.138f,.815f,iron);
    for(int j=0;j<=count;j+=3){
        for(float k:{-.312f,.312f})
            drum(h.m,extra(j*step,k),-2.99f,.022f,.052f,.052f,6,iron);
        box(h.d,extra.move(j*step,0),.004f,.077f,.076f,.849f,rim);
    }
    line(extra,count,.67f,step);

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
