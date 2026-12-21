// Permanently moored two-deck pleasure craft. The bank-side gangway,
// deck, aft stairs, cabin and railings participate in the usual walk test.
constexpr float freeboard=.574f,deck=3.198f;
// Hull is reserved for rocking, locally transformed boats. These planks
// belong to the fixed mooring and are in world space like the gangway.
const Paint hull(0x402821,Timber),wood(0x503025,Timber),lath(0x765037,Timber),
    curtain(0x817873,Window,.271f),roofTile(0x313a3d,Tile);

void gangway(Site& h,Frame land,Frame boat){
    auto p=land(-5.319f,8.932f),q=boat(6.38f,-1.887f);
    float len=glm::distance(p,q),a=1.168f,b=freeboard;
    Frame path((p+q)*.5f,q-p);
    h.floor(path,len,1.856f,(a+b)*.5f,(b-a)/len);
    plank(h.s,at(p,a-.129f),at(q,b-.129f),1.858f,.232f,frame);
    int n=int(len/.228f);
    for(int i=0;i<n;++i){
        auto t=[&](float u){return glm::mix(at(p,a-.039f),at(q,b-.039f),(i+u)/n);};
        plank(h.d,t(.009f),t(.984f),1.872f,.074f,wood.shade(.777f+.299f*noise(i+312)));
    }
    for(float k:{-1.f,1.f}){
        vec3 off=at(path.v)*.883f*k;
        for(int j=0;j<5;++j){
            auto peg=glm::mix(at(p,a),at(q,b),j*.199f+.038f)+off;
            drum(h.m,xz(peg),-.76f,peg.y+.333f,.081f,.084f,7,frame,2);
            drum(h.d,xz(peg),peg.y+.162f,peg.y+.23f,.089f,.086f,7,ashlar);
        }
    }
    // Clear room for the boarding gap between the lines.
    for(float x:{4.837f,8.207f}){
        auto edge=boat(x,freeboard+.17f,-2.069f);
        auto knot=glm::mix(at(p,a),at(q,b),.834f)+(x<6?1.f:-1.f)*at(path.v)*.89f+.189f*up;
        auto atLine=[&](float s){return glm::mix(edge,knot,s)-.617f*up*s*(1-s);};
        for(int j=0;j<6;++j)cord(h.d,atLine(j/6.f),atLine((j+1)/6.f),.024f,oak,5);
    }
}
void bargeHull(Site& h,Frame a){
    struct End {float x,w,rise;};
    constexpr std::array<End,8> rim{{{-8.97f,1.652f,.104f},{-8.68f,1.991f,.016f},
        {-7.551f,2.268f,0},{-4.66f,2.304f,0},{4.72f,2.311f,0},{7.554f,2.13f,0},
        {8.55f,1.91f,.061f},{8.977f,1.543f,.153f}}};
    for(int i=1;i<int(rim.size());++i){
        auto p=rim[i-1],q=rim[i];
        auto edge=[&](End e,float s){return a(e.x,freeboard+e.rise,e.w*s);};
        face(h.s,edge(p,-1),edge(q,-1),edge(q,1),edge(p,1),wood);
        for(float k:{-1.f,1.f}){
            auto u=edge(p,k),v=edge(q,k);
            face(h.s,a(p.x*.987f,-.314f,p.w*k*.831f),a(q.x*.987f,-.314f,q.w*k*.831f),
                 v,u,hull,.439f,.944f);
            plank(h.m,u-up*.076f,v-up*.076f,.157f,.137f,frame);
            plank(h.d,u-up*.163f,v-up*.163f,.109f,.059f,lath);
            if(k>0||i<5)h.wall(xz(u),xz(v),.063f,-.266f,freeboard+.239f);
        }
    }
    for(int i:{0,int(rim.size())-1}){
        auto p=rim[i];float t=freeboard+p.rise;
        face(h.s,a(p.x*.987f,-.314f,-p.w*.831f),a(p.x*.987f,-.314f,p.w*.831f),
             a(p.x,t,p.w),a(p.x,t,-p.w),hull,.438f,1);
        h.wall(a(p.x,-p.w),a(p.x,p.w),.098f,-.269f,t+.524f);
        box(h.m,a.move(p.x,0),t-.045f,.137f,.117f,p.w*2,frame);
    }
    h.floor(a,17.468f,4.206f,freeboard);
    h.wall(a(7.462f,-2.083f),a(8.982f,-1.542f),.055f,-.339f,.789f);
    for(float side:{-1.f,1.f}){
        for(float x:{-6.082f,-2.956f,.411f,3.816f,7.956f}){
            vec2 p=a(x,side*2.198f);
            lathe(h.d,p,.114f,1,7,iron,{{0,.043f},{.047f,.151f},{.253f,.153f},{.311f,.055f}},3);
            cord(h.d,at(p,.377f),a(x,freeboard+.061f,side*2.09f),.019f,oak,5);
        }
    }
}
// The lower salon is enclosed by pleated curtains behind six bays,
// each with a low carved panel. Alternate gathers expose the glazing.
void salon(Site& h,Frame a,float len,int n){
    box(h.s,a.move(0,-.074f),1.782f,len,2.373f,.138f,hull);
    box(h.m,a.move(0,.018f),1.117f,len,.854f,.101f,wood);
    float pitch=len/n;
    for(int i=0;i<n;++i){
        float x=pitch*(i+.5f)-len*.5f;
        auto bay=a.move(x,0);
        box(h.m,bay.move(0,.061f),2.112f,pitch-.109f,1.188f,.045f,pane);
        for(int j=0;j<12;++j){
            auto fold=[&](int idx,float y){
                float u=(idx/12.f-.5f)*(pitch-.091f);
                float p=idx%2?.171f:.091f;
                float pull=(i%4==0||i==n-1)?(.043f+.355f*std::max(0.f,2.61f-y)):.008f;
                return bay(u*(1-pull)-(i==0?-1.f:1.f)*.42f*pitch*pull,y,p);
            };
            face(h.d,fold(j,1.477f),fold(j+1,1.477f),fold(j+1,2.727f),fold(j,2.727f),
                curtain.shade(.876f+noise(i*7+j)*.188f),.973f,.792f);
        }
        for(float y:{.753f,1.107f,1.412f}){
            box(h.d,bay.move(0,.116f),y,pitch-.134f,.061f,.072f,lath);
            box(h.f,bay.move(0,.12f),y-.061f,pitch-.149f,.023f,.051f,frame);
        }
        for(float dx:{-.374f,.374f})box(h.d,bay.move(dx*pitch,.116f),1.073f,.058f,.728f,.064f,lath);
    }
    for(int i=0;i<=n;++i){
        auto f=a.move(pitch*i-len*.5f,.186f);
        box(h.m,f,1.81f,.149f,2.497f,.144f,wood);
        box(h.d,f,2.733f,.216f,.188f,.202f,frame);
    }
    for(float y:{.697f,1.481f,2.773f})
        box(h.m,a.move(0,.181f),y,len+.147f,.109f,.213f,wood);
}

