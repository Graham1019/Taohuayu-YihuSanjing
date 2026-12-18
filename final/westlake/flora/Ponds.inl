    // Elliptical management plots in the shallower inlets. The masks only
    // clip individual plants against the actual shore; their centres, edge
    // lines, density and species mixes are art-directed estimates.
    struct Pool {
        vec2 p,radius;
        float turn,pitch,height;
        bool rails;
        bool yingxun=false;
        vec2 at(float x,float y)const {
            vec2 u=spin(turn);
            return p+x*u+y*perp(u);
        }
        // Leave a narrow channel along the tip of the islet. The same
        // taper is inverted when planting, to keep stems inside the mesh.
        float channel(float z)const {
            return .938f-.029f*std::sin(.177f*z+.63f);
        }
        vec2 boundary(float a)const {
            vec2 q=at(radius.x*std::cos(a),radius.y*std::sin(a));
            if(yingxun&&q.x<p.x)q.x=p.x+(q.x-p.x)*channel(q.y-p.y);
            return q;
        }
        float extent(float dx,float dy)const {
            vec2 q=at(dx,dy)-p;
            if(yingxun&&q.x<0) {
                q.x/=channel(q.y);
                vec2 axis=spin(turn);
                dx=dot(q,axis);
                dy=dot(q,perp(axis));
            }
            vec2 r=vec2(dx,dy)/radius;
            return dot(r,r);
        }
    };
    void containment(Pen& post,Pen& net,const Pool& bed,bool rail) {
        vec3 wood(.381f,.334f,.23f),fiber(.204f,.239f,.212f);
        if(bed.yingxun) {
            wood=vec3(.468f,.476f,.411f);
            fiber=vec3(.211f,.362f,.316f);
        }
        int n=std::max(12,int(std::round(tau*length(bed.radius)*.7071f/2.9f)));
        if(rail)n=34;
        if(bed.yingxun)n=39;
        auto point=[&](int i) {
            if(rail) {
                float t=float(i)/n;
                return vec2(110.63f,-1862.51f)+vec2(71.37f,67.91f)*t+vec2(6,-5)*(4*t*(1-t));
            }
            float a=tau*((i%n)+(bed.yingxun?.207f:0.f))/n;
            return bed.boundary(a);
        };
        auto height=[&](int i){
            return (rail?.573f:bed.yingxun?.497f:.437f)+.047f*std::sin(i*41.174f);
        };
        for(int i=0;i<n;++i) {
            auto p=point(i),q=point(i+1);
            if(bankDistance(p)>-.27f||occupied(p,.83f))continue;
            vec3 a=lift(p,height(i)),b=lift(q,height((i+1)%n));
            vec3 foot=lift(p,bed.yingxun?ground(p)-.22f:-.31f)+.063f*direction(13.3f*i);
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
                    float end=bed.yingxun?z.y+.083f:.413f;
                    float radius=bed.yingxun?.00206f:.0017f;
                    net.stem(z,z-end*Y,radius,radius,fiber,Timber,-1,1);
                }
            }
        }
    }
    void fence(const Pool& bed,bool rail=false) {
        Pen post,net;
        containment(post,net,bed,rail);
        if(bed.yingxun)containment(post,net,nearReeds(),false);
        world.add(std::move(post.mesh),0,250.f,false);
        world.add(std::move(net.mesh),0,bed.yingxun?156.f:42.f,false);
    }
    // Two cultivated beds east of the arched crossings. Their banks and
    // stake runs are in metres. The curved foreground of 1566 and 1575
    // belongs to the same bed seen at the far left of 1558.
    static Pool nearReeds() {
        return {{-1545.1f,-874.02f},{19.96f,12.94f},.196f,.569f,1.128f,false,true};
    }
