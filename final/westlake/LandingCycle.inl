// A step-through town bicycle, drawn in millimetres. The returned mesh is in
// metres, centred between the tyre contacts. +X is forward, +Z the chain side.
// Allow X +/-0.92, Y 0..1.14, Z +/-0.31. A sphere at (0,.565,0), R=1.10,
// covers either wheel, the bars and the optional basket at both distances.
struct LandingCycle : SkiffTool {
    const bool fine;
    const vec3 paint;
    const vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
    const vec3 rubber{.108f,.114f,.118f},iron{.184f,.207f,.215f},steel{.637f,.675f,.68f},
        chrome{.817f,.839f,.831f},brass{.879f,.637f,.347f},cream{.918f,.871f,.751f},
        leather{.448f,.24f,.131f},lining{.278f,.149f,.105f},red{.819f,.192f,.113f};
    const vec3 rear{-548,335,0},front{548,335,0},crank{-116.15f,279,0};
    const vec3 seat{-254,759,0},crown{390,698,0},head{338,861,0};
    LandingCycle(bool detail,vec3 enamel):fine(detail),paint(enamel){
        m.vertices.reserve(fine?31000:3500);
        m.indices.reserve(fine?114000:11400);
    }
    int count(int nearN,int farN)const{return fine?nearN:farN;}
    static vec3 bend(vec3 a,vec3 b,vec3 c,vec3 d,float t){
        return mix(mix(mix(a,b,t),mix(b,c,t),t),mix(mix(b,c,t),mix(c,d,t),t),t);
    }
    static vec3 ray(float angle){return vec3(radial(angle),0);}
    void tube(vec3 a,vec3 b,float r,vec3 color,int sides=7){
        if(fine)rod(a,b,r,r,color,sides);
        else cord(1,r,color,[=](float t){return mix(a,b,t);},4);
    }
    void collar(vec3 p,vec3 axis,float halfLength,float radius,vec3 dye,int sides=10){
        rod(p-axis*halfLength,p+axis*halfLength,radius,radius,dye,sides);
    }

    // A rolled section revolved about the hub. Profile points are radius,
    // lateral offset and a small baked darkening at the bead and rim well.
    void turn(vec3 hub,int n,vec3 c,std::initializer_list<vec3> section){
        const auto* row=section.begin();
        int size=int(section.size());
        for(int j=0;j<size;j++){
            auto d=row[std::min(j+1,size-1)]-row[std::max(j-1,0)];
            for(int i=0;i<n;i++){
                auto r=ray(tau*i/n);
                auto k=vertex(hub+r*row[j].x+Z*row[j].y,normalize(r*d.y-Z*d.x),c*row[j].z);
                if(j){
                    auto next=i+1==n?k+1-n:k+1;
                    quad(k-n,next-n,next,k);
                }
            }
        }
    }
    void wheel(vec3 p,bool driven){
        int n=count(80,28);
        kind=Wall;
        if(fine){
            turn(p,n,rubber,{{297,-11,.72f},{302,-16,.96f},{309,-19,1.28f},{316,-19.5f,1.19f},
                {322,-18,.95f},{329,-13,.71f},{334,-7,.76f},{335,0,.82f},{334,7,.76f},
                {329,13,.71f},{322,18,.95f},{316,19.5f,1.19f},{309,19,1.28f},
                {302,16,.96f},{297,11,.72f}});
            turn(p,n,cream*.795f,{{307,-18.98f,1},{311,-19.59f,.955f}});
            turn(p,n,cream*.795f,{{311,19.59f,.955f},{307,18.98f,1}});
        }else turn(p,n,rubber,{{293,-9,1},{311,-20,1.31f},{330,-13,.86f},{335,0,.86f},
                                  {330,13,.86f},{311,20,1.31f},{293,9,1}});
        kind=Bronze;
        if(fine)turn(p,n,chrome,{{300,12,1},{289,12,.897f},{282,5,.726f},{282,-5,.726f},
                                {289,-12,.897f},{300,-12,1}});
        else turn(p,n,steel,{{297,12,1},{282,0,.887f},{297,-12,1}});
        float radius=driven?21.f:15.f;
        collar(p,Z,driven?66.f:52.f,7,iron,count(8,4));
        collar(p,Z,30,radius,steel,count(16,6));
        if(fine)for(float s:{-1.f,1.f}){
            vec3 z=s*Z;
            collar(p+z*27.f,Z,2.1f,30,chrome,20);
            collar(p+z*33.f,Z,5.5f,radius*.71f,iron,12);
            collar(p+z*(driven?73.f:58.f),Z,5.6f,10.7f,steel,6);
            collar(p+z*(driven?79.f:64.f),Z,1.75f,5.6f,iron,9);
        }
        // Eighteen holes per flange. Alternate leading and trailing spokes
        // on each side, with the valve in the gap between parallel pairs.
        int spokes=count(36,18);
        float phase=driven?.357f:-.483f;
        for(int i=0;i<spokes;i++){
            float s=i%2?1.f:-1.f,lead=i%4<2?1.f:-1.f;
            float a=phase+tau*i/spokes;
            vec3 foot=p+ray(a+lead*(fine?tau/6.f:.73f))*(fine?24.f:radius*.78f)+Z*(s*(fine?27.f:23.f));
            vec3 nipple=p+ray(a)*283.f+Z*(2.6f*s);
            if(fine){
                rod(foot,nipple,1.21f,1.11f,steel*.879f,4);
                rod(mix(foot,nipple,.955f),nipple,1.81f,2.3f,chrome,4);
            }else{
                auto offset=normalize(cross(nipple-foot,Z))*1.62f;
                face(foot-offset,nipple-offset,nipple+offset,foot+offset,steel*.771f);
            }
        }
        if(fine){
            auto v=ray(phase+tau*1.5f/36);
            rod(p+v*256.f,p+v*284.f,2.65f,3.1f,brass,7);
            rod(p+v*249.f,p+v*257.f,3.32f,3.32f,rubber,7);
        }
    }

