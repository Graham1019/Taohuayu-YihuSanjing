// Construct a spherical stone shell as five adjoining sectors. Each sector interpolates from
// a round aperture to its own rectangular longitude/latitude boundary, on both radii.
// No alpha discard is involved. The bore stays open from one face of the stone to the other.
void perforatedSphere(Site& h,Frame a,float center,Paint stone){
    constexpr float radius=.46f,inner=.395f,latitude=.899f;
    auto sample=[&](float phi,float angle){
        auto d=a.u*sinf(phi)+a.v*cosf(phi);
        return at(d*cosf(angle),sinf(angle));
    };
    auto origin=at(a.p,center);
    auto patch=[&](Mesh& m,float r,bool outer,vec3 p,vec3 q,vec3 u,vec3 v,Paint mat){
        auto i=std::uint32_t(m.vertices.size());
        for(auto n:{p,q,u,v}){
            vec3 normal=outer?n:-n;
            m.vertices.push_back({origin+r*n,normal,{},mat.c*(.867f+n.y*.113f),mat.k,mat.t});
        }
        vec3 e=glm::cross(q-p,v-p);
        if((glm::dot(e,p)>0)==outer)m.indices.insert(m.indices.end(),{i,i+1,i+2,i,i+2,i+3});
        else m.indices.insert(m.indices.end(),{i,i+3,i+2,i,i+2,i+1});
    };
    constexpr int divisions=8,steps=5;
    auto square=[](int j){
        float s=2.f*(j%divisions)/divisions;
        switch((j/divisions)%4){
            case 0:return vec2(1,-1+s);
            case 1:return vec2(1-s,1);
            case 2:return vec2(-1,1-s);
            default:return vec2(-1+s,-1);
        }
    };
    // A faint peach point on the upper lip, as described by the site conservators.
    // Integrate over the actual projected 32-gon. The two shoulders give back the
    // added area, leaving the bore width, lower semicircle and wick axis in place.
    constexpr int rim=divisions*4;
    std::array<vec2,rim> outline{};
    auto crown=[](vec2 d){
        if(d.y<=0)return vec2(0);
        return vec2(sq(std::max(0.f,1.f-2.5f*std::abs(d.x))),sq(d.x*sq(d.y)));
    };
    for(int j=0;j<rim;j++)outline[j]=glm::normalize(square(j)*vec2(pi/5,latitude));
    vec2 area(0);
    for(int j=0;j<rim;j++)
        area+=crown(outline[j])*(outline[(j+rim-1)%rim].x-outline[(j+1)%rim].x);
    for(auto& d:outline){
        auto b=crown(d);
        d.y+=.088f*(b.x-b.y*area.x/area.y);
    }
    for(int k=0;k<5;k++){
        const float phi=k*tau/5;
        auto spherical=[&](int j,float t,float opening){
            auto boundary=square(j)*vec2(pi/5,latitude);
            auto dir=outline[j%rim];
            float h=asinf(dir.y*opening/radius);
            float u=asinf(dir.x*opening/(radius*cosf(h)));
            auto p=glm::mix(vec2(u,h),boundary,t);
            return sample(phi+p.x,p.y);
        };
        for(int j=0;j<divisions*4;j++){
            for(int i=0;i<steps;i++){
                float t=float(i)/steps,q=float(i+1)/steps;
                auto p0=spherical(j,t,.099f),p1=spherical(j+1,t,.099f);
                auto p2=spherical(j+1,q,.099f),p3=spherical(j,q,.099f);
                patch(h.m,radius,true,p0,p1,p2,p3,stone);
                patch(h.d,inner,false,p0,p1,p2,p3,Paint(0x24150b,Lantern));
            }
            auto p=origin+spherical(j,0,.099f)*radius;
            auto q=origin+spherical(j+1,0,.099f)*radius;
            auto a=spherical(j,0,.086f),b=spherical(j+1,0,.086f);
            auto u=origin+a*.446f,v=origin+b*.446f;
            face(h.m,p,q,v,u,stone.shade(.792f));
            // Deepening the reveal warms the inner arris first. The five perspective
            // openings still see the same wick, with true parallax at grazing angles.
            auto w=Paint(0x87512a,Lantern);
            face(h.m,u,v,origin+b*.421f,origin+a*.421f,w,.184f,.673f);
            face(h.m,origin+a*.421f,origin+b*.421f,origin+spherical(j+1,0,.099f)*inner,
                origin+spherical(j,0,.099f)*inner,w,.673f,1.f);
        }
    }
}
// A continuous turned stone surface. Each station gives height, outer radius,
// weathering value and optional fluting depth. Normal continuity across the
// shoulders matters here: a stack of individually shaded cones reads as tiers.
void moonTurning(Mesh& m,Frame a,Paint stone,int sides,int folds,
                 std::initializer_list<vec4> profile){
    const auto first=std::uint32_t(m.vertices.size());
    const auto* b=profile.begin();
    const int last=int(profile.size())-1;
    for(int i=0;i<=last;i++){
        for(int j=0;j<sides;j++){
            float t=tau*j/sides;
            vec2 ray=a.u*cosf(t)+a.v*sinf(t);
            // Three samples per lobe, with analytic tangents on the two flanks.
            float flute=(.5f+cosf(t*folds))/1.5f;
            auto section=[&](int k){return vec2(b[k].x,b[k].y-b[k].w*flute);};
            auto point=section(i);
            auto before=glm::normalize(section(std::max(i,1))-section(std::max(i-1,0)));
            auto after=glm::normalize(section(std::min(i+1,last))-section(std::min(i,last-1)));
            auto tangent=before+after;
            float slope=b[i].w*folds*sinf(t*folds)/(1.5f*point.y);
            vec3 n=glm::normalize(at(ray-slope*turn(ray),-tangent.y/tangent.x));
            float stain=.984f+.033f*sinf(3*t+point.x*9)+.021f*cosf(5*t-point.x*4);
            float value=b[i].z*stain*(1.f-12.f*b[i].w*flute);
            m.vertices.push_back({at(a.p+ray*point.y,point.x),n,{float(j)/sides,point.x},
                stone.c*value,stone.k,stone.t});
            if(i){
                auto l=first+(i-1)*sides+j,r=first+(i-1)*sides+(j+1)%sides;
                m.indices.insert(m.indices.end(),{l,l+sides,r+sides,l,r+sides,r});
            }
        }
    }
    for(int j=0;j<sides;j++){
        auto i=first+last*sides;
        tri(m,at(a.p,b[last].x),m.vertices[i+(j+1)%sides].p,m.vertices[i+j].p,stone.shade(b[last].z));
    }
}

