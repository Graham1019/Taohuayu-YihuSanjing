// Octagonal courses are specified by their apothem, so the measured side changes do not
// propagate a radius/diameter error into the walkable gallery. Each gallery joins at 45°.
constexpr float octTan=.414213562373095f,octSec=1.082392200292394f;
void octagon(Mesh& mesh,Frame a,float bottom,float top,float lower,float upper,Paint color,int caps=0){
    float angle=atan2f(a.u.y,a.u.x)+pi/8;
    drum(mesh,a.p,bottom,top,lower*octSec,upper*octSec,8,color,caps,angle,false);
}
void octFloor(Site& h,Frame a,float r,float level,float thickness,Paint mat,bool walk=true){
    octagon(h.s,a,level-thickness,level,r,r,mat,3);
    if(walk)for(int j=0;j<4;j++)h.floor(a.rotate(j*pi/4),2*r*octTan,2*r,level);
}
void octBoundary(Site& h,Frame a,float r,float bottom,float top,float radius=.123f){
    for(int i=0;i<8;i++){
        auto f=a.rotate(i*pi/4);
        h.wall(f(-r*octTan,r),f(r*octTan,r),radius,bottom,top);
    }
}

void baochu(Model& model){
    // Seven solid tapering brick storeys, with shallow blind niches and corbelled eaves.
    Site h(model);
    Frame a(anchor("baochu"),{.9848f,.17365f});
    constexpr float y=63;
    auto stone=Paint(0x958674),patinaStone=Paint(0x756e61);
    octFloor(h,a,5.672f,y+.212f,1.851f,ash);
    octFloor(h,a,4.717f,y+.423f,.214f,granite);
    octagon(h.s,a,y+.418f,y+1.637f,4.422f,4.321f,stone,2);
    octagon(h.s,a,y+1.626f,y+1.867f,4.4f,4.427f,patinaStone,2);
    octBoundary(h,a,4.342f,y+.406f,y+2.734f);
    constexpr float levels[]={1.846f,9.273f,14.957f,20.248f,25.191f,29.896f,34.359f,38.637f};
    for(int i=0;i<7;i++){
        float base=y+levels[i],end=y+levels[i+1],height=end-base;
        float r=3.935f-.334f*i,next=r-.259f;
        octagon(h.s,a,base,end-.582f,r,next,stone.shade(.971f+.044f*noise(i)));
        for(int j=0;j<5;j++){
            float z=end-.644f+j*.103f;
            octagon(j==0?h.s:h.m,a,z,z+.119f,next+.072f*j,next+.085f*(j+1),
                j%2?patinaStone:stone,2);
        }
        octagon(h.s,a,end-.534f,end-.107f,next,next+.496f,patinaStone);
        octagon(h.s,a,end-.108f,end+.08f,next+.505f,next-.065f,patinaStone,2);
        for(int j=0;j<8;j++){
            auto p=a.rotate(j*pi/4);
            float side=2*r*octTan,hw=side*(i==0?.202f:.16f);
            float foot=base+height*.238f,top=base+height*.679f;
            auto atWall=[&](float x,float z,float d){return p(x,z,r-.259f*(z-base)/(height-.582f)+d);};
            face(h.m,atWall(-hw,foot,.031f),atWall(hw,foot,.031f),atWall(hw,top,.031f),
                atWall(-hw,top,.031f),shadow);
            for(float k:{-1.f,1.f}){
                beam(h.m,atWall(k*hw,foot,.053f),atWall(k*hw,top,.053f),.129f,.141f,stone.shade(1.06f));
                beam(h.d,atWall(0,top+hw,.021f),atWall(k*hw*1.22f,top,.05f),.149f,.123f,patinaStone);
            }
            beam(h.m,atWall(-hw,top,.08f),atWall(hw,top,.08f),.155f,.141f,stone.shade(1.04f));
            beam(h.d,atWall(-hw-.17f,foot,.12f),atWall(hw+.17f,foot,.12f),.238f,.121f,patinaStone);
            for(float k:{-.5f,0.f,.5f})
                beam(h.d,atWall(k*hw,foot,.075f),atWall(k*hw,top,.075f),.053f,.051f,ash,51);
            // Courses sit proud of the tapered shaft. The corner pilasters are continuous.
            beam(h.m,atWall(r*octTan,base,.01f),atWall(next*octTan,end-.533f,.014f),.116f,.167f,patinaStone);
            int courses=int((height-.592f)/.186f);
            for(int k=1;k<courses;k++){
                float z=base+k*.186f;
                float s=(r-.259f*(z-base)/(height-.582f))*octTan;
                auto panel=[&](float l,float r){
                    face(h.d,atWall(l,z,.012f),atWall(r,z,.012f),atWall(r,z+.016f,.012f),
                        atWall(l,z+.016f,.012f),patinaStone);
                };
                if(z>foot&&z<top){panel(-s,-hw);panel(hw,s);}
                else panel(-s,s);
            }
        }
    }
    octagon(h.s,a,y+38.617f,y+39.971f,1.907f,.379f,patinaStone,2);
    lathe(h.s,a.p,y+39.866f,1,10,bronze,{{0,.424f},{1.115f,.267f},{3.746f,.147f},
        {4.419f,.128f},{4.691f,.217f},{5.434f,.028f}});
    for(int k=0;k<6;k++){
        float t=103.91f+.373f*k,r=.462f-.038f*k;
        drum(h.m,a.p,t,t+.139f,r,r*.875f,10,bronze,3);
    }
    h.finish(13500,3000,129,31);
}

