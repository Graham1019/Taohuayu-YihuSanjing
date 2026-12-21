// Original visitors in repose. They keep a fixed footprint on the level
// segments of each walked deck. Directions, visitor counts and colours are
// compositions. They are not a reconstruction of a particular tour group.
void overlooks(World& w){
    auto& groups=w.model.groups;
    w.observerBase=unsigned(groups.size());
    for(int type=0;type<World::observerKinds;type++){
        auto people=object(observer(type,true),{0,.98f,0},1.32f,39.f);
        people.levels.push_back({observer(type,false),39.f,565.f,true});
        groups.push_back(std::move(people));
    }
    auto guest=[&](int type,vec2 p,float y,vec2 gaze,float height,vec3 coat,float start){
        Group& group=groups[w.observerBase+type];
        group.instances.push_back({vec4(at(p,y),height),faceAlong(gaze),vec4(coat,start)});
    };
    // Changqiao, looking to Leifeng or out across the lake. Keep the
    // landings, crest approach and the path through the western bend clear.
    guest(1,{510.96f,1108.01f},.947f,{-.914f,.404f},1.03f,{.163f,.218f,.271f},2.73f);
    guest(0,{511.89f,1103.89f},.947f,{-.962f,.247f},.982f,{.739f,.234f,.156f},.381f);
    guest(2,{512.07f,1102.25f},.947f,{-.73f,.56f},1.004f,{.884f,.669f,.489f},4.14f);
    guest(1,{504.65f,1083.67f},2.387f,{-.753f,-.66f},.961f,{.427f,.539f,.599f},5.076f);
    guest(0,{499.836f,1068.63f},.947f,{-1,.361f},1.051f,{.617f,.566f,.309f},2.517f);
    guest(1,{502.03f,1064.27f},.947f,{-.361f,-.814f},.934f,{.46f,.196f,.157f},3.758f);
    // East arch. The central strip and the steps are free on both spans.
    guest(1,{-1652.7609f,-872.0887f},1.8870f,{.690f,.420f},1.040f,{.149f,.224f,.298f},3.452f);
    guest(0,{-1653.5616f,-868.4962f},1.0780f,{-.570f,-.860f},.949f,{.871f,.529f,.149f},1.320f);
    guest(0,{-1651.8101f,-867.2105f},1.0780f,{-.270f,.910f},.975f,{.710f,.216f,.153f},2.850f);
    guest(1,{-1651.4463f,-865.5189f},1.0780f,{.230f,.980f},1.013f,{.090f,.318f,.286f},.679f);
    guest(0,{-1651.1886f,-864.4180f},1.0780f,{.700f,-.510f},.940f,{.898f,.816f,.761f},.771f);
    guest(1,{-1652.3617f,-862.6377f},1.0780f,{-.710f,.490f},.974f,{.322f,.263f,.216f},.191f);
    guest(0,{-1651.8860f,-859.9388f},1.0780f,{-.800f,.810f},.953f,{.204f,.220f,.396f},4.263f);
    guest(1,{-1650.0173f,-858.4723f},1.0780f,{.600f,.350f},1.037f,{.565f,.161f,.149f},3.258f);
    guest(0,{-1653.3804f,-875.1874f},1.0780f,{-.090f,.980f},.972f,{.596f,.337f,.463f},2.149f);
    guest(1,{-1655.1479f,-876.7044f},1.0780f,{.420f,.850f},1.007f,{.376f,.396f,.455f},5.451f);
    // West arch.
    guest(0,{-1765.1561f,-881.3407f},1.8360f,{-.600f,-.320f},.982f,{.808f,.624f,.392f},1.687f);
    guest(1,{-1764.1854f,-875.6428f},1.0780f,{-.920f,.260f},1.020f,{.200f,.467f,.392f},4.179f);
    // Three visitors at the gabled shelter of the Nine-Turn Bridge.
    guest(0,{-1531.6823f,-797.7172f},1.0780f,{-.920f,-.360f},1.010f,{.898f,.486f,.282f},.916f);
    guest(1,{-1527.1879f,-799.9947f},1.0780f,{.430f,-.540f},.941f,{.325f,.282f,.361f},4.812f);
    guest(3,{-1526.5536f,-797.2940f},1.0780f,{.510f,.370f},1.028f,{.192f,.282f,.369f},5.347f);
    // Through the pillars.
    guest(1,{-1699.4312f,-892.2877f},2.0050f,{.240f,.920f},.982f,{.376f,.384f,.420f},2.851f);
    guest(0,{-1696.5627f,-891.8615f},2.0050f,{.840f,.660f},.959f,{.651f,.396f,.208f},3.144f);
    // Tea terrace. Keep the main walk and sightline into the garden clear.
    guest(4,{-1687.2977f,-891.9282f},1.2180f,{.816f,.470f},.921f,{.549f,.188f,.278f},2.757f);
    guest(1,{-1686.6711f,-895.1273f},1.2180f,{-.330f,.620f},1.021f,{.286f,.431f,.408f},3.254f);
    guest(0,{-1680.8903f,-890.4941f},1.2180f,{.964f,.241f},.990f,{.796f,.784f,.627f},1.151f);
    guest(1,{-1694.0527f,-889.7965f},1.2180f,{.670f,.920f},1.010f,{.067f,.204f,.271f},4.053f);
    // Two silhouettes beneath the upper roof on Yudai. Leave the central
    // bay and both inclined stairways unoccupied.
    vec2 u=normalize(vec2(.955f,-.298f)),v=perpendicular(u);
    auto yudai=anchor("yudai");
    guest(0,yudai-u*2.37f-v*3.866f,4.475f,-v-.41f*u,1.f,{.22f,.242f,.277f},2.172f);
    guest(1,yudai+u*2.37f-v*3.899f,4.475f,-v+.281f*u,1.052f,{.368f,.136f,.096f},4.158f);
    // Xiling, looking southwest from the railing towards the sculling boat.
    // The crown and the paving course follow the walked deck. Sample the
    // actual sloping blocks instead of levelling the ends of the bridge.
    auto paving=[&](vec2 q){
        float height=ground(q);
        for(const auto& d:w.model.decks){
            vec2 v=q-d.center;
            if(std::abs(dot(v,d.u))<=d.halfSize.x&&std::abs(dot(v,perpendicular(d.u)))<=d.halfSize.y)
                height=std::max(height,d.y+d.slope*dot(v,d.u));
        }
        return height;
    };
    vec2 axis=normalize(vec2(.6796f,.7336f)),normal=perpendicular(axis);
    auto span=[&](float s,float offset){return anchor("xiling")+axis*s+normal*offset;};
    auto atRail=[&](int type,float s,float side,vec2 look,float size,vec3 coat,float phase){
        auto q=span(s,side);
        guest(type,q,paving(q)+.006f,look,size,coat,phase);
        auto& r=groups[w.observerBase+type].instances.back().rotation;
        // Align the soles with the walking surface while the wearer stays
        // upright. Store a shortest-arc swing followed by a yaw twist.
        float offset=.12f;
        float slope=(paving(q+axis*offset)-paving(q-axis*offset))/(2*offset);
        vec3 n=normalize(at(-axis*slope,1)),arm=cross(up,n);
        auto rotation=normalize(glm::quat(1+n.y,arm))*glm::quat(r.w,r.x,r.y,r.z);
        r=vec4(rotation.x,rotation.y,rotation.z,rotation.w);
    };
    atRail(1,-18.71f,3.58f,normal+.32f*axis,.981f,{.137f,.269f,.345f},4.713f);
    atRail(2,-12.4f,-3.21f,-normal+.33f*axis,.942f,{.753f,.446f,.273f},1.24f);
    atRail(0,-4.78f,3.38f,normal-.227f*axis,1.013f,{.238f,.481f,.524f},.739f);
    atRail(1,-1.21f,3.51f,normal+.256f*axis,.938f,{.586f,.181f,.186f},2.46f);
    atRail(0,6.71f,3.34f,normal-.436f*axis,.96f,{.831f,.47f,.222f},1.376f);
    atRail(1,7.84f,3.49f,normal,1.013f,{.19f,.174f,.14f},1.927f);
    atRail(2,14.23f,3.24f,normal+.23f*axis,1.011f,{.204f,.354f,.442f},.105f);
    atRail(1,17.78f,3.37f,normal+.273f*axis,1.056f,{.379f,.46f,.344f},5.736f);
    // Couples and scattered islands of colour rather than a line of clones.
    // The lane between the two groups remains open for the first-person walk.
    atRail(3,-28.81f,3.13f,normal+.51f*axis,1.007f,{.467f,.306f,.223f},.87f);
    atRail(0,-23.25f,-3.28f,axis-normal*.82f,.953f,{.26f,.396f,.271f},3.174f);
    atRail(1,-19.84f,-3.56f,-normal-.81f*axis,.909f,{.43f,.456f,.51f},5.385f);
    atRail(4,-17.93f,3.27f,normal-1.53f*axis,.975f,{.904f,.771f,.568f},2.256f);
    atRail(4,-12.85f,2.91f,normal+.97f*axis,1.03f,{.524f,.184f,.133f},4.77f);
    atRail(3,-11.83f,3.31f,normal-.39f*axis,.94f,{.139f,.246f,.244f},1.468f);
    atRail(1,-10.84f,2.56f,normal-1.02f*axis,1.04f,{.693f,.662f,.592f},3.737f);
    atRail(1,-6.472f,3.476f,normal-.469f*axis,.999f,{.759f,.525f,.187f},3.65f);
    atRail(2,-3.15f,2.71f,-axis+.35f*normal,1.011f,{.536f,.408f,.238f},2.441f);
    atRail(4,-.277f,3.46f,normal-.976f*axis,1.015f,{.376f,.577f,.496f},4.032f);
    atRail(0,3.16f,-3.24f,-normal-.267f*axis,1.033f,{.786f,.423f,.173f},3.326f);
    atRail(1,5.91f,-2.82f,-normal+axis,.961f,{.284f,.303f,.251f},2.616f);
    atRail(3,9.11f,3.07f,normal,1.015f,{.825f,.815f,.718f},.244f);
    atRail(4,10.51f,-3.11f,-normal+.49f*axis,.957f,{.712f,.247f,.217f},1.22f);
    atRail(0,12.83f,2.94f,normal-1.166f*axis,1.005f,{.253f,.287f,.342f},3.796f);
    atRail(1,15.273f,3.23f,normal-1.382f*axis,.965f,{.83f,.649f,.178f},2.352f);
    atRail(4,16.91f,3.44f,normal+.4f*axis,1.014f,{.372f,.228f,.183f},4.458f);
    atRail(0,18.21f,2.21f,-normal*.07f-axis,.919f,{.19f,.306f,.289f},4.539f);
    atRail(3,20.38f,3.31f,normal+.089f*axis,.932f,{.227f,.269f,.291f},3.861f);
    atRail(1,20.97f,2.56f,normal-axis,1.012f,{.58f,.19f,.127f},1.123f);
    atRail(4,21.63f,3.427f,normal-.56f*axis,.972f,{.793f,.702f,.568f},5.328f);
    atRail(0,24.93f,3.32f,normal-.193f*axis,.98f,{.771f,.239f,.198f},1.661f);
    atRail(2,24.89f,-3.11f,-normal+.5f*axis,.936f,{.446f,.294f,.408f},5.1f);
    atRail(3,27.318f,3.145f,normal-.88f*axis,1.033f,{.247f,.204f,.239f},.997f);
    atRail(1,28.051f,3.453f,normal+.75f*axis,.947f,{.444f,.438f,.357f},1.94f);
    atRail(4,28.918f,3.06f,normal-.924f*axis,.925f,{.835f,.464f,.173f},4.152f);
    atRail(0,29.639f,2.54f,-axis,1.022f,{.365f,.461f,.66f},.731f);
    atRail(1,32.913f,3.411f,normal-.179f*axis,.954f,{.813f,.752f,.63f},2.153f);
    // Quiet pauses under the blossom canopy. Look up the surveyed
    // road centreline at each station so both chains stay unobstructed.
    vec2 avenue=spans[3].axis;
    auto beside=[&](float along,float offset){
        for(const auto& path:paths()){
            if(path.route!=1)continue;
            float a=dot(path.a-spans[3].center,avenue),b=dot(path.b-spans[3].center,avenue);
            if(along<std::min(a,b)||along>std::max(a,b)||std::abs(a-b)<.01f)continue;
            auto t=normalize(path.b-path.a)*(b<a?-1.f:1.f);
            return mix(path.a,path.b,(along-a)/(b-a))+perpendicular(t)*offset;
        }
        return spans[3].center+avenue*along+perpendicular(avenue)*offset;
    };
    auto oldTree=beside(-82.05f,-2.239f);
    auto petals=beside(-71.4f,2.04f);
    auto flowers=beside(-43.7f,-1.82f);
    guest(1,oldTree,paving(oldTree),-avenue+.171f*perpendicular(avenue),1.f,{.279f,.347f,.288f},1.682f);
    guest(0,petals,paving(petals),avenue+.55f*perpendicular(avenue),1.033f,{.633f,.222f,.166f},5.36f);
    guest(2,flowers,paving(flowers),avenue-.056f*perpendicular(avenue),.982f,{.903f,.775f,.614f},2.69f);
    auto spring=[&](int type,float t,float x,float look,float h,vec3 dye,float phase){
        auto p=beside(t,x);
        auto gaze=(look<0?-avenue:avenue)+(std::abs(look)-1)*perpendicular(avenue);
        guest(type,p,paving(p),gaze,h,dye,phase);
    };
    spring(4,-103.7f,-1.64f,-1.18f,1.023f,{.904f,.884f,.793f},3.623f);
    spring(0,-80.21f,-2.18f,-.84f,.961f,{.712f,.164f,.104f},1.992f);
    spring(1,-78.56f,-2.427f,-1.72f,1.042f,{.656f,.109f,.115f},4.05f);
    spring(3,-77.9f,-1.82f,-1.14f,.917f,{.783f,.278f,.223f},4.29f);
    spring(4,-62.81f,2.257f,-.53f,.966f,{.284f,.379f,.448f},.747f);
    spring(3,-54.31f,-2.298f,-1.79f,1.028f,{.344f,.394f,.313f},2.147f);
    spring(0,-48.77f,1.637f,-1.4f,1.003f,{.738f,.644f,.49f},2.638f);
    spring(1,-33.191f,2.464f,.77f,1.041f,{.159f,.233f,.275f},2.331f);
    spring(4,-31.78f,2.121f,.337f,.905f,{.671f,.237f,.166f},1.425f);
    // Two visitors have turned to read the inscription on the gate,
    // with a photographer and a sketcher farther down the approach.
    auto east=normalize(templeEast),south=perpendicular(east);
    auto visit=[&](int type,float x,float z,vec2 look,float h,vec3 dye,float phase){
        auto p=vec2(-70.55f,1484.96f)+east*x+south*z;
        guest(type,p,paving(p),look,h,dye,phase);
    };
    visit(1,-2.86f,-16.629f,south+east*.339f,1.024f,{.71f,.194f,.153f},2.163f);
    visit(4,-3.658f,-16.939f,south+east*.738f,.943f,{.928f,.485f,.552f},5.119f);
    visit(0,3.723f,-25.24f,south-.216f*east,.989f,{.218f,.321f,.316f},2.664f);
    visit(3,-6.01f,-21.672f,south+.378f*east,.978f,{.31f,.211f,.174f},4.356f);
    vec2 willows=normalize(vec2(-26.3f,-30.7f));
    auto reader=vec2(573,376)+willows*27.65f+perpendicular(willows)*.627f;
    guest(1,reader,paving(reader)+.0075f,-willows,.979f,{.602f,.482f,.426f},.897f);
    // Both bicycles share the visitors switch, including their collision.
    auto park=[&](vec2 p,vec2 forward,bool basket,float lift){
        auto make=[&](bool near){return basket?cycle(near,true):cycle(near,false,{.693f,.272f,.142f});};
        Group g=object(make(true),{0,.565f,0},1.024f,26.f);
        g.levels.push_back({make(false),26.f,437.f,true});
        g.instances.push_back({vec4(at(p,paving(p)+lift),1),faceAlong(forward),vec4(0)});
        groups.push_back(std::move(g));
    };
    park(beside(-84.037f,-2.309f),avenue,true,0);
    park(span(1.754f,3.49f),axis,false,.006f);
    // A moment stopped in traffic, not a simulated transit route. The
    // two axle centres define one grade. Solve for their horizontal spacing
    // as the wheelbase is measured along the road, not the plan.
    vec2 q=span(-6.36f,-1.513f);
    float pitch=0,front=0,rear=0;
    for(int step=0;step<5;++step){
        vec2 spacing=axis*(LakesideCoach::axle*std::cos(pitch));
        front=paving(q-spacing);
        rear=paving(q+spacing);
        pitch=std::asin((front-rear)/(2*LakesideCoach::axle));
    }
    auto yaw=faceAlong(-axis);
    auto tilt=glm::quat(yaw.w,yaw.x,yaw.y,yaw.z)*angleAxis(pitch,vec3(0,0,1));
    Instance coach{vec4(at(q,.5f*(front+rear)+.007f),1),vec4(tilt.x,tilt.y,tilt.z,tilt.w),vec4(0)};
    w.coachGroup=unsigned(groups.size());
    Group saloon=object(LakesideCoach(true).body(),{0,1.424f,0},4.96f,65.f);
    saloon.levels.push_back({LakesideCoach(false).body(),65.f,696.f,true});
    saloon.instances.push_back(coach);
    groups.push_back(std::move(saloon));
    w.windowGroup=unsigned(groups.size());
    Group windows=object(LakesideCoach(false).windows(),{0,1.424f,0},4.96f,696.f,false);
    windows.instances.push_back(coach);
    groups.push_back(std::move(windows));
    w.visitorEnd=unsigned(groups.size());
}
