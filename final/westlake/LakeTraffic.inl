// Composed secondary traffic, not public ferry services. Checked against the
// bathymetry, stone towers, fixed props and the entire passenger route.
struct Circuit {
    vec2 center,u,v;
    float rate,phase;
    vec2 point(float a)const{return center+u*cos(a)+v*sin(a);}
    vec2 tangent(float a)const{return v*cos(a)-u*sin(a);}
};
constexpr Circuit circuits[]={
    {{-94,-928},{82,15},{-12,65},0.0225f,3.61f}, // pinghu
    {{160,826},{-53,-18},{14,-39},0.0335f,3.73f}, // leifeng
    {{-845,136},{-81,31},{24,62},0.0211f,2.61f}, // shuangfeng
    {{350,-123},{61,146},{-116,49},0.0115f,4.8f}, // eastern
    {{-696,775},{64,-15},{12,52},0.0267f,2.65f}, // santan, west of the island
    {{-387.4f,663.6f},{39.5f,0},{0,39.5f},.037f,-2.725f}, // east of the three stones
};
void aviary(World& w){
    // Reuse the original lofted body, flight feathers and resting span. On
    // the lake, shoulder, elbow and wrist bend independently in the shader.
    auto bird=grove::makeEgret(0,1);
    const auto raised=grove::makeEgret(1,1);
    for(unsigned i=0;i<bird.vertices.size();i++){
        auto& v=bird.vertices[i];
        v.part=distance(v.p,raised.vertices.at(i).p)>1.e-6f?1.f:0.f;
        v.color=sqrt(max(vec3(0),v.color));
        v.kind=Heron;
    }
    w.heronGroup=unsigned(w.model.groups.size());
    w.model.groups.emplace_back(object(std::move(bird),vec3(0,.086f,0),1.02f,546));
}
struct FlyBy {
    vec2 point,dir;
    float phase,slope,height,bank;
};
FlyBy orbit(unsigned i,unsigned j,float seconds){
    const auto& track=circuits[i];
    float phase=track.phase+1.86f*i;
    float rate=track.rate*(i==2?4.02f:4.41f);
    float b=track.phase+seconds*rate+.214f-.057f*j;
    vec2 dv=track.tangent(b),dir=unit(dv);
    float sign=j==1?-1.f:1.f;
    vec2 point=track.point(b)+perpendicular(dir)*(sign*(j+1)*1.85f);
    float climb=b*3.f+phase+.022f*j;
    float altitude=7.72f+4.43f*sin(climb)+.45f*j;
    float slope=atan(13.29f*cos(climb)/length(dv));
    float bank=clamp(dot(track.center-point,perpendicular(dir))*rate*rate/9.81f,-.24f,.24f);
    return {point,dir,phase,slope,altitude,bank};
}
void traffic(World& w,float seconds){
    auto& skiffs=w.model.groups[w.scullGroup].instances;
    skiffs.resize(1);
    auto& shades=w.model.groups[w.shadeGroup].instances;
    shades.clear();
    auto& flock=w.model.groups[w.heronGroup].instances;
    flock.clear();
    for(unsigned i=0;i<std::size(circuits);++i){
        auto& track=circuits[i];
        float a=track.phase+seconds*track.rate;
        auto p=track.point(a),v=track.tangent(a);
        float phase=track.phase+1.86f*i;
        float speed=length(v)*track.rate;
        float rise=.014f*sin(2.13f*seconds+phase);
        skiffs.push_back({vec4(at(p,rise),1),faceAlong(v),{speed,phase,i*.819f,-1}});
        // Elevation relative to the birds' course, not to the camera. Keep
        // 2.9 m of clearance over boats, and leave open reaches between pairs.
        if(i==1||i==3||i==5){
            shades.push_back(skiffs.back());
            continue;
        }
        float wind=clamp(w.weather.windSpeed*.124f,0.f,.62f);
        for(unsigned j=0;j<(i==0?3u:2u);++j){
            auto flight=orbit(i,j,seconds);
            float beatTime=seconds*(16.812f+.746f*j)+.725f*phase+3.47f*j;
            float surge=.5f+.5f*sin(seconds*1.912f+phase+.71f*j);
            float effort=.19f+.79f*smoothstep(.389f,.713f,surge)+wind*.091f;
            float beat=mix(.113f+.038f*cos((track.phase+seconds*.091f)*7.f),sin(beatTime),effort);
            float span=1-effort*(.31f+.268f*cos(beatTime)+.062f*sin(beatTime));
            float h=flight.height-.063f*beat;
            auto q=angleAxis(-directionAngle(flight.dir),up)*angleAxis(flight.slope,vec3(0,0,1))*
                   angleAxis(flight.bank,vec3(1,0,0));
            flock.push_back({vec4(at(flight.point,h),1.03f-.048f*j),{q.x,q.y,q.z,q.w},{beat,span,0,0}});
        }
    }
}
