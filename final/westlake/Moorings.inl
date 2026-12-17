// Quiet morning, T08. The water still runs under the floorboards.
// Local -X is tied to a common buoy. The fan is a compositional element,
// without a claim that boats are kept here in this arrangement today.
Mesh lakePunt(bool near){
    Tool b;b.kind=Hull;
    const vec3 tar(.129f,.099f,.094f),red(.379f,.167f,.082f);
    const vec3 edge(.217f,.119f,.073f),board(.553f,.289f,.134f),worn(.646f,.442f,.246f);
    auto width=[](float u){return .573f-.369f*u*u-.11f*u*u*u*u;};
    auto gun=[](float u){return .282f+.076f*u*u+.095f*u*u*u*u;};
    auto rib=[&](float u,float side,float v){
        return vec3((2.754f+.126f*v)*u,mix(-.152f+.081f*u*u,gun(u),v),
            width(u)*side*(.587f+v*(.703f-.29f*v)));
    };
    auto set=[&](int part){b.part=float(part);};
    int n=near?30:14;
    for(int i=0;i<n;i++){
        float a=2.f*i/n-1.f,d=2.f*(i+1)/n-1.f;
        int count=near?6:2;
        set(6);
        b.face(rib(a,-1,0),rib(d,-1,0),rib(d,1,0),rib(a,1,0),tar);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<count;j++){
                float l=float(j)/count,r=float(j+1)/count;
                auto p=rib(a,side,l),q=rib(d,side,l);
                auto o=rib(a,side,r),s=rib(d,side,r);
                vec3 hue=(r<=.52f?tar:j+1==count?red*1.11f:mix(tar,red,.488f))*(.922f+.078f*sin(j*2.3f));
                set(6); b.face(p,q,s,o,hue);
                if(near&&j>=2){
                    vec3 offset=vec3(0,0,-side*.021f);
                    b.face(o+offset,s+offset,q+offset,p+offset,board*(.618f+.054f*j));
                    b.plank(p,q,.0028f,.0061f,tar*.82f);
                }
            }
            auto x=rib(a,side,1),y=rib(d,side,1);
            set(7); b.plank(x,y,.027f,.034f,tar);
            if(near){
                b.plank(x+.024f*up,y+.024f*up,.005f,.026f,edge*1.4f);
                b.plank(x-.029f*up,y-.029f*up,.0038f,.031f,worn);
                if((i%3)==1){
                    set(8);
                    b.rod(x+up*.028f,x+up*.032f,.009f,.008f,tar,7);
                    b.rod(x-vec3(0,.018f,.036f*side),rib(a,side,.344f)-vec3(0,0,.036f*side),
                        .022f,.023f,edge,6);
                }
            }
        }
        // A sloping, tightly laid floor, including both ends. At the
        // gunwale's largest roll and pitch the deck remains above water.
        auto floor=[&](float t,float side){
            return rib(t,side,.551f);
        };
        set(10);
        b.face(floor(a,-1),floor(d,-1),floor(d,1),floor(a,1),board*(.67f+.075f*sin(i*3.9f)));
        if(near&&i>0)
            b.plank(floor(a,-1),floor(a,1),.003f,.005f,tar);
        if(abs(a+d)>1.65f){
            set(7);
            b.face(rib(a,-1,1),rib(d,-1,1),rib(d,1,1),rib(a,1,1),red);
        }
    }
    for(float end:{-1.f,1.f}){
        set(6);
        b.face(rib(end,-1,0),rib(end,1,0),rib(end,1,1),rib(end,-1,1),edge);
        b.rod({end*2.744f,-.096f,0},{end*2.88f,gun(end)+.046f,0},.076f,.066f,tar,8);
        b.plank(rib(end,1,1),rib(end,-1,1),.038f,.043f,tar);
        set(7);
        vec3 peg(end*2.589f,.381f,0);
        b.rod(peg,peg+.137f*up,.031f,.029f,edge,8);
        b.rod(peg+.115f*up,peg+.142f*up,.051f,.047f,tar,9);
    }
    for(float u:{-.742f,-.311f,.319f,.721f}){
        float w=width(u)*.906f;
        auto p=vec3(2.83f*u,gun(u)-.092f,0);
        set(8);
        auto corner=[&](float sign,float side,float y){
            float t=u+sign*.043f;
            return vec3(2.83f*t,p.y+y,width(t)*.914f*side);
        };
        auto tread=[&](float a,float d){
            b.face(corner(a,-1,-.019f),corner(a,1,-.019f),corner(a,1,.019f),corner(a,-1,.019f),red);
            b.face(corner(-1,a,-.019f),corner(-1,a,.019f),corner(1,a,.019f),corner(1,a,-.019f),red);
            b.face(corner(a,-1,.019f*d),corner(a,1,.019f*d),
                   corner(-a,1,.019f*d),corner(-a,-1,.019f*d),board);
        };
        tread(1,1);tread(-1,-1);
        if(near){
            for(float side:{-1.f,1.f}){
                auto post=p+vec3(0,0,side*w*.872f);
                b.rod(post,post-up*.117f,.023f,.026f,red,7);
                b.rod(post+up*.02f,post+up*.022f,.009f,.008f,tar,7);
            }
            b.plank(p-vec3(0,.016f,w*.867f),p+vec3(0,-.016f,w*.867f),.008f,.09f,edge);
        }
    }
    // The mooring line bears on the stern post and sags into the eye
    // of the buoy. Its far end is stationary in the rolling hull shader.
    if(near){
        set(9);
        vec3 hemp(.523f,.412f,.279f);
        auto loop=[](float u){return vec3(-2.589f+.039f*cos(u),.444f+.00228f*u,.039f*sin(u));};
        for(int i=0;i<30;i++)b.rod(loop(i*tau/10),loop((i+1)*tau/10),.008f,.008f,hemp,6);
        vec3 last(-2.589f,.482f,.036f);
        for(int i=0;i<=13;i++){
            float s=i/13.f;
            vec3 p(mix(-2.877f,-3.591f,s),mix(.497f,.241f,s)-.261f*s*(1.f-s),.021f*(1.f-s));
            b.rod(last,p,.0102f,.0102f,hemp,6);last=p;
        }
    }
    return std::move(b.m);
}

