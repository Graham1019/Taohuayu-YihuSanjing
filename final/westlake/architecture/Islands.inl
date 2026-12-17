// Construct a spherical stone shell as five adjoining sectors. Each sector interpolates from
// a circular aperture to its own rectangular longitude/latitude boundary, on both radii.
// No alpha discard is involved. The bore stays open from one face of the stone to the other.
void perforatedSphere(Site& h,Frame a,float center,Paint stone){
    constexpr float radius=.46f,inner=.395f,latitude=.899f;
    auto sample=[&](float phi,float angle){
        auto d=a.u*sinf(phi)+a.v*cosf(phi);
        return at(d*cosf(angle),sinf(angle));
    };
    auto origin=at(a.p,center);
    auto patch=[&](Mesh& m,float r,bool outer,vec3 p,vec3 q,vec3 u,vec3 v,Paint mat){
        auto i=std::uint32_t(m.vertices.size());
        for(auto n:{p,q,u,v}){
            vec3 normal=outer?n:-n;
            m.vertices.push_back({origin+r*n,normal,{},mat.c*(.867f+n.y*.113f),mat.k,mat.t});
        }
        vec3 e=glm::cross(q-p,v-p);
        if((glm::dot(e,p)>0)==outer)m.indices.insert(m.indices.end(),{i,i+1,i+2,i,i+2,i+3});
        else m.indices.insert(m.indices.end(),{i,i+3,i+2,i,i+2,i+1});
    };
    constexpr int divisions=8,steps=5;
    auto square=[](int j){
        float s=2.f*(j%divisions)/divisions;
        switch((j/divisions)%4){
            case 0:return vec2(1,-1+s);
            case 1:return vec2(1-s,1);
            case 2:return vec2(-1,1-s);
            default:return vec2(-1+s,-1);
        }
    };
    for(int k=0;k<5;k++){
        const float phi=k*tau/5;
        auto spherical=[&](int j,float t,float opening){
            auto boundary=square(j)*vec2(pi/5,latitude);
            auto dir=glm::normalize(boundary);
            float h=asinf(dir.y*opening/radius);
            float u=asinf(dir.x*opening/(radius*cosf(h)));
            auto p=glm::mix(vec2(u,h),boundary,t);
            return sample(phi+p.x,p.y);
        };
        for(int j=0;j<divisions*4;j++){
            for(int i=0;i<steps;i++){
                float t=float(i)/steps,q=float(i+1)/steps;
                auto p0=spherical(j,t,.099f),p1=spherical(j+1,t,.099f);
                auto p2=spherical(j+1,q,.099f),p3=spherical(j,q,.099f);
                patch(h.m,radius,true,p0,p1,p2,p3,stone);
                patch(h.d,inner,false,p0,p1,p2,p3,Paint(0x24150b,Lantern));
            }
            auto p=origin+spherical(j,0,.099f)*radius;
            auto q=origin+spherical(j+1,0,.099f)*radius;
            auto a=spherical(j,0,.086f),b=spherical(j+1,0,.086f);
            auto u=origin+a*.446f,v=origin+b*.446f;
            face(h.m,p,q,v,u,stone.shade(.792f));
            // Deepening the reveal warms the inner arris first. The five perspective
            // openings still see the same wick, with true parallax at grazing angles.
            auto w=Paint(0x87512a,Lantern);
            face(h.m,u,v,origin+b*.421f,origin+a*.421f,w,.184f,.673f);
            face(h.m,origin+a*.421f,origin+b*.421f,origin+spherical(j+1,0,.099f)*inner,
                origin+spherical(j,0,.099f)*inner,w,.673f,1.f);
        }
    }
}
void moonStone(Model& model,Frame a){
    Site h(model);
    auto p=a.p;
    const Paint stone(0xb4a48a),cap(0x948771),bed(0x625f51),soot(0x453f35);
    // A separate submerged plinth meets the surface. The ornamental stem begins above it.
    drum(h.s,p,-2.81f,.009f,.747f,.699f,24,bed,2);
    drum(h.m,p,-.21f,.053f,.707f,.697f,32,moss,2);
    lathe(h.s,p,0,1,20,stone,{{.036f,.416f},{.092f,.459f},{.266f,.446f},{.328f,.417f},
        {.394f,.347f},{.427f,.319f},{.469f,.341f},{.513f,.303f}},2);
    lathe(h.m,p,0,1,32,cap,{{.055f,.441f},{.092f,.465f},{.12f,.464f},{.171f,.458f},
        {.189f,.449f}},0);
    // Coarse shell only occupies the range inside the neck. No backup sphere can close the holes.
    perforatedSphere(h,a,.84f,stone);
    drum(h.m,p,.457f,.496f,.283f,.291f,24,soot,2);
    drum(h.m,p,1.184f,1.221f,.292f,.299f,24,soot,1);
    // The taper is only visible on an aligned sightline through the 17 cm bore.
    lathe(h.d,p,0,1,12,bronze,{{.491f,.095f},{.546f,.043f},{.576f,.108f},{.604f,.119f}});
    drum(h.d,p,.603f,.793f,.043f,.039f,9,Paint(0xc39564,Wall),2);
    drum(h.d,p,.793f,.823f,.005f,.004f,6,ink);
    lathe(h.m,p,0,1,12,Paint(0xffd399,Lantern),{{.806f,.004f},{.812f,.012f},
         {.821f,.017f},{.831f,.0178f},{.842f,.015f}},1);
    auto tip=at(p+a.u*.011f,.899f),curve=at(p+a.u*.008f,.871f);
    tube(h.m,at(p,.842f),curve,.015f,.0057f,12,Paint(0xffad3c,Lantern));
    tube(h.m,curve,tip,.0057f,.0011f,12,Paint(0xfa861f,Lantern),2);
    lathe(h.s,p,0,1,16,cap,{{1.179f,.291f},{1.204f,.318f},{1.241f,.411f},{1.278f,.406f},
        {1.316f,.366f},{1.341f,.266f},{1.368f,.222f}},3);
    // A second, slotted lantern stage stands below the inverted lotus and gourd.
    lathe(h.m,p,0,1,8,stone,{{1.333f,.232f},{1.387f,.221f},{1.416f,.215f}},2,pi/8,false);
    for(int i=0;i<8;i++){
        auto post=a.rotate(i*pi*.25f);
        auto f=post.move(0,.168f);
        box(h.m,f,1.475f,.088f,.136f,.086f,stone);
        box(h.d,f,1.535f,.113f,.027f,.113f,cap);
    }
    drum(h.m,p,1.39f,1.565f,.103f,.107f,12,soot,2);
    lathe(h.s,p,0,1,8,cap,{{1.531f,.191f},{1.564f,.221f},{1.594f,.354f},
        {1.648f,.358f},{1.683f,.258f},{1.712f,.17f}},3,pi/8,false);
    lathe(h.s,p,0,1,14,stone,{{1.706f,.148f},{1.734f,.172f},{1.816f,.213f},
        {1.859f,.203f},{1.903f,.155f},{1.934f,.111f},{2.006f,.159f},
        {2.071f,.152f},{2.134f,.088f},{2.173f,.062f},{2.276f,.045f},{2.32f,.052f}});
    for(int j=0;j<16;j++){
        auto f=a.rotate(j*tau/16);
        auto lo=f(0,1.743f,.174f),v=f(0,1.901f,.16f);
        auto mid=f(0,1.832f,.222f),delta=at(f.u)*.033f;
        tri(h.d,lo,mid+delta,v,stone.shade(1.05f));
        tri(h.d,lo,v,mid-delta,stone.shade(.841f));
        auto p1=f(0,.197f,.452f),p2=f(0,.385f,.355f);
        tube(h.d,p1,p2,.038f,.016f,6,stone.shade(.896f));
    }
    for(int j=0;j<48;j++){
        float t=tau*j/48,q=tau*(j+1)/48;
        auto atPoint=[&](float x){return a(sinf(x)*.465f,.16f+.025f*sinf(8*x),cosf(x)*.465f);};
        cord(h.f,atPoint(t),atPoint(q),.009f,stone.shade(.851f),4);
    }
    // Distant image is carried by the same shell with matching silhouettes for reflections.
    h.finish(3700,2970,108,21);
}

