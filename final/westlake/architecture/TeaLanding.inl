// Four dark rounds and folded shades are visible on the pale waterside
// platform in the 2023 nadir photograph. The cups and bentwood joinery are
// interpretation, kept local to the terrace and out of the central passage.
void lotusSeat(Site& h,Frame p,float y,Paint wood){
    const Paint iron(0x313327,Bronze);
    auto atSeat=[&](float x,float Y,float z){return p(x,y+Y,z);};
    drum(h.m,p.p,y+.409f,y+.451f,.209f,.214f,12,wood,3);
    drum(h.d,p.p,y+.451f,y+.463f,.212f,.193f,12,wood.shade(1.076f),2);
    for(float side:{-1.f,1.f}){
        for(float k:{-1.f,1.f}){
            auto foot=atSeat(.157f*side,.013f,.167f*k);
            auto post=atSeat(.125f*side,.418f,.123f*k);
            beam(h.m,foot,post,.034f,.038f,wood);
            tube(h.f,foot-up*.013f,foot+up*.023f,.024f,.021f,6,iron,3);
        }
        beam(h.d,atSeat(.14f*side,.201f,-.144f),atSeat(.14f*side,.201f,.145f),
            .027f,.028f,wood,51);
    }
    // The back rail is curved in plan. Its two ends return down to the seat.
    auto arc=[&](float t,float height){
        float f=t*1.344f;
        return atSeat(sinf(f)*(.205f+.014f*height),
            .454f+height*(.394f-.149f*t*t),cosf(f)*(.189f+height*.047f)-.006f);
    };
    for(int j=-4;j<=4;j++){
        float t=j*.25f;
        bool end=std::abs(j)==4;
        if(end||j%2==0)
            tube(h.m,arc(t,0),arc(t,1),end?.018f:.013f,end?.019f:.011f,5,wood);
        else beam(h.d,arc(t,0),arc(t,1),.014f,.017f,wood);
        if(j==4)continue;
        tube(h.m,arc(t,1),arc(t+.25f,1),.022f,.022f,6,wood,3);
        tube(h.d,arc(t,.79f),arc(t+.25f,.79f),.009f,.009f,5,wood.shade(1.225f));
    }
    h.wall(p.p,p.p,.232f,y,y+.856f);
}

void lotusShade(Site& h,Frame p,float y,Paint cloth){
    const Paint pole(0x514638,Timber),foot(0x46463f,Bronze);
    box(h.m,p,y+.043f,.412f,.083f,.423f,foot);
    drum(h.m,p.p,y+.062f,y+.237f,.069f,.042f,9,foot,2);
    drum(h.m,p.p,y+.17f,y+2.372f,.023f,.019f,8,pole,2);
    constexpr int n=24;
    auto point=[&](int j,int row){
        float theta=tau*(j%n)/n+.027f*row;
        float fold=j%3==0?.77f:(j%3==1?1.085f:1.01f);
        float ys[]={1.023f,1.166f,1.672f,1.758f,2.062f,2.319f};
        float rs[]={.187f,.171f,.103f,.089f,.076f,.034f};
        float radius=rs[row]*fold;
        float hem=ys[row]+(row==0?(.063f*cosf(8*theta)+.023f*sinf(3*theta)):0);
        return p(radius*cosf(theta),y+hem,radius*sinf(theta));
    };
    for(int i=0;i<n;i++){
        float l=i%3==0?.671f:i%3==1?1.013f:.898f;
        for(int j=0;j<5;j++)
            face(h.m,point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1),
                cloth.shade(l),j==0?.721f:.968f,1);
        if(i%3==1)tube(h.d,point(i,0),point(i,1),.009f,.007f,5,pole,1);
    }
    drum(h.d,p.p,y+1.687f,y+1.747f,.112f,.106f,14,cloth.shade(.6f),3);
    drum(h.m,p.p,y+2.295f,y+2.334f,.049f,.038f,10,foot,2);
    h.wall(p.p,p.p,.185f,y,y+2.381f);
}

void lotusTray(Site& h,Frame p,float y,Paint clay){
    const Paint ware(0x95ada1,Ceramic),tea(0x775529,Bronze),wood(0x916c47,Timber);
    box(h.d,p,y+.009f,.392f,.018f,.247f,wood);
    for(float s:{-1.f,1.f}){
        box(h.f,p.move(s*.189f,0),y+.019f,.014f,.023f,.247f,wood);
        box(h.f,p.move(0,s*.117f),y+.019f,.369f,.023f,.014f,wood);
        auto cup=p.move(.103f,s*.061f);
        lathe(h.f,cup.p,y+.018f,1,10,ware,{{0,.021f},{.012f,.026f},
            {.033f,.038f},{.041f,.039f},{.042f,.036f},{.009f,.022f}},1);
        drum(h.f,cup.p,y+.048f,y+.052f,.031f,.033f,10,tea,2);
    }
    auto pot=p.move(-.052f,0);
    float z=y+.018f;
    lathe(h.d,pot.p,z,1,12,clay,{{0,.041f},{.019f,.062f},{.048f,.067f},
        {.074f,.054f},{.084f,.038f},{.089f,.048f},{.101f,.023f},{.111f,.011f},
        {.12f,.014f},{.124f,.009f}},2);
    tube(h.f,pot(.042f,z+.04f,0),pot(.083f,z+.058f,0),.021f,.013f,8,clay);
    tube(h.f,pot(.083f,z+.058f,0),pot(.107f,z+.099f,0),.013f,.01f,8,clay,2);
    auto handle=[&](float t){
        return pot(-.043f-.063f*sinf(t*pi),z+.061f+.036f*cosf(t*pi),0);
    };
    for(int i=0;i<7;i++)tube(h.f,handle(i/7.f),handle((i+1)/7.f),.009f,.009f,6,clay);
}

void teaLanding(Site& h,Frame a,float y){
    const Paint walnut(0x453b31,Timber),iron(0x30332c,Bronze),weathered(0x555249,Timber);
    constexpr float x[]={7.184f,9.731f,12.229f,14.734f};
    constexpr float shades[]={6.019f,10.946f,13.496f,16.677f};
    for(int i=0;i<4;i++){
        auto p=a.move(x[i],3.584f+.044f*i).rotate(i==3?0.f:.16f*(noise(i+7)-.41f));
        drum(h.m,p.p,y+.677f,y+.746f,.397f,.406f,16,walnut,3);
        drum(h.d,p.p,y+.746f,y+.759f,.405f,.388f,16,weathered,2);
        drum(h.m,p.p,y+.045f,y+.677f,.051f,.043f,8,iron,1);
        h.wall(p.p,p.p,.403f,y,y+.762f);
        for(int j=0;j<4;j++){
            auto row=p.rotate(j*.5f*pi);
            beam(h.m,row(0,y+.108f,0),row(0,y+.031f,.288f),.041f,.047f,iron);
            beam(h.d,row(0,y+.523f,0),row(0,y+.69f,.264f),.031f,.028f,iron);
            float dis=.673f+.042f*noise(i*162+j);
            auto seat=row.move(.066f*(noise(i*23+j)-.5f),dis).rotate(.282f*(noise(i*8+j)-.5f));
            lotusSeat(h,seat,y,walnut.shade(.894f+.175f*noise(j*113+i)));
        }
        auto mast=a.move(shades[i],3.668f+.102f*(i%2));
        lotusShade(h,mast,y,Paint(i==3?0x62705c:0xc4c1aa,Wall));
        if(i%2==0)lotusTray(h,p.rotate(i==0?.13f:-.431f),y+.759f,
            Paint(i==0?0x9b5539:0x805239,Ceramic));
    }
}