void causewayAtSunset(Model& model){
    // W1465334694, the reed-edged walk, its single raised middle section and the spur to Xiying.
    Site h(model);
    vec2 junction(497.09f,1036.17f);
    auto p=Frame(anchor("xiying"),junction-anchor("xiying"));
    float y=.942f;
    float faceAngle=atan2f(p.u.y,p.u.x)+pi/8;
    drum(h.s,p.p,y-.395f,y,4.423f,4.419f,8,ash,3,faceAngle,false);
    h.floor(p,7.747f,7.747f,y);
    for(int j=0;j<8;j++){
        auto a=p.rotate(j*pi/4);
        auto corner=a.move(-1.124f,2.713f);
        box(h.s,corner,y*.5f-.157f,.374f,y+.241f,.369f,shadow);
        box(h.d,corner,.112f,.404f,.32f,.4f,moss,31);
        if(j!=6)woodGuard(h,a.move(0,2.713f),y,2.244f,.729f,beams,true);
    }
    // The 2025 conservation notice identifies an eight-post timber pavilion.
    belvedere(h,p,y,2.713f,8,3.401f,1.338f,2.773f,beams,false,true,true);
    for(int j=0;j<8;j++){
        auto a=p.rotate(j*pi/4);
        pendant(h,a(.842f,2.733f),3.937f,.482f,false);
    }
    vec2 start(499.64f,1070.51f),end(512.9f,1100.95f);
    vec2 axis=glm::normalize(end-start);
    auto center=start+axis*14.02f;
    auto first=center-axis*5.22f,last=center+axis*5.22f;
    gardenWalk(h,{{{501.97f,1023.81f},2.574f},{junction,2.574f},
        {{498.42f,1044.09f},2.574f},{{500.63f,1051.48f},2.574f},
        {{503.72f,1053.36f},2.574f},{{506.56f,1056.84f},2.574f},
        {start,2.655f},{first,2.698f},{last,2.698f},{end,2.684f},
        {{512.23f,1106.83f},2.586f},{{510.87f,1109.71f},2.586f},
        {{508.74f,1125.13f},2.586f},{{510.98f,1126.77f},2.586f}},
        y,GardenStone::Sunset,7,&p);
    stoneBridge(h,{center,axis,10.44f,2.698f,4.07f,y},-1,1.892f,0,GardenStone::Sunset);
    h.finish(2450,410,93,31);
}