// Place the relief on the actual 24-sided seat, including its chord sag.
// The outside edges of each carving sink into stone instead of floating on it.
void moonSeat(Site& h,Frame a,Paint stone,Paint cap){
    moonTurning(h.s,a,stone,24,0,{
        {.036f,.416f,.49f,0},{.065f,.456f,.62f,0},{.089f,.465f,.78f,0},
        {.112f,.451f,.73f,0},{.217f,.451f,.86f,0},{.232f,.456f,.96f,0},
        {.265f,.447f,.95f,0},{.315f,.419f,.97f,0},{.358f,.382f,1,0},
        {.392f,.338f,.94f,0},{.407f,.314f,.87f,0},{.432f,.303f,.78f,0},
        {.461f,.320f,.86f,0},{.493f,.296f,.91f,0}});
    lathe(h.d,a.p,0,1,24,stone.shade(.91f),{
        {.395f,.317f},{.406f,.329f},{.421f,.331f},{.431f,.312f},{.436f,.299f}},0);
    lathe(h.d,a.p,0,1,24,cap,{
        {.437f,.300f},{.449f,.324f},{.458f,.326f},{.471f,.309f}},0);
    constexpr float half=pi/24;
    auto seat=[&](float angle,float y,float radius,float offset){
        float r=radius*cosf(half)/cosf(std::fmod(std::abs(angle),2*half)-half)+offset;
        return a(cosf(angle)*r,y,sinf(angle)*r);
    };
    // Rounded, overlapping tones of the shoulder, with a softly raised central rib.
    const vec4 shoulder[]={{.232f,.456f,.10f,-.004f},{.265f,.447f,.69f,.012f},
        {.315f,.419f,.94f,.021f},{.358f,.382f,.88f,.017f},
        {.392f,.338f,.57f,.009f},{.407f,.314f,.14f,-.004f}};
    const vec2 tendril[]={{.002f,.131f},{.021f,.142f},{.033f,.170f},{.054f,.193f},
        {.082f,.197f},{.101f,.182f},{.105f,.156f},{.091f,.137f},
        {.068f,.136f},{.055f,.149f},{.061f,.164f},{.076f,.167f},{.082f,.155f}};
    for(int j=0;j<12;j++){
        float angle=tau*j/12,wear=noise(j+119);
        std::array<vec3,5> prev{};
        for(int i=0;i<6;i++){
            auto s=shoulder[i];
            std::array<vec3,5> cur;
            for(int k=0;k<=4;k++){
                float u=(k-2)*.5f;
                float lift=(s.w+.005f)*(1-u*u)*(.85f+.15f*wear)-.005f;
                float side=s.z*(u+.038f*(wear-.5f))*pi/12;
                cur[k]=seat(angle+side,s.x,s.y,lift);
                if(i&&k)face(h.d,prev[k-1],cur[k-1],cur[k],prev[k],
                    stone.shade((k==1||k==4?.886f:.967f)+.051f*wear),.96f,1);
            }
            prev=cur;
        }
        // Matched inward curls on the darker waterline band. The arris tapers
        // out at both ends, and the groove varies slightly with the surface wear.
        for(float sign:{-1.f,1.f}){
            std::array<vec3,3> last{};
            for(int i=0;i<13;i++){
                std::array<vec3,3> cur;
                vec2 q=tendril[i];
                auto side=turn(glm::normalize(tendril[std::min(12,i+1)]-tendril[std::max(0,i-1)]));
                float fade=std::min(1.f,std::min(i,12-i)*.69f);
                for(int k=0;k<3;k++){
                    auto point=q+side*((k-1)*sign*(.003f+fade*.009f));
                    float rise=k==1?fade*(.014f+.003f*wear)-.004f:-.004f;
                    cur[k]=seat(angle+sign*point.x/.451f,point.y,.451f,rise);
                    if(i&&k)face(h.f,cur[k-1],last[k-1],last[k],cur[k],
                        stone.shade(.85f+.063f*wear),k==1?.78f:1.f,k==1?1.f:.78f);
                }
                last=cur;
            }
        }
    }
}
// Six square windows through a hollow, hexagonal stone lantern. There is no
// backplate: at a low enough angle the opposite window frames the distant bank.
void moonLantern(Site& h,Frame a,Paint stone,Paint cap){
    const float start=atan2f(a.v.y,a.v.x)+pi/6;
    constexpr float depth=.8660254f;
    constexpr float radius=.217f,inner=.144f;
    lathe(h.m,a.p,0,1,6,stone,{{1.337f,.234f},{1.372f,.241f},
        {1.402f,.227f},{1.409f,radius}},2,start,false);
    for(int i=0;i<6;i++){
        auto side=a.rotate(i*pi/3);
        auto corners=[&](float halfWidth,float bottom,float top,float z){
            return std::array<vec3,4>{side(-halfWidth,bottom,z),side(halfWidth,bottom,z),
                side(halfWidth,top,z),side(-halfWidth,top,z)};
        };
        // Share the very same world positions on either side of each corner.
        auto ends=[&](float r){
            auto left=a.p+unit(start+i*tau/6)*r,right=a.p+unit(start+((i+5)%6)*tau/6)*r;
            return std::array<vec3,4>{at(left,1.408f),at(right,1.408f),
                at(right,1.547f),at(left,1.547f)};
        };
        auto frame=ends(radius);
        auto lip=corners(.058f,1.419f,1.534f,radius*depth);
        auto reveal=corners(.051f,1.426f,1.527f,radius*depth-.009f);
        auto throat=corners(.049f,1.427f,1.526f,inner*depth);
        auto back=ends(inner);
        for(int j=0;j<4;j++){
            int k=(j+1)%4;
            face(h.m,frame[j],frame[k],lip[k],lip[j],stone.shade(.923f),.87f,1);
            face(h.m,lip[j],lip[k],reveal[k],reveal[j],stone.shade(.90f),1,.78f);
            face(h.m,reveal[j],reveal[k],throat[k],throat[j],cap,.77f,.43f);
            face(h.m,throat[j],throat[k],back[k],back[j],cap.shade(.52f));
        }
    }
    lathe(h.s,a.p,0,1,6,cap,{{1.546f,.217f},{1.556f,.239f},{1.591f,.347f},
        {1.603f,.358f},{1.642f,.357f},{1.654f,.342f},{1.688f,.239f},{1.711f,.158f}},
        3,start,false);
    lathe(h.d,a.p,0,1,6,stone.shade(.91f),{{1.535f,.212f},{1.543f,.230f},
        {1.560f,.254f},{1.568f,.269f},{1.576f,.282f}},0,start,false);
    lathe(h.d,a.p,0,1,6,cap,{{1.383f,.229f},{1.393f,.242f},
        {1.404f,.239f},{1.414f,.214f}},0,start,false);
}

