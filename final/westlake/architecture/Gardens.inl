// Ablasion at the waterline and individual courses are carried around all four faces.
void quay(Site& h,Frame f,float width,float depth,float y,bool piles=false){
    ledge(h,f,y,width,depth,slate,.186f);
    float W=width*.5f,D=depth*.5f;
    if(!piles)box(h.s,f,y*.5f-.236f,width-.141f,y+.143f,depth-.141f,joint,15);
    for(int i=0;i<4;i++){
        float w=i%2?depth:width;
        auto a=f.rotate(i*pi*.5f).move(0,i%2?W:D);
        int n=std::max(1,int(w/(piles?2.3f:1.3f)+.5f));
        if(piles){
            box(h.m,a.move(0,-.24f),y-.311f,w,.27f,.376f,ash);
            for(int j=0;j<n;j++){
                auto leg=a.move((float(j)/n-.5f)*(w-.55f),-.241f);
                box(h.s,leg,y*.5f-.35f,.405f,y+.051f,.45f,ash,15);
                box(h.m,leg,.124f,.432f,.277f,.476f,moss,15);
            }
        }else{
            int rows=std::max(2,int(y/.386f+.5f));
            float height=(y-.116f)/rows;
            for(int j=0;j<rows;j++)for(int k=0;k<n;k++){
                auto panel=a.move((float(k+.5f)/n-.5f)*w,-.092f);
                float center=(j+.5f)*height-.077f;
                Paint stone=j==0?moss:ash;
                box(h.d,panel,center,w/n-.014f,height-.014f,.132f,
                    stone.shade(.83f+noise(k*12+j+1)*.23f),1);
            }
        }
        box(h.m,a,y-.109f,w+.137f,.21f,.199f,granite);
    }
    int count=std::max(1,int(depth/.791f+.4f));
    for(int i=0;i<count;i++){
        float start=-W;
        int j=0;
        while(start<W-.036f){
            float end=std::min(W,start+1.12f+.77f*noise(157*i+j*31));
            float d=depth/count,z=-D+i*d;
            face(h.d,f(start,y+.006f,z+.007f),f(start,y+.006f,z+d-.007f),
                f(end-.016f,y+.006f,z+d-.007f),f(end-.016f,y+.006f,z+.007f),
                slate.shade(.922f+.104f*noise(71*j+37*i)));
            start=end;j++;
        }
    }
}

void interior(Site& h,Frame f,float y,float width,float depth,float ht,int nx,int nz,Paint wood,
              Paint panes,bool passage=true,bool rich=false){
    for(int k=0;k<4;k++){
        auto a=f.rotate(k*pi*.5f).move(0,(k%2?width:depth)*.5f);
        float w=(k%2)?depth:width;
        int n=k%2?nz:nx;
        for(int i=0;i<n;i++){
            float dx=w/n;
            auto p=a.move(-.5f*w+(i+.5f)*dx,0);
            if(!(passage&&k%2==0&&i==n/2)){
                auto room=panes;
                if(n==2&&i==0)room.t=.93f;
                screenWall(h,p,y,dx,ht,wood,room,k%2==0,false,rich?2:1);
            }else{
                fret(h,p,y+ht-.587f,dx,.485f,wood,2);
                for(float j:{-1.f,1.f}){
                    auto stile=p.move(j*dx*.412f,-.21f).rotate(.45f*j);
                    screenWall(h,stile,y,dx*.226f,ht-.616f,wood,panes,true);
                }
            }
            box(h.m,p.move(-.5f*dx,0),y+ht*.5f,.137f,ht,.136f,wood,15);
        }
    }
}
void watersideHall(Site& h,Frame f,float y,float w,float depth,float ht,Paint mat=beams,
                   bool pass=true,bool lite=false,bool rich=false){
    float s=std::clamp(ht*.183f,.78f,1.76f);
    int bays=std::max(3,2*int(w/8)+1);
    auto finish=RoofFinish{tile,ridge,mat,.714f*s,s,rich,!lite};
    if(!lite){
        openHall(h,f,y,w-.62f,depth-.62f,.612f*ht,bays,2,mat,s,rich);
        interior(h,f,y,w-1.4f,depth-1.53f,ht*.59f,bays,2,mat,glass,pass,rich);
    }else{
        box(h.s,f,y+.289f*ht,w-.65f,.643f*ht,depth-.61f,ivory,15);
        h.solid(f,w-.65f,depth-.61f,y,y+.643f*ht);
        for(float k:{-1.f,1.f}){
            auto row=f.face(0,k*(depth*.5f-.26f),k);
            bearing(h,row,y+.573f*ht,w,s,mat);
            for(int i=0;i<bays;i++){
                auto g=row.move((i+.5f)*w/bays-w*.5f,0);
                auto dx=w/bays;
                box(h.m,g,y+.301f*ht,dx*.78f,.361f*ht,.206f,glass,3);
                for(int j=-2;j<=2;j++)box(h.d,g.move(dx*j*.164f,.096f),y+.305f*ht,
                    .061f,.366f*ht,.066f,mat,15);
                box(h.m,g.move(-dx*.5f,0),y+.32f*ht,.211f,.642f*ht,.239f,mat);
            }
        }
    }
    xieshan(h,f,y+.62f*ht,w+1.38f*s,depth+1.34f*s,ht*.34f,finish);
}
void gardenWall(Site& h,Frame a,float y,float width,float ht,Paint plaster=ivory){
    box(h.s,a,y+ht*.47f,width,ht*1.057f,.264f,plaster,31);
    h.wall(a(-width*.5f,0),a(width*.5f,0),.128f,y-.5f,y+ht);
    box(h.m,a,y+.112f,width,.319f,.317f,ash);
    box(h.m,a,y+ht-.026f,width+.051f,.135f,.385f,ridge);
    box(h.s,a,y+ht+.072f,width+.16f,.117f,.486f,tile,31);
    int n=std::max(1,int(width/.247f));
    for(int i=0;i<n;i++){
        float x=width*((i+.5f)/n-.5f);
        cord(h.d,a(x,y+ht+.139f,-.277f),a(x,y+ht+.139f,.277f),.049f,ridge,5);
    }
}
void bench(Site& h,Frame a,float y,float width=1.83f,bool back=true){
    for(float j:{-1.f,1.f}){
        auto p=a.move((width*.5f-.194f)*j,0);
        for(float k:{-1.f,1.f})
            beam(h.m,p(0,y,.213f*k),p(0,y+.423f,.14f*k),.062f,.054f,ink);
        box(h.m,p,y+.37f,.096f,.106f,.573f,ink);
        if(back){
            auto leg=[&](float t){return p(0,y+.292f+.572f*t,-.178f-.163f*t*t);};
            for(int j=0;j<5;j++)beam(h.m,leg(j*.2f),leg((j+1)*.2f),.041f,.042f,ink);
        }
    }
    for(int j=-2;j<=2;j++){
        box(h.m,a.move(0,.106f*j),y+.457f,width,.064f,.095f,oak);
        if(back&&j>=0){
            float lift=.632f+.102f*j;
            box(h.m,a.move(0,-.178f-.163f*sq((lift-.292f)/.572f)),y+lift,width,.071f,.043f,oak.shade(.67f));
        }
    }
    h.wall(a(-width*.46f,0),a(width*.46f,0),.215f,y,y+.64f);
}

