    // Populate the canopy on the far faces above the water. Existing
    // trees, walks and masonry always win. The grid is only for deciding
    // density. Each trunk is rooted on its own exact terrain triangle.
    void ridgeGrove(){
        constexpr int side=191;
        constexpr vec2 start(-6864.f,-4416.f);
        constexpr float spacing=48.f;
        std::vector<float> dem(side*side);
        auto index=[](int x,int y){return x+side*y;};
        auto sample=[&](float x,float y){
            int i=int(x),j=int(y);
            float a=x-i,b=y-j;
            return mix(mix(dem[index(i,j)],dem[index(i+1,j)],a),
                       mix(dem[index(i,j+1)],dem[index(i+1,j+1)],a),b);
        };
        for(int j=0;j<side;j++)for(int i=0;i<side;i++)
            dem[index(i,j)]=ground(start+spacing*vec2(i,j));

        // Estimate terrain occlusion from across the basin, not from the
        // current eye or a bookmark. Adjacent samples have different
        // horizons. Keep sub-ridges visible through the nearer saddles.
        constexpr vec2 across[]={{-440,-30},{40,-1075},{616,93},{-522,856},
            {-1240,-713},{-1187,813},{-1818,-309},{-559,-1543},{-199,1313}};
        auto exposure=[&](vec2 end,float y){
            float best=-1.e5f;
            for(auto eye:across){
                vec2 from=(eye-start)/spacing,delta=end-from;
                float range=length(delta),slope=-1.e5f;
                int steps=int(range+.85f);
                if(steps<2)continue;
                for(int k=2;k<steps-1;k++){
                    float t=float(k)/steps;
                    vec2 p=from+delta*t;
                    float foot=sample(p.x,p.y);
                    slope=std::max(slope,(foot-4)/t);
                    if(slope>y+31.f)break;
                }
                best=std::max(best,y-4-slope);
                if(best>14.f)break;
            }
            return smoothstep(-22.f,12.f,best);
        };
        for(int j=1;j<side-1;j++)for(int i=1;i<side-1;i++){
            float y=dem[index(i,j)];
            if(y<29.f)continue;
            float crest=exposure(vec2(i,j),y);
            if(crest<=.001f)continue;
            vec2 pivot=start+spacing*vec2(i,j);
            float high=smoothstep(29.f,83.f,y);
            float grade=variation(pivot);
            float amount=crest*high*(.59f+.48f*grade);
            int count=int(28.7f*amount+.79f);
            for(int k=0;k<count;k++){
                Seed rng(salt(pivot,18534591u+unsigned(k)*227u));
                vec2 p=pivot+spacing*vec2(rng(-.5f,.5f),rng(-.5f,.5f));
                float bed=ground(p);
                if(bed<32.f)continue;
                float age=variation(p);
                float s=rng(.512f,.978f);
                float dye=rng();
                Form f=dye<.601f?Camphor:dye<.776f?Elder:dye<.87f?LowMaple:
                       dye<.964f?Yellow:Cypress;
                float scale=f==Cypress?s*.609f:f==Elder?s*.764f:f==LowMaple?s*1.199f:s;
                float hue=.273f*age+rng(.04f,.33f);
                float angle=rng(0,tau);
                tree(f,p,scale,angle,hue,0,4.871f);
            }
        }
    }
