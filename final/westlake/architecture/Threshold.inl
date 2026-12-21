#include "DragonSteps.inl"

// North gate of Jingci. Retain both walk planes and the surveyed street
// gradient. The long upper flight straddles a central stone slab. Lower
// down, four short treads have sloped returns on the outside instead.
void thresholdFlight(Site& h,Frame f,float from,float to,float low,float high,
                     float width,bool upper){
    const Paint dressed(upper?0x87857e:0xb3afa7),tread(upper?0x797872:0x968f87),
        riser(upper?0x64635f:0x77736e),edge(upper?0xa59f94:0xc6c2b8);
    const int count=upper?11:4;
    const float run=to-from,rise=high-low,t=run/count,r=rise/count,half=width*.5f;
    h.floor(Frame(f(0,(from+to)*.5f),f.v),run,width,(low+high)*.5f,rise/run);
    // Fill the stone backing all the way down to grade. Each flank is
    // a vertical retaining face, not the thin underside of a floating ramp.
    auto p=f(0,low-.108f,from),q=f(0,high-.108f,to);
    plank(h.m,p-.735f*up,q-.735f*up,width+.067f,1.47f,riser,31);
    for(float side:{-1.f,1.f}){
        for(int i=0;i<count;i++){
            float x=(half+.049f)*side,z=from+(i+.5f)*t;
            float top=low+r*i+.019f;
            float feet=4.844f;
            box(h.d,f.move(x,z),.5f*(feet+top),.064f,top-feet,t-.012f,
                dressed.shade(.791f+.142f*noise(i)),31);
        }
        if(upper)box(h.d,f.move((half+.036f)*side,(from+to)*.5f),5.043f,.092f,.132f,run,tread,31);
    }
    auto ramp=[&](float x,float w,float offset,Paint stone){
        float depth=.181f;
        plank(h.m,f(x,low+offset-depth*.5f,from),f(x,high+offset-depth*.5f,to),
              w,depth,stone,31);
    };
    auto flight=[&](float x,float w,int panels){
        for(int i=0;i<count;i++){
            float y=low+r*(i+1),z=from+t*i;
            box(h.m,f.move(x,z+t*.5f),y-.131f,w,.244f,t+.002f,riser,31);
            for(int j=0;j<panels;j++){
                float dx=x+w*((j+.5f)/panels-.5f);
                auto mat=tread.shade(.97f+.14f*noise(i+37*j));
                box(h.d,f.move(dx,z+t*.5f-.013f),y-.029f,w/panels-.008f,.081f,t+.014f,mat,31);
                box(h.d,f.move(dx,z-.019f),y-.006f,w/panels-.009f,.039f,.039f,
                    mat.shade(1.134f),31);
            }
        }
    };
    if(upper){
        ramp(0,1.996f,.039f,dressed);
    }else flight(0,5.466f,4);
    for(float k:{-1.f,1.f}){
        ramp((half+.082f)*k,.213f,.119f,dressed);
        if(upper){
            flight((half+1)*.5f*k,half-1,2);
            ramp(.971f*k,.139f,.071f,edge);
            ramp(.862f*k,.027f,.046f,riser);
        }else{
            ramp(k*(half+2.733f)*.5f,half-2.733f,.047f,dressed);
            ramp(2.825f*k,.171f,.144f,edge);
            ramp(3.742f*k,.021f,.049f,riser);
        }
    }
}