void autumnMoon(Model& model){
    auto f=readingRoom();
    constexpr float y=1.15f;
    Site h(model);
    // The whole structure stands over open water, with a north court and three separate links.
    quay(h,f.move(0,11.075f),23.3f,11.15f,y);
    quay(h,f.move(0,.5f),16.22f,10.05f,y,true);
    quay(h,f.move(0,-10.6f),24,2.79f,y,true);
    trestle(h,f(0,-9.42f),f(0,-4.29f),2.74f,y,y,Rail::Wood);
    for(float k:{-1.f,1.f}){
        quay(h,f.move(k*9,-7),4.64f,4.53f,y,true);
        walkway(h,{f(k*10.13f,-5.06f),f(k*10.13f,-2.82f),f(k*9.37f,-2.82f),
            f(k*9.37f,3.18f),f(k*9.065f,3.18f),f(k*9.065f,5.63f)},1.55f,y,Rail::Wood);
        stoneRail(h,Frame(f(k*11.5f,11.08f),k*f.v),y,11.04f,.853f,true,true,Paint(0xc2bdac,Stone,212),true);
        stoneRail(h,f.face(k*10.96f,5.712f,-1),y,1.06f,.826f);
        gardenWall(h,f.move(k*9.16f,-12.68f),1,13.39f,2.85f);
        bench(h,f.face(5.15f*k,6.04f),y,2.53f);
        // Match the three planted axes in flora/Landmarks.inl, including the roots.
        for(float z:{8.5f,14.3f}){
            if(z<9&&k>0)continue;
            auto planting=f.move(8.3f*k,z<9?z:k<0?11.84f:14.7f);
            for(float side:{-1.f,1.f}){
                box(h.m,planting.move(0,.62f*side),y+.093f,1.37f,.183f,.126f,ash);
                box(h.m,planting.move(.62f*side,0),y+.093f,.126f,.183f,1.37f,ash);
            }
            box(h.d,planting,y+.021f,1.13f,.041f,1.13f,Paint(0x554735,Earth));
            // Two recessed uplights on opposing sides of the bed. Paired
            // with the same coordinates on Terrace trees in westShape.
            for(float side:{-1.f,1.f}){
                vec2 centre=planting(.434f*side,.325f);
                drum(h.m,centre,y+.022f,y+.061f,.074f,.069f,10,patina,2);
                drum(h.m,centre,y+.061f,y+.067f,.056f,.052f,10,lamp,2);
                for(int bar=-1;bar<=1;++bar)
                    box(h.d,Frame(centre,f.u).move(0,bar*.026f),y+.069f,.109f,.005f,.005f,bronze);
            }
        }
    }
    stoneRail(h,f.move(0,16.52f),y,23.09f,.854f,true,true,Paint(0xc2bdac,Stone,212),true);
    // The marble facing the garden is shielded by the parapet. Only
    // lake-facing stone receives the strong upward wash of the channel.
    for(auto mesh:{&h.s,&h.m,&h.d,&h.f})
        for(auto& a:mesh->vertices)if(a.kind==Stone&&a.part==212.f){
            vec2 toFace=xz(a.p)-f(0,11.075f);
            if(dot(xz(a.n),toFace)<=1.f)a.part=-1;
        }
    // Underside light strips are fixed to the outward coping, as in O03.
    // Segment the sources so radiance follows the full length of the pier.
    auto toeLight=[&](Frame rail,int bays,float length){
        float gap=length/bays;
        for(int i=0;i<bays;++i){
            auto led=rail.move((i+.5f)*gap-length*.5f,0);
            box(h.m,led,y+.017f,gap-.07f,.062f,.046f,Paint(0xffd27b,Lantern,211));
            box(h.m,led,y+.072f,gap,.049f,.061f,bronze);
            box(h.d,led.move(0,-.057f),y+.051f,gap,.051f,.102f,bronze);
        }
    };
    toeLight(f.move(0,16.652f),18,23.27f);
    for(float k:{-1.f,1.f})
        toeLight(Frame(f(k*11.647f,11.074f),-k*f.v),8,11.103f);
    auto arch=f.move(0,-12.68f);
    for(float k:{-1.f,1.f})box(h.s,arch.move(2.21f*k,0),2.54f,.593f,3.23f,.69f,ivory);
    box(h.m,arch,3.93f,4.65f,.42f,.59f,beams);
    xieshan(h,arch,4.09f,5.92f,2.15f,.623f,{tile,ridge,beams,.312f,.711f,false,false});
    // Upper viewing floor. A full three-bay lower passage opens from the shore onto the lake.
    auto hall=f.move(0,.5f);
    openHall(h,hall,y,14.72f,9.55f,3.91f,3,2,beams,1.163f,true);
    interior(h,hall,y,12.51f,7.19f,3.898f,3,2,teak,Paint(0x8a8074,Window,2.21f),true,true);
    const auto finish=RoofFinish{tile,ridge,beams,.814f,1.095f,true,true,true};
    xieshan(h,hall,y+4.047f,17.6f,12.223f,2.128f,finish,.602f,beams);
    ledge(h,hall,y+4.72f,13.83f,8.479f,beams,.342f,false);
    box(h.s,hall,y+5,13.623f,1.55f,8.88f,beams,15);
    box(h.m,hall,y+5.09f,13.846f,.246f,9.155f,cedar);
    box(h.d,hall,y+5.21f,13.894f,.048f,9.167f,brass);
    // Glazed clerestory behind a second carved screen, with warm
    // lines sheltered under the plinth of the upper storey.
    for(float k:{-1.f,1.f}){
        auto end=Frame(hall(k*7.082f,0),-k*hall.v);
        for(int i=-1;i<=1;++i){
            auto panel=end.move(i*2.879f,0);
            box(h.m,panel.move(0,-.041f),6.094f,2.804f,.327f,.034f,Paint(0xf7ab46,Lantern,218),3);
            fret(h,panel,5.932f,2.84f,.326f,beams,1,true);
            for(float sign:{-1.f,1.f})
                box(h.m,panel.move(sign*1.413f,0),6.096f,.081f,.337f,.116f,teak);
        }
        box(h.m,end,5.906f,8.83f,.083f,.122f,cedar);
        box(h.m,end.move(0,.096f),6.21f,8.74f,.041f,.042f,lamp);
        box(h.m,end.move(0,.079f),6.274f,8.93f,.091f,.217f,brass);
    }
    openHall(h,hall,y+5.239f,13.343f,8.58f,2.386f,3,2,cedar,1,false,false,teak);
    interior(h,hall,y+5.272f,13.015f,8.063f,2.411f,3,2,teak,paper,false,true);
    // The end windows read across the lake. Recessed lighting is
    // different in the two rooms, even within one paper screen.
    for(auto& a:h.s.vertices)if(a.kind==Window){
        float along=glm::dot(xz(a.p)-hall.p,hall.u);
        if(std::abs(along)>6.16f&&std::abs(glm::dot(xz(a.n),hall.u))>.996f){
            a.part=a.p.y<5.3f?213.f:214.f;
        }
    }
    xieshan(h,hall,y+7.572f,15.81f,10.92f,2.82f,finish,.582f,Paint(0xf6eddc,Wall,211));
    for(float k:{-1.f,1.f}){
        for(int i=-1;i<=1;i++)for(float j:{-1.f,1.f}){
            auto p=hall(4.91f*i+j*1.931f,k*4.802f);
            pendant(h,p,y+3.82f,.626f,false);
        }
        inscription(h,hall.face(0,4.951f*k,k),y+3.434f,2.35f,.711f,20,ink);
        box(h.m,hall.move(0,4.645f*k),y+5.704f,13.32f,.095f,.127f,lamp);
    }
    // Moon-wave open hall to the west, stele pavilion to the east.
    auto booth=f.move(-9,-7).rotate(-pi*.5f);
    openHall(h,booth,y,3.72f,3.62f,3.08f,1,1,beams,.92f);
    xieshan(h,booth,y+3.04f,5.304f,5.167f,1.62f,{tile,ridge,beams,.715f,.88f,true});
    woodGuard(h,booth.move(0,-1.81f),y,3.71f,.92f,beams,true);
    // Retain an open bay. A continuous squared-spiral sill and a finer
    // transom frame a planted branch across the pool (photograph 1473).
    // This joinery is interpreted, and does not locate the photographer.
    Frame opening=booth.move(0,1.81f);
    box(h.m,opening,y+.193f,3.72f,.114f,.16f,dark);
    box(h.m,opening,y+.887f,3.71f,.092f,.128f,dark);
    box(h.d,opening,y+.831f,3.71f,.039f,.104f,oak);
    h.wall(opening(-1.859f,0),opening(1.859f,0),.074f,y,y+.961f);
    auto key=[&](int n,float low,float height,float w,bool flipped){
        constexpr float span=3.478f;
        float dx=span/n;
        for(int i=0;i<n;++i){
            auto atKnot=[&](float u,float v){
                return opening(dx*(i+u)-span*.5f,y+low+height*(flipped?1.f-v:v),0);
            };
            auto bar=[&](float u,float v,float s,float t){
                auto p=atKnot(u,v),q=atKnot(s,t);
                Frame member(xz(.5f*(p+q)),opening.u);
                box(h.d,member,(p.y+q.y)*.5f,std::abs(s-u)*dx+w,
                    std::abs(v-t)*height+w,u==s?.076f:.081f,dark);
            };
            bar(0,0,0,.731f); bar(0,.731f,.57f,.731f);
            bar(.57f,.731f,.57f,.261f); bar(.57f,.261f,.29f,.261f);
            bar(.29f,.261f,.29f,0);bar(.793f,.525f,.793f,1);
            bar(.793f,.525f,1,.525f);bar(.305f,.998f,.305f,.495f);
        }
        box(h.m,opening,y+low+height,span+.06f,.044f,.086f,dark);
        box(h.m,opening,y+low,span+.06f,.044f,.086f,dark);
    };
    key(8,.259f,.539f,.039f,false);
    key(10,2.152f,.408f,.029f,true);
    box(h.m,opening,y+2.696f,3.741f,.196f,.137f,beams);
    for(auto bed:{f.move(-5.39f,-9.946f),f.move(-2.61f,-9.812f)}){
        box(h.m,bed,y+.092f,1.339f,.18f,1.037f,ash);
        box(h.d,bed,y+.179f,1.188f,.039f,.912f,Paint(0x483226,Earth));
        for(int i:{-1,1}){
            box(h.d,bed.move(.637f*i,0),y+.194f,.096f,.124f,1.061f,granite);
            box(h.d,bed.move(0,.475f*i),y+.194f,1.311f,.119f,.098f,granite);
        }
        h.wall(bed(-.512f,0),bed(.512f,0),.509f,y,y+.25f);
    }
    h.finish(2440,465,114,33);
    monument(model,f.move(9,-7),2,y);
}