    // Enamelled mudguards have a rolled edge above each sidewall and a
    // small air gap over the tread. Two stays return to the axle nuts.
    void guard(vec3 p,bool back){
        kind=Ceramic;
        float begin=back?.589f:.647f,end=back?3.147f:3.454f;
        int n=count(34,12);
        auto curve=[&](float t){return ray(mix(begin,end,t));};
        int strips=count(8,2);
        for(int i=0;i<=n;i++){
            vec3 v=curve(float(i)/n);
            for(int j=0;j<=strips;j++){
                float a=(float(j)/strips-.5f)*2.42f;
                vec3 r=std::cos(a)*v+std::sin(a)*Z;
                vec3 c=fine&&(j==0||j==strips)?paint:cream*(.962f+.038f*r.y);
                auto k=vertex(p+v*328.f+26.f*r,r,c);
                if(i&&j)quad(k-2-strips,k-1,k,k-1-strips);
            }
        }
        kind=Bronze;
        for(float s:{-1.f,1.f}){
            vec3 axle=p+(back?67.f:51.f)*s*Z;
            for(float t:{back?.627f:.744f,.962f}){
                vec3 foot=p+curve(t)*340.f+s*Z*23.f;
                tube(axle,foot,count(3,4),steel,5);
                if(fine)collar(foot,s*Z,3,5.5f,iron,7);
            }
        }
        kind=Wall;
        vec3 lip=p+curve(1)*346.f;
        auto tail=lip-Y*(back?67.f:59.f)+X*(back?-7.f:11.f);
        for(int i=0;i<=strips;i++){
            float a=(float(i)/strips-.5f)*2.42f;
            auto r=std::cos(a)*curve(1)+std::sin(a)*Z;
            vertex(p+curve(1)*328.f+26.f*r,r,rubber);
            auto k=vertex(tail+Z*(33.f*std::sin(a)),curve(1),rubber*.791f);
            if(i)quad(k-3,k-2,k,k-1);
        }
        if(fine){
            kind=Bronze;
            for(float s:{-1.f,1.f})collar(lip-7.f*Y+s*17.f*Z,X,4,3.7f,steel,6);
        }
    }

