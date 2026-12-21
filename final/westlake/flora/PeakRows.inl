    // At Fuxing the north flank is a low stand. Without this limit two
    // randomly selected cypresses would reach more than 28 m above the
    // approach. Keep their original stems and random streams.
    static float mountainHeight(Form f,vec2 p,float y,float scale) {
        // Short growth on the southeast lip below the hexagonal lookout.
        // This is the photographed opening toward Yuhuang and the river.
        if(p.x> -795.f&&p.x< -774.f&&p.y>2474.f&&p.y<2499.f){
            vec2 q=p-fromWGS(120.1367616,30.2226942);
            vec2 down(.441f,.898f);
            if(dot(q,down)<24.5f&&std::abs(dot(q,perp(down)))<6.74f)
                scale=std::min(scale,std::max(.24f,.655f*(184.1f-y)/shapeOf(f).height));
        }
        if(f!=Cypress)return scale;
        if(p.x< -516.f||p.x> -433.f||p.y<3067.f||p.y>3114.f)return scale;
        const vec2 u(.82348163f,-.56734294f);
        vec2 q=p-fromWGS(120.140120525,30.216755075);
        if(std::abs(dot(q,u))>33.5f||dot(q,perp(u))> -25.6f)return scale;
        return std::min(scale,.691f+.104f*variation(p));
    }
    void mountainTrees(){
        vec2 u(.82348163f,-.56734294f),center=fromWGS(120.140120525,30.216755075);
        auto at=[&](float x,float z){return center+u*x+perp(u)*z;};
        // Two levels of planted beds on the masonry courts. These are
        // deliberately rooted at the built surface, not the buried DEM.
        place(Camphor,at(-3.665f,-1.223f),231.339f,.953f,1.471f,.681f);
        place(Yellow,at(-2.461f,13.24f),231.339f,.718f,.121f,.393f);
        place(Camphor,at(18.97f,9.42f),231.339f,.836f,2.51f,.564f);
        place(LowMaple,at(18.68f,.051f),231.339f,.971f,.827f,.848f);
        place(Camphor,at(-21.64f,11.217f),230.42f,.827f,6.027f,.26f);
        place(Elder,at(20.346f,-12.166f),231.339f,.917f,1.418f,.251f);
        for(vec2 uv : {vec2(-37.5f,-21),vec2(-36.84f,-12),vec2(-37.2f,-3),vec2(-35.67f,4),
                       vec2(-28,-29.65f),vec2(-18,-30.11f),vec2(-11,-31.83f),vec2(-3,-30.08f),
                       vec2(3,-32.611f),vec2(6,-39.333f),vec2(11,-44.2f),vec2(-1,-44.2f),
                       vec2(-4,-51.336f),vec2(5,-53.736f),vec2(12,-60),vec2(14,-30.82f),vec2(23,-31.9f),vec2(28,-29.85f),vec2(38,-12),
                       vec2(39,2),vec2(37.54f,16.3f),vec2(-24,34.71f),vec2(-17,34.34f),
                       vec2(-4,35.25f),vec2(14,36.16f),vec2(27,35.69f)}) {
            vec2 p=at(uv.x,uv.y);
            Seed patch(salt(p,92732451));
            float hue=patch(),scale=patch(.755f,1.14f),angle=patch(0,tau);
            tree(hue<.253f?Yellow:Camphor,p,scale,angle,hue,0,2.566f);
            under(BankShrub,p+spin(angle)*1.248f,1.165f,angle);
        }
    }