#include "BeishanSeat.inl"

void northBank(Model& model){
    // The classic snow view looks along the Beishan embankment. Sample its true southern edge.
    Site h(model);
    auto bank=[](float x){
        float lo=-1892,hi=-1848;
        for(int j=0;j<15;j++){
            float z=(lo+hi)*.5f;
            if(bankDistance({x,z})>0)lo=z;else hi=z;
        }
        return vec2(x,hi+.067f);
    };
    for(int i=0;i<28;i++){
        auto a=bank(69+5.0f*i),b=bank(74+5.0f*i);
        Frame walk(.5f*(a+b),b-a);
        float length=glm::distance(a,b),level=1.084f;
        auto p=at(a,level),q=at(b,level);
        plank(h.s,p-.687f*up,q-.687f*up,.594f,1.313f,ash);
        plank(h.m,p-.127f*up,q-.127f*up,.766f,.26f,granite);
        vec3 back(0,0,-4.927f);
        auto snowPaving=[&](Mesh& m,vec3 a0,vec3 b0,vec3 c0,vec3 d0,Paint paving){
            auto first=m.vertices.size();
            paving.t=51;
            face(m,a0,b0,c0,d0,paving);
            for(auto j=first;j<m.vertices.size();j++){
                vec3 r=m.vertices[j].p;
                float u=glm::clamp((r.x-p.x)/(q.x-p.x),0.f,1.f);
                m.vertices[j].uv={r.x,glm::mix(p.z,q.z,u)-r.z};
            }
        };
        snowPaving(h.m,p,q,q+back,p+back,slate);
        h.floor(walk.move(0,-2.428f),length+.244f,5.141f,level);
        for(int j=0;j<6;j++)for(int k=0;k<4;k++){
            auto c=glm::mix(p,q,(k+.005f)*.25f)+up*.007f;
            auto d=glm::mix(p,q,(k+.995f)*.25f)+up*.007f;
            auto r=back*((j+.012f)/6),s=back*((j+.988f)/6);
            snowPaving(h.d,c+r,d+r,d+s,c+s,slate.shade(.966f+.076f*noise(37*i+j+319*k)));
        }
    }
    beishanSeat(h,Frame({103.396f,-1863.891f},{.994f,-.112f}),1.09f,true);
    for(float x:{82.f,121.f,145.f,169.f}){
        auto b=bank(x);
        beishanSeat(h,Frame(b-1.23f*south,{.993f,-.119f}),1.093f);
    }
    Frame plane({108,-1865.4f});
    box(h.m,plane,1.105f,1.464f,.036f,1.46f,Paint(0x524331,Earth),16);
    for(float k:{-1.f,1.f}){
        box(h.m,plane.move(0,.721f*k),1.137f,1.583f,.107f,.086f,granite);
        box(h.m,plane.move(.721f*k,0),1.137f,.086f,.107f,1.49f,granite);
    }
    h.finish(1044,420,65,20);
    auto p=Frame({217.79f,-1836.29f},{.741f,-.671f});
    Site pavilion(model);
    quay(pavilion,p,13.52f,10.81f,1.24f);
    openHall(pavilion,p,1.24f,11.33f,8.32f,3.25f,3,2,beams,1.011f);
    for(float k:{-1.f,1.f}){
        auto a=p.face(0,k*4.17f,k);
        inscription(pavilion,a.move(0,.16f),3.931f,2.199f,.52f,22,ink);
        for(int i=-1;i<=1;i++){
            fret(pavilion,a.move(3.76f*i,0),3.614f,3.568f,.464f,beams);
            if(i!=0)woodGuard(pavilion,a.move(3.76f*i,0),1.24f,3.693f,.826f,beams);
        }
        woodGuard(pavilion,Frame(p(k*5.64f,0),p.v),1.24f,8.16f,.776f,beams);
    }
    xieshan(pavilion,p,4.51f,13.87f,10.77f,2.61f,{tile,ridge,beams,1.02f,1.148f},.656f);
    pavilion.finish(2240,355,97,23);
    monument(model,Frame(anchor("duan_marker"),{-.73f,.68f}),3,1.094f);
    // Mucai, above the west end of Xiling bridge.
    Site tomb(model);
    auto mt=Frame(anchor("mucai"),{.672f,-.74f});
    float y=baseHeight(mt.p)+.133f;
    drum(tomb.s,mt.p,y-.51f,y,3.38f,3.381f,6,granite,2,pi*.114f,false);
    belvedere(tomb,mt,y,2.266f,6,3.344f,1.016f,2.059f,beams,true);
    drum(tomb.m,mt.p,y,y+.313f,1.84f,1.77f,20,granite,2);
    lathe(tomb.m,mt.p,y+.275f,1,20,ash,{{0,1.64f},{.46f,1.48f},{.83f,1.13f},{1.13f,.699f},{1.227f,.153f}});
    tomb.wall(mt.p,mt.p,1.736f,y,y+1.429f);
    tomb.finish(1930,471,88,28);
    monument(model,Frame(anchor("sudi"),spans[3].axis),0,1.056f);

    springAvenue(model);
}