    vec3 lower(float t)const{
        return bend(crank,{126,341,0},{112,555,0},crown+normalize(head-crown)*41.f,t);
    }
    vec3 upper(float t)const{
        return bend(crank+normalize(seat-crank)*119.f,{52,421,0},{72,646,0},
                    head-normalize(head-crown)*33.f,t);
    }
    void frame(){
        vec3 saddle=normalize(seat-crank),stem=normalize(head-crown);
        kind=Ceramic;
        tube(crank,seat,18,paint,12);
        tube(crown,head,22,paint,14);
        cord(count(19,6),23.4f,paint,[&](float t){return lower(t);},count(12,6));
        cord(count(18,6),13.7f,paint,[&](float t){return upper(t);},count(10,5));
        tube(lower(.705f),upper(.724f),7.2f,paint);
        collar(crank,Z,34,24,paint,count(14,5));
        for(float s:{-1.f,1.f}){
            vec3 z=s*Z;
            cord(count(8,3),8.7f,paint,[&](float t){
                return bend(crank+z*21.f,{-253,293,s*41.f},{-396,324,s*52.f},rear+z*65.f,t);
            },count(7,4));
            cord(count(8,3),8.3f,paint,[&](float t){
                return bend(seat+z*10.f,{-364,622,s*45.f},{-453,441,s*55.f},rear+z*65.f,t);
            },count(7,4));
            vec3 hub=front+z*48.f;
            cord(count(12,5),13.2f,paint,[&](float t){
                return bend(crown+z*33.f,{419,580,s*46.f},{445,412,s*50.f},hub,t);
            },count(9,5));
            if(fine){
                collar(rear+z*65.f,Z,3.8f,15,paint,10);
                collar(hub,Z,4,16,paint,10);
                // Cream and vermilion rectangles follow the curved tube.
                // No lettering or texture is required at grazing angles.
                auto stripe=[&](float a,float b,float width,vec3 color){
                    for(int i=0;i<=5;i++)for(int j=-2;j<=2;j++){
                        float t=mix(a,b,i*.2f),angle=j*width;
                        auto axis=normalize(lower(t+.001f)-lower(t-.001f));
                        auto r=std::cos(angle)*z+std::sin(angle)*cross(axis,z);
                        auto k=vertex(lower(t)+r*24.14f,r,color);
                        if(i&&j> -2)quad(k-6,k-1,k,k-5);
                    }
                };
                stripe(.322f,.516f,.299f,cream);
                stripe(.534f,.564f,.299f,red);
                stripe(.578f,.589f,.299f,brass);
            }
        }
        tube(crown-34.f*Z,crown+34.f*Z,17,paint,10);
        kind=Bronze;
        collar(head+stem*4.f,stem,8.1f,24.2f,steel,count(14,5));
        collar(seat,saddle,9.2f,21,iron,count(12,5));
        if(fine){
            collar(crown+stem*14.f,stem,6.5f,23.8f,steel);
            collar(head-stem*19.f,stem,2.8f,22.8f,brass);
            collar(seat-saddle*25.f,saddle,3.9f,18.7f,cream);
            collar(seat-saddle*36.f,saddle,2.6f,18.7f,red);
            collar(seat-X*21.f,Z,12,4.7f,chrome,8);
        }
    }

