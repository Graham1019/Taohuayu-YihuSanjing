// Yingxun Ge, Qūyuàn. The gilt line is a frame with a real opening.
// A full gold plate directly under the lettering was less than one depth
// buffer increment away in the 150 mm sightline, even at normal incidence.
void gardenBoard(Site& h,Frame a,float y,Paint wood,int id,float w,float H){
    const Paint lacquer(0x241e18,Lacquer),gilt(0xa7844c,Gold);
    box(h.m,a,y,w+.099f,H+.099f,.098f,lacquer,62);
    inscription(h,a,y,w,H,id,Paint(0x201d19),false,.049f);
    for(float k:{-1.f,1.f}){
        box(h.m,a.move(0,.051f),y+k*(H*.5f+.009f),w+.035f,.018f,.013f,gilt);
        box(h.m,a.move(k*(w*.5f+.009f),.051f),y,.018f,H,.013f,gilt);
        box(h.m,a.move(0,.058f),y+k*(H*.5f+.0335f),w+.099f,.031f,.033f,lacquer);
        box(h.m,a.move(k*(w*.5f+.0335f),.058f),y,.031f,H+.035f,.033f,lacquer);
        float hanger=.329f*w*k;
        auto support=a.move(hanger,-.079f);
        box(h.m,support,y+.199f,.087f,.461f,.103f,wood);
        box(h.m,support.move(0,-.06f),y+.384f,.139f,.122f,.224f,wood);
        box(h.f,a.move(hanger,.068f),y+H*.5f+.031f,.069f,.032f,.031f,brass);
    }
}

// A row of half-round cover tiles, clipped against the two inclined hips.
// The ridges in photos 1566/1575 stay parallel instead of narrowing to a fan.
template<class Surface>
void gardenTiles(Site& h,Frame side,Surface surface,float halfWidth,float topWidth,
                 float run,Paint timber,Paint grey){
    int pairs=std::max(4,int(std::round(halfWidth/.213f)));
    float pitch=halfWidth/pairs;
    auto axis=at(side.u);
    for(int i=-pairs+1;i<pairs;i++){
        float x=i*pitch;
        float end=std::min(.991f,(halfWidth-std::abs(x))/(halfWidth-topWidth));
        if(end<.027f)continue;
        auto e=surface(x,0),tip=glm::normalize(surface(x,end*.12f)-e);
        auto color=grey.shade(.854f+.202f*noise(931+i)),under=timber.shade(.81f);
        auto front=e-tip*.091f+up*.022f;
        tube(h.d,front,e+tip*.159f+up*.029f,.079f,.067f,7,color,1);
        auto edge=[&](int j){return front+.049f*(axis*cosf(j*tau/6)+glm::cross(tip,axis)*sinf(j*tau/6));};
        for(int j=0;j<6;j++)
            tri(h.f,edge(j)+tip*.004f,edge(j+1)+tip*.004f,front-tip*.021f,color.shade(.81f));
        float cut=std::min(.93f,.77f/std::max(.01f,end*run))*end;
        beam(h.d,e-tip*.044f-up*.204f,surface(x,cut)-up*.201f,.079f,.086f,under,55);
        // Between two round ends a pointed, slightly projecting drip tile.
        if(i+1<pairs){
            auto lip=surface(x+pitch*.5f,0)-tip*.075f-up*.03f;
            auto left=lip-axis*.082f,right=lip+axis*.082f,low=lip-up*.103f-tip*.016f;
            tri(h.d,left,low,right,color.shade(.786f));
            face(h.d,left,right,right+tip*.108f,left+tip*.108f,color.shade(.927f));
            tri(h.f,lip-axis*.042f-tip*.009f,low+up*.036f-tip*.007f,
                lip+axis*.042f-tip*.009f,color.shade(1.18f));
        }
        // A narrow triangular strip catches late light on the side of the roll.
        int steps=std::max(1,int(std::ceil(run*end/.77f)));
        for(int j=0;j<steps;j++){
            auto a=surface(x,end*j/steps),b=surface(x,end*(j+1)/steps);
            auto left=-axis*.064f,peak=up*.081f,right=axis*.064f;
            face(h.d,a+left,a+peak,b+peak,b+left,color);
            face(h.d,a+peak,a+right,b+right,b+peak,color.shade(.896f));
            // A return lip at the lap makes the joints read in grazing light.
            auto mid=glm::mix(a,b,.462f);
            auto seam=[&](vec3 p){
                auto back=glm::normalize(b-a)*.031f;
                for(float k:{-1.f,1.f}){
                    auto d=axis*(.067f*k);
                    face(h.f,p+d,p+peak*1.117f,p+peak+back,p+d+back,color.shade(1.053f));
                }
            };
            seam(mid);
            if(j)seam(a);
        }
    }
}

