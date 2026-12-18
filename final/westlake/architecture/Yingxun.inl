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
                face(h.s,l0,r0,r1,l1,pan,.91f,1.f);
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

void yingxun(Site& h,Frame a,float y){
    const Paint fir(0x79523d,Timber),frame(0x573b2b,Timber),reed(0x88644a,Timber);
    const Paint pan(0x635d50,Stone),pane(0x344039,Window);
    constexpr float eave=4.084f,landing=5.426f,upper=7.446f,peak=9.923f;
    openHall(h,a,y,9.924f,6.697f,eave+.012f,3,2,fir,1.09f);
    interior(h,a,y,9.071f,6.26f,eave-.166f,3,2,frame,pane,true,true);
    box(h.m,a,y+eave-.145f,10.126f,.159f,6.969f,frame,32);
    for(float k:{-1.f,1.f}){
        auto front=a.face(0,k*3.432f,k);
        gardenBoard(h,front.move(0,.226f),y+3.529f,frame,25,1.776f,.468f);
        for(float j:{-1.f,1.f}){
            auto side=front.move(j*3.188f,0);
            woodGuard(h,side,y,3.05f,.669f,fir,true);
            // The turn of the first-floor balustrade is visible to the left
            // of the pond bridge, beneath the open screens at the corner.
            auto wing=a.rotate(k*pi*.5f).move(j*1.672f,4.979f);
            woodGuard(h,wing,y,3.199f,.624f,frame,true,false);
            auto out=wing.move(0,.092f);
            box(h.m,out,y+.619f,3.191f,.077f,.233f,reed);
        }
        for(int j=-1;j<=1;j++){
            auto strut=front.move(j*3.151f,-.107f);
            beam(h.d,strut(0,y+eave-.113f,0),strut(0,y+eave-.021f,1.754f),
                .118f,.152f,fir);
        }
    }
    yingxunRoof(h,a,y+eave,{5.987f,5.354f},{3.504f,3.438f},1.245f,.684f,fir);
    // Narrow plaster reveal and projecting sill below the shuttered upper room.
    box(h.s,a,y+4.941f,7.228f,.917f,7.017f,frame,15);
    box(h.m,a,y+5.267f,7.346f,.16f,7.179f,Paint(0xc2b49e,Wall),15);
    box(h.m,a,y+5.364f,7.582f,.122f,7.425f,pan);
    box(h.d,a,y+5.413f,7.607f,.04f,7.456f,reed);
    openHall(h,a,y+landing,7.229f,7.064f,upper-landing,3,3,fir,.877f,false,false,pan);
    for(int j=0;j<4;j++){
        float width=j%2?6.791f:6.99f,depth=j%2?6.99f:6.791f;
        auto row=a.rotate(j*pi*.5f).move(0,depth*.5f);
        float bottom=y+landing+.024f,ht=upper-landing-.148f;
        for(int i=-1;i<=1;i++){
            auto q=row.move(width*i/3,0);
            if(i||j>=2){
                screenWall(h,q,bottom,width/3,ht,frame,pane,true,false,2,false);
            }else{
                // One open bay on the front and west elevations. The leaves
                // are folded back against the jambs, exposing the far lattice.
                fret(h,q,bottom+ht-.242f,width/3,.208f,frame,1);
                for(float k:{-1.f,1.f}){
                    auto folded=q.move(k*(width/6-.097f),-.257f).rotate(k*1.352f);
                    screenWall(h,folded,bottom,.538f,ht-.264f,frame,pane,true,false,2,false);
                }
                box(h.m,q,bottom+.046f,width/3,.092f,.19f,reed);
                h.wall(q(-width/6,0),q(width/6,0),.081f,bottom,bottom+.201f);
            }
            for(float s:{0.f,1.f})
                box(h.d,q.move(0,.084f),bottom+.073f+s*(ht-.178f),width/3,.036f,.033f,reed);
        }
    }
    box(h.m,a,y+upper-.118f,7.645f,.118f,7.451f,frame,32);
    yingxunRoof(h,a,y+upper,{4.713f,4.624f},{0,0},peak-upper,.716f,fir);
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
