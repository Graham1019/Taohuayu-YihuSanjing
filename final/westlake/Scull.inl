// Small utility skiff from the Western arm. The anonymous rower is an
// original stylisation. Its shape, oar and silhouette rotate in 3D.
Mesh lightCraft(){
    Tool b;
    b.kind=Hull;
    const vec3 pitch(.188f,.145f,.131f),rim(.387f,.211f,.114f),tan(.783f,.508f,.261f),
        crate(.814f,.553f,.283f),hemp(.824f,.712f,.49f),black(.121f,.134f,.137f),
        white(.957f,.933f,.831f),vest(1.19f,.372f,.036f),skin(.779f,.462f,.312f);
    auto hull=[](float u,float side,float h){
        float x=u*(3.124f+.254f*h);
        float w=.837f-.252f*u*u-.382f*u*u*u*u;
        float sheer=.336f+.239f*u*u*u*u;
        return vec3(x,mix(-.272f+.11f*u*u,sheer,h),side*w*(.677f+.323f*h));
    };
    for(int i=0;i<30;++i){
        float s=i/15.f-1.f,t=(i+1)/15.f-1.f;
        b.face(hull(s,-1,0),hull(s,1,0),hull(t,1,0),hull(t,-1,0),pitch);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<6;j++){
                float k=j/6.f,l=(j+1)/6.f;
                b.face(hull(s,side,k),hull(s,side,l),hull(t,side,l),hull(t,side,k),
                       j<4?pitch:j==4?rim:tan*.767f);
            }
            b.plank(hull(s,side,1),hull(t,side,1),.019f,.027f,rim);
        }
        if((i%3)==1){
            b.plank(hull(s,1,.86f),hull(s,-1,.86f),.027f,.119f,tan*.88f);
            for(float side:{-1.f,1.f})b.rod(hull(s,side*.88f,.06f),hull(s,side*.956f,.96f),.025f,.037f,rim);
        }
    }
    for(float end:{-1.f,1.f})
        b.face(hull(end,1,0),hull(end,-1,0),hull(end,-1,1),hull(end,1,1),rim);
    auto chest=[&](vec3 p,vec3 c){
        for(float sign:{-1.f,1.f}){
            b.box(p+vec3(0,0,.322f*sign),{.424f,0,0},up*.149f,{0,0,.031f},c);
            b.box(p+vec3(.391f*sign,0,0),{.035f,0,0},up*.149f,{0,0,.305f},c*.791f);
            for(float side:{-1.f,1.f})b.box(p+vec3(.321f*side,0,.351f*sign),
                {.034f,0,0},up*.159f,{0,0,.012f},c*.682f);
        }
        b.box(p-up*.139f,{.366f,0,0},up*.021f,{0,0,.319f},pitch);
    };
    chest({-.79f,.473f,-.052f},crate);
    chest({.337f,.463f,.022f},crate*.79f);
    chest({1.67f,.49f,-.03f},tan*.717f);
    b.egg({-.782f,.587f,0},{.464f,.176f,.313f},vest);
    for(float sign:{-1.f,1.f})b.rod({-.752f+.132f*sign,.624f,-.314f},{-.804f+.113f*sign,.727f,.295f},.021f,.021f,pitch);
    // Spare roll of net, reed pole and line to the cleat.
    b.rod({1.19f,.666f,-.24f},{2.134f,.666f,-.24f},.128f,.128f,vec3(.198f,.318f,.277f));
    b.rod({3.03f,.218f,0},{2.81f,1.58f,0},.019f,.011f,rim);
    b.rod({1.98f,.397f,.338f},{2.82f,1.487f,0},.006f,.006f,hemp,5);
    b.plank({-2.387f,.563f,-.475f},{-2.387f,.563f,.5f},.023f,.173f,tan);
    // Lower body sits on the after thwart. Both feet are on the deck.
    for(float z:{-.107f,.107f}){
        vec3 hip(-2.327f,.71f,z),knee(-2.733f,.677f,z*1.19f),shoe(-2.779f,.319f,z*1.196f);
        b.rod(hip,knee,.121f,.084f,black,12);
        b.egg(knee,{.09f,.09f,.091f},black);
        b.rod(knee,shoe,.091f,.061f,black);
        b.egg(shoe,{.146f,.056f,.083f},pitch);
    }
    b.part=4;
    vec3 hip(-2.343f,.746f,0),chestPoint(-2.47f,1.158f,0);
    b.rod(hip,chestPoint,.174f,.208f,white);
    b.rod(hip+.034f*up,chestPoint,.184f,.211f,vest);
    b.rod(hip+.132f*up,hip+.159f*up,.201f,.2f,hemp);
    b.rod(chestPoint,chestPoint+up*.155f,.079f,.084f,skin);
    vec3 head(-2.541f,1.35f,0);
    b.egg(head,{.117f,.141f,.109f},skin,16,9);
    b.egg(head+vec3(.041f,.05f,0),{.096f,.12f,.108f},black,14,8);
    b.rod(head+vec3(.016f,.082f,0),head+vec3(-.024f,.259f,0),.303f,.013f,hemp,24);
    b.rod(head+up*.081f,head+up*.093f,.304f,.301f,hemp*.771f,24);
    b.egg(head+vec3(-.111f,-.023f,0),{.019f,.02f,.016f},skin);
    for(float sign:{-1.f,1.f}){
        b.egg(head+vec3(-.106f,.004f,.042f*sign),{.008f,.005f,.008f},black);
        vec3 shoulder=chestPoint+vec3(-.031f,0,.184f*sign);
        vec3 elbow=shoulder+vec3(-.103f,-.247f,.032f*sign);
        vec3 hand=vec3(-2.689f,.576f,.597f)+vec3(.281f,-.774f,1.274f)*(-.389f+.103f*sign);
        b.egg(shoulder,{.094f,.084f,.081f},white);
        b.rod(shoulder,elbow,.078f,.064f,white);
        b.egg(elbow,{.066f,.065f,.067f},white);
        auto first=b.m.vertices.size();b.part=6;
        b.rod(elbow,hand,.065f,.042f,white);
        for(size_t i=first;i<b.m.vertices.size();++i){
            auto& v=b.m.vertices[i];
            v.part=distance(v.p,hand)<distance(v.p,elbow)?5.f:4.f;
        }
        b.part=5;b.egg(hand,{.052f,.041f,.048f},skin);
        b.part=4;
    }
    // Oar pivots at the gunwale in the same phase as the pull of the torso.
    vec3 pin(-2.689f,.576f,.597f);
    b.part=0;b.rod(pin-up*.217f,pin+up*.074f,.031f,.022f,rim);
    b.part=5;
    vec3 reach(.281f,-.774f,1.274f);
    b.rod(pin-.604f*reach,pin+1.16f*reach,.023f,.033f,hemp);
    b.plank(pin+.741f*reach,pin+1.24f*reach,.019f,.081f,rim);
    return std::move(b.m);
}
void mooredBoat(Model& m){
    // The surveyed bridge and viewpoint stay fixed. The little boat is an
    // artistic addition anchored in open water, outside the passenger route.
    vec2 mooring(-1207.213f,-811.903f),heading=normalize(vec2(.809f,.588f));
    for(float s:{-3.5f,0.f,3.5f})if(ground(mooring+s*heading)>-.37f)
        throw std::runtime_error("Workboat outside West Lake");
    auto skiff=object(lightCraft(),vec3(0,.59f,0),4.35f,720);
    skiff.instances.push_back({vec4(at(mooring,0),1),faceAlong(heading),{0,0,2.87f,0}});
    m.groups.push_back(std::move(skiff));
    m.views.push_back({"skiff",at(mooring+vec2(-5.5f,7.7f),1.29f),at(mooring,.86f),31});
}