void yingxunRoof(Site& h,Frame f,float y,vec2 size,vec2 upper,float rise,float curl,Paint wood){
    const Paint grey(0x71746e,Tile),pan(0x494f51,Tile);
    RoofFinish style{pan,grey,wood,curl,.957f};
    for(int i=0;i<4;i++){
        auto a=f.rotate(i*pi*.5f);
        float W=size[i%2],D=size[1-i%2],w=upper[i%2],d=upper[1-i%2];
        auto roof=[&](float x,float t){
            float u=x/std::max(.001f,glm::mix(W,w,t));
            float h=y+rise*pitchProfile(t)+curl*endRise(u)*sq(1-t);
            return a(x,h,glm::mix(D,d,t));
        };
        auto sample=[&](float u,float t){return roof(glm::mix(W,w,t)*u,t);};
        // The surface and the hip share their full run, including the soffit.
        for(int j=-6;j<6;j++){
            float l=j/6.f,r=(j+1)/6.f;
            auto p=sample(l,0),q=sample(r,0);
            face(h.s,p,q,q-up*.114f,p-up*.114f,pan);
            plank(h.m,p-up*.148f,q-up*.148f,.097f,.104f,wood.shade(.803f),51);
            for(int k=0;k<5;k++){
                float t=k*.2f,z=(k+1)*.2f;
                auto l0=sample(l,t),r0=sample(r,t),l1=sample(l,z),r1=sample(r,z);
                if(k==4&&w==0)tri(h.s,l0,r0,a(0,y+rise,d),pan);
                else face(h.s,l0,r0,r1,l1,pan,.91f,1.f);
                if(k<4){
                    auto s=up*.148f;
                    face(h.m,r0-s,l0-s,l1-s,r1-s,wood.shade(.72f),.92f,.79f);
                }
            }
        }
        gardenTiles(h,a,roof,W,w,D-d,wood,grey);
        roofRidge(h,[&](float t){return sample(1,t);},.191f,style,true);
        for(int j=0;j<6;j++){
            auto p=sample(1,j/6.f),q=sample(1,(j+1)/6.f);
            beam(h.m,p-up*.171f,q-up*.171f,.179f,.214f,wood.shade(.896f),51);
        }
        auto p=sample(1,.017f);
        auto d0=glm::normalize(xz(sample(1,0)-sample(1,.2f)));
        beam(h.d,p-up*.211f,p+at(d0*.24f,-.166f),.108f,.151f,wood);
    }
    h.roof(f,2*size.x,2*size.y,y+.38f*rise);
}

