// Quiet morning, T08. The water still runs under the floorboards.
// Local -X is tied to a common buoy. The fan is a compositional element,
// without a claim that boats are kept here in this arrangement today.
constexpr float extraLine=.48f;
Group shorePunt(const Model& model,bool island){
    Group fleet;
    fleet.center=vec3(island?-.561f:-.346f,.14f,0);
    fleet.radius=island?3.63f:3.38f;
    fleet.lensReach=580.f;
    const float stations[]={0.f,5.6f,48.f,island?285.f:435.f};
    for(int j=0;j<3;++j){
        auto mesh=loadStudioMesh(model,"lakeside/punt-"+std::to_string(j));
        if(island)for(auto& v:mesh.vertices){
            if(v.part!=9.f||v.p.x>=-2.878f)continue;
            // The extra 480 mm belong only to the free run of the painter.
            // Transform its tangent and normal by J and inverse transpose.
            float s=1.f+extraLine/.713f;
            v.p.x=-2.878f+(v.p.x+2.878f)*s;
            v.n.x/=s;v.n=normalize(v.n);
            auto& t=mesh.studioTangents[&v-mesh.vertices.data()];
            vec3 tangent(t);
            tangent.x*=s;
            vec3 bytes=round(normalize(tangent)*127.f);
            t=glm::i8vec4(int8_t(bytes.x),int8_t(bytes.y),int8_t(bytes.z),t.w);
        }
        fleet.levels.push_back({std::move(mesh),stations[j],stations[j+1],true});
    }
    return fleet;
}
vec4 hullWear(unsigned index,float phase,bool island){
    // Cold tar, tung oil, a repaired shoulder and a recently re-oiled bow.
    // First component is the paint family, second the retained stain height.
    constexpr vec2 treatments[]={{.13f,.065f},{.93f,.029f},{.48f,.094f},
        {.06f,.127f},{.72f,.068f},{.26f,.093f},{.56f,.051f},{.97f,.077f},
        {.19f,.094f},{.41f,.036f}};
    return vec4(treatments[(index+(island?3:0))%10],phase,island?3.f:2.f);
}
void moorings(Model& m){
    constexpr vec2 pivot(-474.5981f,-123.8056f);
    auto fan=shorePunt(m,false);
    // Separate hulls even at the inner ends, with an open approach
    // between the outlying two craft. Angles are relative to the east.
    for(float a:{-2.713f,-2.155f,-1.591f,-1.049f,-.439f,.162f,.766f,1.371f,1.923f,2.756f}){
        vec2 heading=radial(a),center=pivot+heading*3.67f;
        if(ground(center)>-.49f)throw std::runtime_error("Shallow berth at Twin Peaks");
        fan.instances.push_back({vec4(at(center,0),1),faceAlong(heading),hullWear(unsigned(fan.instances.size()),a*3.93f,false)});
    }
    m.groups.push_back(std::move(fan));
    Tool b;
    b.kind=Bronze;
    b.rod(at(pivot,-.171f),at(pivot,.205f),.217f,.181f,{.241f,.099f,.052f});
    b.rod(at(pivot,.153f),at(pivot,.195f),.195f,.198f,{.716f,.483f,.268f});
    b.rod(at(pivot,.198f),at(pivot,.288f),.083f,.083f,{.163f,.173f,.154f});
    b.rod(at(pivot,.277f),at(pivot,.293f),.112f,.109f,{.312f,.246f,.161f});
    m.batches.push_back({std::move(b.m),0,115,true});
}

// A second, smaller berth by the real Huxinting shore. Leave the open
// lake flotilla, the ferry and all their original survey stations intact.
// Sizes are compositional estimates. Timber, oars and cord share each
// instance's heel and pitch. The far end of each painter stays on the pin.
void islandBoats(Model& m){
    constexpr vec2 pivot(-538.40243f,-346.43125f);
    struct Berth {float angle,scale;bool gear;};
    constexpr Berth moored[]={
        {.1422f,.919f,true},{.9893f,1.05f,false},{1.5099f,.891f,false},
        {1.9685f,.801f,true},{2.7087f,.771f,false},{-1.79f,.924f,true},
        {-1.3719f,.982f,false},{-.9219f,.911f,true},{-.4852f,.872f,true}};
    auto fan=shorePunt(m,true);
    auto gear=object(loadStudioMesh(m,"lakeside/sweep-0"),vec3(.15f,.164f,.08f),1.98f,6.5f);
    gear.lensReach=126.f;
    gear.levels.push_back({loadStudioMesh(m,"lakeside/sweep-1"),6.5f,32,true});
    Tool fittings;fittings.kind=Bronze;
    for(const auto& b:moored){
        float scale=b.scale*6.55f/(6.55f+extraLine);
        vec2 heading=radial(b.angle),center=pivot+heading*((3.67f+extraLine)*scale);
        if(ground(center)>-.49f)throw std::runtime_error("Shallow berth at Huxinting");
        Instance pose{vec4(at(center,0),scale),faceAlong(heading),
            hullWear(unsigned(fan.instances.size()),b.angle*4.3f+.64f,true)};
        fan.instances.push_back(pose);
        if(b.gear)gear.instances.push_back(pose);
        // The line bears on a ferrule in the bronze eye. Heights follow
        // the individual hulls; this end stays fixed when a boat rocks.
        vec3 pin=at(pivot,.241f*scale),dir=at(heading,0);
        vec3 collar=pin+dir*.101f;
        fittings.rod(pin+dir*.073f,collar,.017f,.015f,{.193f,.152f,.093f},10);
        fittings.rod(collar,collar+dir*.008f,.0155f,.0148f,{.572f,.381f,.167f},10);
    }
    m.groups.push_back(std::move(fan));
    m.groups.push_back(std::move(gear));
    // Tie at different heights on a shared bronze pin.
    Tool& b=fittings;
    b.rod(at(pivot,-.171f),at(pivot,.145f),.217f,.181f,{.241f,.099f,.052f});
    b.rod(at(pivot,.122f),at(pivot,.154f),.195f,.198f,{.716f,.483f,.268f});
    b.rod(at(pivot,.147f),at(pivot,.284f),.085f,.085f,{.163f,.173f,.154f});
    b.rod(at(pivot,.277f),at(pivot,.293f),.112f,.109f,{.312f,.246f,.161f});
    // The exposed wooden handle stands just above the converging gunwales.
    b.kind=Timber;
    b.rod(at(pivot,.28f),at(pivot,.665f),.072f,.058f,{.229f,.126f,.072f});
    b.kind=Bronze;
    for(float h:{.333f,.551f,.649f})
        b.rod(at(pivot,h),at(pivot,h+.022f),.077f,.077f,{.395f,.302f,.166f});
    b.rod(at(pivot,.664f),at(pivot,.679f),.068f,.058f,{.193f,.138f,.088f});
    // Two spare turns on the handle, below the upper metal band.
    b.kind=Wood;
    auto turn=[&](float t){
        float u=tau*2.57f*t;
        return at(pivot+.071f*radial(u),.402f+.048f*t);
    };
    for(int j=0;j<39;++j)b.rod(turn(j/39.f),turn((j+1)/39.f),.0093f,.0093f,{.474f,.364f,.221f},6);
    m.add(std::move(b.m),0,115);
}