#include "Yudai.inl"

void yudaiGarden(Model& model){
    Site h(model);
    Frame a(anchor("yudai"),{.955f,-.298f});
    // Three lintel openings under the covered central bay, not a single high round arch.
    constexpr float y=4.475f,r=4.74f,base=1.205f,w=9.4f;
    const Paint stone(0x67665f),guard(0x77786e),wood(0x4b372d,Timber),beamWood(0x3e3029,Timber);
    ledge(h,a,y,r*2,w,stone,.717f);
    // Six double-eye panels sit over the flat head. Continue both bands on
    // the incline at the same pitch as the stone treads, including the bores.
    auto parapet=[&](vec3 p,vec3 q,int count){yudaiRail(h,a,p,q,count,guard,stone);};
    for(float k:{-1.f,1.f}){
        auto pier=a.move(k*3.365f,0);
        box(h.s,pier,1.522f,2.13f,4.502f,w+.036f,stone.shade(.81f));
        box(h.m,pier,.116f,2.202f,.512f,w+.113f,moss);
        for(int j=0;j<8;j++)box(h.m,pier,.549f+j*.421f,2.158f,.411f,w+.058f,
            stone.shade(.849f+.196f*noise(j)));
        box(h.m,pier,3.622f,2.426f,.334f,w+.095f,guard);
        for(float side:{-1.f,1.f}){
            // Triangular cutwaters project from the masonry face at both ends.
            auto front=pier.face(0,side*(w*.5f-.047f),side);
            for(int row=0;row<11;row++){
                float y0=-.383f+.369f*row,y1=y0+.361f;
                auto pt=[&](float x,float y){return front(x*.933f,y,1.121f*(1-fabsf(x)));};
                for(float d:{-1.f,1.f})
                    face(h.m,pt(0,y0),pt(d,y0),pt(d,y1),pt(0,y1),
                        row<2?moss:stone.shade(.915f+.114f*noise(row)));
                tri(h.m,pt(0,y1),pt(1,y1),pt(-1,y1),guard);
            }
            h.wall(front(-.866f,0),front(0,1.036f),.05f,-1,3.65f);
            h.wall(front(0,1.036f),front(.866f,0),.05f,-1,3.65f);
        }
        auto p=a(k*r,y,0),q=a(k*16.f,base,0);
        plank(h.s,p-.343f*up,q-.343f*up,w,.681f,stone);
        auto border=at(a.v)*((w*.5f+.018f)*k);
        for(float x:{-1.f,1.f}){
            auto start=a(x*r,y,0)+border,end=a(x*16,base,0)+border;
            plank(h.m,start-up*.372f,end-up*.372f,.207f,.079f,stone.shade(.71f));
            plank(h.m,start-up*.509f,end-up*.509f,.146f,.182f,guard);
        }
        auto start=a(-r,y,0)+border,end=a(r,y,0)+border;
        plank(h.m,start-up*.372f,end-up*.372f,.207f,.079f,stone.shade(.71f));
        plank(h.m,start-up*.509f,end-up*.509f,.146f,.182f,guard);
        for(float s:{-1.f,1.f}){
            auto cap=pier.move(0,s*w*.5f);
            box(h.m,cap,3.732f,2.73f,.197f,.528f,stone);
            for(int j=-2;j<=2;j++)box(h.m,cap.move(j*.467f,0),
                3.577f,.286f,.206f,.389f,guard.shade(.827f));
        }
        h.floor(a.move(k*(r+16.f)*.5f,0),16.f-r+.02f,w,.5f*(y+base),k*(base-y)/(16.f-r));
        h.roof(a.move(k*(r+16.f)*.5f,0),16.f-r,w,.5f*(y+base)-.61f);
        for(int i=0;i<29;i++){
            auto v=glm::mix(p,q,(i+.5f)/29);
            for(float fl:{-1.f,1.f})
                box(h.d,Frame(xz(v)+a.v*(fl*2.78f),a.u),v.y-.05f,.39f,.236f,3.45f,slate,31);
        }
        plank(h.m,p+.029f*up,q+.029f*up,2.167f,.087f,ash);
        for(float fl:{-1.f,1.f}){
            auto d=a.v*(1.083f*fl);
            plank(h.d,p+at(d,.085f),q+at(d,.085f),.161f,.137f,granite);
        }
        float x0=k<0?7.688f:7.488f,slope=(y-base)/(16.f-r);
        yudaiAbutment(h,a,k,x0,w,y-.619f-slope*(x0-r),slope,stone);
        trestle(h,a(k*15.963f,0),a(k*29.8f,0),w-.135f,base,1.074f,
            Rail::Rock,false,false,false,guard);
        float z=k*(w*.5f-.134f);
        parapet(a(-r,y,z),a(r,y,z),6);
        for(float u:{-1.f,1.f})parapet(a(u*r,y,z),a(u*16,base,z),7);
    }
    h.roof(a,2*r,w,y-.667f);
    openHall(h,a,y,7.949f,6.122f,3.44f,3,1,wood,1.16f,false,false,guard);
    RoofFinish roof{Paint(0x343d3e,Tile),Paint(0x555e5d,Tile),beamWood,.794f,1.176f};
    roof.sealRidge=true;
    xieshan(h,a,y+3.485f,12.615f,9.417f,1.489f,roof,.572f);
    for(float k:{-1.f,1.f}){
        for(int i=-1;i<=1;i++)fret(h,a.face(i*2.645f,k*3.064f,k),y+2.685f,2.346f,.487f,beamWood,1,true);
        auto panel=a.face(0,k*2.103f,k);
        box(h.m,panel,y+4.308f,6.906f,.581f,.186f,beamWood);
        box(h.m,panel,y+4.629f,7.063f,.103f,.239f,wood);
        fret(h,panel,y+4.697f,6.721f,.607f,beamWood,1,true);
        for(int i=-2;i<=2;i++)box(h.m,panel.move(i*1.694f,0),y+5.038f,.24f,.991f,.243f,wood);
        box(h.m,a.move(3.424f*k,0),y+5.056f,.177f,1.238f,4.242f,beamWood);
    }
    xieshan(h,a,y+5.433f,9.623f,6.847f,2.126f,roof,.65f);
    yudaiCrest(h,a,y+8.065f,guard);
    h.finish(2010,517,321,33);
    monument(model,Frame(anchor("quyuan_marker")),1,1.063f);
}

