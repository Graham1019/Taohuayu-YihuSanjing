// Quiet morning, T08. The water still runs under the floorboards.
// Local -X is tied to a common buoy. The fan is a compositional element,
// without a claim that boats are kept here in this arrangement today.
Mesh lakePunt(bool near,bool middle=false){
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
                    if(middle){
                        // At the shore the seam is narrower than one pixel.
                        // Keep its outer face, the six strakes and all ribs.
                        vec3 outer=normalize(cross(q-p,up))*(side*.0061f);
                        vec3 x=p+outer,y=q+outer,h=up*.0028f;
                        b.face(x-h,y-h,y+h,x+h,tar*.82f);
                    }else b.plank(p,q,.0028f,.0061f,tar*.82f);
                }
            }
            auto x=rib(a,side,1),y=rib(d,side,1);
            set(7); b.plank(x,y,.027f,.034f,tar);
            if(near){
                if(middle){
                    vec3 rib=normalize(cross(y-x,up));
                    vec3 a=x+.029f*up,d=y+.029f*up,v=rib*.026f;
                    b.face(a-v,d-v,d+v,a+v,edge*1.4f);
                    for(float s:{-1.f,1.f}){
                        vec3 u=x+s*.031f*rib-.029f*up,w=u+y-x,h=.0038f*up;
                        b.face(u-h,w-h,w+h,u+h,worn);
                    }
                }else{
                    b.plank(x+.024f*up,y+.024f*up,.005f,.026f,edge*1.4f);
                    b.plank(x-.029f*up,y-.029f*up,.0038f,.031f,worn);
                }
                if((i%3)==1){
                    set(8);
                    if(!middle)b.rod(x+up*.028f,x+up*.032f,.009f,.008f,tar,7);
                    b.rod(x-vec3(0,.018f,.036f*side),rib(a,side,.344f)-vec3(0,0,.036f*side),
                        .022f,.023f,edge,middle?4:6);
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
        if(near&&i>0){
            if(middle){
                auto p=floor(a,-1)+up*.003f,q=floor(a,1)+up*.003f;
                vec3 x(.005f,0,0);
                b.face(p-x,q-x,q+x,p+x,tar);
            }else b.plank(floor(a,-1),floor(a,1),.003f,.005f,tar);
        }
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
                if(!middle)b.rod(post+up*.02f,post+up*.022f,.009f,.008f,tar,7);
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
        if(middle)b.rod({-2.589f,.436f,0},{-2.589f,.491f,0},.047f,.047f,hemp,9);
        else for(int i=0;i<30;i++)b.rod(loop(i*tau/10),loop((i+1)*tau/10),.008f,.008f,hemp,6);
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

// A second, smaller berth by the real Huxinting shore. Leave the open
// lake flotilla, the ferry and all their original survey stations intact.
// Sizes are compositional estimates. Timber, oars and cord share each
// instance's heel and pitch. The far end of each painter stays on the pin.
Mesh puntGear(bool middle){
    Tool b;b.kind=Hull;
    constexpr vec3 ash(.658f,.438f,.228f),ebony(.156f,.087f,.053f),
                   ochre(.734f,.468f,.212f),hemp(.747f,.607f,.384f);
    b.part=8;
    // The shaft rests across the two middle thwarts. Its ash blade is
    // shouldered around a tapering spar and protected by a darker tip.
    auto sweep=[](float x){return vec3(x,.2394f+.0003f*x,.185f-.044f*x);};
    b.rod(sweep(-1.571f),sweep(1.428f),.022f,.027f,ash,10);
    b.rod(sweep(-1.508f),sweep(-1.546f),.036f,.042f,ebony,10);
    b.rod(sweep(-1.546f),sweep(-1.606f),.042f,.029f,ochre,10);
    b.part=9;
    for(int i=0;i<9;++i){
        float x=-1.35f+.013f*i;
        b.rod(sweep(x),sweep(x+.012f),.026f,.026f,i%3?hemp:ebony,8);
    }
    b.part=7;
    constexpr float profile[][2]={{1.067f,.019f},{1.24f,.064f},{1.56f,.103f},{1.86f,.11f},{1.895f,.093f}};
    vec3 crosswise=normalize(vec3(.044f,0,1));
    auto rim=[&](int i,float s,float h){
        return sweep(profile[i][0])+s*crosswise*profile[i][1]+h*.01f*up;
    };
    for(int i=0;i<4;++i){
        for(float side:{-1.f,1.f}){
            b.face(rim(i,-1,side),rim(i,1,side),rim(i+1,1,side),rim(i+1,-1,side),i==3?ebony:ochre);
            b.face(rim(i,side,-1),rim(i,side,1),rim(i+1,side,1),rim(i+1,side,-1),ebony);
        }
    }
    for(int i:{0,4})b.face(rim(i,-1,-1),rim(i,-1,1),rim(i,1,1),rim(i,1,-1),ebony);
    b.rod(sweep(1.426f),sweep(1.831f),.027f,.011f,ash,8);
    // A loose coil settles on the bottom boards to port.
    b.part=9;
    auto loop=[](float t){
        float a=tau*4.67f*t,r=.081f+.096f*t;
        return vec3(.265f+r*cos(a),.0975f+.0018f*cos(2*a),-.197f+r*sin(a));
    };
    if(middle){
        for(int i=0;i<48;++i){
            auto p=loop(i/48.f)+up*.009f,q=loop((i+1)/48.f)+up*.009f;
            vec3 across=normalize(cross(q-p,up))*.011f;
            b.face(p-across,q-across,q+across,p+across,hemp);
        }
    }else for(int i=0;i<75;++i)b.rod(loop(i/75.f),loop((i+1)/75.f),.0109f,.0109f,hemp,5);
    return std::move(b.m);
}
constexpr float extraLine=.48f;
Mesh islandPunt(bool close,bool middle=false){
    Mesh mesh=lakePunt(close,middle);
    for(auto& v:mesh.vertices){
        // More line between the boats and the pin keeps even the closest
        // pair of stern rails apart. Leave the turns on the posts untouched.
        if(v.part==9.f){
            float x=-v.p.x;
            v.p.y+=.055f*smoothstep(2.657f,2.851f,x)*(1.f-smoothstep(2.897f,3.193f,x));
            v.p.x-=extraLine*smoothstep(2.877f,3.591f,x);
        }
        // A pitch-dark waterline, then a pale strip of rubbed timber
        // wherever the upper rail has lost its stain.
        if(v.part==6.f)v.color*=mix(vec3(.55f,.62f,.71f),vec3(.89f,.815f,.78f),smoothstep(.067f,.222f,v.p.y));
        if(v.part==7.f&&v.p.y>.255f&&abs(v.p.z)>.173f){
            float wear=smoothstep(.193f,.436f,v.color.x);
            v.color=mix(v.color,vec3(.742f,.608f,.432f),wear*.83f);
        }
    }
    if(!close){
        Tool b;b.kind=Hull;b.part=9;
        vec3 last(-2.589f,.481f,.024f);
        for(int i=0;i<=3;++i){
            float s=i/3.f;
            vec3 p(mix(-2.877f,-3.591f-extraLine,s),mix(.552f,.241f,s)-.284f*s*(1.f-s),.021f*(1.f-s));
            b.rod(last,p,.013f,.013f,{.51f,.42f,.29f},4);last=p;
        }
        unsigned base=unsigned(mesh.vertices.size());
        mesh.vertices.insert(mesh.vertices.end(),b.m.vertices.begin(),b.m.vertices.end());
        for(auto i:b.m.indices)mesh.indices.push_back(base+i);
    }
    return mesh;
}
void islandBoats(Model& m){
    constexpr vec2 pivot(-538.40243f,-346.43125f);
    struct Berth {float angle,scale;bool gear;};
    constexpr Berth moored[]={
        {.1422f,.919f,true},{.9893f,1.05f,false},{1.5099f,.891f,false},
        {1.9685f,.801f,true},{2.7087f,.771f,false},{-1.79f,.924f,true},
        {-1.3719f,.982f,false},{-.9219f,.911f,true},{-.4852f,.872f,true}};
    auto fan=object(islandPunt(true),vec3(-.561f,.14f,0),3.58f,4.9f);
    fan.levels.push_back({islandPunt(true,true),4.9f,39,true});
    fan.levels.push_back({islandPunt(false),39,285,true});
    auto gear=object(puntGear(false),vec3(.15f,.164f,.08f),1.98f,6.5f);
    gear.levels.push_back({puntGear(true),6.5f,32,true});
    Tool fittings;fittings.kind=Bronze;
    for(const auto& b:moored){
        float scale=b.scale*6.55f/(6.55f+extraLine);
        vec2 heading=radial(b.angle),center=pivot+heading*((3.67f+extraLine)*scale);
        if(ground(center)>-.49f)throw std::runtime_error("Shallow berth at Huxinting");
        Instance pose{vec4(at(center,0),scale),faceAlong(heading),{0,0,b.angle*4.3f+.64f,0}};
        fan.instances.push_back(pose);
        if(b.gear)gear.instances.push_back(pose);
        // The line bears on a ferrule in the bronze eye. Heights follow
        // the individual hulls; this end stays fixed when a boat rocks.
        vec3 pin=at(pivot,.241f*scale),dir=at(heading,0);
        vec3 collar=pin+dir*.101f;
        fittings.rod(pin+dir*.073f,collar,.017f,.015f,{.193f,.152f,.093f},10);
        fittings.rod(collar,collar+dir*.008f,.0155f,.0148f,{.572f,.381f,.167f},10);
    }
    m.groups.push_back(std::move(fan));
    m.groups.push_back(std::move(gear));
    // Tie at different heights on a shared bronze pin.
    Tool& b=fittings;
    b.rod(at(pivot,-.171f),at(pivot,.145f),.217f,.181f,{.241f,.099f,.052f});
    b.rod(at(pivot,.122f),at(pivot,.154f),.195f,.198f,{.716f,.483f,.268f});
    b.rod(at(pivot,.147f),at(pivot,.284f),.085f,.085f,{.163f,.173f,.154f});
    b.rod(at(pivot,.277f),at(pivot,.293f),.112f,.109f,{.312f,.246f,.161f});
    // The exposed wooden handle stands just above the converging gunwales.
    b.kind=Timber;
    b.rod(at(pivot,.28f),at(pivot,.665f),.072f,.058f,{.229f,.126f,.072f});
    b.kind=Bronze;
    for(float h:{.333f,.551f,.649f})
        b.rod(at(pivot,h),at(pivot,h+.022f),.077f,.077f,{.395f,.302f,.166f});
    b.rod(at(pivot,.664f),at(pivot,.679f),.068f,.058f,{.193f,.138f,.088f});
    // Two spare turns on the handle, below the upper metal band.
    b.kind=Wood;
    auto turn=[&](float t){
        float u=tau*2.57f*t;
        return at(pivot+.071f*radial(u),.402f+.048f*t);
    };
    for(int j=0;j<39;++j)b.rod(turn(j/39.f),turn((j+1)/39.f),.0093f,.0093f,{.474f,.364f,.221f},6);
    m.add(std::move(b.m),0,115);
}
