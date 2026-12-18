    // SF-03. Six facets match the existing stone drum. Its upper marble
    // course, the route surfaces and collision features remain architectural.
    template<class Plant>
    void hongchun(Plant&& plant) {
        auto hub=anchor("hongchun");
        constexpr float lip=3.22f*.5f+.36f;
        float datum=ground(hub);
        plant(Bedding,hub,datum,1.f,0.f);
        std::vector<vec2> herb,gravel;
        auto scatter=[&](EdgeForm form,vec2 p,float scale,float yaw){
            bool rock=form==Pebbles;
            float clearance=0.f;
            for(int e=0;e<3;++e)
                clearance=std::max(clearance,std::abs(dot(p-hub,spin((e+.5f)*pi/3.f))));
            if(clearance<lip+.043f+(rock?.134f:form==Plantain?.177f:.292f)*scale)return;
            if(pathDistance(p)<.32f||accessLane(p))return;
            auto& others=rock?gravel:herb;
            for(auto& q:others)if(distance(q,p)<(rock?.143f:.111f)*scale)return;
            others.push_back(p);
            float y=ground(p);
            plant(form,p,y+(rock?.0049f:0.f)*scale,scale,yaw);
        };
        for(int e=0;e<6;++e){
            vec2 out=spin((e+.5f)*pi/3.f),along=perp(out);
            auto at=[&](float x,float d){return hub+along*x+out*(lip+d);};
            Seed pick(salt(hub+out,148761));
            // Keep a worn strip on the approach and thinner bedding at
            // the visible face. Moss and stones collect at the arrises.
            for(int k=0;k<16;++k){
                float x=(k-7.5f+pick(-.419f,.437f))*.143f;
                float loss=std::abs(x);
                float pouch=smoothstep(-.48f,1.f,std::cos(6.343f*x+e*2.045f));
                float edge=smoothstep(.46f,1.16f,loss);
                if(pick()<.434f+.242f*pouch+.161f*edge){
                    float d=pick(.181f,.493f);
                    float size=pick(.668f,1.212f),turn=pick(0,tau);
                    scatter(Pebbles,at(x,d),size,turn);
                }
                if(e==1&&loss<.666f)continue;
                if(pick()>.235f+.242f*pouch+.514f*edge)continue;
                float d=pick(.257f,.676f),w=pick(.68f,1.21f);
                for(int j=0;j<4;++j){
                    float s=x+pick(-.17f,.187f),shift=d+pick(-.094f,.134f);
                    float size=pick(.494f,1.037f)*w,turn=pick(0,tau);
                    scatter(pick()<.578f?Plantain:Wireleaf,at(s,shift),size,turn);
                }
            }
        }
    }
