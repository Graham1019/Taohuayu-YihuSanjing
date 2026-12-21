// Keep the three existing distance layers for the western walks and Jiuqu.
// Their small ornaments share the joinery's draw and distance cutoff.
void joinBridgeDetail(Site& h){
    auto first=std::uint32_t(h.d.vertices.size());
    h.d.vertices.insert(h.d.vertices.end(),h.f.vertices.begin(),h.f.vertices.end());
    for(auto i:h.f.indices)h.d.indices.push_back(first+i);
    h.f={};
}

void nineTurns(Site& h,float y){
    // W51714396 at the southern pavilion, broad terrace and folded spine.
    vec2 first(-1529.58f,-773.77f),elbow(-1528.83f,-820.07f);
    Frame path(first,elbow-first);
    Frame hall(path(24.75f,0),path.v);
    const Paint oakBrown(0x52372a,Timber),ashlar(0x74756a),lightGrey(0x787872);
    quay(h,hall,7.639f,6.423f,y,true);
    openHall(h,hall,y,6.987f,5.719f,4.27f-y,3,2,oakBrown,.807f);
    RoofFinish finish{tile,ridge,oakBrown,.521f,.795f,false,true,false,true};
    constexpr float gable=(5.18f-3.482f)/4.028f;
    xieshan(h,hall,4.27f,10.36f,8.056f,6.607f-4.27f-.189f*.521f-.311f*.795f,
        finish,gable,Paint(0xe4e2d6,Wall));
    for(float k:{-1.f,1.f}){
        auto side=hall.rotate(k*pi*.5f).move(0,3.53f);
        woodGuard(h,side,y,5.714f,.869f,oakBrown);
        box(h.m,side.move(0,-.231f),y+.419f,5.561f,.097f,.42f,oakBrown);
        for(float j:{-1.f,1.f}){
            box(h.m,side.move(j*1.986f,-.198f),y+.226f,.116f,.409f,.317f,oakBrown);
            auto panel=hall.face(j*2.326f,k*2.864f,k);
            woodGuard(h,panel,y,2.334f,.867f,oakBrown);
        }
    }
    trestle(h,first,hall(0,3.214f),2.29f,y,y,Rail::Low,false,false,false,ashlar);
    // A landing projects towards the water west of the first right-angle turn.
    Frame deck(elbow,path.v);
    constexpr float W=7.72f,D=8.16f,cx=-1.701f,cz=-.954f;
    quay(h,deck.move(cx,cz),W,D,y,true);
    auto handrail=[&](vec2 a,vec2 b){
        auto p=at(a,y),q=at(b,y);
        plank(h.m,p+up*.073f,q+up*.073f,.157f,.141f,ashlar);
        plank(h.m,p+up*.51f,q+up*.51f,.152f,.131f,ashlar);
        int n=std::max(1,int(std::round(glm::distance(a,b)/1.94f)));
        for(int i=0;i<n;i++){
            Frame post(glm::mix(a,b,float(i)/n),deck.u);
            box(h.m,post,y+.31f,.186f,.621f,.186f,lightGrey,15);
            squareCoping(h,post,y+.621f,.186f,lightGrey);
        }
        h.wall(a,b,.094f,y,y+.62f);
    };
    auto corner=[&](float i,float j){return deck(cx+i*(W*.5f-.099f),cz+j*(D*.5f-.099f));};
    handrail(deck(1.069f,cz+D*.5f-.099f),corner(1,1));
    handrail(corner(1,1),deck(cx+W*.5f-.099f,1.036f));
    handrail(deck(cx+W*.5f-.099f,-1.036f),corner(1,-1));
    handrail(corner(1,-1),corner(-1,-1));
    handrail(corner(-1,-1),corner(-1,1));
    handrail(corner(-1,1),deck(-1.069f,cz+D*.5f-.099f));
    trestle(h,hall(0,-3.213f),deck(0,cz+D*.5f),2.29f,y,y,Rail::Low,false,false,false,ashlar);
    GardenBranch arm{0,{-1506.96f,-820.30f},{-1500.82f,-782.43f},2.12f};
    gardenWalk(h,{{deck(cx+W*.5f,0),2.29f},{{-1502.4f,-820.35f},2.29f},
        {{-1502.01f,-826.89f},2.29f},{{-1496.59f,-827.15f},2.29f},
        {{-1496.59f,-842.81f},2.29f},{{-1492.59f,-842.81f},2.29f},
        {{-1493.23f,-849.75f},2.29f},{{-1487.17f,-850.65f},2.29f},
        {{-1488.2f,-859.9f},2.29f},{{-1491.17f,-864.52f},2.29f},
        {{-1488.58f,-882.11f},2.29f},{{-1486.63f,-900.37f},2.29f},
        {{-1486.14f,-904.97f},2.29f}},y,GardenStone::Standard,-1,nullptr,&arm);
}