// East and west doors form the through passage. On the water side the wide
// middle bay looks out over the low rail. Its corner returns read in O02.
void lotusRoom(Site& h,Frame a,float y,float ht,float W,float D,bool upper,Paint fir,Paint wood){
    const float size=upper?.736f:.891f;
    const Paint pane(0x454939,Window),field(0x574332,Timber),quiet(0x38362c,Window);
    for(int i=0;i<4;i++){
        Frame face0=a.rotate(i*pi*.5f);
        float w=i%2?D:W,d=i%2?W:D;
        const bool front=i==0,south=i==1,door=i%2==0&&!upper;
        auto row=face0.move(0,d);
        bearing(h,row,y+ht-.053f,2*w+.236f*size,size,wood);
        // The centre opening is wider than the two flanking shutter bays.
        float mid=w*(south?.436f:.399f);
        float cuts[]={-w,-mid,mid,w};
        for(int j=0;j<3;j++){
            float step=cuts[j+1]-cuts[j],x=(cuts[j]+cuts[j+1])*.5f;
            auto bay=row.move(x,-.153f),post=row.move(cuts[j],0);
            column(h,post,y,y+ht,.139f*size,fir,false,false,true,upper?field:ash);
            bracket(h,post,y+ht+.019f,.714f*size,wood);
            if(!upper){
                for(int k:{-1,1}){
                    if(k<0&&j==0)continue;
                    beam(h.d,post(0,y+ht-.691f,0),post(k*.433f,y+ht-.254f,0),
                        .113f,.083f,wood,51);
                }
            }
            bool aperture=j==1&&(front||south||door);
            float height=ht-.195f;
            if(aperture){
                float transom=upper?.258f:.385f;
                auto line=bay.move(0,-.04f);
                fret(h,line,y+height-transom,step-.066f,transom,wood,2);
                box(h.m,line,y+height-transom,step,.076f,.135f,wood,51);
                for(float k:{-1.f,1.f}){
                    // Folding leaves turn into the room at each jamb, protecting
                    // the unobstructed axis through the ground-floor doors.
                    auto folded=bay.move(k*(step*.5f-.174f),-.302f).rotate(1.416f*k);
                    screenWall(h,folded,y,.523f,height-transom-.027f,wood,quiet,true,false,1,false);
                }
                if(upper){
                    box(h.m,bay,y+.079f,step,.159f,.214f,fir);
                    h.wall(bay(-step*.5f,0),bay(step*.5f,0),.092f,y,y+.169f);
                }
            }else{
                screenWall(h,bay,y,step-.036f,height,wood,i==3?quiet:pane,true,false,2,false);
                // Fine light catching bars stay legible at the 150 mm station.
                int count=int(std::round(step/.169f));
                for(int t=1;t<count;t++){
                    auto p=bay.move((float(t)/count-.5f)*step,.059f);
                    float h0=upper?.508f:.762f,h1=height-.502f;
                    box(h.d,p,y+(h0+h1)*.5f,.022f,h1-h0,.027f,wood.shade(1.162f),15);
                }
            }
            if(!upper&&((door&&j!=1)||(!door&&j==1))){
                auto railing=row.move(x,.155f);
                float span=door?step:2*w;
                woodGuard(h,railing,y,span,.594f,wood,false);
                box(h.m,railing,y+.583f,span+.026f,.063f,.177f,fir);
                box(h.m,railing,y+.438f,span,.039f,.125f,wood);
                if(south&&j==1){
                    // The low sill is also a seat facing the lake.
                    auto seat=bay.move(0,-.157f);
                    box(h.m,seat,y+.385f,step-.38f,.089f,.379f,wood);
                    for(float k:{-1.f,1.f})
                        box(h.d,seat.move(k*.74f,0),y+.185f,.095f,.376f,.294f,wood);
                    h.wall(seat(-.9f,0),seat(.9f,0),.19f,y,y+.431f);
                }
            }
        }
        if(!upper&&front)gardenBoard(h,row.move(0,.356f),y+ht-.561f,wood,25,1.787f,.456f);
    }
    if(!upper){
        // Timber coffers under the upper room. Their seams follow its bays.
        box(h.s,a,y+ht-.069f,2*W+.223f,.145f,2*D+.28f,field,63);
        for(int i=-3;i<=3;i++){
            auto beamFrame=a.move(0,i*.811f);
            box(h.d,beamFrame,y+ht-.192f,2*W,.11f,.13f,wood);
        }
        for(int j=-2;j<=2;j++)
            box(h.d,a.move(j*1.191f,0),y+ht-.128f,.093f,.143f,2*D,wood,15);
    }
}

void yingxun(Site& h,Frame a,float y){
    const Paint fir(0x79523d,Timber),frame(0x573b2b,Timber),reed(0x88644a,Timber);
    const Paint pan(0x635d50,Stone);
    constexpr float eave=3.585f,landing=4.735f,upper=6.755f,peak=9.136f;
    lotusRoom(h,a,y,eave,3.307f,2.994f,false,fir,frame);
    yingxunRoof(h,a,y+eave,{5.26f,4.694f},{2.617f,2.497f},1.052f,.742f,fir);
    // Plaster strip and dark sill under the upper shutters.
    box(h.s,a,y+landing-.427f,5.184f,.889f,4.958f,frame,15);
    box(h.m,a,y+landing-.162f,5.273f,.159f,5.062f,Paint(0xc2b9a1,Wall),15);
    box(h.m,a,y+landing-.065f,5.423f,.13f,5.212f,pan);
    box(h.d,a,y+landing-.023f,5.446f,.038f,5.239f,reed);
    lotusRoom(h,a,y+landing,upper-landing,2.596f,2.488f,true,fir,frame);
    box(h.m,a,y+upper-.109f,5.462f,.172f,5.193f,frame,32);
    yingxunRoof(h,a,y+upper,{4.302f,4.052f},{0,0},peak-upper,.756f,fir);
    // One terracotta drop on a short foot, wider at the haunches and
    // pinched toward the lip. This is distinct from the paired stone gourds.
    const Paint earthen(0xa55539,Ceramic);
    lathe(h.m,a.p,y+peak,1,18,earthen,{
        {-.052f,.211f},{.104f,.273f},{.171f,.23f},{.219f,.194f},
        {.274f,.254f},{.366f,.294f},{.463f,.293f},{.55f,.244f},
        {.629f,.153f},{.705f,.105f},{.815f,.086f},{1.218f,.101f},
        {1.279f,.119f},{1.312f,.106f}});
    drum(h.d,a.p,y+peak+.177f,y+peak+.226f,.221f,.215f,18,
         Paint(0x713828,Ceramic));
}
