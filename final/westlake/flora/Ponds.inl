    // Elliptical management plots in the shallower inlets. The masks only
    // clip individual plants against the actual shore; their centres, edge
    // lines, density and species mixes are art-directed estimates.
    struct Pool {
        vec2 p,radius;
        float turn,pitch,height;
        bool rails;
        vec2 at(float x,float y)const {
            vec2 u=spin(turn);
            return p+x*u+y*perp(u);
        }
    };
    void fence(const Pool& bed,bool rail=false) {
        Pen post,net;
        vec3 wood(.381f,.334f,.23f),fiber(.204f,.239f,.212f);
        int n=std::max(12,int(std::round(tau*length(bed.radius)*.7071f/2.9f)));
        if(rail)n=34;
        auto point=[&](int i) {
            if(rail) {
                float t=float(i)/n;
                return vec2(110.63f,-1862.51f)+vec2(71.37f,67.91f)*t+vec2(6,-5)*(4*t*(1-t));
            }
            float a=tau*(i%n)/n;
            return bed.at(bed.radius.x*std::cos(a),bed.radius.y*std::sin(a));
        };
        auto height=[rail](int i){return (rail?.573f:.437f)+.047f*std::sin(i*41.174f);};
        for(int i=0;i<n;++i) {
            auto p=point(i),q=point(i+1);
            if(bankDistance(p)>-.27f||occupied(p,.83f))continue;
            vec3 a=lift(p,height(i)),b=lift(q,height((i+1)%n));
            vec3 foot=lift(p,-.31f)+.063f*direction(13.3f*i);
            post.branch(std::array<vec3,2>{foot,a},.052f,.041f,6,wood,Timber,-1);
            if(bankDistance(q)>-.27f||occupied(q,.83f))continue;
            a-=.061f*Y;b-=.061f*Y;
            auto wire=[&](float u) {
                return mix(a,b,u)-.047f*std::sin(pi*u)*Y;
            };
            for(int k=0;k<4;++k) {
                vec3 x=wire(k*.25f),y=wire((k+1)*.25f);
                float width=rail?.035f:.008f;
                post.stem(x,y,width,width,fiber,Timber,-1);
                if(rail)post.stem(x-Y*.351f,y-Y*.351f,.014f,.014f,fiber,Timber,-1);
                for(int j=1;j<4;++j) {
                    vec3 offset=.106f*j*Y;
                    net.stem(x-offset,y-offset,.0022f,.0022f,fiber,Timber,-1,1);
                }
                for(int j=0;j<6;++j) {
                    vec3 z=mix(x,y,j/6.f);
                    net.stem(z,z-.413f*Y,.0017f,.0017f,fiber,Timber,-1,1);
                }
            }
        }
        world.add(std::move(post.mesh),0,250.f,false);
        world.add(std::move(net.mesh),0,42.f,false);
    }
    void lotus(const Pool& bed) {
        if(bed.rails)fence(bed);
        float pr=bed.pitch;
        // Patchy emergence, with floating leaves in the less dense gaps.
        for(float y=-bed.radius.y;y<bed.radius.y;y+=pr)
        for(float x=-bed.radius.x;x<bed.radius.x;x+=pr) {
            dice=Seed(salt(bed.at(x,y),7844693u));
            float dx=x+dice(-.361f,.361f)*pr,dy=y+dice(-.363f,.363f)*pr;
            vec2 rel=vec2(dx,dy)/bed.radius;
            if(dot(rel,rel)>.985f)continue;
            vec2 p=bed.at(dx,dy);
            float d=distance(p,vec2(-1698.8f,-867.4f));
            if(d<.94f)continue;
            float wave=.511f+.241f*std::sin(.887f*dx+.311f*dy)
                           +.244f*std::sin(.672f*dy-.194f*dx);
            if(dice()>.592f+.51f*wave||bankDistance(p)>-.393f||occupied(p,.533f))continue;
            float scale=bed.height*dice(.681f,1.183f)*(.835f+.346f*wave);
            float a=dice(0,tau);
            float t=dice();
            Form leaf=t<.261f?Pads:t<.329f?Folded:PadRise;
            place(leaf,p,0,leaf==Pads?dice(.786f,1.377f):scale*(d<2.48f?.774f:1.f),a);
            float chance=dice();
            if(chance<.145f&&d>3.23f) {
                Form f=chance<.045f?Blossom:chance<.081f?Bud:Pod;
                float h=scale*dice(.99f,1.263f);
                place(f,p+spin(a+.73f)*.18f,0,h,a+1.176f);
            }
            if(dice()<.608f) {
                float r=dice();
                Form f=r<.337f?Shredded:r<.755f?ReedStem:Dry;
                place(f,p,0,dice(.439f,1.211f)*bed.height,a-.51f);
            }
        }
    }
    void ponds() {
        // The plot near Yingxun reflects _K1A1566/1575. Open water lies
        // mainly south of the plot and along the gallery side.
        vec2 near(-1698.8f,-867.4f),u=unit(vec2(8.8f,-28.6f)),v=perp(u);
        place(Blossom,near+u*2.25f-v*.68f-vec2(.18f,.048f),0,1.012f,0.f);
        place(Bud,near+u*2.85f+v*1.03f,0,1.118f,1.2f);
        lotus({{-1701.3f,-861.11f},{24.8f,25.1f},-.252f,.468f,1.061f,true});
        lotus({{-1735,-840},{11.4f,27.6f},.235f,.679f,1.08f,false});
        lotus({{-1674.1f,-821.3f},{15.8f,11.4f},-.272f,.614f,.928f,false});
        lotus({{-1544,-780},{29,15.3f},.348f,.963f,1.07f,false});
        lotus({{-1467,-853},{31.2f,13.9f},1.13f,.795f,1.127f,true});
        lotus({{-1388,-591},{27.6f,9.47f},-.41f,.733f,1.137f,true});
        // Broken Bridge and the Inner Lake, _K1A1526 Xiling foreground.
        fence({{},{1,1},0,1,1,false},true);
        lotus({{145,-1736},{47.2f,13.6f},-.921f,.661f,1.143f,true});
        lotus({{194,-1812},{21.4f,9.7f},-.851f,.825f,.997f,true});
        lotus({{171,-1851},{24.1f,9.6f},-.16f,.981f,.819f,false});
        lotus({{-80,-1444},{44,13.6f},-.921f,.824f,1.221f,false});
        lotus({{-1061.3f,-955},{39,9.4f},1.351f,.745f,1.14f,true});
        lotus({{-401,-1112},{26,16},-.476f,.808f,1.02f,false});
        // Smaller interior pools on Xiaoying.
        lotus({{-396,399},{19,6.3f},-.252f,.686f,.871f,false});
        lotus({{-421,485},{22.3f,8.8f},.357f,.698f,.913f,false});
    }