void moonStone(Model& model,Frame a){
    Site h(model);
    auto p=a.p;
    const Paint stone(0xc4ad7f,Stone,46),cap(0xbda780,Stone,46),
                bed(0x625f51,Stone,46),soot(0x453f35,Stone,46);
    // A separate submerged plinth meets the surface. The ornamental stem begins above it.
    drum(h.s,p,-2.81f,.009f,.747f,.699f,24,bed,2);
    drum(h.m,p,-.21f,.053f,.707f,.697f,32,moss,2);
    moonSeat(h,a,stone,cap);
    // Coarse shell only occupies the range inside the neck. No backup sphere can close the holes.
    perforatedSphere(h,a,.84f,stone);
    drum(h.m,p,.457f,.496f,.283f,.291f,24,soot,2);
    drum(h.m,p,1.184f,1.221f,.292f,.299f,24,soot,1);
    // The taper is only visible on an aligned sightline through the 17 cm bore.
    lathe(h.d,p,0,1,12,bronze,{{.491f,.095f},{.546f,.043f},{.576f,.108f},{.604f,.119f}});
    drum(h.d,p,.603f,.793f,.043f,.039f,9,Paint(0xc39564,Wall),2);
    drum(h.d,p,.793f,.823f,.005f,.004f,6,ink);
    lathe(h.m,p,0,1,12,Paint(0xffd399,Lantern),{{.806f,.004f},{.812f,.012f},
         {.821f,.017f},{.831f,.0178f},{.842f,.015f}},1);
    auto tip=at(p+a.u*.011f,.899f),curve=at(p+a.u*.008f,.871f);
    tube(h.m,at(p,.842f),curve,.015f,.0057f,12,Paint(0xffad3c,Lantern));
    tube(h.m,curve,tip,.0057f,.0011f,12,Paint(0xfa861f,Lantern),2);
    lathe(h.s,p,0,1,16,cap,{{1.179f,.296f},{1.203f,.319f},{1.231f,.396f},
        {1.243f,.411f},{1.274f,.408f},{1.299f,.387f},{1.322f,.338f},
        {1.342f,.257f},{1.36f,.225f}},3);
    lathe(h.d,p,0,1,16,stone.shade(.89f),{{1.191f,.292f},{1.201f,.327f},
        {1.214f,.355f},{1.222f,.362f}},0);
    moonLantern(h,a,stone,cap);
    // The lower bulb swells under a short pinched waist. Flutes fade away
    // before the slender stem and rim. A single surface carries both lobes.
    moonTurning(h.s,a,stone,24,8,{
        {1.701f,.136f,.78f,0},{1.733f,.170f,.89f,.004f},
        {1.781f,.202f,.95f,.009f},{1.826f,.213f,1,.012f},
        {1.864f,.205f,1,.011f},{1.898f,.178f,1,.008f},
        {1.919f,.126f,.94f,.003f},{1.926f,.098f,.76f,0},
        {1.951f,.127f,.83f,.003f},{1.989f,.153f,.88f,.006f},
        {2.035f,.159f,.91f,.007f},{2.068f,.144f,.93f,.006f},
        {2.094f,.111f,.95f,.004f},{2.125f,.075f,.96f,.002f},
        {2.151f,.059f,.94f,0},{2.193f,.052f,.91f,0},
        {2.285f,.046f,.87f,0},{2.314f,.052f,.92f,0},{2.320f,.045f,.96f,0}});
    lathe(h.d,p,0,1,16,cap,{{1.911f,.118f},{1.922f,.125f},
        {1.934f,.120f},{1.944f,.107f}},0);
    // Distant image is carried by the same shell with matching silhouettes for reflections.
    h.finish(3700,2970,108,21);
}