    // The 40 and 18 tooth wheels share a 12.7 mm pitch and one chainline.
    // Teeth lie halfway between the roller centres on each wrapped arc.
    void sprocket(vec3 p,float radius,int teeth,float start){
        kind=Bronze;
        int n=fine?4*teeth:16;
        for(int i=0;i<n;i++){
            auto point=[&](int j,float r,float depth){
                return p+Z*depth+ray(start+tau*j/n)*r;
            };
            auto profile=[&](int j){
                return fine?radius+((j+1)%4<2?-3.08f:2.48f):radius;
            };
            float r=profile(i),q=profile(i+1);
            float hole=radius-(fine?12.3f:14.f);
            for(float s:{-1.f,1.f}){
                if(!fine&&s<0)continue;
                float z=1.87f*s;
                face(point(i,hole,z),point(i,r,z),point(i+1,q,z),point(i+1,hole,z),steel*.88f);
            }
            if(fine){
                face(point(i,r,-1.87f),point(i+1,q,-1.87f),point(i+1,q,1.87f),point(i,r,1.87f),iron);
                face(point(i,hole,1.87f),point(i+1,hole,1.87f),point(i+1,hole,-1.87f),point(i,hole,-1.87f),iron);
            }
        }
        for(int i=0;i<5;i++){
            vec3 d=ray(i*tau/5-.738f),outer=p+d*(radius-10.f);
            box(mix(p,outer,.5f),.5f*(outer-p),cross(Z,d)*(teeth>30?6.45f:4.f),Z*2.63f,steel*.937f);
            if(fine&&teeth>30)collar(outer,Z,3.17f,3.74f,iron,6);
        }
    }
    void chain(){
        float R=6.35f/std::sin(tau/80),r=6.35f/std::sin(tau/36);
        vec3 a=rear+Z*54.f,b=crank+Z*54.f;
        float d=distance(a,b),offset=(R-r)/d;
        float angle=std::atan2(b.y-a.y,b.x-a.x),turn=std::acos(-offset);
        float span=std::sqrt(d*d-(R-r)*(R-r)),arc=2.f*turn*R;
        float path=2.f*span+arc+(tau-2.f*turn)*r;
        vec3 high=ray(angle+turn),low=ray(angle-turn);
        auto link=[&](float u){
            if(u<span)return mix(a+high*r,b+high*R,u/span);
            u-=span;
            if(u<arc)return b+R*ray(angle+turn-u/R);
            u-=arc;
            if(u<span)return mix(b+low*R,a+low*r,u/span);
            return a+r*ray(angle-turn-(u-span)/r);
        };
        sprocket(a,r,18,angle+turn);
        sprocket(b,R,40,angle+turn+span/R);
        collar(a,Z,9,17,iron,count(14,6));
        if(fine){
            constexpr int links=98;
            for(int i=0;i<links;i++){
                vec3 p=link(path*i/links),q=link(path*(i+1)/links);
                vec3 side=normalize(cross(Z,q-p))*3.81f;
                for(float s:{-1.f,1.f}){
                    vec3 gap=Z*(s*(i%2?3.83f:2.84f));
                    face(p+gap-side,q+gap-side,q+gap+side,p+gap+side,
                         i%2?iron*1.78f:iron*1.22f);
                }
                collar(p,Z,4.51f,2.684f,steel*.816f,5);
            }
        }else{
            tube(a+high*r,b+high*R,4.38f,iron);
            tube(a+low*r,b+low*R,4.38f,iron);
            cord(9,4.38f,iron,[&](float t){return link(span+t*arc);},4);
            cord(7,4.38f,iron,[&](float t){return link(mix(2*span+arc,path,t));},4);
        }
        collar(crank,Z,78,12,iron,count(12,5));
        for(float s:{-1.f,1.f}){
            auto z=Z*s;
            vec3 pivot=crank+z*76.f,tip=pivot+ray(-.738f)*(169.f*s);
            kind=Bronze;
            tube(pivot,tip,10.4f,steel,9);
            collar(pivot,z,8,16.5f,chrome,count(12,5));
            collar(tip,z,8,12.2f,steel,count(10,5));
            if(fine)collar(pivot+z*9.f,z,2.7f,7.34f,iron,6);
            vec3 pedal=tip+z*68.f;
            tube(tip,pedal+z*49.f,7.65f,steel);
            kind=Wall;
            for(float x:{-1.f,1.f}){
                box(pedal+X*(x*26.f),X*10.f,Y*10.8f,Z*48.f,rubber);
                if(fine){
                    box(pedal+X*(x*36.f),X*1.2f,Y*5.15f,Z*32.f,brass);
                    for(int j=-3;j<=3;j++)
                        box(pedal+X*(x*26.f)+Z*(j*13.f),X*9.7f,Y*12.35f,Z*2.17f,iron);
                }
            }
            for(float v:{-1.f,1.f})box(pedal+Z*(45.f*v),X*28.f,Y*6.7f,Z*3.8f,iron);
        }
    }