void moorings(Model& m){
    constexpr vec2 pivot(-474.5981f,-123.8056f);
    auto fan=object(lakePunt(true),vec3(-.346f,.14f,0),3.33f,61);
    fan.levels.push_back({lakePunt(false),61,435,true});
    // Separate hulls even at the inner ends, with an open approach
    // between the outlying two craft. Angles are relative to the east.
    for(float a:{-2.713f,-2.155f,-1.591f,-1.049f,-.439f,.162f,.766f,1.371f,1.923f,2.756f}){
        vec2 heading=radial(a),center=pivot+heading*3.67f;
        if(ground(center)>-.49f)throw std::runtime_error("Shallow berth at Twin Peaks");
        fan.instances.push_back({vec4(at(center,0),1),faceAlong(heading),{0,0,a*3.93f,0}});
    }
    m.groups.push_back(std::move(fan));
    Tool b;
    b.kind=Bronze;
    b.rod(at(pivot,-.171f),at(pivot,.205f),.217f,.181f,{.241f,.099f,.052f});
    b.rod(at(pivot,.153f),at(pivot,.195f),.195f,.198f,{.716f,.483f,.268f});
    b.rod(at(pivot,.198f),at(pivot,.288f),.083f,.083f,{.163f,.173f,.154f});
    b.rod(at(pivot,.277f),at(pivot,.293f),.112f,.109f,{.312f,.246f,.161f});
    m.batches.push_back({std::move(b.m),0,115,true});
}
