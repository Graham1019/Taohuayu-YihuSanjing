    // Elliptical management plots in the shallower inlets. The masks only
    // clip individual plants against the actual shore; their centres, edge
    // lines, density and species mixes are art-directed estimates.
    struct Pool {
        vec2 p,radius;
        float turn,pitch,height;
        bool rails;
        bool yingxun=false;
        float southScale()const {return yingxun?1.112f:1.f;}
        vec2 at(float x,float y)const {
            vec2 u=spin(turn);
            return p+x*u+y*perp(u);
        }
        // The fence in 1566 curves in front of the bridge and gives way
        // to a broad reflection on the east. Invert the same deformation
        // for the root test instead of compressing the roots against it.
        float bankFactor(float z)const {
            return .541f+.024f*std::sin(.216f*z+.41f)-.0058f*z;
        }
        vec2 boundary(float a)const {
            float dy=radius.y*std::sin(a);
            vec2 q=at(radius.x*std::cos(a),dy>0?dy*southScale():dy);
            if(yingxun&&q.x>p.x)q.x=p.x+(q.x-p.x)*bankFactor(q.y-p.y);
            return q;
        }
        float extent(float dx,float dy)const {
            vec2 q=at(dx,dy)-p;
            if(yingxun&&q.x>0) {
                q.x/=bankFactor(q.y);
                vec2 axis=spin(turn);
                dx=dot(q,axis);
                dy=dot(q,perp(axis));
            }
            if(dy>0)dy/=southScale();
            vec2 r=vec2(dx,dy)/radius;
            return dot(r,r);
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
            return bed.boundary(a);
        };
        auto height=[&](int i){
            return (rail?.573f:bed.yingxun?.497f:.437f)+.047f*std::sin(i*41.174f);
        };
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
                float width=rail?.035f:bed.yingxun?.013f:.008f;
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
        world.add(std::move(net.mesh),0,bed.yingxun?156.f:42.f,false);
    }
    void inlet(vec2 p,float edge,float wave,float height) {
        vec2 delta=p-vec2(-1698.8f,-867.4f);
        float d=length(delta);
        vec2 deep=unit(vec2(8.8f,-28.6f));
        float x=dot(delta,perp(deep)),y=dot(delta,deep);
        // A shallow, meandering gap between two clumps, stretching out
        // past the blossom and opening into the reflection by the arch.
        float reach=.41f+.51f*std::sin(.813f*y-.36f)+.924f*std::sin(.318f*y);
        float width=.48f+.29f*std::sin(.296f*y+.371f)+.031f*std::max(0.f,y);
        float run=smoothstep(width*.36f,width+.62f,std::abs(x-reach));
        run=mix(1.f,run,smoothstep(-3.f,1.6f,y));
        float patch=.487f+.207f*std::sin(.476f*x+.923f*std::sin(.772f*y))
                   +.194f*std::sin(.672f*y+.233f*x)+.156f*std::cos(.52f*(x+y))
                   +.084f*std::sin(1.391f*x-.632f*y);
        float cover=smoothstep(.082f,.539f,patch);
        float shore=smoothstep(.0f,.328f,1.f-edge);
        float density=(.28f+.72f*shore)*(.101f+.899f*cover);
        if(dice()>density*(.045f+.955f*run))return;
        float a=dice(0,tau);
        float ground=.59f+.22f*cover+.19f*shore;
        float scale=height*dice(.685f,1.19f)*(.839f+.347f*wave)*ground;
        float t=dice()-.17f*(1-run);
        Form f=t<.249f?Pads:t<.293f?Folded:PadRise;
        if(d<2.68f)scale*=.822f;
        if(f==Pads)scale=dice(.738f,1.322f);
        place(f,p,0,scale,a);
        float bloom=dice();
        if(bloom<.147f&&d>3.26f) {
            Form flower=bloom<.057f?Blossom:bloom<.087f?Bud:Pod;
            float h=height*dice(.787f,1.263f)*(.847f+.263f*wave)*ground;
            place(flower,p+spin(a+.73f)*.18f,0,h,a+1.176f);
        }
        // The western bed keeps a few late green leaves. The dry blades
        // are concentrated in islands with low stems at the edges.
        float fall=clamp(.47f+.31f*std::sin(.533f*y+.778f*std::sin(.246f*x))
                            +.27f*std::cos(.659f*x+.327f*y),0.f,1.f);
        if(dice()>.493f+.471f*cover-.22f*fall)return;
        float r=dice();
        Form spent=r<.336f?Shredded:r<.817f?ReedStem:Dry;
        float rise=height*dice(.486f,1.356f)*ground*(1.232f-.568f*fall);
        float age=clamp(dice(.0f,.834f)+.354f*fall,.0f,1.f);
        place(spent,p,0,std::min(1.739f,rise),a-.51f,age);
    }
    void lotus(const Pool& bed) {
        if(bed.rails)fence(bed);
        float pr=bed.pitch;
        // Patchy emergence, with floating leaves in the less dense gaps.
        float edgeY=bed.radius.y*bed.southScale();
        for(float y=-bed.radius.y;y<edgeY;y+=pr)
        for(float x=-bed.radius.x;x<bed.radius.x;x+=pr) {
            dice=Seed(salt(bed.at(x,y),7844693u));
            float dx=x+dice(-.361f,.361f)*pr,dy=y+dice(-.363f,.363f)*pr;
            float edge=bed.extent(dx,dy);
            if(edge>.985f)continue;
            vec2 p=bed.at(dx,dy);
            float d=distance(p,vec2(-1698.8f,-867.4f));
            if(d<.94f)continue;
            float wave=.511f+.241f*std::sin(.887f*dx+.311f*dy)
                           +.244f*std::sin(.672f*dy-.194f*dx);
            if(dice()>.592f+.51f*wave||bankDistance(p)>-.393f||occupied(p,.533f))continue;
            if(bed.yingxun) {
                inlet(p,edge,wave,bed.height);
                continue;
            }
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
        lotus({{-1701.3f,-861.11f},{24.8f,25.1f},-.252f,.468f,1.061f,true,true});
        lotus({{-1735,-840},{11.4f,27.6f},.235f,.679f,1.08f,false});
        lotus({{-1674.1f,-821.3f},{15.8f,11.4f},-.272f,.614f,.928f,false});
        lotus({{-1544,-780},{29,15.3f},.348f,.963f,1.07f,false});
        lotus({{-1467,-853},{31.2f,13.9f},1.13f,.795f,1.127f,true});
        lotus({{-1388,-591},{27.6f,9.47f},-.41f,.733f,1.137f,true});
        // Inside the bend of the east-pond walk, off the three lintel
        // openings. The stems and containment posts are fixed in the pond.
        lotus({{-1392.86f,-702.9f},{6.39f,13.9f},-.289f,.491f,1.391f,true});
        // Broken Bridge and the Inner Lake, _K1A1526 Xiling foreground.
        fence({{},{1,1},0,1,1,false},true);
        lotus({{145,-1736},{47.2f,13.6f},-.921f,.661f,1.143f,true});
        lotus({{194,-1812},{21.4f,9.7f},-.851f,.825f,.997f,true});
        lotus({{171,-1851},{24.1f,9.6f},-.16f,.981f,.819f,false});
        lotus({{-80,-1444},{44,13.6f},-.921f,.824f,1.221f,false});
        // Keep the southern end and pull back from the Xiling arch.
        lotus({{-1060.17f,-949.93f},{33.8f,9.4f},1.351f,.612f,1.431f,true});
        lotus({{-401,-1112},{26,16},-.476f,.808f,1.02f,false});
        // Smaller interior pools on Xiaoying.
        lotus({{-396,399},{19,6.3f},-.252f,.686f,.871f,false});
        lotus({{-421,485},{22.3f,8.8f},.357f,.698f,.913f,false});
    }
