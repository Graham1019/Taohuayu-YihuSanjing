// Original visitors in repose. They keep a fixed footprint on the level
// segments of each walked deck. Directions, visitor counts and colours are
// compositions. They are not a reconstruction of a particular tour group.
void overlooks(World& w){
    auto& groups=w.model.groups;
    w.observerBase=unsigned(groups.size());
    for(int type=0;type<3;type++){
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
    // Short garden bridge at the lotus pond. On the lower railing the
    // crescent of planted water remains visible beneath the long lens.
    guest(1,{-1698.17f,-880.792f},1.030f,{.74f,.56f},.977f,{.174f,.262f,.371f},4.892f);
    guest(0,{-1696.84f,-880.79f},1.030f,{-.526f,.851f},.99f,{.72f,.231f,.151f},3.58f);
    guest(1,{-1689.91f,-880.778f},2.345f,{-.54f,.849f},.988f,{.40f,.354f,.297f},1.41f);
    guest(0,{-1683.06f,-880.782f},1.030f,{.396f,.916f},.916f,{.196f,.521f,.481f},.849f);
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
    // Three quiet pauses under the blossom canopy. Look up the surveyed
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
    vec2 willows=normalize(vec2(-26.3f,-30.7f));
    auto reader=vec2(573,376)+willows*27.65f+perpendicular(willows)*.627f;
    guest(1,reader,paving(reader),-willows,.979f,{.602f,.482f,.426f},.897f);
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
    w.visitorEnd=unsigned(groups.size());
}
