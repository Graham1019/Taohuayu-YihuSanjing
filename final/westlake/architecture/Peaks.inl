// © OpenStreetMap contributors, ODbL. Horizontal anchors are centroids of
// the four surveyed corners, in this scene's WGS84 frame. w1417737301 is
// the entire precinct, not an individual hall. Internal axes, eaves and
// levels are estimates from south aerial and north telephoto photographs.
// Keep both structures off the summit nodes, and keep the DEM unchanged.
namespace summits {
const Paint glaze(0x373e42,Tile),coping(0x73726a,Tile),brown(0x572c22,Lacquer),
    stucco(0x92382e,Wall),lime(0xe1dbc8,Wall),stone(0x848479,Stone),base(0x585950,Stone),
    sill(0xab8c66,Timber),paperLight(0xb5966d,Window,.142f),dusk(0x3c3229,Window,.047f);
Frame precinct(){return Frame(fromWGS(120.140120525,30.216755075),{.82348163f,-.56734294f});}
Frame tea(){return Frame(fromWGS(120.13634815,30.223045725),{.99696786f,.0778145f});}
Frame rest(){return Frame(trail::center(),trail::axis());}

// Downhill faces are retaining walls. Each stem reaches the actual slope,
// even on the much steeper west corners. Only their stone caps count as decks.
void platform(Site& h,Frame a,float y,float w,float d,Paint mat=slate){
    ledge(h,a,y,w,d,mat,.258f);
    float b=y;
    for(int s=0;s<4;++s){
        Frame f=a.rotate(.5f*pi*s);
        float width=s%2?d:w,depth=s%2?w:d;
        int sections=int(width/3)+1;
        auto side=f.move(0,depth*.5f);
        for(int i=0;i<=sections;++i)
            b=std::min(b,ground(side(width*(float(i)/sections-.5f),0)));
        box(h.m,side.move(0,.012f),y-.206f,width+.09f,.116f,.132f,stone);
    }
    box(h.s,a,(y+b-.67f)*.5f,w-.09f,y-b+.186f,d-.09f,base,15);
    h.solid(a,w-.08f,d-.08f,b-.56f,y-.244f);
}
void facing(Site& h,Frame f,float top,float width){
    // Uneven, staggered courses. Buried blocks are omitted.
    for(int r=0;r<14;r++){
        float y=top-.31f-r*.723f;
        for(float x=-width*.5f;x<width*.5f-.001f;){
            int seed=int(f.p.x*367)+7*int(x*51)+r*37;
            float w=std::min(width*.5f-x,x==-width*.5f&&r%2?.73f:1.238f+.723f*noise(seed));
            auto q=f.move(x+.5f*w,-.048f);
            if(w>.05f&&y>ground(q.p)-.47f)
                box(h.d,q,y-.341f,w-.031f,.697f,.089f+.086f*noise(seed+1),
                    stone.shade(.694f+.208f*noise(seed+2)),1);
            x+=w;
        }
    }
}
void flight(Site& h,vec2 from,vec2 to,float low,float high,float width,bool cheek=true){
    float run=glm::distance(from,to);
    Frame q((from+to)*.5f,to-from);
    float foot=std::min({ground(from),ground(to),low,high})-.72f;
    float cap=std::min(low,high)-.18f;
    plank(h.s,at(from,low-.285f),at(to,high-.285f),width-.05f,.396f,stone);
    box(h.s,q,.5f*(foot+cap),run-.039f,cap-foot,width-.13f,base,15);
    for(float k:{-1.f,1.f}){
        auto a=from+q.v*(k*(.5f*width-.049f)),b=to+q.v*(k*(.5f*width-.049f));
        face(h.s,at(a,cap-.072f),at(b,cap-.072f),at(b,high-.236f),at(a,low-.236f),stone.shade(.864f));
    }
    stairs(h,from,to,low,high,width,granite,cheek);
}
void segment(Site& h,Frame f,float y,float w,float ht,Paint paint,float depth=.32f){
    box(h.s,f,y+.5f*ht,w,ht,depth,paint);
    h.wall(f(-.5f*w,0),f(.5f*w,0),.5f*depth,y,y+ht);
}
void enclosure(Site& h,Frame f,float y,float w,float ht,Paint paint){
    segment(h,f,y,w,ht,paint,.46f);
    box(h.m,f,y+.337f,w+.02f,.675f,.529f,stone);
    for(float k:{-1.f,1.f}){
        auto p=f(-.5f*w,y+ht+.175f,0),q=f(-.5f*w,y+ht,.37f*k);
        auto run=at(f.u)*w;
        face(h.s,p,p+run,q+run,q,glaze);
        plank(h.m,q,q+run,.124f,.131f,burnt,51);
    }
    box(h.m,f,y+ht+.15f,w+.06f,.16f,.18f,coping);
}
void plinth(Site& h,Frame a,float y,float w,float d,float rise,Paint mat=granite){
    box(h.s,a,y-.5f*rise,w-.27f,rise+.03f,d-.27f,stone,15);
    box(h.s,a,y-.105f,w,.21f,d,mat,31);
    box(h.m,a,y-.265f,w-.125f,.12f,d-.125f,ash);
    box(h.m,a,y-rise+.117f,w-.09f,.234f,d-.09f,base);
    h.floor(a,w,d,y);
    h.solid(a,w-.246f,d-.246f,y-rise-.12f,y-.202f);
}

RoofFinish porcelain(float curl,float scale=1,bool details=false) {
    return {glaze,coping,brown,curl,scale,false,details,false,true};
}
void bud(Site& h,vec2 p,float y,float s){
    lathe(h.s,p,y,s,8,coping,{{-.11f,.221f},{.116f,.232f},{.238f,.107f},
        {.38f,.172f},{.49f,.148f},{.62f,.062f},{.685f,.102f},{.748f,.096f},{1,.019f}});
    for(float t:{.131f,.289f,.604f,.746f})
        drum(h.d,p,y+(t-.027f)*s,y+(t+.014f)*s,t>.5f?.109f*s:.171f*s,t>.5f?.116f*s:.192f*s,10,brass,3);
}
// The two nested horseshoe-shaped coping tiles on each end of the main ridge
// read at lake distance. All round ends and beads live on the close tier.
void crest(Site& h,Frame f,float y,float half,float size){
    for(float k:{-1.f,1.f}){
        auto q=f.move(k*half,0);
        auto atY=[&](float u,float t){return q(size*u*k,y+size*t,0);};
        auto last=atY(-.23f,.16f);
        for(vec2 p: {vec2(.02f,.27f),vec2(.067f,.52f),vec2(.039f,.764f),vec2(-.116f,1.031f)}){
            auto next=atY(p.x,p.y);
            beam(h.s,last,next,.32f*size,(.461f-.25f*p.y)*size,coping,51);
            last=next;
        }
        for(float t:{-.18f,.18f}){
            auto a=q(-k*.258f*size,y+.466f*size,t*size);
            tube(h.m,a,a+at(q.v)*(t*.5f*size),.149f*size,.113f*size,9,coping,3);
        }
    }
    for(float i:{-1.f,0.f,1.f}){
        auto p=f.move(half*i*.455f,0);
        bud(h,p.p,y+.23f*size,(i==0?.735f:.491f)*size);
    }
}
// A light rolled-tile profile for the service ranges and high roofs.
// Vertices match the slope samples used by tileFan and are shared along each
// rib. The lower main eave and the gate keep their modelling of every drip.
template<class Surface>
void rolls(Site& h,Surface p,float span,float run,int across){
    int count=std::max(3,int(span/.249f)),ny=run>5?5:4;
    vec3 side=glm::normalize(p(1,0)-p(-1,0));
    for(int j=0;j<count;++j){
        auto tint=coping.shade(.723f+.142f*noise(719*j));
        float s=(j+.5f)*across/count;
        int x=int(s);
        auto atRow=[&](int y){
            float t=float(y)/ny;
            return glm::mix(p(x*2.f/across-1,t),p((x+1.f)*2/across-1,t),s-x);
        };
        for(int y=0;y<=ny;++y){
            auto centre=atRow(y);
            vec3 along=atRow(std::min(y+1,ny))-atRow(std::max(0,y-1));
            vec3 normal=glm::normalize(glm::cross(side,along));
            if(normal.y<0)normal=-normal;
            float t=float(y)/ny,r=.042f*(1-.379f*t);
            auto n=std::uint32_t(h.d.vertices.size());
            for(float k:{-1.f,0.f,1.f}){
                auto pos=centre+side*(r*k)+up*(k==0?1.29f*r:.009f);
                auto norm=glm::normalize(normal+side*k);
                h.d.vertices.push_back({pos,norm,{.5f*k+.5f,t},tint.c,tint.k,tint.t});
            }
            if(y)h.d.indices.insert(h.d.indices.end(),{n-3,n-2,n+1,n-3,n+1,n,n-2,n-1,n+2,n-2,n+2,n+1});
        }
    }
}
void cap(Site& h,Frame f,int sides,float y,float radius,float rise,RoofFinish style){
    radialRoof(h,f,sides,y,radius,0,rise,style);
    float slope=tanf(pi/sides);
    for(int i=0;i<sides;++i){
        auto a=f.rotate(i*tau/sides);
        rolls(h,[&](float u,float t){
            return a(u*slope*radius*(1-t),y+rise*pitchProfile(t)+style.curl*endRise(u)*sq(1-t),
                     radius*(1-t));
        },2*radius*slope,radius,6);
    }
}
void upperRoof(Site& h,Frame f,float y){
    constexpr float width=22.38f,depth=15.37f,rise=4.488f,gable=.576f;
    constexpr float W=width*.5f,D=depth*.5f,G=W-D*gable;
    auto style=porcelain(1.059f,1.209f);
    xieshan(h,f,y,width,depth,rise,style,gable,lime);
    for(float k:{-1.f,1.f}){
        auto height=[&](float u,float t){
            return y+rise*pitchProfile(t)+style.curl*endRise(u)*sq(std::max(0.f,1-t/(gable-.15f)));
        };
        rolls(h,[&](float u,float t){
            return f(k*u*(W+(G-W)*std::min(1.f,t/(gable-.15f))),height(u,t),k*D*(1-t));
        },width,D,8);
        rolls(h,[&](float u,float t){
            return f(k*(W+(G-W)*t),height(u,t*(gable-.15f)),-k*u*D*(1-t*(gable-.15f)));
        },depth,W-G,6);
    }
    crest(h,f,y+rise,G,1.177f);
}

// Straight-ended side wings have no invented cross-gable. Roll tiles
// and stepped bargeboards share the pitch and the upturned terminal.
void wingRoof(Site& h,Frame f,float eave,float w,float d,float rise,Paint wall=lime){
    float W=.5f*w,D=.5f*d;
    for(float sign:{-1.f,1.f}){
        auto p=[&](float u,float t){
            float lip=.29f*endRise(u);
            return f(sign*u*W,eave+pitchProfile(t)*rise+lip*(1-.56f*t),sign*D*(1-t));
        };
        tileFan(h,p,w,rise,D,porcelain(.22f,.82f),true);
        for(int side:{-1,1}){
            for(int j=0;j<5;++j){
                auto a=p(float(side),j*.2f),b=p(float(side),j*.2f+.2f);
                auto in=at(f.u)*(-side*sign*.127f);
                auto aa=a+in,bb=b+in;
                aa.y=bb.y=eave-.14f;
                face(h.s,aa,bb,b+in,a+in,wall,.912f,.84f);
                beam(h.m,a,b,.194f,.212f,coping,51);
                beam(h.d,a-up*.186f,b-up*.186f,.149f,.155f,brown,51);
            }
        }
        rolls(h,p,w,D,8);
        plank(h.s,p(0,1)+up*.085f,p(1,1)+up*.085f,.27f,.231f,coping,51);
        beam(h.m,p(1,1),p(1.013f,1)+up*.411f,.21f,.16f,coping);
    }
    h.roof(f,w,d,eave+.396f*rise);
}
void chamber(Site& h,Frame f,float y,float w,float d,float ht,Paint paint){
    box(h.s,f,y+.5f*ht,w,ht,d,paint,31);
    // A closed room has no walkable void inside. This also prevents a
    // descent from free flight landing inside a non-open service wing.
    h.solid(f,w,d,y,y+ht);
    int n=int(std::ceil(d/1.4f));
    float row=d/n;
    for(int i=0;i<n;++i){
        float z=row*(i+.5f)-.5f*d;
        h.wall(f(-.5f*w+.5f*row,z),f(.5f*w-.5f*row,z),.5f*row,y,y+ht);
    }
}
// Recessed window bands gain sash and horizontal bars as the eye approaches.
void lights(Site& h,Frame facade,float y,float w,float ht,int n,Paint timber,Paint infill){
    float bay=w/n;
    auto f=facade.move(0,.035f);
    box(h.s,f,y+.5f*ht,w,ht,.057f,infill,1);
    for(float k:{0.f,1.f})box(h.m,f.move(0,.031f),y+ht*k,w+.12f,.107f,.145f,timber);
    for(int i=0;i<=n;++i){
        auto q=f.move(i*bay-.5f*w,.062f);
        box(h.m,q,y+.5f*ht,.126f,ht,.16f,timber,15);
        if(i==n)continue;
        for(int l=1;l<4;l++)
            box(h.d,q.move(.25f*l*bay,.013f),y+.5f*ht,.048f,ht,.06f,timber,1);
        box(h.d,q.move(.5f*bay,.024f),y+ht*.743f,bay,.072f,.06f,timber,1);
    }
}

constexpr float courtY=231.38f,westY=230.46f;
void terrace(Site& h,Frame a){
    platform(h,a.move(10.15f,0),courtY,45.3f,51.25f);
    platform(h,a.move(-22.65f,0),westY,20.3f,51.25f,slate.shade(.907f));
    facing(h,a.move(-22.65f,-25.625f).rotate(pi),westY,20.3f);
    facing(h,a.move(-32.8f,0).rotate(pi*.5f),westY,51.25f);
    facing(h,a.move(10.15f,-25.625f).rotate(pi),courtY,45.3f);
    facing(h,a.move(32.8f,0).rotate(-pi*.5f),courtY,51.25f);
    flight(h,a(-14.81f,6),a(-12.5f,6),westY,courtY,4.61f);
    // The long downslope flight recorded as w514919045 passes the gate.
    float approach=230.65f;
    platform(h,a.move(11.25f,28.83f),approach,43.1f,6.41f);
    facing(h,a.move(11.25f,32.035f),approach,43.1f);
    flight(h,a(6.45f,27.324f),a(6.45f,25.625f),approach,courtY,4.52f);
    stoneRail(h,a.move(11.31f,31.76f),approach,42.66f,.876f,false,true,marble);
    platform(h,a.move(-21.55f,27.96f),westY,22.5f,4.67f,slate.shade(.943f));
    facing(h,a.move(-21.55f,30.295f),westY,22.5f);
    stoneRail(h,a.move(-21.47f,30.08f),westY,22.56f,.875f,false,true,marble);
    segment(h,a.move(-10.12f,30.93f).rotate(.5f*pi),approach,1.8f,.787f,marble,.27f);
    flight(h,a(-11.1f,27.94f),a(-10.3f,27.94f),westY,approach,3.85f,false);
    // Descend along the observed east continuation to the natural ground.
    vec2 p=a(32.8f,30.17f),q=a(39.8f,31.1f);
    flight(h,q,p,ground(q)+.064f,approach,2.72f);
    float low=ground(a(-38.617f,9.682f))+.126f;
    vec2 route[]={a(-38.617f,9.682f),a(-39.708f,15.473f),a(-37.798f,20.369f),
                  a(-33.485f,24.916f),a(-32.45f,25.424f)};
    float last=low;
    for(int i=0;i<4;++i){
        float next=low+(westY-low)*std::min(1.f,.327f*(i+1));
        if(i>=2)next=westY;
        flight(h,route[i],route[i+1],last,next,2.14f,false);
        auto dir=glm::normalize(route[i+1]-route[i]);
        auto outer=turn(dir)*1.044f;
        float run=glm::distance(route[i+1],route[i]);
        auto p=at(route[i]+outer,last),q=at(route[i+1]+outer,next);
        plank(h.m,p+.815f*up,q+.815f*up,.16f,.11f,marble);
        plank(h.m,p+.341f*up,q+.341f*up,.108f,.089f,stone);
        int count=std::max(1,int(std::ceil(run/1.333f)));
        for(int j=0;j<=count;++j){
            auto post=glm::mix(p,q,float(j)/count);
            box(h.m,Frame(xz(post),dir),post.y+.403f,.165f,.977f,.163f,granite);
        }
        h.wall(xz(p),xz(q),.089f,last-.131f,next+.959f);
        last=next;
    }
}
void upperCourt(Site& h,Frame f){
    float y=courtY+1.31f;
    plinth(h,f,y,23.9f,17.34f,1.31f);
    flight(h,f(0,11.41f),f(0,8.67f),courtY,y,6.04f);
    for(float k:{-1.f,1.f}){
        stoneRail(h,f.move(k*7.69f,8.36f),y,7.93f,.862f,false,true,marble);
        stoneRail(h,f.move(k*11.63f,0).rotate(.5f*pi),y,16.68f,.862f,false,true,marble);
    }
    openHall(h,f,y,20.45f,14.23f,5.44f,5,3,brown,1.41f,true);
    chamber(h,f,y,16.98f,11.82f,8.88f,stucco.shade(.883f));
    // Three closed pairs of doors, side windows and a pierced transom.
    for(int j=-2;j<=2;j++){
        auto leaf=f.move(j*3.28f,5.976f);
        if(std::abs(j)==2)lights(h,leaf,y+.91f,2.96f,2.77f,4,rouge,dusk);
        else{
            for(float k:{-1.f,1.f}){
                auto panel=leaf.move(.786f*k,0);
                box(h.m,panel,y+1.874f,1.54f,3.75f,.156f,brown);
                box(h.d,panel.move(0,.08f),y+1.891f,1.263f,3.403f,.065f,rouge.shade(.889f));
                for(int i=0;i<4;i++)for(int r=0;r<6;r++){
                    auto dot=panel.move((i-1.5f)*.354f,.121f);
                    box(h.f,dot,y+.588f+r*.518f,.06f,.06f,.087f,brass);
                }
            }
        }
        box(h.m,leaf.move(-1.643f,0),y+2.48f,.164f,4.96f,.258f,rouge);
        fret(h,leaf.move(0,.065f),y+3.82f,3.19f,.819f,teak,1);
        fret(h,f.move(j*4.09f,7.1f),y+4.27f,3.72f,.718f,teak);
    }
    lights(h,f.move(0,-5.91f).rotate(pi),y+1.33f,15.61f,2.025f,9,teak,dusk);
    for(float k:{-1.f,1.f}){
        lights(h,f.move(8.49f*k,0).rotate(-.5f*pi*k),y+1.24f,10.17f,2.4f,6,teak,paperLight);
        for(float z:{-1.f,1.f}){
            auto q=f.move(0,z*5.91f).rotate(z>0?0:pi);
            if(k<0)lights(h,q,y+7.071f,16.03f,1.36f,11,brown,dusk);
        }
        auto q=f.move(0,7.198f*k);
        box(h.s,q,y+5.435f,21.1f,.292f,.23f,brown);
        box(h.d,q,y+5.338f,21.1f,.038f,.245f,brass);
    }
    skirt(h,f,25.27f,18.546f,16.93f,11.78f,y+5.427f,1.81f,porcelain(.963f,1.25f,true));
    float e=y+8.725f;
    upperRoof(h,f,e);
    // Flagstaff and a pair of bronze courtyard furnishings, clear of the steps.
    auto staff=f.move(6.8f,10.85f);
    plinth(h,staff,courtY+.57f,1.16f,1.16f,.57f);
    drum(h.m,staff.p,courtY+.57f,courtY+11.18f,.073f,.038f,8,ash,2);
    h.wall(staff.p,staff.p,.109f,courtY,courtY+11.18f);
    globe(h.d,staff.p,courtY+11.21f,.092f,8,brass);
    for(float k:{-1.f,1.f})censer(h,f.move(k*5.31f,10.124f),courtY,.671f);
}
void corner(Site& h,Frame f,float y,bool eastern){
    float e=y+(eastern?10.52f:9.52f),balcony=e-3.58f;
    chamber(h,f,y,8.54f,8.54f,balcony-y-.03f,lime.shade(.937f));
    box(h.s,f,balcony-.104f,9.547f,.32f,9.547f,stone);
    box(h.s,f,y+(balcony-y)*.5f,8.831f,.238f,8.831f,brown);
    chamber(h,f,balcony,6.904f,6.904f,3.987f,brown);
    for(int i=0;i<4;i++){
        auto side=f.rotate(.5f*pi*i);
        auto low=side.move(0,4.27f);
        float storey=.5f*(balcony-y);
        for(float dy:{.0f,storey})
            lights(h,low,y+.755f+dy,7.92f,storey-.964f,5,teak,i%2?paperLight:dusk);
        lights(h,side.move(0,3.452f),balcony+.646f,6.54f,2.45f,6,teak,dusk);
        auto front=side.move(0,4.421f);
        woodGuard(h,front,balcony,8.846f,.925f,brown,false,false);
        box(h.s,front,balcony+.794f,8.83f,.179f,.18f,brown);
        bearing(h,front,e+.014f,9.04f,1.056f,brown);
        for(int j=-1;j<=0;++j){
            auto p=front.move(4.42f*j,0);
            drum(h.s,p.p,balcony,e,.15f,.131f,7,brown);
            bracket(h,p,e,.951f,brown);
        }
    }
    cap(h,f,4,e,5.65f,2.958f,porcelain(.733f,1.06f));
    bud(h,f.p,e+2.958f,1.149f);
}
void southTurret(Site& h,Frame f){
    float y=westY,a=atan2f(f.u.y,f.u.x)+pi/8;
    struct Stage {float level,ht,r; Paint tint;};
    for(auto [level,ht,r,tint]: {Stage{y,3.624f,3.62f,lime},Stage{y+3.624f,4.489f,3.059f,brown}}){
        drum(h.s,f.p,level,level+ht,r,r,8,tint,3,a,false);
        for(int i=0;i<8;i++){
            auto side=f.rotate(i*pi*.25f).move(0,r*cosf(pi*.125f));
            lights(h,side,level+.768f,r*.674f,ht-1.363f,3,teak,dusk);
        }
    }
    h.wall(f.p,f.p,3.36f,y,y+8.1f);
    drum(h.s,f.p,y+3.06f,y+3.38f,3.896f,3.896f,8,stone,3,a,false);
    radialRoof(h,f,8,y+3.672f,4.17f,2.67f,1.168f,porcelain(.297f,.79f));
    cap(h,f,8,y+7.731f,3.704f,2.661f,porcelain(.451f,.89f));
    bud(h,f.p,y+10.392f,.84f);
}

void smallHall(Site& h,Frame f,float y,float w,float d,float e,int n,Paint stuccoColor){
    chamber(h,f,y,w,d,e+.094f,stuccoColor);
    wingRoof(h,f,y+e,w+.71f,d+1.644f,1.822f,stuccoColor);
    for(float k:{-1.f,1.f}){
        auto face=f.move(0,.5f*d*k).rotate(k<0?pi:0);
        lights(h,face,y+.953f,w-.559f,1.745f,n,teak,dusk);
        box(h.m,face,y+e-.121f,w+.372f,.24f,.259f,brown);
    }
}
void sideCourts(Site& h,Frame a){
    // The west service range steps down a storey. Its glazed flat link
    // is visible between the pyramidal tower and the back of the hall.
    auto nw=a.move(-17.166f,-21.527f);
    chamber(h,nw,westY,10.86f,7.497f,4.887f,lime);
    box(h.s,nw,westY+4.862f,11.201f,.284f,7.866f,glaze);
    lights(h,nw.move(0,-3.749f).rotate(pi),westY+1.926f,10.19f,2.282f,5,brown,paperLight);
    auto high=nw.move(-1.061f,-.873f);
    chamber(h,high,westY+4.987f,7.52f,4.672f,2.307f,brown);
    box(h.s,high,westY+7.355f,7.89f,.183f,5.041f,stone);
    lights(h,high.move(0,-2.336f).rotate(pi),westY+5.234f,7.026f,1.766f,4,brown,paperLight);
    auto link=a.move(-8.883f,-21.354f);
    smallHall(h,link,courtY,6.026f,5.828f,4.242f,4,lime);
    auto west=a.move(-25.11f,-9.804f);
    chamber(h,west,westY,12.61f,9.79f,5.86f,lime);
    box(h.s,west,westY+5.911f,12.949f,.289f,10.149f,stone);
    lights(h,west.move(-6.305f,0).rotate(.5f*pi),westY+2.111f,9.19f,2.438f,5,brown,paperLight);
    lights(h,west.move(6.305f,0).rotate(-.5f*pi),westY+1.113f,9.113f,2.093f,6,brown,dusk);
    for(int i=0;i<4;++i){
        Frame q=west.rotate(.5f*pi*i);
        woodGuard(h,q.move(0,i%2?6.259f:4.779f),westY+6.052f,i%2?9.599f:12.552f,.81f,pine,false,false);
    }
    smallHall(h,a.move(-28.659f,7.019f).rotate(-.5f*pi),westY,21.128f,5.991f,3.678f,7,lime);
    smallHall(h,a.move(-19.26f,-.552f),westY,11.891f,5.427f,3.317f,5,stucco);
    smallHall(h,a.move(-7.502f,10.44f).rotate(.5f*pi),courtY,10.661f,5.505f,3.701f,5,lime);
    enclosure(h,a.move(-12.343f,-7.159f).rotate(pi*.5f),courtY,20.96f,3.619f,lime);
    enclosure(h,a.move(-12.345f,16.789f).rotate(pi*.5f),courtY,16.658f,3.486f,lime);
    // East gallery is two distinct gables, with a narrow continuous
    // weather roof over the doors between the floors.
    for(int wing=0;wing<2;++wing){
        float y=courtY;
        auto e=a.move(28.694f,wing?14.583f:-2.067f).rotate(pi*.5f);
        float w=15.566f,d=6.928f;
        chamber(h,e,y,w,d,6.794f,stucco);
        wingRoof(h,e,y+6.672f,w+.931f,d+2.17f,2.162f,stucco);
        for(float t:{.0f,3.232f}){
            auto q=e.move(0,d*.5f);
            lights(h,q,y+t+.837f,w-.687f,1.88f,8,rouge,dusk);
            for(int i=0;i<=6;i++){
                auto pier=q.move((i/6.f-.5f)*w,.157f);
                box(h.m,pier,y+t+1.61f,.169f,3.22f,.202f,cinnabar);
                bracket(h,pier,y+t+3.102f,.636f,rouge);
            }
            box(h.s,q,y+t+3.16f,w+.394f,.232f,.547f,brown);
        }
        auto panel=[&](float s,float t){return e(s*(.5f*w+.145f),y+2.98f+.493f*t,4.692f-1.244f*t);};
        tileFan(h,panel,w,.493f,1.244f,porcelain(0,.807f));
        for(int i=0;i<4;i++){
            auto b=e.move((i/3.f-.5f)*(w-.353f),d*.5f+.398f);
            drum(h.m,b.p,y,y+3.059f,.106f,.089f,8,brown);
            h.wall(b.p,b.p,.112f,y,y+3.059f);
        }
    }
    smallHall(h,a.move(20.934f,-6.909f).rotate(.5f*pi),courtY,6.593f,4.371f,3.072f,3,lime);
    enclosure(h,a.move(32.166f,4.993f).rotate(.5f*pi),courtY,39.286f,3.089f,stucco);
    enclosure(h,a.move(22.305f,-13.71f),courtY,19.559f,3.536f,stucco);
}

// Raised, hand-drawn strokes. Both surviving boards read right to left.
// No part of the photograph or external typeface is sampled in the scene.
void board(Site& h,Frame f,float y,float size,bool gate){
    Paint body=gate?Paint(0xe9b954,Gold):Paint(0xe5ddcc,Stone);
    float cell=size/20,offset=0;
    auto point=[&](float x,float z){
        return f(offset+cell*(x-10+.041f*(9-z)),y+cell*(10-z+.049f*(x-10)),.019f);
    };
    auto pen=[&](std::initializer_list<vec2> pts,float width=.91f){
        auto a=pts.begin();
        for(auto b=a+1;b!=pts.end();a=b,++b){
            vec3 p=point(a->x,a->y),q=point(b->x,b->y);
            float w=cell*width*.5f;
            vec3 u=glm::normalize(q-p),v=glm::cross(u,at(f.v))*w;
            p-=u*(.59f*w);q+=u*(.34f*w);
            vec3 cut=at(f.v)*.021f;
            face(h.d,p-v,p+v,q+.818f*v,q-.762f*v,body);
            face(h.f,p-v,p-v-cut,q-.762f*v-cut,q-.762f*v,body.shade(.61f));
        }
    };
    auto rect=[&](float x,float z,float w,float ht){
        pen({{x,z},{x+.15f,z+ht+.36f}});
        pen({{x,z},{x+w,z-.21f},{x+w-.172f,z+ht+.2f}});
        pen({{x,z+ht},{x+w,z+ht-.12f}});
    };
    auto sun=[&](float x,float z,float w,float ht){
        rect(x,z,w,ht);
        pen({{x+.44f,z+.51f*ht},{x+w-.51f,z+.46f*ht}});
    };
    if(gate){
        // 福星觀
        offset=1.203f*size;
        pen({{3,1},{5,3}},1.49f);
        pen({{1,5.6f},{6.9f,5},{4.5f,8.7f},{1,12.1f}},1.238f);
        pen({{4.39f,9},{4.283f,19}},1.392f);
        pen({{5.2f,9.84f},{7.13f,11.8f}},1.113f);
        pen({{8,2.13f},{18.9f,1.74f}},1.245f);
        rect(9.58f,4.53f,7.551f,3.92f);
        sun(8.54f,10.7f,9.91f,7.565f);
        pen({{13.44f,11},{13.47f,17.945f}});
        offset=0;
        sun(5.057f,1.47f,10.74f,6.18f);
        pen({{5.8f,8.88f},{4.7f,11.23f},{2.6f,13.5f}},1.236f);
        pen({{5.43f,11.25f},{17.666f,10.85f}},1.231f);
        pen({{4.68f,14.628f},{16.43f,14.139f}},1.139f);
        pen({{10.62f,8.9f},{10.42f,18.07f}},1.344f);
        pen({{1.96f,18.35f},{18.67f,17.883f}},1.437f);
        offset=-1.206f*size;
        pen({{.8f,2.37f},{10.86f,2.13f}});
        pen({{3.49f,.62f},{3.719f,3.84f}});
        pen({{8.64f,.421f},{8.228f,3.561f}});
        rect(1.856f,4.73f,3.14f,2.662f);
        rect(7.137f,4.668f,3.09f,2.635f);
        pen({{3.56f,8.39f},{.586f,13.378f}});
        pen({{7.646f,8.541f},{6.742f,10.42f}});
        pen({{2.92f,10.23f},{2.84f,19.249f}});
        pen({{6.472f,10.578f},{6.411f,17.89f}});
        for(float z:{10.646f,13.043f,15.41f,17.921f})pen({{3,z},{10.017f,z-.131f}},.778f);
        rect(12.074f,2.21f,5.275f,10.368f);
        for(float z:{5.74f,9.064f})pen({{12.3f,z},{17.069f,z-.21f}},.821f);
        pen({{13.44f,13.084f},{12.277f,16.311f},{9.542f,19.368f}});
        pen({{15.75f,13.071f},{15.486f,17.221f},{15.931f,18.287f},{19.021f,18.081f},{19.411f,15.381f}});
    }else{
        // 九曜閣
        offset=1.224f*size;
        pen({{8.623f,1.36f},{8.15f,6.813f},{7.083f,11.987f},{5.102f,15.761f},{1.424f,18.783f}},1.893f);
        pen({{1.92f,8.035f},{14.339f,6.258f},{13.119f,15.712f},{13.615f,17.251f},
             {17.56f,17.503f},{18.343f,16.83f},{18.821f,13.834f}},1.72f);
        offset=0;
        sun(1.218f,3.59f,3.854f,12.362f);
        for(float x:{6.69f,13.114f}){
            pen({{x,1.648f},{x+4.924f,1.355f},{x+4.706f,7.349f},{x+3.568f,7.117f}});
            pen({{x+.701f,3.194f},{x+2.732f,4.189f}});
            pen({{x+.21f,6.81f},{x+3.801f,5.218f}});
        }
        pen({{9.675f,8.049f},{8.133f,10.368f},{5.492f,13.023f}});
        pen({{8.436f,10.053f},{8.328f,19.323f}});
        pen({{14.148f,8.273f},{13.452f,10.06f}});
        pen({{13.389f,10.52f},{13.26f,18.12f}});
        for(float z:{10.624f,13.101f,15.619f,18.293f})pen({{8.74f,z},{18.394f,z-.327f}});
        offset=-1.212f*size;
        for(float x:{1.692f,11.579f})sun(x,1.54f,6.318f,4.846f);
        pen({{1.73f,6.4f},{1.601f,19.133f}},1.12f);
        pen({{17.913f,6.268f},{17.763f,18.674f},{15.951f,18.179f}},1.111f);
        pen({{8.387f,7.327f},{5.546f,10.579f}});
        pen({{7.545f,8.56f},{13.763f,8.134f},{10.604f,10.916f},{4.432f,13.434f}});
        pen({{7.381f,9.304f},{10.054f,11.421f},{15.54f,13.282f}});
        rect(7.154f,13.647f,5.717f,3.566f);
    }
}

void entrance(Site& h,Frame a){
    float y=courtY;
    auto f=a.move(6.45f,21.414f);
    // FuxingCourts.blend uses the original level and precinct axes. Preserve
    // platform() and both stair paths. Only the paving dress, eaves and
    // roof are in the new, separately culled court package.
    Site courtTile(h.world);
    auto origin=a(0,courtY,0);
    appendStudio(h.world,courtTile.s,"architecture/fuxing-s",origin,a.u);
    appendStudio(h.world,courtTile.m,"architecture/fuxing-m",origin,a.u);
    appendStudio(h.world,courtTile.d,"architecture/fuxing-d",origin,a.u);
    appendStudio(h.world,courtTile.f,"architecture/fuxing-f",origin,a.u);
    courtTile.finish(6700,424,113,47,"summit-court");
    h.roof(a.move(6.45f,21.414f),21.62f,9.477f,237.07433f);
    for(float k:{-1.f,1.f}){
        // The side rooms leave a clear door, with the open leaves against
        // the jambs. The gate and plinth share the same walkable level.
        auto wing=f.move(5.194f*k,0);
        chamber(h,wing,y,7.061f,6.422f,4.911f,stucco);
        auto facade=wing.move(0,3.211f);
        box(h.m,facade,y+.286f,7.06f,.57f,.09f,ash);
        lights(h,facade,y+3.13f,6.52f,.863f,7,brown,dusk);
        fret(h,facade.move(0,.147f),y+3.118f,6.545f,.87f,teak,1);
        auto q=f.move(k*1.68f,3.236f);
        box(h.m,q,y+1.994f,.201f,3.996f,.247f,brown);
        box(h.m,q.move(-.04f*k,-.772f),y+1.52f,.156f,3.07f,1.672f,teak);
        box(h.d,q.move(-.105f*k,-.772f),y+1.52f,.094f,2.827f,1.374f,brown);
        auto flank=f.move(k*8.729f,0).rotate(-k*pi*.5f);
        piercedRoundel(h,flank,y+2.048f,.825f);
        auto lionFrame=a.move(6.45f+k*3.044f,26.258f);
        box(h.m,lionFrame,y-.208f,1.087f,.885f,1.056f,ash);
        box(h.d,lionFrame,y+.159f,1.149f,.125f,1.108f,marble);
        lion(h,lionFrame,y+.247f,3.159f,granite);
        h.wall(lionFrame.p,lionFrame.p,.554f,230.55f,y+1.6f);
    }
    auto front=f.move(0,3.194f);
    box(h.s,front,y+3.867f,3.51f,1.612f,.492f,brown);
    box(h.s,f.move(0,-3.194f),y+3.867f,3.51f,1.612f,.492f,brown);
    box(h.m,front.move(0,.367f),y+3.837f,4.331f,1.439f,.279f,brass);
    box(h.m,front.move(0,.512f),y+3.837f,4.131f,1.236f,.041f,rouge);
    board(h,front.move(0,.535f),y+3.837f,.926f,true);
    enclosure(h,a.move(23.736f,24.493f),y,17.346f,3.896f,stucco);
    enclosure(h,a.move(-7.293f,24.493f),y,10.225f,3.896f,stucco);
    enclosure(h,a.move(-17.181f,24.493f),westY,9.62f,4.816f,stucco);
    enclosure(h,a.move(-29.841f,23.78f),westY,4.41f,3.662f,lime);
}
void temple(Model& model){
    auto a=precinct();
    Site h(model);
    terrace(h,a);
    upperCourt(h,a.move(6.45f,-15.424f));
    corner(h,a.move(26.484f,-20.26f),courtY,true);
    corner(h,a.move(-26.958f,-20.26f),westY,false);
    southTurret(h,a.move(-25.293f,21.718f));
    sideCourts(h,a);
    entrance(h,a);
    h.finish(6700,424,113,47);
}

// Jiuyaoge is the small modern two-storey tea house, not the timber
// pavilion at the end of the stepped path. Keep the hipped roof low.
const Paint post(0x67524a,Timber);
void teaTable(Site& h,Frame f,float y){
    drum(h.m,f.p,y+.706f,y+.788f,.536f,.532f,15,oak,3);
    drum(h.m,f.p,y,y+.706f,.152f,.098f,9,pine,1);
    for(float k:{-1.f,1.f}){
        auto q=f.move(k*.84f,.028f);
        drum(h.m,q.p,y,y+.377f,.189f,.112f,8,pine);
        drum(h.m,q.p,y+.374f,y+.475f,.228f,.232f,10,teak,3);
        lathe(h.f,q(-k*.523f,-.061f),y+.791f,1,9,ivory,
            {{0,.026f},{.011f,.026f},{.05f,.046f},{.058f,.044f},{.058f,.039f},{.017f,.023f}});
        drum(h.f,q(-k*.523f,-.061f),y+.823f,y+.836f,.032f,.036f,8,sill,2);
        h.wall(q.p,q.p,.229f,y,y+.474f);
    }
    lathe(h.d,f.p,y+.792f,1,12,brown,{{0,.074f},{.083f,.116f},{.131f,.104f},
        {.147f,.061f},{.159f,.074f},{.17f,.022f},{.189f,.024f}});
    tube(h.d,f(.059f,y+.881f,0),f(.183f,y+.937f,0),.034f,.02f,7,teak);
    for(int i=0;i<7;++i){
        auto p=[&](float t){return f(-.061f-.093f*sinf(t*pi/7),y+.887f+.065f*cosf(t*pi/7),0);};
        tube(h.f,p(i),p(i+1),.011f,.01f,5,brown);
    }
    h.wall(f.p,f.p,.53f,y,y+.956f);
}
void house(Site& h){
    Frame a=tea();
    float y=179.193f;
    platform(h,a.move(0,.434f),y,9.756f,9.955f,stone);
    facing(h,a.move(-4.878f,.434f).rotate(pi*.5f),y,9.955f);
    facing(h,a.move(0,-4.544f).rotate(pi),y,9.756f);
    // Keep the branch of the trail, the deck and the raised lettering.
    // The first-floor door and north porch now join through a clear room.
    Site timber(h.world);
    auto origin=a(0,y,0);
    appendStudio(h.world,timber.s,"architecture/jiuyao-s",origin,a.u);
    appendStudio(h.world,timber.m,"architecture/jiuyao-m",origin,a.u);
    appendStudio(h.world,timber.d,"architecture/jiuyao-d",origin,a.u);
    appendStudio(h.world,timber.f,"architecture/jiuyao-f",origin,a.u);
    timber.finish(5650,342,97,43,"summit-tea");
    // BEGIN Jiuyao.inc
    h.wall(a(-3.205f,2.695f),a(3.205f,2.695f),0.144f,179.193f,185.293f);
    h.wall(a(3.205f,2.695f),a(3.205f,0.742f),0.144f,179.193f,185.293f);
    h.wall(a(3.205f,-0.742f),a(3.205f,-2.695f),0.144f,179.193f,185.293f);
    h.wall(a(3.205f,-2.695f),a(0.706f,-2.695f),0.144f,179.193f,185.293f);
    h.wall(a(-0.706f,-2.695f),a(-3.205f,-2.695f),0.144f,179.193f,185.293f);
    h.wall(a(-3.205f,-2.695f),a(-3.205f,2.695f),0.144f,179.193f,185.293f);
    h.roof(a.move(3.914f,0),1.436f,5.5f,182.16f);
    h.wall(a(4.454f,1.647f),a(4.454f,1.647f),0.142f,179.193f,182.098f);
    h.wall(a(4.428f,1.609f),a(4.428f,0.777f),0.067f,179.193f,180.633f);
    h.wall(a(4.454f,-1.647f),a(4.454f,-1.647f),0.142f,179.193f,182.098f);
    h.wall(a(4.428f,-0.777f),a(4.428f,-1.609f),0.067f,179.193f,180.633f);
    h.wall(a(-2.21f,1.434f),a(-2.21f,-1.211f),0.295f,179.193f,180.039f);
    h.roof(a.move(0,0),8.172f,7.386f,185.9219f);
    // END Jiuyao.inc
    auto front=a.rotate(-.5f*pi).move(0,3.915f);
    board(h,front.move(0,.774f),y+2.507f,.59f,false);
    // Stilted deck on the side overlooking the lake, with space for a
    // pedestrian at its centre. Deck boards and piers run down to the DEM.
    float level=y+.123f;
    ledge(h,a.move(0,-5.13f),level,9.343f,4.853f,oak,.251f);
    for(int j=0;j<28;j++)
        box(h.d,a.move(0,-2.791f-j*.172f),level+.012f,9.327f,.036f,.163f,
            oak.shade(.876f+.157f*noise(j)),31);
    for(int i=0;i<5;i++){
        vec2 p=a(2.215f*(i-2),-7.296f);
        drum(h.s,p,ground(p)-.351f,level-.183f,.172f,.157f,8,pine);
        if(i<4)beam(h.m,at(p,level-1.913f),at(p+a.u*1.44f,level-.191f),.167f,.194f,pine);
    }
    woodGuard(h,a.move(0,-7.419f),level,9.088f,1.051f,post);
    for(float k:{-1.f,1.f}){
        woodGuard(h,a.move(k*4.521f,-5.357f).rotate(.5f*pi),level,4.105f,1.051f,post);
        teaTable(h,a.move(k*2.585f,-5.94f),level+.032f);
    }
    woodGuard(h,a.move(-4.723f,.931f).rotate(.5f*pi),y,8.702f,.97f,post);
    woodGuard(h,a.move(-1.686f,5.291f),y,6.08f,.97f,post);
    // Trail junction shared by w514648386 and w1373341973.
    auto landing=a(8.653f,1.462f);
    flight(h,landing,a(4.878f,.126f),178.912f,y,2.341f,false);
}
void path(Site& h){
    // Six runs share the original junctions and foot gradients. Split
    // geometry into two spatial bins, separate from the pavilion landing.
    const auto points=trail::points();
    const auto a=rest();
    const auto origin=a(0,trail::platform,0);
    float y=trail::landing;
    for(int b=0;b<2;++b){
        Site stairs(h.world);
        for(int j=3*b;j<3*b+3;++j){
            vec2 q=points[j+1],last=points[j];
            float next=ground(q)+.242f;
            float span=glm::distance(last,q);
            Frame f((q+last)*.5f,q-last);
            h.floor(f,span+.341f,1.581f,.5f*(y+next),(next-y)/span);
            std::string prefix="lakeside/grade-"+std::to_string(j)+"-";
            appendStudio(h.world,stairs.s,prefix+"s",origin,a.u);
            appendStudio(h.world,stairs.m,prefix+"m",origin,a.u);
            appendStudio(h.world,stairs.d,prefix+"d",origin,a.u);
            y=next;
        }
        stairs.finish(592,592,57,24,"summit-path");
    }
    // Fill the two outside mitres. Extending both sloping rectangles
    // across a bend would make ledges above the lower approach.
    for(int k:{4,5}){
        auto axis=glm::normalize(points[k]-points[k-1])+glm::normalize(points[k+1]-points[k]);
        h.floor(Frame(points[k],axis),.506f,1.684f,ground(points[k])+.242f);
    }
    // The turn into the pavilion used to leave a vertical edge up to
    // 318 mm high. Meet the sloping upper edge with a short eased landing.
    vec2 start=glm::mix(points[5],points[6],.736f);
    vec2 end=a(-3.906f,-.29f);
    float bottom=std::max(ground(start)+.029f,glm::mix(ground(points[5]),ground(points[6]),.736f)+.253f);
    h.floor(Frame(.5f*(start+end),end-start),glm::length(end-start)+.16f,1.63f,
        .5f*(trail::apron+bottom),(trail::apron-bottom)/glm::length(end-start));
    // The end cross-section is wider than the mitre measured orthogonal
    // to the arriving path. Its stone and its floor are aligned to the stair.
    h.floor(a.move(-4.162f,-.29f),.548f,1.771f,trail::apron-.033f,.129f);
}
void lookout(Site& h){
    auto a=rest();
    float y=trail::platform;
    platform(h,a,y,5.379f,3.859f,granite);
    // Keep the original smooth collision ramp over four real stone treads.
    auto foot=a(-3.906f,-.29f),head=a(-2.689f,-.29f);
    // Centre the ramp around the treads rather than the bottom corner
    // of every riser. Keep its rise/run. Terminate on a short flat landing.
    constexpr float halfTread=1.217f/8.f;
    auto lip=head-a.u*halfTread;
    h.floor(Frame((foot+lip)*.5f,head-foot),1.217f-halfTread,1.831f,
        .5f*(trail::apron+y)+(y-trail::apron)/16.f,(y-trail::apron)/1.217f);
    h.floor(Frame(.5f*(lip+head),head-foot),halfTread,1.831f,y);
    Site flight(h.world);
    auto origin=a(0,y,0);
    appendStudio(h.world,flight.s,"lakeside/pilgrim-s",origin,a.u);
    appendStudio(h.world,flight.m,"lakeside/pilgrim-m",origin,a.u);
    appendStudio(h.world,flight.d,"lakeside/pilgrim-d",origin,a.u);
    appendStudio(h.world,flight.f,"lakeside/pilgrim-f",origin,a.u);
    flight.finish(1420,481,76,26,"summit-pavilion");
    auto f=a.rotate(.5f*pi);
    belvedere(h,f,y,1.547f,6,3.116f,1.143f,1.38f,pine);
    for(int i=0;i<6;++i){
        auto side=f.rotate(i*pi/3).move(0,1.548f);
        fret(h,side,y+2.493f,1.659f,.349f,post,1);
        if(i==0||i==3)continue;
        woodGuard(h,side,y,1.781f,.833f,pine,true);
        box(h.m,side.move(0,-.172f),y+.388f,1.644f,.102f,.364f,oak);
        for(float k:{-.53f,.53f})box(h.d,side.move(k,-.172f),y+.161f,.149f,.361f,.208f,pine);
    }
    stoneRail(h,a.move(2.539f,0).rotate(.5f*pi),y,3.609f,.816f,false);
}
void build(Model& model){
    temple(model);
    Site h(model);
    house(h);
    path(h);
    lookout(h);
    h.finish(5650,342,97,43);
}
} // namespace summits