void southStairs(Model& model,Frame f){
    Site h(model);
    float low=6.848f,high=40.198f;
    // Stone stairs either side of the two metal flights, rising on the south axis of Xizhao Hill.
    stairs(h,f(0,90),f(0,35),low,high,2.97f,Paint(0x67686a,Bronze),false);
    for(float k:{-1.f,1.f}){
        stairs(h,f(3.632f*k,90),f(3.632f*k,35),low,high,3.614f,ash);
        for(float x:{.058f,1.63f,5.57f}){
            auto p=f(x*k,low,90),q=f(x*k,high,35);
            auto rim=x<2?ink:granite;
            plank(h.s,p+up*.516f,q+up*.516f,.102f,.979f,x<2?Paint(0x596366,Glass):rim);
            plank(h.m,p+up*1.057f,q+up*1.057f,.173f,.127f,rim);
            for(int j=0;j<=24;j++){
                auto v=glm::mix(p,q,j/24.f);
                box(h.m,Frame(xz(v),f.u),v.y+.602f,.138f,1.227f,.144f,rim,31);
            }
            h.wall(xz(p),xz(q),.121f,low-.11f,high+1.08f);
        }
    }
    ledge(h,f.move(0,31.615f),high,18.771f,7.212f,granite,.538f);
    ledge(h,f.move(0,91.63f),low,13.033f,3.445f,granite,.439f);
    stairs(h,f(0,98.5f),f(0,93.3f),6.289f,low,10.72f,granite);
    for(float k:{-1.f,1.f}){
        auto p=f.move(k*7.32f,31.24f);
        ironLight(h,p,high,3.95f,true);
        h.wall(p.p,p.p,.126f,high,high+4);
    }
    h.finish(2490,615,109,26);
}

// A seam follows each arris of the octagon, with two inset stone bands in the
// paving. Each voussoir is an actual trapezoid, so the joints survive oblique views.
void towerPaving(Site& h,Frame side,float y,int sector){
    constexpr float edges[]={15.57f,16.324f,16.738f,17.758f,18.826f,19.894f,20.971f,
        22.017f,23.094f,24.171f,25.248f,25.661f,26.712f,27.407f};
    const Paint field(0xb1a08c),stripe(0x7c7971),inside(0xbdb6a8),copper(0x82725a,Bronze);
    auto point=[&](float r,float t,float d=0){
        return side((2*t-1)*r*octTan,y+.031f+d,r);
    };
    for(int row=0;row<13;row++){
        float r=edges[row]+.012f,q=edges[row+1]-.012f;
        bool band=row==1||row==10;
        int nx=band?18:14;
        for(int j=0;j<nx;j++){
            float x=(j+.01f)/nx,t=(j+.99f)/nx;
            auto base=band?stripe:(row==0||row==12||j==0||j+1==nx)?inside:field;
            auto mat=base.shade(.944f+.104f*noise(387*sector+row*24+j));
            face(h.m,point(r,x),point(q,x),point(q,t),point(r,t),mat);
            if(!band)continue;
            // Brass lozenges are nearly flush with the threshold, and only visible close up.
            float u=(x+t)*.5f,v=(r+q)*.5f,du=.14f/(v*octTan);
            face(h.d,point(v,u-du,.007f),point(v+.106f,u,.007f),point(v,u+du,.007f),
                point(v-.106f,u,.007f),copper);
        }
    }
    for(float r:{16.273f,16.777f,25.188f,25.695f})
        plank(h.m,point(r,0,.005f),point(r,1,.005f),.085f,.014f,stripe,16);
    for(float u:{0.f,.07143f,.92857f})
        plank(h.m,point(15.617f,u,.011f),point(27.264f,u,.011f),u==0?.169f:.088f,.016f,stripe,16);
    // Low bronze lamps and corner finials stand on the parapet, leaving the stair clear.
    auto p=side.move(-27.464f*octTan,27.464f).rotate(pi/8);
    box(h.m,p,y+.545f,.592f,1.085f,.574f,inside);
    box(h.d,p,y+1.076f,.661f,.117f,.644f,granite);
    lathe(h.m,p.p,y+1.124f,1,8,copper,{{0,.216f},{.081f,.23f},{.147f,.161f},
        {.382f,.089f},{.435f,.139f},{.503f,.251f}},2,pi/8,false);
    drum(h.m,p.p,y+1.629f,y+2.003f,.221f,.268f,8,lamp,0,pi/8,false);
    lathe(h.m,p.p,y+1.99f,1,8,bronze,{{0,.32f},{.049f,.324f},{.168f,.137f},
         {.264f,.06f},{.312f,.057f}},3,pi/8,false);
    for(int j=0;j<8;j++){
        auto q=unit(pi/8+j*pi/4);
        cord(h.d,at(p.p+.222f*q,y+1.61f),at(p.p+.276f*q,y+2.003f),.018f,copper,4);
    }
}