// Circular portal. Radial jamb quads and backing wall share one edge around the opening.
#include "ImprintHall.inl"

void moonPortal(Site& h,Frame a,float y,float width,float height,float r,float center,float depth){
    std::vector<float> angles;
    for(int i=0;i<64;i++)angles.push_back(i*tau/64);
    for(float x:{-width*.5f,width*.5f})for(float z:{-center,height-center}){
        float t=atan2f(z,x);
        if(t<0)t+=tau;
        angles.push_back(t);
    }
    std::sort(angles.begin(),angles.end());
    auto point=[&](float t,float radius,float z){
        float x=cosf(t),u=sinf(t);
        float lim=std::min(width*.5f/std::max(.0001f,fabsf(x)),(u>0?height-center:center)/std::max(.0001f,fabsf(u)));
        radius=std::min(radius,lim);
        return a(x*radius,y+center+u*radius,z);
    };
    for(size_t i=0;i<angles.size();i++){
        float t=angles[i],s=angles[(i+1)%angles.size()];
        for(float k:{-1.f,1.f}){
            float z=k*depth*.5f;
            face(h.s,point(t,r,z),point(t,100,z),point(s,100,z),point(s,r,z),ivory);
            face(h.m,point(t,r,z+.041f*k),point(t,r+.132f,z+.041f*k),point(s,r+.132f,z+.041f*k),
                 point(s,r,z+.041f*k),ash);
            face(h.m,point(t,r+.132f,z+.041f*k),point(t,r+.132f,z),point(s,r+.132f,z),
                 point(s,r+.132f,z+.041f*k),joint);
            auto start=point(t,r+.138f,z+.022f*k),end=point(s,r+.138f,z+.022f*k);
            if(std::max(start.y,end.y)>y+.03f)beam(h.d,start,end,.052f,.054f,ridge,51);
        }
        float reveal=depth*.5f+.041f;
        if(std::max(point(t,r,0).y,point(s,r,0).y)>y+.002f)
            face(h.m,point(t,r,-reveal),point(s,r,-reveal),point(s,r,reveal),point(t,r,reveal),ash);
    }
    float clearance=sqrtf(std::max(.01f,r*r-center*center));
    box(h.m,a,y+.001f,2*clearance+.16f,.038f,depth+.129f,joint);
    for(float k:{-1.f,1.f}){
        box(h.m,a.move(k*(width*.5f-.038f),0),y+height*.5f,.096f,height,depth+.046f,ash);
        h.wall(a(k*clearance,0),a(k*width*.5f,0),depth*.5f,y,y+height);
    }
}
void heartPavilion(Model& model){
    auto f=imprint();
    float y=1.155f;
    Site h(model);
    quay(h,f.move(0,.106f),15.77f,8.626f,y);
    ledge(h,f.move(0,-4.579f),y,6.361f,1.885f,slate);
    float top=y+4.347f;
    moonPortal(h,f.move(0,-2.764f),y,7.528f,top-y-.126f,1.889f,1.715f,.385f);
    // Central opening faces the southern stone. The narrower lateral bays frame the other two.
    constexpr float stations[]={-6.585f,-2.401f,2.401f,6.585f};
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,k*2.946f,k);
        bearing(h,row,top,13.513f,1.103f,beams);
        for(float t:stations){
            auto p=row.move(t,0);
            column(h,p,y,top+.088f,.193f,beams);
            bracket(h,p,top+.085f,.979f,beams);
        }
        for(int j=0;j<3;j++){
            float w=stations[j+1]-stations[j];
            auto p=row.move(.5f*(stations[j+1]+stations[j]),0);
            if(k>0){
                imprintFret(h,p,top-.955f,w-.298f,j-1);
                if(j!=1)imprintSeat(h,p,y,w-.282f);
            }else if(j!=1)
                fret(h,row.move(j==0?-5.088f:5.088f,0),top-.857f,2.705f,.559f,beams,2);
        }
        if(k<0){
            auto sign=row.move(0,.62f);
            gardenBoard(h,sign,top-.337f,beams,21,2.252f,.532f);
            for(float side:{-1.f,1.f})
                box(h.d,sign.move(side*.741f,-.353f),top-.166f,.123f,.121f,.489f,beams);
        }
    }
    for(float k:{-1.f,1.f}){
        auto flank=f.rotate(pi*.5f*k).move(0,6.565f);
        bearing(h,flank,top,6.228f,1.081f,beams);
        auto wing=f.move(k*9.368f,.988f).rotate(.292f*k);
        quay(h,wing,6.541f,4.707f,y+.019f,true);
        openHall(h,wing,y+.019f,5.671f,3.631f,2.958f,2,1,beams,.846f);
        imprintJoin(h,f,wing,k,y,top);
        woodGuard(h,wing.move(0,1.802f),y,5.623f,.826f,beams);
    }
    imprintBalustrade(h,f.move(0,4.279f),y);
    RoofFinish roof{tile,ridge,beams,1.028f,1.242f};
    roof.sealRidge=true;
    xieshan(h,f,top+.077f,15.778f,8.464f,2.526f,roof,.477f);
    for(int i=-5;i<=5;i++){
        auto a=f.move(1.072f*i,0);
        box(h.d,a,top-.137f,i%2?.067f:.123f,i%2?.041f:.113f,5.855f,dark,47);
    }
    for(int j=-1;j<=1;j++)
        box(h.m,f.move(0,1.973f*j),top-.198f,13.142f,.119f,.152f,beams.shade(.81f));
    h.finish(2100,445,113,34);
    Site southCourt(model);
    // The stele is 21 m north of the viewing pavilion. A short spur joins the three-bend bridge.
    auto st=Frame(f.p+vec2(8.58f,-19.17f),f.u);
    quay(southCourt,st,5.817f,5.771f,1.098f,true);
    walkway(southCourt,{{-463.94f,533.564f},{-458.05f,523.27f},{-449.46f,526.47f},{-441.945f,509.405f}},
        2.689f,1.098f,Rail::Rock);
    trestle(southCourt,{-453.756f,524.87f},st(0,-2.375f),2.145f,1.095f,1.098f,Rail::None);
    walkway(southCourt,{{-436.11f,497.43f},{-433.57f,488.97f},{-428.53f,480.551f}},
        2.676f,1.074f,Rail::Wood);
    southCourt.finish(1100,259,75,21);
    monument(model,st,9,1.098f);
}


