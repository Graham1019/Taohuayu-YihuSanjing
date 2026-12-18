    // SF-01. A register along the causeway from Yadi. T08 supports a
    // succession of low gaps and narrow upright trees on the north reach.
    // Neither that camera nor the individual species are a survey. Every
    // stem retains the position that passed the original terrain, access,
    // building and line-of-sight tests. The mountains are never modified.
    bool shoreProfile(Form f,vec2 p,float height,float& size)const {
        if(height>2.f||p.x< -1265.f||p.x> -887.f||p.y< -527.f||p.y>584.f)return false;
        if(f!=Camphor&&f!=Elder&&f!=Avenue&&f!=Yellow&&f!=Cypress&&f!=Streamer&&f!=Peach)return false;
        auto d=p-spans[3].center;
        const float s=dot(d,spans[3].axis),t=dot(d,perp(spans[3].axis));
        if(s< -688.f||s>339.f||std::abs(t)>24.5f)return false;
        // The photographed walk to the bridge and the stone landings
        // already have individual controls. Preserve both ends.
        if((s> -158.f&&s<36.f)||std::abs(s+570.f)<28.f||bridgeEnd(p))return false;
        Seed old(salt(p,165111));
        bool row=f==Peach||f==Streamer;
        // Near the existing cypresses, favour a few narrower, taller
        // silhouettes. Do not replace the axial peach and willow rows.
        if(!row) {
            constexpr vec3 markers[]={{76.6f,-11.f,.929f},{86.f,-11.f,1.224f},
                {103.6f,17.7f,1.077f},{111.7f,15.6f,.837f},
                {212.2f,-12.4f,1.103f},{215.5f,10.1f,.961f},{232.5f,-13.4f,1.227f},
                {257.2f,-14.4f,.917f},{276.5f,8.2f,1.232f},{284.7f,-19.9f,.862f}};
            for(auto& point:markers){
                if(std::abs(s-point.x)<.21f&&std::abs(t-point.y)<.21f&&
                   sight(p,height,shapeOf(Redwood).height*point.z*1.16f)){
                    size=point.z;return true;
                }
            }
        }
        float low=0.f;
        for(vec2 pocket:{vec2(-642,22),vec2(-515,27),vec2(-434,39),vec2(-357,31),vec2(-296,16),
                         vec2(-228,24),vec2(-185,19),vec2(56,18),vec2(120,16),vec2(192,17),
                         vec2(249,19),vec2(293,13)}){
            float margin=std::abs(s-pocket.x+.133f*t)/pocket.y;
            low=std::max(low,1.f-smoothstep(.186f,1.f,margin));
        }
        float region=smoothstep(-688.f,-645.f,s)*(1.f-smoothstep(292.f,339.f,s));
        float wave=.113f*std::sin(.176f*s+.191f*t)+.063f*std::cos(.061f*s+.321f*t);
        float seam=t>0.f?.127f:-.022f;
        float fraction=row?.937f+.771f*wave-.236f*low:1.f+wave-seam-.47f*low;
        float scale=size*mix(1.f,clamp(fraction+old(-.133f,.111f),row?.674f:.393f,row?1.116f:1.211f),region);
        if(scale<size||sight(p,height,shapeOf(f).height*scale*1.16f))size=scale;
        return false;
    }