void museumBay(Site& h,Frame f,float y,int j){
    const Paint copper(0x66412e,Bronze),osmanthus(0x7c5536,Timber);
    // Concentric ceiling coffers and the cast fittings for the exhibit lights.
    for(int i=0;i<5;i++){
        float r=5.579f+i*4.624f;
        auto p=f.move(0,r);
        box(h.m,p,48.772f,r*octTan*2,.868f,.404f,osmanthus);
        box(h.m,p,48.354f,r*octTan*2,.122f,.472f,copper);
        if(i==0)continue;
        for(float u:{-.658f,0.f,.658f}){
            auto v=p.move(r*octTan*u,0);
            drum(h.d,v.p,48.184f,48.321f,.181f,.127f,8,copper,1);
            drum(h.m,v.p,48.146f,48.191f,.138f,.132f,9,lamp,1);
        }
    }
    for(int i=-2;i<=1;i++){
        float t=i*.5f*octTan;
        auto a=f(5.338f*t,48.697f,5.338f),b=f(27.38f*t,48.697f,27.38f);
        plank(h.m,a,b,.173f,.488f,osmanthus);
    }
    // Directional strips trace the visitor path without obscuring the old brick courses.
    for(float r:{13.77f,14.063f,19.458f,19.676f,25.924f}){
        auto p=f.move(0,r);
        box(h.m,p,y+.014f,2*r*octTan,.024f,.139f,r<14||r>25?copper:ash,31);
    }
    if(j!=0)for(float k:{-1.f,1.f}){
        auto wall=f.move(5.533f*k,27.038f);
        box(h.m,wall,43.212f,7.153f,4.626f,.313f,osmanthus);
        box(h.m,wall.move(0,-.173f),43.219f,6.844f,4.304f,.144f,Paint(0x8b7c65,Wall));
        for(int i=0;i<9;i++){
            auto p=wall.move((i-4)*.738f,-.27f);
            box(h.d,p,43.252f,.055f,4.307f,.082f,copper);
            box(h.d,p,45.262f,.651f,.073f,.117f,Paint(0x75604b,Lantern));
        }
    }
    // A stepped, partly collapsed masonry skin faces the rail. Its open gaps
    // make the inner octagonal foundation legible.
    auto random=[&](int i){return noise(1647*j+i);};
    for(int row=0;row<13;row++){
        float z=11.238f-.161f*(row/4);
        float dx=2*octTan*z/16;
        for(int i=0;i<16;i++){
            if(row>3+9*random(i/3))continue;
            float x=dx*(i-7.5f+(row%2==0?.26f:-.22f));
            float depth=z+.085f*random(row*149+i);
            float yaw=.035f*(random(i*23+row)-.5f);
            auto block=f.move(x,depth).rotate(yaw);
            float tint=.68f+.475f*random(row*27+i);
            box(h.d,block,y+.101f+row*.207f,dx-.013f,.201f,.468f,
                Paint(0x905f46).shade(tint),31);
        }
    }
    for(int i=0;i<8;i++){
        float x=i*.91f-3.19f;
        auto p=f.move(x,4.042f);
        float height=.612f+1.29f*random(42+i);
        box(h.m,p,y+.5f*height,.943f,height,1.655f,Paint(0x885640));
        box(h.d,p.move(.233f,.102f).rotate(.128f),y+height+.092f,.567f,.189f,.449f,Paint(0x966349));
    }
    auto p=f.move(0,13.521f);
    box(h.m,p,y+.946f,11.087f,.067f,.181f,brass);
    box(h.d,p.move(0,.083f),y+.894f,11.069f,.047f,.052f,Paint(0xcd8845,Lantern),3);
}

