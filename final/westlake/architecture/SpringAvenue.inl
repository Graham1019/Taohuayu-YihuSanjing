// South of Yadi, the avenue and the bridge have slightly different bearings.
// Chain stanchions, kerbs and drain mouths follow the surveyed road polyline.
void springAvenue(Model& model){
    const Frame bridge(anchor("yadi"),spans[3].axis);
    const Paint oxide(0x252e2e,Bronze),rim(0x39413f,Bronze),alloy(0x514e43,Bronze);
    const Paint sill(0xa6a097,Stone),jointStone(0x6b6863,Stone),lip(0xc1bebb,Stone);
    auto road=[&](float x,float offset){
        for(const auto& line:paths()){
            if(line.route!=1)continue;
            float a=glm::dot(line.a-bridge.p,bridge.u),b=glm::dot(line.b-bridge.p,bridge.u);
            if(x<std::min(a,b)||x>std::max(a,b)||fabsf(a-b)<.01f)continue;
            vec2 dir=glm::normalize(line.b-line.a)*(b<a?-1.f:1.f);
            vec2 center=glm::mix(line.a,line.b,(x-a)/(b-a));
            return Frame(center+turn(dir)*offset,dir);
        }
        return bridge.move(x,offset);
    };
    // Keep the existing lamp footings and their collision masks. The new iron
    // mouldings sit outside the post sleeve, on stone pads following the turf.
    Site lights(model);
    for(float side:{-1.f,1.f})for(int i=0;i<8;i++){
        float x=-28.f-i*36.71f;
        auto site=bridge.move(x,side*4.766f);
        float level=ground(site.p);
        if(level<=.62f||glm::distance(site.p,anchor("sudi"))<=4.f)continue;
        ironLight(lights,site,level,4.39f);
        lights.wall(site.p,site.p,.151f,level,level+4.41f);
        box(lights.m,site,level+.019f,.541f,.152f,.541f,jointStone,31);
        box(lights.d,site,level+.099f,.505f,.037f,.505f,sill,31);
        lathe(lights.d,site.p,level,1,12,oxide,{
            {.107f,.235f},{.164f,.235f},{.187f,.192f},{.208f,.184f},
            {.244f,.216f},{.299f,.216f},{.353f,.172f},{.397f,.148f},
            {.524f,.134f},{.599f,.166f},{.662f,.177f},{.714f,.149f},
            {.795f,.103f},{.809f,.091f}},0);
        lathe(lights.d,site.p,level,1,12,rim,{{.371f,.165f},{.384f,.175f},
             {.405f,.175f},{.426f,.147f}},0);
        for(float y:{.948f,1.053f,3.262f})
            lathe(lights.d,site.p,level+y,1,10,rim,{{-.041f,.062f},{-.023f,.079f},
                {.012f,.079f},{.044f,.06f}},0);
        for(float k:{-1.f,1.f})for(float j:{-1.f,1.f})
            drum(lights.f,site(.187f*k,.187f*j),level+.111f,level+.148f,.026f,.022f,6,alloy,2);
    }
    lights.finish(1233,201,73,22);

    const int sections=7,bays=10;
    constexpr float from=-136.17f,to=-18.64f;
    auto station=[&](int i){return from+(to-from)*i/(sections*bays);};
    auto pin=[&](float x,float side){return road(x,3.052f*side);};
    for(int j=0;j<sections;j++){
        Site border(model);
        for(float side:{-1.f,1.f}){
            for(int i=j*bays;i<(j+1)*bays;i++){
                float x=station(i),end=station(i+1);
                Frame a=pin(x,side),b=pin(end,side);
                float ya=ground(a.p),yb=ground(b.p);
                // Dressed granite in two courses. A shallow scupper breaks
                // the strip every sixth bay without interrupting the walkway.
                for(int half=0;half<2;half++){
                    float x0=glm::mix(x,end,half*.5f),x1=glm::mix(x,end,(half+1)*.5f);
                    auto left=road(x0,side*2.842f),right=road(x1,side*2.842f);
                    vec3 p=at(left.p,ground(left.p)),q=at(right.p,ground(right.p));
                    vec3 out=at(side*left.v),axis=at(left.u);
                    auto faceColor=sill.shade(.883f+.159f*noise(87*i+half+int(side)));
                    plank(border.m,p-up*.026f,q-up*.026f,.227f,.113f,jointStone,3);
                    plank(border.m,p+up*.019f+axis*.004f,q+up*.019f-axis*.004f,
                          .207f,.062f,faceColor,31);
                    plank(border.d,p+up*.024f-out*.095f,q+up*.024f-out*.095f,.029f,.058f,lip,19);
                    plank(border.d,p-up*.007f-out*.137f,q-up*.007f-out*.137f,
                          .038f,.041f,jointStone.shade(.823f),19);
                    if(i%6==1&&half==0){
                        vec3 center=(p+q)*.5f-out*.219f;
                        plank(border.d,center-axis*.19f,center+axis*.19f,.164f,.041f,oxide,31);
                        for(int n=-4;n<=4;n++){
                            vec3 bar=center+axis*(n*.041f)+up*.022f;
                            plank(border.d,bar-out*.078f,bar+out*.078f,.018f,.014f,alloy,31);
                        }
                        for(float k:{-1.f,1.f})
                            plank(border.d,center-axis*.179f+up*.023f+out*(.078f*k),
                                  center+axis*.179f+up*.023f+out*(.078f*k),.017f,.014f,rim,31);
                    }
                }
                auto post=[&](Frame f,float groundY){
                    drum(border.m,f.p,groundY-.023f,groundY+.391f,.038f,.031f,6,oxide);
                    drum(border.m,f.p,groundY+.381f,groundY+.439f,.045f,.042f,6,rim,2);
                    lathe(border.d,f.p,groundY,1,6,oxide,{
                        {.009f,.063f},{.048f,.061f},{.106f,.038f}},0);
                    drum(border.d,f.p,groundY+.438f,groundY+.449f,.042f,.019f,6,oxide,2);
                    if((x> -121.f&&x< -96.f)||x> -36.f)
                        tube(border.f,f(0,groundY+.381f,-.049f),f(0,groundY+.381f,.049f),
                             .011f,.011f,5,alloy,3);
                };
                post(a,ya);
                if(i==sections*bays-1)post(b,yb);
                // Clear opening towards the monument, and staggered garden
                // entrances on either side. No missing run at an LOD seam.
                if((i==68&&side<0)||(i==41&&side>0)||(i==13&&side<0))continue;
                auto link=[&](float t){
                    vec3 p=glm::mix(at(a.p,ya),at(b.p,yb),t);
                    return p+up*(.376f-.394f*t*(1.f-t));
                };
                for(int k=0;k<4;k++)
                    tube(border.m,link(k*.25f),link((k+1)*.25f),.009f,.009f,4,oxide);
                // Interlocking oval links are only needed within reach. Their
                // narrow core above is retained to limit flicker at distance.
                if((x> -121.f&&x< -96.f)||x> -36.f){
                    constexpr int count=18,steps=8;
                    auto& mesh=border.f;
                    for(int n=0;n<count;n++){
                        float t=(n+.5f)/count;
                        vec3 p=link(t);
                        vec3 u=glm::normalize(link(t+.01f)-link(t-.01f));
                        vec3 v=(n&1)?at(a.v):glm::normalize(glm::cross(at(a.v),u));
                        vec3 normal=glm::normalize(glm::cross(u,v));
                        auto base=std::uint32_t(mesh.vertices.size());
                        for(int k=0;k<steps;k++){
                            float theta=tau*k/steps,c=cosf(theta),s=sinf(theta);
                            vec3 radial=glm::normalize(u*c+v*(s*2.81f));
                            vec3 out=p+u*(.057f*c)+v*(.021f*s);
                            vec3 in=out-radial*.0072f+normal*.0032f;
                            mesh.vertices.push_back({out,glm::normalize(normal+.38f*radial),{0,0},
                                rim.c,rim.k,rim.t});
                            mesh.vertices.push_back({in,glm::normalize(normal-.38f*radial),{0,1},
                                oxide.c,oxide.k,oxide.t});
                            auto j=base+k*2,l=base+((k+1)%steps)*2;
                            mesh.indices.insert(mesh.indices.end(),{j,l,l+1,j,l+1,j+1});
                        }
                    }
                }
                border.wall(a.p,b.p,.026f,std::min(ya,yb),std::max(ya,yb)+.427f);
            }
        }
        border.finish(620,182,40,9);
    }
    // Transition from the 5.70 m avenue to Yadi's 4.00 m stone deck.
    // Fan-cut margins join the last kerb to the foot of the ramp. Keep
    // a drainage course outside the parapet along the old road shoulder.
    Site toe(model);
    float stop=-.5f*spans[3].length-8.55f;
    float width=.5f*spans[3].width;
    auto course=[&](vec3 a,vec3 b,vec3 c,vec3 d,Paint finish){
        // Both mirrored shoulders must receive the same snow displacement.
        if(glm::cross(c-a,d-b).y<0)std::swap(b,d);
        float drop=.119f;
        face(toe.m,a,b,c,d,finish);
        auto edge=[&](vec3 p,vec3 q){
            face(toe.m,q,p,p-up*drop,q-up*drop,finish.shade(.812f));
        };
        edge(a,b);edge(b,c);edge(c,d);edge(d,a);
    };
    for(float side:{-1.f,1.f}){
        auto street=road(to,2.842f*side);
        auto pier=bridge.move(stop,(width-.035f)*side);
        auto margin=[&](float t,float z,float lift){
            vec2 a=street(0,z*side),b=pier(0,z*side);
            return at(glm::mix(a,b,t),spans[3].y+lift);
        };
        for(int i=0;i<4;i++){
            float t=(i+.008f)/4,r=(i+.992f)/4;
            auto p=[&](float x,float z){return margin(x,z,.053f+.039f*x);};
            course(p(t,-.11f),p(t,.11f),p(r,.11f),p(r,-.11f),sill.shade(.961f+.147f*noise(i)));
            // Two dressed stones meet at the centre line in each course.
            for(int j=0;j<2;j++){
                auto slab=[&](float t,float u){
                    auto a=margin(t,-.107f,.026f);
                    auto b=at(glm::mix(road(to,0).p,bridge(stop,0),t),spans[3].y+.026f);
                    return glm::mix(a,b,u);
                };
                float u=.5f*(j+.004f),v=.5f*(j+.996f);
                course(slab(t,u),slab(t,v),slab(r,v),slab(r,u),
                    ash.shade(.91f+.125f*noise(i*31+j)));
            }
        }
        auto offset=[&](float x,float z,float y){
            auto p=road(x,side*z).p;
            return at(p,ground(p)+y);
        };
        for(int i=0;i<8;i++){
            float x0=to+.801f*i,x1=x0+.795f;
            auto p=offset(x0,2.866f,.007f),q=offset(x1,2.866f,.007f);
            plank(toe.m,p,q,.167f,.086f,sill.shade(.858f+.16f*noise(i+27)),31);
            if(i<2)continue;
            auto a=offset(x0,2.778f,.025f),b=offset(x1,2.778f,.025f);
            auto c=bridge(x1,1.082f,side*(width+.063f)),d=bridge(x0,1.082f,side*(width+.063f));
            course(a,b,c,d,jointStone.shade(.839f+.173f*noise(i+74)));
            if(i==2||i==6){
                auto mid=Frame(xz((a+b+c+d)*.25f),street.u);
                box(toe.d,mid,1.089f,.34f,.024f,.241f,oxide,31);
                for(int k=-3;k<=3;k++)
                    box(toe.d,mid.move(.045f*k,0),1.102f,.021f,.014f,.223f,rim.shade(1.35f),31);
            }
        }
        auto base=pier.move(.083f,0);
        box(toe.m,base,1.175f,.341f,.304f,.315f,sill,31);
        box(toe.d,base,1.337f,.357f,.051f,.329f,lip,31);
        box(toe.d,base,1.118f,.387f,.111f,.349f,sill.shade(.88f),31);
    }
    toe.finish(420,169,51,14);
}