    // A folding centre stand, a sprung rear carrier and a ruby reflector.
    void rack(){
        kind=Bronze;
        vec3 pin(-189,288,0);
        collar(pin,Z,42,10.4f,iron,count(9,5));
        for(float s:{-1.f,1.f}){
            vec3 z=Z*s;
            vec3 heel(-288,9,122*s);
            tube(pin+z*32.f,heel,8.75f,iron,8);
            box(heel,X*19.f,Y*9.f,Z*12.6f,rubber);
            if(fine){
                tube(pin+z*32.f,mix(pin+z*32.f,heel,.25f),11.7f,steel);
                collar(pin+z*43.f,Z,3.72f,6.9f,chrome,6);
            }
            vec3 a(-763,719,69*s),b(-365,719,69*s);
            tube(a,b,6.4f,iron);
            tube(b,seat-14.f*Y+z*18.f,4.75f,iron);
            tube(rear+z*68.f,mix(a,b,.139f),5.6f,iron);
            tube(rear+z*68.f,mix(a,b,.786f),5.6f,iron);
        }
        for(int i=0;i<=count(6,2);i++){
            vec3 p(mix(-763.f,-365.f,float(i)/count(6,2)),719,0);
            tube(p-70.f*Z,p+70.f*Z,5.16f,iron);
        }
        if(fine){
            for(float s:{-1.f,1.f}){
                vec3 p(-431,722,s*45);
                cord(10,3.2f,steel,[&](float t){
                    return bend(p,p+vec3(-112,18,0),{-577,719,42*s},{-648,744,42*s},t);
                },5);
                tube({-630,675,s*14},{-630,719,s*14},3.7f,steel);
                collar(p,Z,8,7.9f,steel,10);
            }
            tube({-648,744,-42},{-648,744,42},3.2f,steel,5);
        }
        box({-765,706,0},X*9.f,Y*22.f,Z*40.f,iron);
        kind=Ceramic;
        box({-776,705,0},X*3.5f,Y*15.5f,Z*32.f,red*.898f);
        if(fine)for(int i=-4;i<=4;i++)
            box({-780,705,i*6.7f},X*1.1f,Y*12.5f,Z*.96f,red);
    }

    void saddle(){
        kind=Bronze;
        vec3 clamp=seat+normalize(seat-crank)*82.f;
        tube(seat,clamp,13.3f,steel,11);
        collar(clamp,Z,29,12,iron,count(12,5));
        for(float s:{-1.f,1.f}){
            vec3 z=s*Z;
            vec3 spring(-361,830,48*s);
            tube(spring,clamp+z*21.f,4.77f,steel);
            tube(clamp+z*21.f,{-192,861,s*14},4.48f,steel);
            if(fine){
                cord(46,3.65f,iron,[&](float t){
                    auto d=radial(tau*4.5f*t);
                    return spring+vec3(15.f*d.x,39.f*t,15.f*d.y);
                },5);
                for(float h:{0.f,39.f})collar(spring+h*Y,Y,2.77f,17.8f,steel,11);
            }else tube(spring,spring+Y*39.f,13,iron);
        }
        kind=Wood;
        std::initializer_list<Ring> cover={
            {{-411,900,0},Y*5.f,Z*35.f,lining},
            {{-389,888,0},Y*22.f,Z*77.f,leather},
            {{-348,884,0},Y*27.f,Z*95.f,leather*1.09f},
            {{-299,882,0},Y*24.f,Z*74.f,leather},
            {{-254,878,0},Y*21.f,Z*42.f,leather},
            {{-195,877,0},Y*17.f,Z*26.f,leather*.931f},
            {{-164,877,0},Y*15.f,Z*19.f,leather},
            {{-153,878,0},Y*8.f,Z*10.f,lining}
        };
        cloth(cover,count(16,6),.783f);
        if(!fine)return;
        kind=Bronze;
        for(float s:{-1.f,1.f}){
            for(vec3 p: {vec3(-389,888,77*s),vec3(-348,884,95*s),vec3(-168,877,20*s)})
                collar(p,Z,2.25f,4.21f,brass,8);
            const auto* strip=cover.begin();
            auto edge=[&](const Ring& row){
                return row.center-row.a*.769f+row.b*(s*.769f);
            };
            kind=Wood;
            for(size_t j=1;j<cover.size();j++)
                tube(edge(strip[j-1]),edge(strip[j]),1.7f,lining,5);
            kind=Bronze;
        }
    }