void platform(Model& model,Frame f){
    Site h(model);
    const Paint wall(0xafa99b),stone(0xcac6b9),trim(0x857d73);
    constexpr float low=40.19f,top=49.85f;
    octFloor(h,f,28.258f,low,.855f,slate);
    octFloor(h,f,27.88f,top,.669f,granite);
    for(int i=0;i<8;i++){
        auto side=f.rotate(i*pi/4);
        towerPaving(h,side,top,i);
        float span=27.671f*octTan*2;
        auto a=side.move(0,27.671f);
        auto wallBay=[&](float x,float width){
            auto p=a.move(x,0);
            box(h.s,p,44.779f,width,9.36f,.921f,wall,15);
            for(float ht:{40.45f,43.184f,47.982f}){
                box(h.m,p.move(0,.318f),ht,width,.261f,.509f,stone);
            }
            for(int k=1;k<13;k++)box(h.d,p.move(0,.448f),40.2f+k*.682f,width,.031f,.06f,trim,1);
            int bays=std::max(1,int(width/3.69f));
            for(int k=0;k<bays;k++){
                float u=width*((k+.5f)/bays-.5f);
                auto vent=p.move(u,.47f);
                box(h.m,vent,46.89f,1.501f,.709f,.091f,shadow);
                for(int j=0;j<4;j++)
                    box(h.d,vent.move(0,.064f),46.642f+j*.153f,1.541f,.054f,.086f,trim);
            }
            h.wall(p(-width*.5f,0),p(width*.5f,0),.467f,low-.446f,top-.396f);
        };
        if(i==0){
            for(float k:{-1.f,1.f}){
                float dx=span*.5f-4.22f;
                wallBay(k*(4.22f+dx*.5f),dx);
                for(float u:{1.923f,4.07f}){
                    auto p=a.move(k*u,.182f);
                    column(h,p,low,45.447f,.263f,ash,true);
                    bracket(h,p,45.159f,1.026f,cedar);
                }
            }
            box(h.s,a,47.166f,8.557f,4.395f,.972f,stone);
            box(h.m,a.move(0,.533f),45.327f,9.79f,.61f,1.13f,granite);
            box(h.m,a.move(0,.633f),45.773f,10.846f,.337f,1.283f,stone);
            inscription(h,a.move(0,1.364f),46.785f,3.96f,1.071f,17,Paint(0x35475a,Lacquer));
        }else wallBay(0,span);
        for(float ht:{48.346f,48.87f,49.42f}){
            float w=ht>49?1.83f:1.33f;
            box(h.s,a.move(0,.126f),ht,span+.753f,.35f,w,ht>49?stone:ash);
        }
        if(i==2||i==6){
            float access=i==2?1.f:-1.f;
            // Connection to both outer flights at the top terrace.
            auto p=side.move(access*9.233f,29.363f);
            ledge(h,p,top,4.463f,4.467f,granite,.57f);
            stoneRail(h,a.move(-access*2.224f,-.193f),top,span-4.54f,.996f,false);
            stairs(h,side(-access*10.649f,29.785f),side(access*7.04f,29.785f),
                baseHeight(side(-access*10.649f,29.785f))+.091f,top,3.195f,granite);
            // The stair landing is open only to the terrace and down the flight.
            stoneRail(h,side.move(access*9.211f,31.393f),top,4.51f,.974f,false);
            stoneRail(h,side.move(access*11.357f,29.53f).rotate(pi*.5f),top,3.91f,.974f,false);
            auto p0=side(-access*10.649f,29.785f),p1=side(access*7.04f,29.785f);
            float bottom=baseHeight(p0)+.091f;
            for(float k:{-1.f,1.f}){
                auto lateral=side.v*k*1.577f;
                auto begin=at(p0+lateral,bottom),end=at(p1+lateral,top);
                plank(h.m,begin+.915f*up,end+.915f*up,.19f,.147f,stone);
                for(int j=0;j<=16;j++){
                    auto v=glm::mix(begin,end,j/16.f);
                    box(h.m,Frame(xz(v),side.u),v.y+.479f,.181f,1.041f,.183f,granite);
                }
                h.wall(xz(begin),xz(end),.112f,bottom,top+1);
            }
            for(int j=0;j<6;j++){
                float t=j/6.f;
                auto v=side.move(access*(-10.549f+t*17.605f),29.81f);
                float level=ground(v.p)-.322f;
                float height=std::max(.127f,(top-40.2f)*t+40.05f-level);
                box(h.m,v,level+.5f*height,.389f,height,2.86f,wall,15);
            }
        }else stoneRail(h,a.move(0,-.167f),top,span,.998f,false);
    }
    h.roof(f,52,52,49.42f);
    // Remains of the old masonry tower are interpreted inside the protective plinth.
    // Rings are intentionally incomplete. The public walk and the protected area never intersect.
    for(int j=0;j<8;j++){
        auto faceFrame=f.rotate(j*pi/4);
        museumBay(h,faceFrame,low,j);
        auto guard=faceFrame.move(0,13.466f);
        woodGuard(h,guard,low,11.141f,.943f,dark);
        for(int i=0;i<9;i++){
            auto rib=faceFrame.move((i-4.f)*1.027f,9.91f);
            float ht=.82f+2.034f*noise(18*j+i);
            box(h.m,rib,low+.5f*ht,1.076f,ht,2.231f,Paint(0x8c674f),31);
            for(int k=0;k<3;k++){
                auto c=rib.move(noise(13*i+k)-.5f,noise(71*i+k)-.5f).rotate(.182f*k);
                box(h.d,c,low+ht+.165f*k,.777f,.179f,.429f,Paint(0x906349).shade(.84f+.237f*noise(k+i)));
            }
        }
        auto p=faceFrame.move(-8.11f,19.568f);
        column(h,p,low,49.42f,.323f,Paint(0x918273),true,true);
        bracket(h,p,48.355f,2.215f,beams,true);
        pendant(h,p(0,-1.17f),47.635f,.796f,false);
    }
    h.finish(6811,588,112,25);
}