#include "GardenWalk.inl"
#include "Yingxun.inl"

#include "LotusCourt.inl"

void lotusCourt(Model& model){
    lotusBuildings(model);
    lotusCrossings(model);
    constexpr float ht=1.078f;

    Site jiuqu(model);
    nineTurns(jiuqu,ht);
    walkway(jiuqu,{{-1461.04f,-797.28f},{-1468.06f,-775.45f},{-1472.13f,-773.94f}},2.27f,ht,Rail::Wood);
    trestle(jiuqu,{-1546.03f,-936.28f},{-1543.99f,-947.2f},2.14f,ht,ht,Rail::Rock);
    joinBridgeDetail(jiuqu);
    jiuqu.finish(1315,318,65,19);
    Site eastPond(model);
    walkway(eastPond,{{-1454.37f,-747.58f},{-1449.63f,-748.97f},
        {-1436.76f,-721.32f},{-1408.69f,-726.57f},{-1383.24f,-637.81f}},2.133f,ht,Rail::Low);
    for(auto pair:std::initializer_list<std::pair<vec2,vec2>>{
        {{-1621.93f,-649.41f},{-1623.74f,-660.2f}},{{-1565.44f,-645.79f},{-1556.79f,-655.05f}},
        {{-1552.48f,-612.15f},{-1547.77f,-610.25f}}})
        trestle(eastPond,pair.first,pair.second,2.11f,ht,ht,Rail::Rock);
    eastPond.finish(1040,220,46,19);
    Site house(model);
    Frame houseFrame({-1461.3f,-810.1f},{.079f,.997f});
    quay(house,houseFrame,26.49f,9.83f,1.126f,true);
    watersideHall(house,houseFrame,1.126f,25.11f,8.81f,6.39f,beams,true,false);
    house.finish(1300,211,54,18);
    yudaiGarden(model);
}