    void bars(){
        vec3 stem=head+normalize(head-crown)*127.f;
        vec3 boss(366,993,0);
        vec3 rearBrake(-319,641,0),frontBrake(421,692,0);
        auto wire=[&](float t){return upper(t)+Z*16.17f;};
        kind=Bronze;
        tube(head,stem,13.8f,steel,12);
        tube(stem,boss,14,steel,10);
        collar(boss,Z,22,19.5f,iron,count(14,5));
        if(fine){
            collar(boss,Y,21,4,chrome,6);
            collar(stem,Y,15,6,iron,6);
        }
        for(float s:{-1.f,1.f}){
            auto z=s*Z;
            vec3 a(295,1054,221*s),b(172,1040,278*s);
            cord(count(13,4),11.2f,steel,[&](float t){
                return bend(boss,{368,994,152*s},{367,1036,188*s},a,t);
            },count(9,5));
            auto slide=[&](float t){return mix(a,b,t);};
            auto axis=normalize(b-a);
            collar(a,axis,11.54f,16.8f,iron,count(12,5));
            kind=Wood;
            rod(slide(.065f),b,15.5f,19.7f,leather,count(12,5));
            kind=Bronze;
            vec3 hinge=a+vec3(18,-28,3*s);
            tube(a,hinge,7,iron);
            cord(count(8,2),4.76f,chrome,[&](float t){
                return bend(hinge,{295,993,237*s},{235,988,249*s},{195,985,266*s},t);
            },count(6,4));
            if(!fine)continue;
            for(int j=1;j<10;j++)collar(slide(.06f+j*.09f),axis,.892f,15.94f+j*.427f,lining,12);
            collar(b,axis,3.2f,19.83f,brass,12);
            collar(hinge,z,10,5.93f,steel,7);
            // The rear bowden housing follows the upper frame tube, while
            // the front one falls directly to the bridge between the blades.
            vec3 guide=s>0?wire(.937f):frontBrake-Z*21.f;
            cord(20,2.51f,rubber,[&](float t){
                return bend(hinge,{357,956,s*138},{224,891,46*s},guide,t);
            });
            if(s>0){
                cord(19,2.48f,rubber,[&](float t){return wire(mix(.937f,.068f,t));});
                vec3 seatGuide=crank+(seat-crank)*.771f+Z*20.f;
                cord(13,2.51f,rubber,[&](float t){
                    return bend(wire(.068f),{-179,387,22},{-183,511,21},seatGuide,t);
                });
                bail(seatGuide,rearBrake+Z*23.f,{-7,22,5},2.4f,rubber);
                for(float t:{.167f,.48f,.831f}){
                    auto axis=normalize(upper(t+.001f)-upper(t-.001f));
                    collar(upper(t),axis,2.45f,14.6f,iron);
                    collar(wire(t),axis,3.02f,3.8f,iron,7);
                }
                collar(seatGuide,normalize(seat-crank),3.46f,4.3f,iron,8);
            }
        }
        if(!fine)return;
        for(bool back:{false,true}){
            vec3 bridge=back?rearBrake:frontBrake;
            vec3 pad=back?vec3(-360,562,0):vec3(432,607,0);
            vec3 spoke=back?rear:front;
            tube(bridge,spoke+normalize(bridge-spoke)*351.f,4.3f,steel);
            tube(bridge-44.f*Z,bridge+44.f*Z,5.2f,iron);
            for(float s:{-1.f,1.f}){
                auto arm=bridge+Z*(s*41.f);
                tube(arm,back?vec3(-334,648,32*s):crown+Z*(s*33.f),5.1f,iron);
                bail(arm,pad+Z*(s*39.f),{11,9,7*s},4.3f,steel);
                tube(pad+Z*(s*12.f),pad+Z*(s*42.f),5.86f,iron);
                collar(arm,Z,6.f,5.7f,chrome,6);
            }
        }
        // Small brass thumb bell on the left.
        vec3 bell(338,1058,-183);
        tube({342,1032,-183},bell,6.7f,iron);
        collar(bell,Y,5,26,iron,16);
        rounded(bell+15.f*Y,{26,17,26},brass,18);
        collar(bell+32.f*Y,Y,2.5f,5.2f,iron);
        tube(bell,bell+vec3(-40,7,-14),4.76f,steel);
        rounded(bell+vec3(-40,7,-14),{9,5,8},rubber,8);
    }