void brassSpire(Model& model,Frame a){
    Site h(model);
    constexpr float y=95.55f;
    const Paint gilt(0xe2b04f,Gold),oxide(0x977032,Bronze);
    lathe(h.s,a.p,y,1,16,gilt,{{-.35f,2.027f},{.07f,2.303f},{.45f,2.164f},{.675f,1.844f},
        {1.061f,1.91f},{1.166f,1.802f},{1.419f,1.441f},{1.746f,1.71f},{2.014f,1.418f},
        {2.36f,1.204f},{2.603f,1.419f},{3.138f,1.064f},{7.629f,.726f},{8.336f,.631f}});
    for(int i=0;i<9;i++){
        float ht=y+3.221f+.575f*i;
        float r=1.339f-.058f*i;
        drum(h.s,a.p,ht-.133f,ht+.073f,r,r*.964f,16,gilt,3);
        drum(h.m,a.p,ht+.083f,ht+.226f,r*.937f,r*.731f,16,oxide,2);
    }
    lathe(h.s,a.p,y,1,14,gilt,{{8.037f,.682f},{8.327f,1.535f},{8.671f,1.354f},{8.861f,.836f},
        {9.124f,.354f},{9.313f,.586f},{9.622f,.396f},{12.128f,.181f},{12.327f,.349f},
        {12.445f,.195f},{14.62f,.124f},{15.1f,.259f},{15.338f,.154f},{16.1f,.052f}});
    for(int i=0;i<8;i++){
        auto f=a.rotate(i*pi*.25f);
        auto p=f(0,y+9.55f,.264f);
        for(int j=1;j<=9;j++){
            float t=j/9.f;
            auto q=f(0,y+9.55f+2.587f*t,.26f+.424f*sinf(pi*t));
            cord(h.m,p,q,.074f,gilt,5);
            p=q;
        }
        auto ridge=f.rotate(pi/8);
        // Slender chains connect the spire collar to the eight lifted corner ridges.
        auto pos=[&](float t){return ridge(0,y+8.311f-t*15.547f-sinf(pi*t)*.926f,1.353f+11.638f*t);};
        for(int j=0;j<10;j++)cord(h.m,pos(j*.1f),pos((j+1)*.1f),.032f,bronze,4);
    }
    h.finish(14500,1139,87,24);
}

