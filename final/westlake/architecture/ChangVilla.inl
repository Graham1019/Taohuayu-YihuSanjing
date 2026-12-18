// The lake facade of the Chang residence beside Kuahong Bridge.
// Axis along the two surveyed footprints (w975869994, w975869993).
// Positive z faces Yue Lake. Elevations and joinery are interpretations
// of the two views from the opposite bank, not measured floor plans.
namespace chang {
const Paint plaster(0xadaca1,Wall),wash(0xd9d6c7,Wall),ashlar(0x959789,Stone,60),
    render(0x85988e,Wall),clay(0x822e1c,Tile),cap(0x9c4528,Tile),shutter(0x3e271f,Timber),
    frame(0x35241f,Timber),iron(0x383832,Bronze),pane(0x383e3c,Window);
constexpr float plinth=1.46f,upper=5.78f,attic=10.18f,peak=16.18f;

// Turned balusters between square piers. The broader first and last
// rails are visible above the skyline well beyond the detailed spindles.
void parapet(Site& h,Frame a,float w,float y){
    int n=std::max(1,int(std::ceil(w/3.4f)));
    int count=std::max(1,int(std::floor(w/n/.255f)));
    for(float top:{.074f,.921f})
        box(h.s,a,y+top,w+.08f,.145f,.235f,wash);
    for(int i=0;i<=n;i++){
        auto pier=a.move((float(i)/n-.5f)*w,0);
        box(h.m,pier,y+.529f,.31f,1.061f,.317f,plaster);
        box(h.d,pier,y+1.045f,.397f,.092f,.402f,wash);
        if(i==n)break;
        for(int j=0;j<count;j++){
            auto t=pier(.139f+(w/n-.278f)*(j+.5f)/count,0);
            lathe(h.d,t,y,1,5,plaster,{{.144f,.076f},{.264f,.044f},{.553f,.081f},
                {.799f,.047f},{.865f,.079f}},0);
        }
    }
}
void fan(Site& h,Frame a,float y,float r){
    auto edge=[&](int i,float size,float z){
        return a(size*cosf(pi*i/16),y+size*sinf(pi*i/16),z);
    };
    for(int i=0;i<16;++i){
        auto p=edge(i,r,.056f),q=edge(i+1,r,.056f);
        tri(h.m,a(0,y,.056f),p,q,pane);
        beam(h.d,edge(i,r+.085f,.123f),edge(i+1,r+.085f,.123f),.15f,.184f,wash);
        auto u=edge(i,r+.172f,.164f),v=edge(i+1,r+.172f,.164f);
        face(h.m,p,u,v,q,wash);
        if(i%4==2)beam(h.d,a(0,y,.102f),edge(i,r,.102f),.038f,.042f,oak);
        beam(h.f,edge(i,r*.386f,.119f),edge(i+1,r*.386f,.119f),.033f,.028f,brass);
    }
}
// Closed shutters, partially open leaves, bare sash and transom.
enum class Sash {Closed,Open,Parted,Clear};
void window(Site& h,Frame a,float y,float width=1.034f,float ht=2.093f,
            Sash style=Sash::Closed,bool arched=false){
    float r=width*.5f,t=y+ht;
    float mid=y+ht*.5f;
    box(h.s,a.move(0,.029f),mid,width+.039f,ht+.03f,.068f,frame,31);
    box(h.m,a.move(0,.067f),mid,width-.082f,ht-.122f,.019f,pane);
    for(float d:{-1.f,1.f}){
        box(h.m,a.move(d*(r+.073f),.058f),mid,.148f,ht+.166f,.145f,wash);
        box(h.d,a.move(d*r*.76f,.107f),y-.152f,.15f,.179f,.159f,plaster);
    }
    box(h.m,a.move(0,.079f),y-.06f,width+.366f,.126f,.213f,wash);
    if(arched)fan(h,a,t,r);
    else {
        box(h.m,a.move(0,.059f),t+.066f,width+.3f,.143f,.155f,wash);
        box(h.d,a.move(0,.102f),t+.159f,width+.398f,.045f,.265f,ashlar);
    }
    box(h.d,a.move(0,.096f),mid,.058f,ht,.037f,frame);
    box(h.d,a.move(0,.096f),t-ht*.237f,width,.048f,.039f,frame);
    if(style==Sash::Clear)return;
    for(float sign:{-1.f,1.f}){
        float swing=style==Sash::Open?2.798f:
            style==Sash::Parted&&sign<0?2.031f:0.f;
        Frame f=a.move(sign*(r-.012f),.135f).rotate(-sign*swing).move(-sign*(r-.029f)*.5f,0);
        box(h.m,f,mid,r-.024f,ht-.03f,.061f,shutter.shade(.98f+.071f*sign));
        if(sign<0&&swing>0)
            box(h.d,f.move(0,-.031f),mid,r-.119f,ht-.177f,.016f,frame);
        float back=swing>0?-1.f:1.f;
        int slats=std::max(2,int((ht-.12f)/.063f));
        float step=(ht-.117f)/slats,s=.5f*r-.061f;
        for(int j=0;j<slats;++j){
            float b=y+.057f+step*j,c=.052f*back,d=.031f*back;
            face(h.f,f(-s,b,c),f(s,b,c),f(s,b+step,d),f(-s,b+step,d),shutter,.845f,1.11f);
        }
        for(float level:{y+.083f,t-.089f,t-ht*.237f})
            box(h.d,f.move(0,.047f*back),level,r-.034f,.063f,.024f,frame);
    }
}
void stack(Site& h,Frame a,float base,float top){
    box(h.s,a,(base+top)*.5f,.86f,top-base,.596f,plaster);
    box(h.m,a,top-.246f,1.086f,.096f,.786f,wash);
    box(h.m,a,top-.069f,.983f,.156f,.735f,plaster);
    for(float x:{-.179f,.179f}){
        drum(h.m,a(x,0),top,top+.302f,.127f,.132f,8,wash);
        drum(h.d,a(x,0),top+.288f,top+.314f,.095f,.095f,8,iron,2);
    }
}
// Each course overlaps the one below. The small stepped edges carry
// the highlight along the sloping red roof in the lake reflection.
void roofPlane(Site& h,vec3 a,vec3 b,vec3 c,vec3 d){
    face(h.s,a,b,c,d,clay);
    plank(h.s,a,b,.107f,.128f,frame);
    int n=int(glm::distance(a,d)/.292f)+1;
    for(int j=0;j<n;++j){
        auto p=glm::mix(a,d,float(j)/n),q=glm::mix(b,c,float(j)/n);
        auto r=glm::mix(b,c,float(j+1)/n),s=glm::mix(a,d,float(j+1)/n);
        face(h.d,p+up*.043f,q+up*.043f,r+up*.009f,s+up*.009f,clay.shade(.947f+.111f*noise(j)),1.06f,.894f);
        face(h.d,p,q,q+up*.043f,p+up*.043f,clay.shade(.73f));
    }
    int m=int(glm::distance(a,b)/.198f);
    for(int i=1;i<m;i++)
        tube(h.f,glm::mix(a,b,float(i)/m)+.026f*up,glm::mix(d,c,float(i)/m)+.026f*up,
             .032f,.032f,5,cap.shade(.866f+.127f*noise(i+270)),1);
}
void gable(Site& h,Frame a,float w,float z,float y,float top){
    float d=z*.5f,r=w*.5f;
    for(float sign:{-1.f,1.f}){
        auto wall=a.face(0,sign*d,sign);
        tri(h.s,wall(-r,y,0),wall(r,y,0),wall(0,top,0),plaster);
        for(float i:{-1.f,1.f})
            beam(h.s,wall(i*(r+.08f),y-.032f,0),wall(0,top+.036f,0),.296f,.146f,wash);
        roofPlane(h,a(sign*r,y-.053f,-d),a(sign*r,y-.053f,d),a(0,top,d),a(0,top,-d));
    }
    tube(h.m,a(0,top,-d),a(0,top,d),.095f,.095f,8,cap,3);
}

// The covered balcony is suspended from three corbels. Cast-iron loops
// sit between the painted timber rails rather than filling the opening.
void balcony(Site& h,Frame a){
    constexpr float w=7.44f,d=1.453f;
    box(h.s,a.move(0,d*.5f),upper-.003f,w+.304f,.21f,d+.064f,wash);
    box(h.m,a.move(0,d),upper-.061f,w+.396f,.089f,.148f,plaster);
    for(float x:{-w*.5f,0.f,w*.5f}){
        box(h.m,a.move(x,d-.119f),upper+1.66f,.232f,3.39f,.182f,wash);
        plank(h.m,a(x,upper-.185f,.02f),a(x,upper-.185f,d),.25f,.163f,wash);
        beam(h.m,a(x,upper-.588f,.024f),a(x,upper-.205f,d*.78f),.223f,.187f,plaster);
        box(h.m,a.move(x,.119f),upper-.339f,.241f,.673f,.21f,plaster);
    }
    auto lattice=[&](Frame f,float length){
        for(float y:{.208f,1.017f})
            box(h.m,f,upper+y,length,.123f,.122f,wash);
        int n=std::max(2,int(std::round(length/.372f)));
        float pitch=length/n;
        for(int i=0;i<n;++i){
            float x=-length*.5f+i*pitch;
            box(h.d,f.move(x,0),upper+.587f,.047f,.764f,.049f,iron);
            auto loop=[&](int j){
                return f(x+pitch*(.5f+.451f*cosf(tau*j/10)),upper+.608f+.323f*sinf(tau*j/10),0);
            };
            for(int j=0;j<10;++j)
                beam(h.f,loop(j),loop(j+1),.037f,.032f,iron,15);
        }
        for(float y:{.284f,.936f})box(h.d,f,upper+y,length,.053f,.051f,iron);
    };
    lattice(a.move(0,d-.114f),w);
    for(float s:{-1.f,1.f})
        lattice(a.move(s*w*.5f,.66f).rotate(.5f*pi),1.31f);
    auto eave=a.move(0,1.847f);
    float z=9.205f;
    roofPlane(h,eave(-4.361f,z,0),eave(4.361f,z,0),a(3.16f,10.124f,0),a(-3.16f,10.124f,0));
    box(h.m,eave.move(0,-.904f),z-.059f,8.538f,.125f,1.823f,frame);
    for(float s:{-1.f,1.f}){
        auto k=eave(s*4.361f,z,0),l=a(s*3.16f,10.124f,0);
        tri(h.s,k,l,a(s*4.361f,z,0),clay);
        beam(h.m,k,l,.101f,.109f,cap);
        beam(h.m,k,a(s*4.361f,z,0),.119f,.141f,shutter);
    }
    for(int i=-9;i<=9;++i)
        box(h.f,eave.move(i*.439f,-.931f),z-.15f,.08f,.11f,1.803f,oak.shade(.743f));
}
void rooms(Site& h,Frame a,float w,float z,float y,bool annex=false){
    box(h.s,a,(plinth-.38f)*.5f,w+.18f,plinth+.38f,z+.18f,ashlar,31);
    if(annex)box(h.s,a,(plinth+y)*.5f,w,y-plinth,z,plaster);
    else {
        box(h.s,a,(plinth+upper)*.5f,w,upper-plinth,z,render,15);
        box(h.s,a,(upper+y)*.5f,w,y-upper,z,plaster,31);
    }
    for(float level:{plinth,upper,y}){
        if(annex&&level==upper)continue;
        box(h.m,a,level-.052f,w+.228f,.156f,z+.228f,wash);
        box(h.d,a,level-.169f,w+.1f,.091f,z+.1f,plaster.shade(.813f));
    }
    h.solid(a,w,z,-.48f,y);
    // A visitor can also land from above. Fill the inaccessible interior
    // with inset capsules without extending the exterior wall line.
    constexpr float radius=.96f;
    float half=w*.5f-radius,run=z-2*radius;
    int count=int(std::ceil(run/1.69f));
    for(int j=0;j<=count;++j){
        float offset=run*(float(j)/count-.5f);
        h.wall(a(-half,offset),a(half,offset),radius,-.48f,y);
    }
    h.roof(a,w,z,y);
}
void entrance(Site& h,Frame a){
    float top=plinth+.044f,low=ground(a(0,2.057f));
    ledge(h,a.move(0,.458f),top,2.822f,1.177f,ashlar,.565f);
    stairs(h,a(0,2.057f),a(0,1.045f),low,top,2.311f,ashlar);
    window(h,a,top+.084f,1.92f,2.58f,Sash::Clear,true);
    for(float d:{-1.f,1.f}){
        auto f=a.move(d*.476f,.154f);
        box(h.s,f,top+1.321f,.939f,2.594f,.079f,shutter);
        for(float gap:{-.323f,.323f}){
            box(h.m,f.move(gap,0),top+1.311f,.089f,2.381f,.146f,frame);
        }
        box(h.m,f.move(0,.048f),top+1.823f,.554f,1.136f,.059f,pane);
        for(float level:{.281f,1.088f,1.857f,2.417f})
            box(h.d,f.move(0,.078f),top+level,.708f,.069f,.044f,frame);
        cord(h.d,f(-d*.367f,top+.97f,.121f),f(-d*.367f,top+1.331f,.121f),.027f,brass);
    }
}
void residence(Site& h,Frame site){
    constexpr float g=1.8f,z=5.247f,r=5.09f;
    // Main lake gable, with an equally finished face on the causeway.
    auto main=site.move(g,.198f);
    rooms(h,main,2*r,10.098f,10.84f);
    gable(h,main,r*2,10.098f,10.84f,peak);
    stack(h,main.move(-.746f,4.627f),14.5f,16.939f);
    stack(h,main.move(4.389f,4.251f),10.611f,15.123f);
    for(float k:{-1.f,1.f}){
        auto elevation=main.face(0,5.049f*k,k);
        window(h,elevation.move(-1.699f,0),11.347f,.58f,1.188f);
        window(h,elevation.move(.686f,0),11.396f,.902f,1.223f);
        int i=0;
        for(float x:{-2.68f,.771f,2.969f}){
            if(k<0&&i==0)entrance(h,elevation.move(x,0));
            else window(h,elevation.move(x,0),2.592f,1.022f,2.071f,
                        i==2?Sash::Parted:i==0?Sash::Clear:Sash::Closed);
            window(h,elevation.move(x,0),upper+.102f,.96f,2.723f,i==0?Sash::Clear:Sash::Closed);
            ++i;
        }
        if(k>0)balcony(h,elevation);
    }
    // The lower cross-wing has its ridge along the causeway.
    auto link=site.move(-6.719f,-.131f);
    rooms(h,link,6.882f,9.399f,9.867f);
    gable(h,link.rotate(pi*.5f),9.398f,6.882f,9.868f,12.376f);
    for(float k:{-1.f,1.f}){
        auto wall=link.face(0,k*4.6995f,k);
        window(h,wall.move(.983f,0),2.577f);
        window(h,wall.move(-2.279f,0),4.422f,1.01f,.96f,Sash::Parted);
        for(float x:{-2.279f,.983f})window(h,wall.move(x,0),6.745f,1.008f,1.956f);
        window(h,wall.move(-2.279f,0),9.123f,1.042f,.367f,Sash::Clear);
    }
    // Three shorter storeys under the north wing's level terrace.
    auto north=site.move(-17.47f,.167f);
    constexpr float nw=14.64f,nd=9.921f;
    rooms(h,north,nw,nd,10.374f,true);
    for(float k:{-1.f,1.f}){
        auto wall=north.face(0,k*nd*.5f,k);
        parapet(h,wall.move(0,-.163f),nw-.322f,10.409f);
        for(int i=0;i<4;++i){
            float x=-5.08f+3.443f*i;
            window(h,wall.move(x,0),1.983f,1.222f,1.738f,i==1?Sash::Clear:Sash::Closed);
            window(h,wall.move(x,0),5.161f,1.193f,1.433f,i==3?Sash::Open:Sash::Closed);
            window(h,wall.move(x,0),8.249f,i==3?1.672f:1.022f,1.306f,i==2?Sash::Parted:Sash::Closed);
        }
    }
    auto end=north.move(-nw*.5f,0).rotate(pi*.5f);
    parapet(h,end.move(0,-.167f),nd-.644f,10.409f);
    for(float x:{-2.411f,.257f,2.963f}){
        window(h,end.move(x,0),2.157f,1.23f,1.62f);
        window(h,end.move(x,0),5.138f,1.16f,1.49f,Sash::Clear);
        window(h,end.move(x,0),8.249f,1.14f,1.306f);
    }
    for(float x:{-3.461f,2.496f}){
        auto p=north(x,2.101f);
        drum(h.m,p,10.36f,12.708f,.04f,.04f,6,iron);
        lathe(h.d,p,11.08f,1,8,patina,{{0,.214f},{.879f,.124f},{1.399f,.167f},{1.602f,.045f}});
        globe(h.d,p,12.716f,.061f,6,brass);
    }
    // Side return and a faceted bay. The setback attic has a small
    // stepped parapet and a pair of shaded doorways facing the lake.
    auto wing=site.move(8.502f,-.398f);
    rooms(h,wing,3.33f,8.741f,attic);
    auto upperRoom=site.move(8.362f,-.842f);
    box(h.s,upperRoom,11.767f,3.414f,3.22f,6.541f,plaster);
    box(h.s,upperRoom,13.662f,2.528f,.578f,6.481f,plaster);
    for(float k:{-1.f,1.f}){
        auto back=upperRoom.face(0,k*3.27f,k);
        window(h,back,10.391f,1.048f,1.641f,k>0?Sash::Closed:Sash::Clear);
        box(h.m,back.move(0,.223f),12.14f,1.823f,.068f,.578f,ashlar);
    }
    auto steps=upperRoom.move(1.708f,0).rotate(-pi*.5f);
    for(float x:{-1.781f,1.324f})window(h,steps.move(x,0),10.456f,1.192f,1.64f,Sash::Clear);
    std::array<vec2,5> corners{{{6.886f,z},{8.961f,z},{10.61f,3.861f},{10.61f,1.839f},{10.164f,1.32f}}};
    auto centre=site(8.68f,2.199f);
    for(int j=0;j<4;++j){
        auto p=site(corners[j].x,corners[j].y),q=site(corners[j+1].x,corners[j+1].y);
        Frame wall((p+q)*.5f,q-p);
        float span=glm::distance(p,q);
        face(h.s,at(p,-.35f),at(q,-.35f),at(q,plinth),at(p,plinth),ashlar,.733f,1);
        face(h.s,at(p,plinth),at(q,plinth),at(q,upper),at(p,upper),render,.923f,1);
        face(h.s,at(p,upper),at(q,upper),at(q,attic),at(p,attic),plaster,.923f,1);
        tri(h.s,at(q,attic),at(p,attic),at(centre,attic),plaster);
        for(float y:{plinth,upper,attic})box(h.m,wall,y-.062f,span+.097f,.163f,.219f,wash);
        parapet(h,wall,span,attic);
        if(j<3){
            window(h,wall,2.561f,1.047f,1.992f,j==1?Sash::Clear:Sash::Parted,j>0);
            window(h,wall,6.761f,1.048f,2.041f,j==2?Sash::Parted:Sash::Closed,j>0);
        }
        h.wall(p,q,.09f,-.3f,attic);
    }
    h.wall(site(7.39f,4.673f),site(8.79f,4.673f),.541f,-.3f,attic);
    h.wall(site(8.79f,4.673f),site(10.05f,3.566f),.541f,-.3f,attic);
    h.wall(site(10.05f,3.566f),site(10.05f,1.924f),.541f,-.3f,attic);
    auto side=wing.move(1.665f,-1.63f).rotate(-pi*.5f);
    parapet(h,side,5.411f,attic);
    auto sideGlass=side.move(-.079f,0);
    window(h,sideGlass,2.023f,3.283f,1.743f,Sash::Clear,true);
    window(h,sideGlass,6.479f,3.283f,1.453f,Sash::Clear,true);
    for(int j=-3;j<=3;++j)
        for(float y:{2.921f,7.194f})box(h.d,sideGlass.move(.467f*j,.122f),y,.071f,1.628f,.056f,frame);
    window(h,wing.face(0,-4.3705f,-1),2.472f);
    window(h,wing.face(0,-4.3705f,-1),6.743f);
    // Rain leaders terminate above the lake, with elbow and strap brackets.
    for(vec2 p:std::array<vec2,5>{{{-10.568f,5.194f},{-3.041f,5.307f},
            {6.36f,5.307f},{9.066f,5.231f},{9.92f,-4.84f}}}){
        auto f=site.move(p.x,p.y);
        cord(h.d,f(0,.822f,0),f(0,10.23f,0),.046f,ashlar);
        cord(h.d,f(0,.822f,0),f(0,.629f,.233f),.046f,ashlar);
        for(float y:{1.722f,4.048f,6.727f,9.178f})
            drum(h.f,f.p,y,y+.076f,.061f,.061f,8,iron);
    }
}
Frame bank(Site& h,vec2 p,vec2 q,float width){
    auto length=glm::distance(p,q);
    Frame a((p+q)*.5f,q-p);
    auto base=a.move(0,-width*.5f);
    // A masonry quay follows the clipped shore. Its promenade has the
    // same level in the drawing and in the navigation mesh.
    ledge(h,base,1.166f,length+.041f,width,ashlar,1.511f);
    box(h.m,a,1.068f,length+.084f,.183f,.392f,granite);
    for(int row=0;row<3;++row){
        int n=int(length/(row%2?.913f:1.121f));
        float run=length/n;
        for(int i=0;i<n;++i){
            float b=.133f+.336f*row,t=noise(i+31*row);
            box(h.d,a.move(-length*.5f+(i+.5f)*run,.024f+t*.036f),b,
                run-.021f,.322f,.131f,ashlar.shade(.72f+.34f*t),31);
        }
    }
    return a;
}
void wallPosts(Site& h,Frame a,float length){
    constexpr int n=4;
    box(h.s,a,1.584f,length,.882f,.304f,plaster);
    box(h.m,a,2.018f,length,.094f,.412f,wash);
    box(h.m,a,3.382f,length,.091f,.101f,iron);
    for(int j=0;j<=n;++j){
        auto f=a.move(length*(float(j)/n-.5f),0);
        box(h.s,f,2.54f,.686f,3.098f,.691f,plaster);
        box(h.m,f,3.925f,.837f,.148f,.84f,wash);
        box(h.m,f,4.111f,.781f,.107f,.791f,wash);
        for(float k:{-1.f,1.f}){
            tri(h.m,f(.397f,4.16f,k*.397f),f(0,4.405f,0),f(-.397f,4.16f,k*.397f),plaster);
            tri(h.m,f(k*.397f,4.16f,.397f),f(0,4.405f,0),f(k*.397f,4.16f,-.397f),plaster);
        }
        if(j==1)globe(h.d,f.p,4.49f,.124f,7,Paint(0xb59a67,Lantern));
        if(j==n)continue;
        for(int i=0;i<13;++i){
            auto p=f(.357f+(length/n-.714f)*(i+.5f)/13,0);
            drum(h.d,p,2.015f,3.505f,.024f,.023f,5,iron);
            drum(h.f,p,3.498f,3.653f,.043f,.006f,5,iron);
        }
    }
    h.wall(a(-length*.5f,0),a(length*.5f,0),.178f,.42f,3.447f);
}
void gardenWall(Site& h,Frame site){
    auto edge=[&](float x){return site(x,9.125f-.125f*x);};
    auto low=edge(-6.12f),high=edge(24.37f);
    bank(h,low,edge(9.56f),5.115f);
    auto yard=bank(h,edge(9.56f),high,4.444f);
    wallPosts(h,yard.move(.63f,-.704f),13.308f);
    auto p=site(10.703f,6.941f),q=site(9.342f,5.317f);
    parapet(h,Frame((p+q)*.5f,q-p),glm::distance(p,q),1.182f);
    h.wall(p,q,.133f,1.152f,2.22f);
    // Protective pipe, cellar grilles, and low tie rings on the water face.
    cord(h.d,site(-3.268f,1.974f,5.432f),site(8.938f,1.974f,5.432f),.035f,brass);
    for(int j=0;j<8;++j){
        auto f=site.move(-2.741f+1.597f*j,5.31f);
        box(h.d,f,1.653f,.197f,.159f,.154f,iron);
        box(h.d,f.move(0,.082f),1.867f,.047f,.211f,.091f,frame);
    }
    for(float x:{-3.131f,2.639f,8.431f,15.348f,21.453f}){
        auto dock=edge(x);
        lathe(h.d,dock,1.153f,1,8,iron,{{0,.124f},{.072f,.143f},{.181f,.08f},{.209f,.131f},{.267f,.118f}});
    }
}
#include "YueBarge.inl"
} // namespace chang

void changVilla(Model& model){
    Frame a({-1346.018f,-906.991f},{.22f,.9755f});
    Site h(model);
    chang::residence(h,a);
    chang::gardenWall(h,a);
    h.finish(1560,415,257,73);
    chang::mooring(model,a);
}