    void headlamp(bool basket){
        vec3 p=basket?vec3(754,896,0):vec3(457,822,0);
        kind=Bronze;
        tube(basket?vec3(701,885,0):vec3(350,819,0),p,7.6f,iron);
        rod(p-29.f*X,p+12.f*X,14.32f,34.63f,paint,count(16,6));
        collar(p+12.f*X,X,5,35,chrome,count(18,7));
        kind=Ceramic;
        rod(p+16.f*X,p+23.f*X,30,22,cream,count(16,7));
        if(fine){
            rod(p+23.f*X,p+25.f*X,20,14,vec3(.998f,.964f,.844f),16);
            kind=Bronze;
            for(float s:{-1.f,1.f})collar(p+s*28.f*Z,Z,3.6f,4.39f,brass,7);
        }
    }

    // The basket is open at the top. Cane strips alternately pass inside
    // and outside the uprights, with daylight between adjacent rows.
    void basket(){
        kind=Bronze;
        for(float s:{-1.f,1.f}){
            tube(front+s*57.f*Z,{589,769,83*s},5.1f,iron);
            tube({439,769,83*s},{666,769,83*s},5.4f,iron);
            tube(head+s*17.f*Z,{431,855,45*s},6.9f,iron);
        }
        tube({430,773,0},{430,932,0},6.6f,iron);
        tube({431,855,-51},{431,855,51},5.8f,iron);
        const vec3 cane(.69f,.469f,.264f),straw(.807f,.604f,.372f);
        auto shape=[](float a){
            vec2 d=radial(a);
            return d/std::sqrt(std::sqrt(dot(d*d,d*d)));
        };
        auto atRim=[&](float t,float a,float offset=0.f){
            vec2 d=shape(a);
            return vec3(556.f+6.f*t+d.x*(115.f+40.f*t+offset),777+222*t,d.y*(141.f+45.f*t+offset));
        };
        kind=Wood;
        int posts=count(32,12);
        auto center=vertex({556,776,0},Y,cane*.629f);
        for(int i=0;i<posts;i++){
            float a=tau*i/posts;
            auto k=vertex(atRim(0,a),Y,cane*.81f);
            m.indices.insert(m.indices.end(),{center,i==posts-1?center+1:k+1,k});
        }
        for(int i=0;i<posts;i++){
            float a=tau*i/posts;
            tube(atRim(0,a),atRim(1,a),fine?2.53f:4.8f,cane,5);
        }
        int bands=count(13,4),n=fine?posts*2:posts;
        for(int j=0;j<bands;j++){
            float mid=(j+.5f)/bands,halfWidth=(fine?.354f:.367f)/bands;
            auto tint=mix(cane,straw,.51f+.38f*std::sin(j*2.713f));
            for(int i=0;i<=n;i++){
                float a=tau*i/n;
                float offset=fine?4.36f*std::cos(.5f*tau*(j+.5f*i)):0.f;
                vec3 tangent=atRim(mid,a+.01f)-atRim(mid,a-.01f);
                auto normal=normalize(cross(atRim(1,a)-atRim(0,a),tangent));
                for(float s:{-1.f,1.f})vertex(atRim(mid+halfWidth*s,a,offset),normal,tint*(.946f+.054f*s));
                auto k=unsigned(m.vertices.size())-1;
                if(i)quad(k-3,k-2,k,k-1);
            }
        }
        for(float t:{0.f,1.f}){
            cord(n,t?6.9f:5.6f,straw,[&](float u){return atRim(t,tau*u);},count(7,4));
            if(fine)cord(n,3.78f,cane,[&](float u){return atRim(mix(.047f,.946f,t),tau*u);},5);
        }
        kind=Bronze;
        box({423,854,0},X*7.f,Y*32.f,Z*55.f,iron);
        box({705,887,0},X*11.f,Y*32.f,Z*27.f,iron);
        if(fine)for(float s:{-1.f,1.f})collar({416,851,39*s},X,3,5.36f,chrome,7);
    }