// Circular portal. Radial jamb quads and backing wall share one edge around the opening.
void moonPortal(Site& h,Frame a,float y,float width,float height,float r,float center,float depth){
    std::vector<float> angles;
    for(int i=0;i<64;i++)angles.push_back(i*tau/64);
    for(float x:{-width*.5f,width*.5f})for(float z:{-center,height-center}){
        float t=atan2f(z,x);
        if(t<0)t+=tau;
        angles.push_back(t);
    }
    std::sort(angles.begin(),angles.end());
    auto point=[&](float t,float radius,float z){
        float x=cosf(t),u=sinf(t);
        float lim=std::min(width*.5f/std::max(.0001f,fabsf(x)),(u>0?height-center:center)/std::max(.0001f,fabsf(u)));
        radius=std::min(radius,lim);
        return a(x*radius,y+center+u*radius,z);
    };
    for(size_t i=0;i<angles.size();i++){
        float t=angles[i],s=angles[(i+1)%angles.size()];
        for(float k:{-1.f,1.f}){
            float z=k*depth*.5f;
            face(h.s,point(t,r,z),point(t,100,z),point(s,100,z),point(s,r,z),ivory);
            face(h.m,point(t,r,z+.041f*k),point(t,r+.132f,z+.041f*k),point(s,r+.132f,z+.041f*k),
                 point(s,r,z+.041f*k),granite);
            beam(h.d,point(t,r+.138f,z+.022f*k),point(s,r+.138f,z+.022f*k),.052f,.054f,ridge,51);
        }
        face(h.m,point(t,r,-depth*.5f),point(s,r,-depth*.5f),point(s,r,depth*.5f),point(t,r,depth*.5f),ash);
    }
    float clearance=sqrtf(std::max(.01f,r*r-center*center));
    for(float k:{-1.f,1.f})
        h.wall(a(k*clearance,0),a(k*width*.5f,0),depth*.5f,y,y+height);
}
void heartPavilion(Model& model){
    auto f=imprint();
    float y=1.155f;
    Site h(model);
    quay(h,f.move(0,.106f),15.77f,8.626f,y);
    ledge(h,f.move(0,-4.579f),y,6.361f,1.885f,slate);
    moonPortal(h,f.move(0,-2.764f),y,7.528f,4.155f,1.889f,1.715f,.385f);
    // Central opening faces the southern stone. The narrower lateral bays frame the other two.
    constexpr float stations[]={-6.585f,-2.401f,2.401f,6.585f};
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,k*2.946f,k);
        bearing(h,row,y+3.883f,13.513f,1.211f,beams);
        for(float t:stations){
            auto p=row.move(t,0);
            column(h,p,y,y+3.971f,.193f,beams);
            bracket(h,p,y+3.968f,.979f,beams);
        }
        for(int j=0;j<3;j++){
            float w=stations[j+1]-stations[j];
            auto p=row.move(.5f*(stations[j+1]+stations[j]),0);
            fret(h,p,y+3.027f,w-.278f,.559f,beams,2);
            if(k>0&&j!=1){
                woodGuard(h,p,y,w-.131f,.672f,beams,true);
                bench(h,p.move(0,-.335f).face(0,0,-1.f),y,w-.475f,false);
            }
        }
        if(k<0)inscription(h,row.move(0,.226f),y+3.734f,2.398f,.633f,21,ink);
    }
    for(float k:{-1.f,1.f}){
        auto flank=f.rotate(pi*.5f*k).move(0,6.565f);
        bearing(h,flank,y+3.883f,6.228f,1.081f,beams);
        auto wing=f.move(k*9.368f,.988f).rotate(.292f*k);
        quay(h,wing,6.541f,4.707f,y+.019f,true);
        openHall(h,wing,y+.019f,5.671f,3.631f,2.958f,2,1,beams,.846f);
        xieshan(h,wing,y+2.983f,7.994f,5.415f,1.437f,{tile,ridge,beams,.611f,.826f});
        woodGuard(h,wing.move(0,1.802f),y,5.623f,.826f,beams);
    }
    auto rail=f.move(0,4.279f);
    stoneRail(h,rail,y,15.539f,.658f,true,true,granite);
    for(int j=0;j<=11;j++)
        lion(h,rail.move(15.539f*(j/11.f-.5f),0),y+.676f,.614f,granite);
    xieshan(h,f,y+3.96f,15.778f,8.464f,2.657f,{tile,ridge,beams,1.028f,1.242f},.477f);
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