void pagodaLevel(Model& model,Frame a,int i){
    constexpr float levels[]={49.85f,61.49f,68.933f,76.041f,82.88f,95.55f};
    constexpr float eaves[]={55.24f,65.523f,72.86f,79.88f,86.874f};
    constexpr float roofs[]={17.645f,14.034f,13.475f,12.694f,12.159f};
    constexpr float galleries[]={15.371f,12.031f,11.633f,11.053f,10.582f};
    constexpr float walls[]={12.011f,9.404f,8.963f,8.572f,7.905f};
    const Paint copper(0x743c2e,Lacquer),copperShade(0x422621,Lacquer),jade(0x47706b,Bronze);
    const Paint blueTile(0x313e48,Tile),blueRidge(0x494e51,Tile),oiled(0xa75940,Lacquer);
    Site h(model);
    float y=levels[i],top=levels[i+1],eave=eaves[i],roof=roofs[i],r=walls[i],g=galleries[i];
    bool base=i==0,last=i==4;

    octFloor(h,a,g+.22f,y,base?.427f:.594f,base?granite:Paint(0x636259,Stone),!base);
    octagon(h.s,a,y,eave+.384f,r-.061f,r-.123f,Paint(0x502f26,Lacquer),last?2:0);
    octBoundary(h,a,r,y,top);
    if(!last){
        float g2=galleries[i+1];
        octagon(h.s,a,eave+.403f,eave+.756f,r+.285f,r+.178f,copperShade);
        float reveal=base?eave+3.956f:eave+1.386f;
        octagon(h.s,a,eave+.749f,reveal,r+.196f,r+.164f,copperShade);
        octagon(h.s,a,reveal,top-.998f,r+.164f,r+.141f,ivory.shade(.644f));
        octagon(h.s,a,top-1.267f,top-.61f,g2-.901f,g2+.173f,copper);
        octagon(h.s,a,top-.941f,top-.866f,g2-.137f,g2-.096f,Paint(0xb28a54,Lantern));
    }
    float soffit=eave-.243f;
    // The gallery ceiling runs from the enclosure to the outer purlin. Without
    // this underside a view from the terrace looks through into the attic.
    octagon(h.m,a,soffit+.044f,soffit+.119f,g+.539f,g+.749f,copperShade,1);
    octagon(h.m,a,soffit-.021f,eave+.231f,g+.473f,g+.476f,copper);
    octagon(h.m,a,eave+.169f,eave+.206f,g+.488f,g+.487f,brass);
    auto finish=RoofFinish{blueTile,blueRidge,copper,(base?.926f:.697f),base?1.684f:1.487f,true,true};
    radialRoof(h,a,8,eave,roof,last?1.927f:r-.023f,last?top-eave:base?4.157f:1.568f,finish);
    if(last)octagon(h.s,a,eave+.155f,eave+.359f,r+.584f,r+.323f,copperShade,2);
    for(int j=0;j<8;j++){
        auto b=a.rotate(j*pi/4);
        auto guard=b.move(0,g);
        auto gallery=b.move(0,g-.439f);
        float width=2*(g-.439f)*octTan;
        float facade=2*r*octTan;
        // White upstands under the galleries, black bronze handrail above.
        if(!base){
            box(h.s,guard,y+.276f,2*g*octTan,.596f,.136f,granite.shade(1.1f));
            box(h.m,guard,y+.498f,2*g*octTan,.093f,.179f,marble);
            box(h.s,guard,y+1.018f,2*g*octTan,.119f,.111f,blueRidge);
            h.wall(guard(-g*octTan,0),guard(g*octTan,0),.073f,y,y+1.069f);
            for(int k=0;k<6;k++){
                auto p=guard.move(2*g*octTan*(k/6.f-.5f),0);
                box(h.m,p,y+.587f,.16f,1.183f,.16f,blueRidge);
                drum(h.d,p.p,y+1.152f,y+1.241f,.127f,.041f,8,brass,2);
                auto turn=p.move(g*octTan/6,0);
                box(h.d,turn,y+.314f,g*octTan/3-.235f,.269f,.15f,ash);
            }
        }
        bearing(h,gallery,soffit,width+.115f,1.127f,copper,true);
        if(!last){
            float t=top-(base?1.682f:1.511f);
            float width=2*(r+.191f)*octTan;
            for(int k=-4;k<=4;k++){
                auto p=b.move(k*width/9,r+.191f);
                box(h.m,p,t,.195f,1.518f,.207f,copper,15);
                box(h.d,p.move(0,.096f),t+.224f,.364f,.237f,.337f,brass);
            }
        }
        if(base||last){
            for(int n=-6;n<6;n++){
                float t=n/6.f*octTan;
                plank(h.d,b(t*r,soffit+.018f,r),b(t*g,soffit+.018f,g),.117f,.157f,teak);
            }
        }
        for(int k=0;k<3;k++){
            float t=float(k)/3-.5f;
            auto p=gallery.move(width*t,0);
            column(h,p,y,soffit,base?.244f:.201f,copper,false,false,true);
            bracket(h,p,soffit+.074f,base?1.397f:1.165f,copper,true);
            bracket(h,p.move(width/6,0),soffit+.085f,.862f,jade);
            box(h.d,p.move(0,.134f),soffit-.431f,.384f,.197f,.272f,oiled);
            box(h.d,p.move(0,.276f),soffit-.34f,.357f,.062f,.046f,gold);
            if(!last){
                auto crown=b.move(2*galleries[i+1]*octTan*t,galleries[i+1]-.211f);
                bracket(h,crown,top-.603f,1.171f,copper,false);
            }
            // Amber grilles behind projecting pillars light both the gallery and the lakeside silhouette.
            auto room=b.move(facade*(t+1.f/6.f),r+.166f);
            float opening=facade/3-.173f;
            box(h.s,room,y+(eave-y)*.457f,opening,(eave-y)*.708f,.107f,
                Paint(k==1?0xb29a77:0x9c8060,Window),3);
            box(h.m,room.move(0,.051f),y+.352f,opening,.684f,.099f,teak,3);
            for(float x:{-.486f,-.307f,0.f,.307f,.486f})
                box(h.m,room.move(x*opening,.072f),y+(eave-y)*.461f,.074f,(eave-y)*.744f,.097f,copperShade,15);
            for(int l=0;l<3;l++)box(h.d,room.move(0,.098f),y+.756f+(eave-y)*.21f*l,opening,.052f,.086f,copper);
            if(last||base)fret(h,room.move(0,.131f),eave-.998f,opening,.454f,copperShade,1);
        }
        if(base&&j%2==0){
            auto sign=gallery.move(0,.291f);
            box(h.m,sign,eave-1.165f,4.347f,1.556f,.234f,brass);
            inscription(h,sign.move(0,.119f),eave-1.165f,4.099f,1.32f,17,Paint(0x263d52,Lacquer));
        }
        if(base||last)for(float k:{-1.f,1.f})pendant(h,gallery(k*width*.311f,0),eave-.892f,.612f,false);
        for(int k=0;k<9;k++){
            float t=float(k)/9-.5f;
            auto p=gallery.move(width*t,.709f);
            box(h.d,p,soffit-.017f,.256f,.148f,.686f,copper,31);
            box(h.d,p.move(0,.34f),soffit-.015f,.204f,.131f,.064f,brass,15);
        }
    }
    h.finish(14500,694,base||last?112:44,24);

}
void towers(Model& model){
    baochu(model);
    causewayAtSunset(model);
    Frame a(anchor("leifeng"));
    southStairs(model,a);
    platform(model,a);
    for(int i=0;i<5;i++)pagodaLevel(model,a,i);
    brassSpire(model,a);
    Frame marker(a(-80.f,0),{-.964f,-.265f});
    monument(model,marker,6,baseHeight(marker.p)+.11f);
}