void southernHall(Model& model){
    Site center(model);
    Frame a(anchor("nanshu"),{.898f,.441f});
    auto y=baseHeight(a.p)+.141f;
    ledge(center,a,y,6.786f,6.651f,granite,.721f);
    openHall(center,a,y,4.941f,4.841f,3.231f,1,1,beams,1.039f,false,true);
    xieshan(center,a,y+3.271f,7.361f,7.184f,2.004f,{tile,ridge,beams,.759f,.968f},.719f);
    center.finish(1242,285,79,23);

    // Eastern side of the centre island. Keep the north-south road on the western side open.
    Site wing(model);
    auto p=Frame({-398.028f,451.81f},{-.471f,.882f});
    y=1.222f;
    quay(wing,p,20.91f,11.638f,y,true);
    watersideHall(wing,p,y,19.886f,10.677f,6.234f,cedar,true,false);
    auto end=Frame({-416.937f,472.23f},a.u);
    quay(wing,end,12.934f,12.11f,y,true);
    belvedere(wing,end,y,4.843f,6,3.599f,1.172f,2.479f,beams);
    trestle(wing,{-403.78f,460.633f},{-413.27f,468.803f},3.26f,y,y,Rail::Wood);
    wing.finish(1463,292,59,21);
}
void northPavilions(Model& model){
    Site paths(model);
    float level=1.077f;
    // W30086286 / 87 / 88. The middle of the crossing is itself a small pavilion island.
    walkway(paths,{{-401.051f,424.774f},{-391.05f,401.42f}},2.293f,level,Rail::Rock);
    walkway(paths,{{-387.66f,393.75f},{-379.997f,383.656f}},2.282f,level,Rail::Rock);
    auto middle=Frame({-389.087f,397.523f},{.919f,.396f});
    quay(paths,middle,8.811f,9.344f,level+.029f,true);
    belvedere(paths,middle,level+.029f,2.481f,4,3.662f,.948f,2.161f,pine,true);
    for(float k:{-1.f,1.f})stoneRail(paths,middle.rotate(pi*.5f*k).move(0,4.238f),level,9.089f,.721f);
    paths.finish(1139,276,81,23);

    Site zigzag(model);
    // Each point is a break in the deck centreline from W89568414.
    walkway(zigzag,{{-369.55f,358.62f},{-367.03f,352.04f},{-372.79f,349.42f},
        {-370.19f,343.55f},{-380.19f,337.67f},{-379.14f,335.59f},{-384.09f,332.87f},
        {-385.02f,335.13f},{-388.94f,333.37f},{-387.51f,330.3f},{-390.48f,329.06f},
        {-393.44f,327.44f},{-394.67f,330.65f},{-398.61f,328.56f},{-397.68f,325.62f},
        {-404.41f,322.36f},{-401.52f,316.8f},{-404.37f,315.11f},{-402.03f,310.08f},
        {-404.53f,309.24f},{-400.99f,301.7f},{-397.07f,303.31f},{-393.787f,298.247f}},
        1.961f,level,Rail::Low);
    trestle(zigzag,{-390.48f,329.06f},{-385.93f,319.7f},2.485f,level,level,Rail::Rock);
    auto pavilion=Frame(anchor("kaiwang"),{.884f,.468f});
    quay(zigzag,pavilion,6.792f,6.977f,level+.044f,true);
    belvedere(zigzag,pavilion,level+.044f,2.448f,6,3.293f,1.198f,2.326f,beams);
    auto wan=Frame(anchor("wan"),{.916f,.401f});
    ledge(zigzag,wan,level+.095f,8.492f,8.478f,granite,.586f);
    openHall(zigzag,wan,level+.095f,3.68f,3.68f,3.354f,1,1,beams);
    radialRoof(zigzag,wan,4,level+3.46f,2.893f,0,1.769f,{tile,ridge,beams,.634f,.712f});
    for(int j=0;j<4;j++){
        auto p=wan.rotate(j*pi*.5f).move(1.051f,2.961f);
        box(zigzag.m,p,level+2.698f,4.07f,.18f,1.811f,beams);
        box(zigzag.s,p,level+2.84f,4.43f,.18f,2.133f,tile);
        column(zigzag,p.move(1.27f,.474f),level+.095f,level+2.647f,.127f,beams);
    }
    zigzag.finish(1110,272,68,21);
    Site shrine(model);
    auto entrance=Frame({-386.28f,316.39f},wan.u);
    auto sanctuary=Frame({-371.69f,284.92f},wan.u);
    quay(shrine,entrance,13.136f,12.28f,level+.04f,true);
    openHall(shrine,entrance,level+.04f,10.393f,8.312f,3.616f,3,2,pine,1.044f);
    xieshan(shrine,entrance,level+3.654f,12.712f,10.734f,2.418f);
    ledge(shrine,sanctuary,1.282f,16.854f,14.975f,ash,.821f);
    watersideHall(shrine,sanctuary,1.282f,15.75f,13.281f,7.225f,beams);
    shrine.finish(1345,354,72,19);
    Site dock(model);
    // Preserve the eastern crossing and the pier approaches. The separate southwest ferry is
    // supplied by the boat scene and remains free of railings.
    trestle(dock,{-338.72f,460.9f},{-320.73f,464.624f},2.791f,level,level,Rail::Rock);
    for(auto pair:std::initializer_list<std::pair<vec2,vec2>>{
        {{-265.83f,432.14f},{-279.98f,438.93f}},{{-257.21f,450.62f},{-274.33f,452.23f}},
        {{-264.63f,441.76f},{-275.09f,447.21f}},{{-305.54f,291.82f},{-312.47f,305.97f}}})
        trestle(dock,pair.first,pair.second,3.488f,level,level,Rail::None);
    walkway(dock,{{-285.52f,371.58f},{-284.99f,340.64f},{-287.08f,337.29f}},3.129f,level,Rail::None);
    dock.finish(1291,258,47,22);
}

void islands(Model& model){
    moonStone(model,Frame(anchor("west"),{-.31f,.95f}));
    moonStone(model,Frame(anchor("third"),{.743f,-.669f}));
    moonStone(model,Frame(anchor("east"),{.984f,.173f}));
    heartPavilion(model);
    southernHall(model);
    northPavilions(model);
    // The other two lake islands remain distinct. A low double eave identifies Huxinting.
    Site mid(model);
    auto a=Frame({-513.671f,-397.61f},{.978f,-.209f});
    float y=baseHeight(a.p)+.157f;
    ledge(mid,a,y,17.163f,13.889f,ash,.643f);
    openHall(mid,a,y,14.237f,10.711f,3.834f,3,2,beams,1.124f);
    skirt(mid,a,16.674f,13.746f,10.583f,8.743f,y+3.838f,1.934f,
        {tile,ridge,beams,.967f,1.158f});
    box(mid.s,a,y+6.033f,10.784f,3.325f,8.881f,beams);
    for(float k:{-1.f,1.f})screenWall(mid,a.face(0,4.535f*k,k),y+5.56f,10.643f,2.398f,cedar,glass);
    xieshan(mid,a,y+7.839f,13.462f,11.224f,3.127f);
    mid.finish(2364,341,77,24);
}