// Huagang's older enclosed fish garden and the present red carp pond are separate sites.
void carpGarden(Model& model){
    Site h(model);
    constexpr float y=1.04f;
    const vec2 align(.986f,-.166f);
    Frame terrace({-871.37f,1351.6f},align);
    quay(h,terrace,8.97f,9.814f,y);
    auto a=Frame({-873.16f,1341.24f},{.99f,-.14f});
    auto b=Frame({-864.692f,1357.956f},{.961f,-.275f});
    auto c=Frame({-863.421f,1372.301f},{.982f,-.188f});
    quay(h,a,10.16f,11.738f,y+.026f);
    quay(h,b,7.72f,10.91f,y+.064f);
    quay(h,c,6.447f,7.017f,y+.081f);
    auto court=Frame({-864.676f,1366.465f},align);
    quay(h,court,5.204f,7.277f,y+.056f);
    // Damp stone courses under the coping, with the same streaks used
    // on other waterside masonry. The upper paving keeps its dry tone.
    for(Mesh* m:{&h.s,&h.m,&h.d})for(auto& v:m->vertices) {
        if(v.kind!=Stone&&v.kind!=Moss)continue;
        if(v.kind==Stone)v.part=60.f;
        v.color*=vec3(.78f,.828f,.795f);
    }
    watersideHall(h,a.rotate(pi*.5f),y+.026f,11.01f,9.25f,5.797f,cedar);
    // Narrow gallery follows the measured bend of W1151912727.
    auto link=Frame({-871.578f,1350.461f},align).rotate(pi*.5f);
    openHall(h,link,y,7.57f,3.11f,2.946f,3,1,cedar,.843f);
    xieshan(h,link,y+3,9.25f,4.683f,1.303f,{tile,ridge,cedar,.581f,.817f},.514f);
    for(float s:{-1.f,1.f}){
        for(int j=-1;j<=1;j++){
            auto p=link.face(j*2.53f,s*1.531f,s);
            if(j!=0||s>0)screenWall(h,p,y,2.524f,2.786f,cedar,ivory,false,false,2);
            else fret(h,p,y+2.161f,2.448f,.526f,cedar,1);
        }
    }
    // The small polygonal fishing room projects over the water, joined to the rear gallery.
    auto study=b.move(-1.05f,-.509f);
    openHall(h,b,y+.064f,5.633f,9.14f,3.264f,2,3,cedar,.953f);
    xieshan(h,b.rotate(pi*.5f),y+3.283f,10.474f,6.651f,1.731f,{tile,ridge,cedar,.783f,.907f});
    auto bay=study.rotate(pi*.5f);
    belvedere(h,bay,y+.064f,2.567f,6,3.209f,1.031f,1.864f,cedar);
    // Matching lime-plastered side bays: square windows with through
    // openings, recessed stiles, and a stepped border on both faces.
    // Retain the original low sill footprint and the lit middle screen.
    auto sideWindow=[&](Frame f,bool byPost){
        constexpr float z=.164f,H=3.058f,w=2.887f;
        // The south opening fits between the gallery post and the corner.
        float x=byPost?.362f:0.f,u=byPost?.612f:.735f,low=1.597f-u,high=1.597f+u;
        auto opening=f.move(x,0);
        constexpr float floor=y+.062f;
        Paint lime(0xf4f1e8,Wall);
        const auto first=h.s.vertices.size();
        box(h.s,f,floor+low*.5f,w,low,z,lime);
        box(h.s,f,floor+(H+high)*.5f,w,H-high,z,lime);
        for(float sign:{-1.f,1.f}){
            float width=w*.5f-u-sign*x;
            auto pier=f.move(sign*(w-width)*.5f,0);
            box(h.s,pier,floor+(low+high)*.5f,width,high-low,z,lime);
            box(h.m,opening.move(sign*u,0),floor+low+u,.074f,2*u,.206f,cedar);
        }
        // Continuous plaster across the joints of the lintel and piers.
        for(auto i=first;i<h.s.vertices.size();++i){
            auto& v=h.s.vertices[i];
            v.color=lime.c*(.934f+.066f*(v.p.y-floor)/H);
        }
        box(h.m,f,floor+.063f,w,.126f,.211f,ash);
        for(float level:{low,high})box(h.m,opening,floor+level,2*u+.083f,.084f,.216f,cedar);
        for(float face:{-1.f,1.f})for(float sign:{-1.f,1.f}){
            auto trim=f.move(0,face*.094f);
            float middle=floor+low+u;
            box(h.d,trim.move(sign*1.107f,0),middle,.028f,2.19f,.031f,pine);
            box(h.d,trim,middle+sign*1.095f,2.236f,.028f,.031f,pine);
            for(float opposite:{-1.f,1.f}){
                auto corner=trim.move(sign*.976f,0);
                box(h.d,corner,middle+opposite*.879f,.246f,.029f,.035f,pine);
                box(h.d,corner.move(-sign*.116f,0),middle+opposite*.987f,.029f,.217f,.036f,pine);
            }
        }
        fret(h,opening,floor+low+.015f,2*u-.029f,.26f,oak,1);
        fret(h,opening,floor+high-.275f,2*u-.029f,.26f,oak,1);
        for(int i=-2;i<=2;++i)
            box(h.d,opening.move(i*u*.32f,0),floor+low+u,.034f,2*u-.489f,.058f,oak);
        h.wall(f(-w*.5f,0),f(w*.5f,0),.081f,floor,floor+H);
    };
    for(int k=0;k<6;k++){
        auto faceFrame=bay.rotate(k*pi/3).move(0,2.562f);
        if(k==0)screenWall(h,faceFrame,y+.062f,2.887f,3.058f,oak,paper,false,false,2);
        if(k==1||k==5)sideWindow(faceFrame,k==5);
    }
    openHall(h,court,y+.056f,4.298f,6.548f,2.744f,1,2,cedar,.777f);
    xieshan(h,court.rotate(pi*.5f),y+2.84f,7.746f,5.734f,1.291f,{tile,ridge,cedar,.623f,.796f});
    belvedere(h,c,y+.082f,2.491f,6,3.218f,.864f,1.712f,cedar);
    // Openwork below the west eaves, above the visitor's head.
    // Each fillet returns into a column, leaving the lower bays open.
    auto valance=[&](Frame panel,float sill,float span){
        fret(h,panel,sill,span,.391f,oak,1);
        box(h.m,panel,sill-.022f,span+.073f,.063f,.113f,teak);
        for(float sign:{-1.f,1.f}){
            auto end=panel.move(sign*(span*.5f-.023f),0);
            box(h.m,end,sill+.168f,.064f,.48f,.109f,cedar);
            beam(h.d,end(0,sill-.176f,0),end(-sign*.227f,sill,0),
                 .063f,.069f,oak);
        }
    };
    for(float dz:{-1.637f,1.637f})
        valance(court.move(-2.149f,dz).rotate(pi*.5f),y+.056f+2.153f,3.15f);
    for(int side=0;side<6;++side){
        auto panel=c.rotate(side*pi/3).move(0,2.491f);
        auto end=panel.move(-2.491f*tanf(pi/6),0);
        for(float h0:{.239f,2.43f})
            drum(h.d,end.p,y+.082f+h0,y+.114f+h0,.153f,.154f,12,brass);
    }
    h.finish(1281,327,72,28);

    Site paths(model);
    walkway(paths,{{-953.97f,1388.37f},{-952.57f,1383.91f},{-950.25f,1381.14f},
        {-941.49f,1380.4f},{-928.55f,1376.59f},{-926.4f,1363.65f}},2.444f,1.058f,Rail::Rock);
    walkway(paths,{{-888.77f,1305.56f},{-890.68f,1302.f},{-891.13f,1293.14f},
        {-886.68f,1293.01f},{-886.88f,1287.17f},{-888.88f,1286.91f},{-890.04f,1274.46f}},
        1.96f,1.077f,Rail::Wood);
    walkway(paths,{{-885.1f,1444.48f},{-882.37f,1446.58f},{-876.74f,1448.14f}},2.37f,1.081f,Rail::Rock);
    walkway(paths,{{-854.34f,1324.21f},{-853.41f,1318.97f}},2.53f,1.066f,Rail::Rock);
    paths.finish(1221,267,67,28);
    Site peony(model);
    Frame studySite({-957.96f,1424.35f},{.99f,-.107f});
    auto floor=baseHeight(studySite.p)+.191f;
    ledge(peony,studySite,floor,7.8f,7.6f,granite,.584f);
    belvedere(peony,studySite,floor,2.94f,6,3.261f,1.327f,2.133f,beams,false,true,true);
    peony.finish(1376,254,74,21);
    Site eastGarden(model);
    auto gate=Frame({-728.34f,1212.13f},{1,-.031f});
    float level=baseHeight(gate.p)+.128f;
    ledge(eastGarden,gate,level,7.696f,8.26f,ash,.529f);
    openHall(eastGarden,gate,level,6.684f,7.021f,3.311f,3,2,pine);
    xieshan(eastGarden,gate,level+3.322f,8.78f,8.794f,2.227f);
    trestle(eastGarden,{-710.46f,1183.47f},{-693.48f,1176.76f},3.882f,1.079f,1.088f,Rail::Rock);
    eastGarden.finish(1481,266,69,25);
    monument(model,Frame(anchor("huagang_entry"),{-.358f,-.933f}),5,1.056f);
}