void gallery(Site& h,Frame a,float len){
    for(float y:{.124f,.714f,.915f})
        box(h.m,a,deck+y,len,.067f,.112f,lath);
    int n=std::max(2,int(std::ceil(len/.953f)));
    for(int j=0;j<=n;++j){
        auto f=a.move((float(j)/n-.5f)*len,0);
        box(h.m,f,deck+.506f,.071f,1.041f,.078f,wood);
        box(h.d,f,deck+1.018f,.108f,.094f,.096f,lath);
        if(j==n)continue;
        for(int k=0;k<4;++k){
            auto t=f.move(len/n*(k+.5f)/4.f,0);
            box(h.d,t,deck+(k%2?.452f:.821f),.035f,k%2?.492f:.231f,.038f,lath);
            if(k%2==0)
                box(h.d,t,deck+.488f,.218f,.049f,.081f,wood);
        }
    }
    h.wall(a(-len*.5f,0),a(len*.5f,0),.046f,deck-.104f,deck+1.01f);
}
void stairwell(Site& h,Frame a){
    constexpr float low=-8.167f,high=-6.122f,z=.722f;
    stairs(h,a(low,z),a(high,z),freeboard,deck,1.122f,wood,false);
    for(float k:{-1.f,1.f}){
        float bank=z+k*.583f;
        auto p=a(low,freeboard,bank),q=a(high,deck,bank);
        beam(h.m,p,q,.178f,.242f,frame);
        for(float ht:{.427f,.808f})beam(h.m,p+up*ht,q+up*ht,.066f,.058f,lath);
        for(int i=0;i<4;++i){
            auto b=glm::mix(p,q,i/3.f);
            beam(h.m,b,b+up*.865f,.072f,.071f,wood);
        }
        h.wall(xz(p),xz(q),.056f,freeboard,deck+.911f);
    }
    gallery(h,a.move(high,-.782f).rotate(.5f*pi),1.844f);
    gallery(h,a.move(high,1.503f).rotate(.5f*pi),.409f);
}
void openDeck(Site& h,Frame a){
    constexpr float len=11.304f,span=3.441f;
    auto b=a.move(-.471f,0);
    ledge(h,b,deck,len,span+.267f,wood,.231f);
    gallery(h,b.move(len*.5f,0).rotate(pi*.5f),span);
    for(float k:{-1.f,1.f}){
        auto rail=b.move(0,k*span*.5f);
        gallery(h,rail,len);
        for(float x:{-5.54f,0.f,5.54f}){
            auto p=rail(x,0);
            drum(h.s,p,deck,5.543f,.089f,.081f,8,wood);
            drum(h.m,p,5.201f,5.431f,.134f,.126f,8,frame);
            h.wall(p,p,.096f,deck-.13f,5.477f);
        }
        box(h.s,rail,5.373f,len,.191f,.192f,frame);
        box(h.m,rail,5.206f,len,.064f,.081f,lath);
        for(int j=0;j<30;++j){
            auto f=rail.move((j-14.5f)*len/30,0);
            box(h.d,f,5.244f,.041f,.147f,.087f,lath);
            box(h.d,f,5.157f,.179f,.054f,.077f,lath);
        }
        // A long bench under the eaves, clear of the stair opening.
        auto bench=b.move(.733f,1.141f*k);
        box(h.m,bench,deck+.459f,7.417f,.087f,.412f,wood);
        for(float x:{-3.377f,0.f,3.377f})
            box(h.d,bench.move(x,0),deck+.22f,.097f,.43f,.314f,frame);
        h.wall(bench(-3.692f,0),bench(3.692f,0),.17f,deck,deck+.519f);
    }
    RoofFinish style{roofTile,Paint(0x52544a,Tile),frame,.342f,.516f,false,false};
    xieshan(h,b,5.511f,13.073f,4.641f,1.058f,style,.391f,wood);
    // Forward porch, perpendicular to the main roof.
    auto porch=a.move(6.841f,0).rotate(pi*.5f);
    style.curl=.247f;
    style.scale=.441f;
    xieshan(h,porch,2.987f,4.451f,3.424f,.702f,style,.561f,wood);
    for(float side:{-1.f,1.f}){
        auto p=porch(1.653f*side,-1.243f);
        drum(h.s,p,freeboard,3.02f,.087f,.076f,8,wood);
        h.wall(p,p,.082f,freeboard,3.02f);
    }
    // Keep the boarding gap along the shoreward side open.
    for(float y:{.829f,1.173f})box(h.m,porch.move(0,-1.243f),y,3.31f,.093f,.142f,wood);
    h.wall(porch(-1.65f,-1.228f),porch(1.65f,-1.228f),.067f,.502f,1.31f);
    for(float y:{.847f,1.192f})box(h.m,a.move(6.58f,1.688f),y,2.941f,.062f,.103f,lath);
}
void mooring(Model& model,Frame site){
    auto a=site.move(.14f,26.871f).rotate(-.476f);
    Site h(model);
    gangway(h,site,a);
    bargeHull(h,a);
    auto cabin=a.move(-.237f,0);
    for(float k:{-1.f,1.f}){
        salon(h,cabin.face(0,k*1.31f,k),10.729f,6);
        salon(h,cabin.move(k*5.365f,0).rotate(-k*pi*.5f),2.621f,2);
    }
    h.solid(cabin,10.943f,3.053f,.17f,deck-.169f);
    h.roof(cabin,10.814f,3.693f,deck);
    stairwell(h,a);
    openDeck(h,a);
    h.finish(1230,419,248,62);
}