void gateJoinery(Site& h,Frame a,float y){
    const Paint red(0x9e3d34,Lacquer),deep(0x682625,Lacquer),iron(0x453935,Bronze);
    // The paired iron leaves stand partly open. The middle passage remains
    // clear at human height, including during the guided walk.
    for(float side:{-1.f,1.f}){
        auto wing=a.move(side*1.416f,.192f);
        for(int i=0;i<7;i++){
            auto p=wing.move((i-3)*.139f,0);
            box(h.d,p,y+1.323f,.037f,2.586f,.043f,red);
            lathe(h.f,p.p,y+2.599f,1,6,red,{{0,.025f},{.026f,.051f},{.169f,.004f}},1);
        }
        for(float level:{.207f,1.325f,2.46f})
            box(h.m,wing,y+level,1.013f,.084f,.076f,red);
        box(h.m,wing.move(-side*.482f,0),y+1.366f,.079f,2.678f,.095f,deep);
        lotusBoss(h,wing.move(-side*.152f,.04f),y+1.325f,.294f);
        h.wall(wing(-.493f,0),wing(.493f,0),.055f,y,y+2.72f);
        // Outer door rails, sockets and recessed panels.
        auto jamb=a.move(side*2.592f,.202f);
        for(float t:{-1.f,1.f}){
            box(h.m,jamb.move(.59f*t,0),y+2.292f,.116f,4.565f,.132f,deep);
            box(h.d,jamb.move(.49f*t,.018f),y+2.292f,.041f,4.381f,.051f,red);
        }
        for(float level:{.192f,1.586f,2.987f,4.368f})
            box(h.m,jamb,y+level,1.144f,.127f,.116f,deep);
        box(h.d,jamb,y+.167f,1.177f,.217f,.149f,iron);
        box(h.m,a.move(1.847f*side,.077f),y+2.236f,.182f,4.493f,.28f,red);
    }
    box(h.d,a.move(0,.145f),y+.026f,3.577f,.073f,.271f,deep);
    const float center=y+3.958f;
    auto plaque=a.move(0,.516f);
    const Paint field(0x763331,Lacquer),edge(0x40645b,Lacquer),gilt(0xc19a55,Gold);
    box(h.m,plaque.move(0,-.146f),center+.232f,1.062f,1.773f,.289f,deep);
    box(h.m,plaque.move(0,-.029f),center,1.049f,2.161f,.112f,edge);
    inscription(h,plaque,center,.817f,1.873f,35,field);
    for(float k:{-1.f,1.f}){
        box(h.d,plaque.move(k*.488f,0),center,.113f,2.14f,.088f,edge);
        box(h.d,plaque,center+1.017f*k,1.068f,.152f,.083f,edge);
        box(h.d,plaque,center+.951f*k,.877f,.021f,.092f,gilt);
        box(h.d,plaque.move(k*.422f,0),center,.019f,1.919f,.099f,gilt);
        for(int j=0;j<4;j++){
            auto point=[&](float t){
                return plaque(k*(.486f+.059f*sinf(t)),center-.93f+.471f*j+.076f*t,
                              .058f+.024f*cosf(t));
            };
            for(int i=0;i<9;i++){
                float t=tau*i/9;
                cord(h.d,point(t),point(t+tau/9),.021f,gilt,5);
            }
            auto p=plaque(.514f*k,center-.727f+.471f*j,.037f);
            tube(h.d,p,p+at(plaque.v)*.042f,.072f,.046f,8,brass,2);
        }
        for(int i=0;i<14;i++){
            auto band=[&](float t){
                return plaque(.498f*t,k*(1.051f+.047f*cosf(3*pi*t))+center,.065f);
            };
            cord(h.d,band(i/7.f-1),band((i+1)/7.f-1),.024f,gilt,5);
        }
    }
}