void willowGarden(Model& model){
    Site h(model);
    auto f=willowGate();
    float y=baseHeight(f.p)+.165f;
    Paint buff(0xd8bf93,Stone);
    ledge(h,f,y,23.244f,6.938f,slate,.704f);
    for(float k:{-1.f,1.f}){
        auto row=f.face(0,2.036f*k,k);
        for(float x:{-9.414f,-6.228f,-2.986f,2.986f,6.228f,9.414f}){
            auto post=row.move(x,0);
            box(h.s,post,y+2.36f,.553f,4.722f,.521f,buff);
            box(h.m,post,y+.163f,.712f,.382f,.669f,granite);
            box(h.m,post,y+4.643f,1.25f,.403f,.651f,buff);
            box(h.m,post.move(0,.231f),y+4.842f,.468f,.298f,1.832f,buff);
            for(float j:{-1.f,1.f})beam(h.d,post(0,y+4.2f,.012f),
                post(j*.564f,y+4.612f,.012f),.55f,.228f,buff);
            box(h.d,post.move(0,.329f),y+3.81f,.362f,.081f,.085f,lamp);
            h.wall(post.p,post.p,.318f,y,y+4.816f);
        }
        box(h.s,row,y+4.094f,21.942f,.529f,.513f,buff);
        box(h.m,row,y+4.947f,22.266f,.222f,.541f,buff);
        inscription(h,row.move(0,.309f),y+4.423f,3.643f,.898f,23,ink);
        // The outer approach slopes up to the street. The inner path joins
        // the shaded avenue. Build each as continuous treads at local grade.
        float length=k<0?21.f:24.f;
        float start=3.39f;
        float w=k<0?9.516f:6.7f;
        for(int i=0;i<12;i++){
            float z=start+(length-start)*i/12;
            float z1=start+(length-start)*(i+1)/12;
            auto atZ=[&](float t){
                return t<=start?y:std::max(ground(f(-w*.51f,k*t)),ground(f(w*.51f,k*t)))+.082f;
            };
            float a=atZ(z),b=atZ(z1);
            auto p=f(0,a,k*z),q=f(0,b,k*z1);
            plank(h.m,p-.111f*up,q-.111f*up,w,.223f,slate.shade(.941f+.086f*noise(i+k)),31);
            h.floor(Frame((xz(p)+xz(q))*.5f,k*f.v),z1-z+.026f,w,.5f*(a+b),(b-a)/(z1-z));
            for(float sign:{-1.f,1.f}){
                auto delta=at(f.u)*(w*.487f*sign);
                plank(h.m,p+delta,q+delta,.27f,.109f,granite,31);
                auto strip=at(f.u)*(w*.235f*sign);
                plank(h.d,p+strip,q+strip,.155f,.03f,shadow,31);
                if(i%2==0){
                    auto light=Frame(xz(p+delta),f.u);
                    box(h.d,light,a+.195f,.19f,.319f,.19f,ink);
                    box(h.d,light,a+.415f,.171f,.157f,.17f,lamp);
                    box(h.d,light,a+.506f,.206f,.041f,.211f,ink);
                }
            }
        }
    }
    box(h.s,f,y+5.329f,20.766f,.713f,4.725f,buff);
    xieshan(h,f,y+5.131f,23.374f,6.715f,.911f,{tile,ridge,buff,.125f,.958f},.428f,buff);
    box(h.s,f,y+6.266f,19.722f,.524f,.697f,buff);
    for(int j=-3;j<=3;j++)box(h.m,f.move(j*2.958f,0),y+5.934f,.32f,.418f,5.853f,buff);
    h.finish(1290,291,68,24);
    Site park(model);
    stoneBridge(park,{{541.51f,339.19f},{.65f,.7599f},12.644f,4.372f,3.741f,1.038f},-1,1.667f,0,GardenStone::Willow);
    trestle(park,{545.17f,310.33f},{539.58f,315.881f},2.514f,1.071f,1.067f,Rail::Rock);
    trestle(park,{495.68f,434.37f},{520.62f,440.741f},2.59f,1.054f,1.066f,Rail::Rock);
    walkway(park,{{526.2f,438.2f},{547.81f,438.03f},{576.85f,437.3f}},2.25f,1.073f,Rail::Low);
    park.finish(1352,204,57,21);
    monument(model,Frame(anchor("liulang_marker")),4,baseHeight(anchor("liulang_marker")));
    monument(model,Frame(anchor("hongchun")),7,baseHeight(anchor("hongchun")));
}

void gardens(Model& model){
    autumnMoon(model);
    northBank(model);
    lotusCourt(model);
    carpGarden(model);
    willowGarden(model);
}