#include "Marsh.inl"
    void inlet(const Pool& bed,vec2 p,float edge,float wave) {
        vec2 a=spin(bed.turn),delta=p-bed.p;
        float x=dot(delta,a),y=dot(delta,perp(a));
        float patch=.493f+.226f*std::sin(.463f*x+.841f*std::sin(.813f*y))
                   +.199f*std::sin(.661f*y+.284f*x)+.178f*std::cos(.577f*(x+y))
                   +.082f*std::sin(1.392f*x-.626f*y);
        float cover=smoothstep(.047f,.539f,patch);
        float growth=smoothstep(.0f,.381f,1.f-edge);
        float density=(.769f+.231f*growth)*(.337f+.663f*cover);
        if(dice()>density)return;
        float angle=dice(0,tau);
        float height=bed.height*(.833f+.167f*wave)*(.779f+.221f*cover);
        float scale=height*dice(.814f,1.311f)*(.926f+.198f*growth);
        float kind=dice();
        if(kind<.163f)shootMarsh(Coin,Pads,p,dice(.738f,1.322f),angle);
        else if(kind<.246f)shootMarsh(Roll,Folded,p,scale,angle);
        else youngLeaf(p,scale,angle);
        float bloom=dice();
        if(bloom<.151f) {
            Form flower=bloom<.046f?Blossom:bloom<.073f?Bud:Pod;
            float h=height*dice(.79f,1.127f);
            place(flower,p+spin(angle+.73f)*.18f,0,h,angle+1.176f);
        }
        // In December a few pale green blades remain among dried ochre
        // folds. The stems are lower and more wind-broken on the rim.
        float fall=clamp(.47f+.31f*std::sin(.533f*y+.778f*std::sin(.246f*x))
                            +.27f*std::cos(.659f*x+.327f*y),0.f,1.f);
        float r=dice();
        float keep=.251f+.188f*fall-.128f*(1.f-growth);
        Form spent=r<keep*.69f?Shredded:r<1.f-.31f*keep?ReedStem:Dry;
        float age=clamp(dice(.027f,.917f)+.11f*fall,.0f,1.f);
        float h=height*dice(.761f,1.492f)*(.679f+.385f*growth)*(1.128f-.211f*fall);
        // Wind breaks a narrow run of the older stalks that lie
        // along the western edge of the opening between both beds.
        float swale=dot(p-vec2(-1612.23f,-849.634f),vec2(-.486f,.874f));
        float lee=1.f-smoothstep(.382f,2.17f,std::abs(swale+.237f*std::sin(y)));
        h*=1.f-.247f*lee;
        // Storm-broken blades have shorter stalks towards the curved mesh.
        // Vary groups of adjacent stalks as well as individual tip heights.
        h*=.917f+.114f*std::sin(.723f*x+.551f*y)+.044f*wave;
        if(dice()<.216f*lee+.118f*(1.f-growth))return;
        spentLeaf(spent,p,std::min(1.959f,h),angle-.51f,age);
        if(spent!=ReedStem&&dice()<.774f) {
            auto q=p+spin(angle)*.167f;
            spentLeaf(ReedStem,q,h*dice(.491f,.953f),angle+1.67f,age);
        }
    }
    void teaLotus() {
        // Floating leaves at the outer tip of the sheltered west inlet.
        Seed buds(49176);
        for(int i=0;i<39;++i) {
            float a=i*phyllo,r=1.13f*std::sqrt(buds());
            vec2 p=vec2(-1713.527f,-840.146f)+r*spin(a)*vec2(1.48f,.967f);
            if(bankDistance(p)<-.337f&&!occupied(p,.68f))shootMarsh(Coin,Pads,p,buds(.683f,1.072f),a);
        }
        // A submerged rhizome bed runs on the south side of the island.
        // The thickest part faces the water. A lower gap in the new leaves
        // surrounds the one fully open flower.
        constexpr vec2 patch{-1661.06f,-876.017f};
        auto u=unit(vec2(.847f,.531f)),v=perp(u);
        shootMarsh(Pink,Blossom,{-1660.806f,-876.2f},1.692f,2.297f,.072f);
        for(float along=-9.f;along<3.99f;along+=.618f)
        for(float across=-6.6f;across<4.31f;across+=.638f) {
            Seed shoot(salt(patch+u*along+v*across,83512));
            float a=along+shoot(-.206f,.211f),b=across+shoot(-.23f,.216f);
            vec2 p=patch+u*a+v*b;
            float east=b+.43f*std::sin(a*.53f);
            float r=length(vec2((a+2.53f)/6.42f,(east+1.3f)/5.174f));
            if(r>.992f||length(p-patch)<.429f||bankDistance(p)>-.69f||occupied(p,.91f))continue;
            float angle=shoot(0,tau);
            if(shoot()<.555f)shootMarsh(Coin,Pads,p,shoot(.738f,1.311f),angle);
            if(shoot()<.53f) {
                Form spent=shoot.index(2)?Dry:Shredded;
                spentLeaf(spent,p,shoot(.58f,1.271f),angle+.811f,shoot(.107f,.93f));
            }
            // Shorter leaves from an earlier shoot overlap below the
            // upper rim. Their paired node follows the same rhizome.
            Seed low(salt(p,5910));
            vec2 q=p+.264f*spin(angle+1.114f);
            if(low()<.872f&&length(q-patch)>.348f&&bankDistance(q)<-.461f&&!occupied(q,.63f)) {
                float rise=low(.936f,1.371f)-.267f*smoothstep(1.217f,2.861f,east);
                rise*=.834f+.166f*smoothstep(.54f,.914f,length(q-patch));
                tallLeaf(q,rise,angle+2.722f,low(.251f,.999f));
            }
            float mantle=smoothstep(-.42f,.81f,a+.616f)+.12f*std::cos(b*1.43f)-.214f*r;
            float crest=1.402f+.319f*mantle-.649f*smoothstep(.837f,2.433f,east);
            float trough=(1.f-smoothstep(.281f,.783f,std::abs(b-.031f*a)))*(1.f-smoothstep(-.17f,.478f,a));
            float h=crest-.381f*trough+shoot(-.185f,.161f);
            // Petioles lean .17 m from the vertical before their own yaw.
            // Give the blossom a gap wide enough for the full wind cycle.
            h*=.626f+.374f*smoothstep(.61f,1.017f,length(p-patch));
            if(shoot()>.932f-.191f*r)continue;
            if(shoot()<.054f&&std::abs(b)>2.84f)place(Bud,p,0,h,angle);
            else tallLeaf(p,h,angle,shoot(.486f,.949f));
        }
    }
    void lotus(const Pool& bed) {
        if(bed.rails)fence(bed);
        float pr=bed.pitch;
        // Patchy emergence, with floating leaves in the less dense gaps.
        float edgeY=bed.radius.y;
        for(float y=-bed.radius.y;y<edgeY;y+=pr)
        for(float x=-bed.radius.x;x<bed.radius.x;x+=pr) {
            dice=Seed(salt(bed.at(x,y),7844693u));
            float dx=x+dice(-.361f,.361f)*pr,dy=y+dice(-.363f,.363f)*pr;
            float edge=bed.extent(dx,dy);
            if(edge>.985f)continue;
            vec2 p=bed.at(dx,dy);
            float wave=.511f+.241f*std::sin(.887f*dx+.311f*dy)
                           +.244f*std::sin(.672f*dy-.194f*dx);
            if(dice()>.592f+.51f*wave||bankDistance(p)>-.393f||occupied(p,.533f))continue;
            if(bed.yingxun) {
                inlet(bed,p,edge,wave);
                continue;
            }
            float scale=bed.height*dice(.681f,1.183f)*(.835f+.346f*wave);
            float a=dice(0,tau);
            float t=dice();
            Form leaf=t<.261f?Pads:t<.329f?Folded:PadRise;
            place(leaf,p,0,leaf==Pads?dice(.786f,1.377f):scale,a);
            float chance=dice();
            if(chance<.145f) {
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
#include "YudaiBed.inl"
    void ponds() {
        teaLotus();
        bridgePads();
        lotus({{-1616.39f,-846.36f},{21.91f,12.11f},.85f,.446f,1.315f,true,true});
        lotus(nearReeds());
        lotus({{-1735,-840},{11.4f,27.6f},.235f,.679f,1.08f,false});
        lotus({{-1674.1f,-821.3f},{15.8f,11.4f},-.272f,.614f,.928f,false});
        lotus({{-1544,-780},{29,15.3f},.348f,.963f,1.07f,false});
        lotus({{-1467,-853},{31.2f,13.9f},1.13f,.795f,1.127f,true});
        lotus({{-1388,-591},{27.6f,9.47f},-.41f,.733f,1.137f,true});
        // Inside the bend of the east-pond walk, off the three lintel
        // openings. The stems and containment posts are fixed in the pond.
        yudaiBed();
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
        quayLotus();
    }