void forecourt(Model& model,Frame f){
    Site h(model);
    const Paint paver(0xb0aca4),border(0x969187),darkStone(0x666662),light(0xc3bfb4),
        steel(0x3f504d,Bronze),white(0xe7e2d2,Lacquer),red(0xab3b30,Lacquer);
    cloudDragon(h,f);
    for(float k:{-1.f,1.f})flankRail(h,f,k);
    // The crossing from Nanshan Road rises to the foot of the stair.
    // Each course has its own fall and two bays remain free at the root flares.
    auto pave=[&](int row,float x0,float x1,float z0,float z1,Paint material,int n){
        float dx=(x1-x0)/n;
        auto point=[&](float x,float z){auto p=f(x,z);return at(p,ground(p));};
        for(int i=0;i<n;i++){
            float x=x0+dx*(i+.5f);
            auto p=point(x,z0+.006f),q=point(x,z1-.006f);
            auto mat=material.shade(.949f+.106f*noise(391*row+int(x*91)));
            plank(h.m,p-.017f*up,q-.017f*up,dx-.012f,.104f,mat,31);
        }
    };
    for(int i=0;i<10;i++){
        float v=-35.299f+i*.607f,w=v+.607f;
        if(i<2){
            pave(i,-9.72f,-3.786f,v,w,paver,6);
            pave(i,-1.626f,9.72f,v,w,paver,11);
        }else {
            float a=i>=8?-7.56f:-9.72f;
            int n=i>=8?16:18;
            if(i&1)pave(i,a,9.72f,v,w,paver,n);
            else{
                pave(i,a,a+.54f,v,w,paver,1);
                pave(i,a+.54f,9.18f,v,w,paver,n-1);
                pave(i,9.18f,9.72f,v,w,paver,1);
            }
        }
    }
    // Inner terrace: broad slabs on axis, smaller staggered stones to the
    // sides, with a keyed margin following the change in platform width.
    for(int i=0;i<16;i++){
        float v=-27.442f+(i+.5f)*.768f;
        int n=i<6?4:10;
        float edge=i<6?4.792f:10.263f;
        float span=(edge-1.16f)/n;
        box(h.d,f.move(0,v),5.446f,2.055f,.063f,.752f,light.shade(.917f+.086f*noise(i)),31);
        for(float k:{-1.f,1.f}){
            box(h.d,f.move(k*1.091f,v),5.439f,.123f,.069f,.761f,border,31);
            for(int j=0;j<n;j++){
                float x=k*(1.16f+span*(j+.5f));
                auto mat=paver.shade(.855f+.146f*noise(i*107+int(x*91)));
                box(h.d,f.move(x,v),5.415f,span-.013f,.094f,.755f,mat,31);
            }
        }
    }
    for(float k:{-1.f,1.f}){
        // Jointed granite courses return around the raised guardian bases.
        auto plinth=f.face(5.427f*k,-12.37f,-1);
        box(h.m,plinth,5.105f,1.641f,.241f,1.631f,border,31);
        box(h.d,plinth,5.245f,1.493f,.093f,1.51f,granite,31);
        box(h.m,plinth,5.974f,1.328f,.148f,1.336f,light,31);
        for(int j=0;j<4;j++){
            auto panel=plinth.rotate(j*pi*.5f).move(0,.704f);
            box(h.d,panel,5.529f,1.142f,.421f,.058f,darkStone,31);
            box(h.d,panel.move(0,.018f),5.529f,1.033f,.333f,.045f,border,31);
            for(float t:{-1.f,1.f})
                box(h.d,panel,5.529f+t*.209f,1.264f,.048f,.083f,granite,31);
        }
        for(int row=0;row<4;row++)for(int j=0;j<8;j++){
            float x=k*(4.443f+(j+.5f)*1.156f);
            auto mat=granite.shade(.832f+.193f*noise(49*j+row));
            box(h.d,f.move(x,-10.739f),5.147f+row*.347f,1.143f,.337f,.067f,mat,31);
        }
        box(h.m,f.move(k*9.104f,-10.759f),6.432f,9.437f,.158f,.181f,light,31);
        stoneRail(h,f.move(k*6.214f,-10.519f),6.536f,3.551f,.778f,false,true,ash);
        box(h.m,f.move(k*4.757f,-25.253f),5.222f,.289f,.502f,4.765f,border,31);
    }
    // A low socketed guard, following the external paint bands in the
    // supplied image. Leave the root collar open at the mature camphor.
    auto tree=f.move(-5.6f,-25.90f);
    for(float k:{-1.f,1.f}){
        box(h.m,tree.move(0,k*1.01f),5.057f,1.544f,.171f,.164f,border,31);
        box(h.m,tree.move(.704f*k,0),5.052f,.148f,.16f,1.871f,border,31);
        for(float l:{-1.f,1.f}){
            auto p=tree(.727f*k,1.021f*l);
            drum(h.d,p,5.118f,5.254f,.061f,.047f,7,steel,2);
            for(int i=0;i<4;i++)
                drum(h.m,p,5.224f+.237f*i,5.224f+.237f*(i+1),.036f,.036f,8,(i&1)?red:white);
            drum(h.d,p,6.169f,6.206f,.041f,.034f,8,steel,2);
        }
        tube(h.d,tree(-.727f,5.72f,1.021f*k),tree(.727f,5.72f,1.021f*k),.013f,.013f,6,steel);
        tube(h.d,tree(.727f*k,5.72f,-1.021f),tree(.727f*k,5.72f,1.021f),.013f,.013f,6,steel);
        h.wall(tree(-.727f,1.021f*k),tree(.727f,1.021f*k),.054f,5,6.21f);
        h.wall(tree(.727f*k,-1.021f),tree(.727f*k,1.021f),.054f,5,6.21f);
    }
    // A worn wooden seat at the landing, with two mortised stone feet.
    auto bench=f.move(6.418f,-30.133f);
    float y=ground(bench.p);
    for(float k:{-1.f,1.f}){
        auto p=bench.move(k*.772f,0);
        box(h.m,p,y+.21f,.231f,.382f,.422f,border,31);
        box(h.d,p,y+.369f,.252f,.089f,.467f,light,31);
        box(h.d,p,y+.42f,.11f,.047f,.481f,steel,31);
    }
    for(int i=-1;i<=1;i++){
        auto a=bench.move(0,i*.167f);
        box(h.m,a,y+.461f,2.106f,.071f,.149f,oak.shade(.821f+.093f*noise(i)));
        for(float k:{-1.f,1.f})drum(h.f,a(k*.772f,0),y+.496f,y+.502f,.013f,.011f,6,steel,2);
    }
    h.wall(bench(-.953f,0),bench(.953f,0),.233f,y,y+.5f);
    h.finish(712,237,79,31);
}