    // Three short sprigs of sweet osmanthus tucked into folded paper.
    // Flowers cluster at the opposite leaf pairs rather than at the tips.
    void sprigs(){
        const vec3 paper(.83f,.739f,.577f),tea(.179f,.339f,.186f);
        vec3 foot(474,779,1),tie(555,950,81);
        kind=Wall;
        cloth({{foot,X*23.f,Z*21.f,paper*.811f},
               {tie,X*29.f,Z*26.f,paper*.977f},
               {{579,992,109},X*51.f,Z*58.f,paper*.909f}},count(13,6),.739f);
        collar(tie,normalize(tie-foot),5.11f,32.1f,red*.829f,count(13,6));
        constexpr vec3 tips[]={{539,1093,188},{637,1066,252},{707,1096,99}};
        for(int j=0;j<3;j++){
            auto bough=[&](float t){
                return mix(tie,tips[j],t)+4*t*(1-t)*vec3(11,14,-8);
            };
            cord(count(8,3),2.07f,lining,bough,count(5,3));
            for(int i=0;i<4;i++){
                vec3 base=bough(.454f+.169f*i);
                float a=j*2.619f+i*1.043f;
                for(float s:{-1.f,1.f}){
                    vec3 d=normalize(vec3(s*cos(a),.122f+.193f*cos(3*a),s*sin(a)));
                    auto side=normalize(cross(d,Y));
                    auto normal=normalize(cross(side,d)+s*.57f*side);
                    auto leaf=tea*(.772f+.129f*i+.21f*sin(11*a+s));
                    vec3 end=base+d*(54.f+13.f*sin(5*a));
                    for(float h:{-1.f,1.f}){
                        auto rim=h*side*14.f;
                        vec3 middle=mix(base,end,.426f)+8.f*Y;
                        face(base,middle+rim,mix(base,end,.787f)+.611f*rim+4.f*Y,
                             end,leaf*(.954f+h*.061f));
                    }
                    if(fine)tube(base,end,1.23f,leaf*1.23f,3);
                    vec3 centre=fine?base+Y*8.f+7.f*d:base;
                    if(fine)tube(base,centre,1.41f,leather,4);
                    int flowers=count(7,2);
                    for(int k=0;k<flowers;k++){
                        float angle=k*2.4f+4*a;
                        vec3 n=normalize(normal+std::cos(angle)*d+std::sin(angle)*side);
                        auto x=normalize(cross(n,side)),z=cross(n,x);
                        auto yellow=mix(brass,vec3(.998f,.718f,.147f),.5f+.46f*sin(7*angle));
                        auto p=fine?centre+n*6.82f:centre;
                        if(fine)cord(1,1.07f,brass,[&](float t){return mix(centre,p,t);},3);
                        auto mid=vertex(p,n,yellow*.715f);
                        int lobes=count(12,4);
                        for(int h=0;h<lobes;h++){
                            vec2 u=radial(tau*h/lobes);
                            vec3 ray=x*u.x+z*u.y;
                            float r=fine?(h%3==0?2.87f:5.1f):11.17f;
                            auto edge=vertex(p+ray*r+n*2.93f,normalize(n+ray*.46f),yellow);
                            m.indices.insert(m.indices.end(),{mid,edge,h+1==lobes?mid+1:edge+1});
                        }
                    }
                }
            }
        }
    }

    Mesh finish(bool withBasket){
        wheel(rear,true);
        wheel(front,false);
        guard(rear,true);
        guard(front,false);
        frame();
        chain();
        rack();
        saddle();
        bars();
        if(withBasket){basket();sprigs();}
        headlamp(withBasket);
        for(auto& v:m.vertices){
            v.p*=.001f;
            v.color=clamp(v.color,vec3(0),vec3(1));
        }
        for(size_t i=0;i<m.indices.size();i+=3){
            const auto& a=m.vertices[m.indices[i]];
            const auto& b=m.vertices[m.indices[i+1]];
            const auto& c=m.vertices[m.indices[i+2]];
            if(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0)std::swap(m.indices[i+1],m.indices[i+2]);
        }
        return std::move(m);
    }
};
// Frame colour uses the same 0..1 sRGB convention as the other mesh pens.
Mesh cycle(bool detail,bool basket,vec3 frameColour){
    return LandingCycle(detail,frameColour).finish(basket);
}
[[maybe_unused]] Mesh cycle(bool detail,bool basket){
    return cycle(detail,basket,{.092f,.427f,.411f});
}