// Secondary rhythm under the broad north roof: a timber grid, tie beams,
// light fittings, and brick courses following the main door axis.
void northHall(Site& h,Frame f,float floor){
    const Paint paving(0x939084),border(0x78756d),lining(0x453226,Timber);
    for(int i=-5;i<=5;i++){
        box(h.d,f.move(i*2.114f,0),floor+5.178f,.142f,.217f,18.65f,lining);
        box(h.d,f.move(0,i*1.742f),floor+5.088f,25.037f,.144f,.13f,beams);
    }
    for(float k:{-1.f,1.f}){
        auto row=f.move(0,3.207f*k);
        box(h.m,row,floor+4.827f,24.986f,.332f,.301f,beams);
        box(h.d,row,floor+4.633f,24.986f,.056f,.298f,teak);
        for(float side:{-1.f,1.f}){
            auto c=row.move(5.389f*side,0);
            bracket(h,c,floor+4.916f,1.084f,rouge,true);
            auto p=row.move(3.566f*side,0);
            pendant(h,p.p,floor+4.729f,.698f);
            auto q=f.face(side*8.043f,k*9.288f,-k);
            for(int i=-2;i<=2;i++){
                if(i==0)continue; // The middle return is split at the through-window.
                auto post=q.move(i*2.181f,0);
                box(h.d,post,floor+2.48f,.123f,4.926f,.122f,beams);
            }
            box(h.d,q,floor+.369f,8.973f,.429f,.207f,granite);
            box(h.d,q,floor+4.603f,8.989f,.204f,.154f,beams);
        }
        box(h.d,f.move(k*1.361f,0),floor+.009f,.175f,.021f,18.257f,border,31);
    }
    for(int i=-12;i<=12;i++){
        float z=i*.731f;
        for(int j=-1;j<=1;j++){
            auto mat=paving.shade(.926f+.132f*noise(i+91*j));
            box(h.d,f.move(j*.852f,z),floor+.003f,.843f,.026f,.72f,mat,31);
        }
    }
}


// The panel above the principal ridge is visible between the camphor boughs.
// A central round mirror and opposing lozenges stand free of the roof planes.
void gateCrest(Site& h,Frame f,float ridgeHeight){
    const Paint fired(0x676967,Tile),moulding(0x817f76,Tile),wash(0x657e7b,Tile),
        inlay(0xaaa798,Stone);
    const float base=ridgeHeight+.488f,center=base+.537f;
    const auto axis=at(f.v);
    auto p=f(0,center,0);
    tube(h.m,p-axis*.172f,p+axis*.172f,.896f,.896f,20,fired,3);
    for(float side:{-1.f,1.f}){
        auto front=p+axis*(.163f*side);
        tube(h.d,front,front+axis*(side*.077f),.772f,.711f,20,moulding,2);
        tube(h.d,front+axis*(side*.072f),front+axis*(side*.099f),.602f,.564f,20,fired,2);
        auto point=[&](float t,float r,float z){
            return f(r*cosf(t),center+r*sinf(t),side*z);
        };
        for(int j=0;j<16;j++){
            float q=tau*j/16.f;
            tri(h.d,point(q-.179f,.622f,.218f),point(q,.882f,.219f),point(q,.688f,.311f),moulding);
            tri(h.d,point(q+.179f,.622f,.218f),point(q,.882f,.219f),point(q,.688f,.311f),wash);
        }
        tube(h.m,front,front+axis*(side*.222f),.404f,.309f,16,inlay,2);
        tube(h.d,front+axis*(side*.214f),front+axis*(side*.307f),.311f,.117f,16,inlay,2);
        // Keep the diamond windows open. Two layers of narrow rails cross
        // in different planes so that the oblique view reads as tilework.
        auto wing=f.face(0,0,side);
        box(h.m,wing.move(4.78f,0),base+.062f,7.993f,.144f,.324f,fired);
        box(h.m,wing.move(4.78f,0),base+.973f,7.984f,.144f,.324f,fired);
        box(h.d,wing.move(4.78f,0),base+1.069f,8.014f,.067f,.387f,moulding);
        for(float x:{.856f,3.377f,4.341f,7.096f,8.058f,8.723f})
            box(h.m,wing.move(x,0),base+.522f,.121f,.824f,.301f,moulding);
        for(float x:{3.854f,7.575f}){
            box(h.m,wing.move(x,0),base+.522f,.841f,.842f,.216f,fired);
            for(float k:{-1.f,1.f}){
                auto c=wing(x,base+.518f,.103f*k);
                tube(h.d,c,c+axis*(k*side*.039f),.283f,.253f,8,moulding,2,pi/8);
            }
        }
        for(int band=0;band<2;band++){
            float a=band?4.36f:.916f,b=band?7.061f:3.35f;
            int n=band?8:7;
            for(int j=0;j<n;j++){
                float l=glm::mix(a,b,float(j)/n),r=glm::mix(a,b,float(j+1)/n);
                for(float k:{-1.f,1.f}){
                    float x=k<0?l:r,z=k<0?r:l;
                    beam(h.d,wing(x,base+.115f,.032f*k),wing(z,base+.949f,.032f*k),
                         .069f,.077f,band?wash:moulding,51);
                }
            }
        }
        auto end=wing(8.47f,base+.068f,0);
        for(int i=1;i<=5;i++){
            float t=.2f*i;
            auto next=wing(8.475f+.848f*t,base+.068f+1.343f*t*t,0);
            beam(h.m,end,next,.318f-.162f*t,.443f-.319f*t,fired);
            end=next;
        }
    }
}
