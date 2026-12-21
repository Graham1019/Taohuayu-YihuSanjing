// Traditional roofs are built in transverse strips. Tile rolls, ridge caps, bargeboards,
// the warm underside and projecting rafters follow the same curved surface.
struct RoofFinish{
    Paint pan=tile,edge=ridge,wood=beams;
    float curl=.63f,scale=1;
    bool lit=false,detail=true,outline=false,sealRidge=false;
};
void cord(Mesh& m,vec3 a,vec3 b,float radius,Paint mat,int n=6){
    tube(m,a,b,radius,radius,n,mat);
}
void globe(Mesh& m,vec2 p,float y,float r,int n,Paint mat){
    lathe(m,p,y,r,n,mat,{{-.975f,.22f},{-.72f,.694f},{-.32f,.947f},{.29f,.957f},
        {.704f,.71f},{.946f,.324f},{.995f,.062f}},3);
}
void finial(Site& h,vec2 p,float y,float height,Paint color){
    lathe(h.m,p,y,height,10,color,{{-.055f,.142f},{.124f,.108f},{.19f,.152f},{.29f,.158f},
        {.44f,.082f},{.473f,.101f},{.581f,.127f},{.687f,.091f},{.765f,.05f},{.95f,.047f},{1,.063f}});
    for(float t:{.137f,.46f,.971f})
        drum(h.d,p,y+height*(t-.02f),y+height*(t+.017f),height*(t>.9f?.075f:.124f),
            height*(t>.9f?.068f:.117f),12,color.shade(1.18f));
}
void pendant(Site& h,vec2 p,float top,float height,bool scarletPaper=true){
    float r=height*.31f,b=top-height;
    auto body=scarletPaper?silk:lamp;
    drum(h.m,p,b+.18f*height,top-.22f*height,r,r,12,body);
    drum(h.m,p,b+.05f*height,b+.18f*height,.57f*r,r,12,body,1);
    drum(h.m,p,top-.22f*height,top-.09f*height,r,.57f*r,12,body,2);
    for(int i=0;i<10;i++){
        vec2 d=unit(i*tau/10);
        cord(h.d,at(p+d*r,b+.184f*height),at(p+d*r,top-.22f*height),height*.009f,scarletPaper?rouge:brass,4);
    }
    for(float i:{.057f,.903f})drum(h.d,p,b+height*(i-.045f),b+height*(i+.023f),r*.63f,r*.63f,10,brass,3);
    drum(h.d,p,b-.21f*height,b+.022f*height,r*.081f,r*.21f,6,rouge,1);
    drum(h.m,p,top-.09f*height,top+.13f*height,r*.053f,r*.05f,6,ink);
}
void bracket(Site& h,Frame f,float y,float s,Paint color,bool rich=false){
    // Dou, gong and an oblique cantilever sit over the column head.
    box(h.m,f,y-.35f*s,.415f*s,.26f*s,.434f*s,color);
    box(h.m,f,y-.164f*s,1.06f*s,.145f*s,.19f*s,color);
    box(h.m,f.move(0,.139f*s),y-.15f*s,.191f*s,.171f*s,1.06f*s,color.shade(.88f));
    for(float k:{-1.f,1.f}){
        beam(h.d,f(0,y-.43f*s,.018f*s),f(.426f*k*s,y-.124f*s,.018f*s),
            .179f*s,.135f*s,color,51);
        box(h.d,f.move(k*.43f*s,0),y-.045f*s,.239f*s,.146f*s,.27f*s,color.shade(1.12f));
    }
    beam(h.d,f(0,y-.42f*s,.018f*s),f(0,y-.064f*s,.717f*s),.143f*s,.16f*s,color);
    if(!rich)return;
    box(h.d,f.move(0,.365f*s),y-.044f*s,1.36f*s,.143f*s,.202f*s,color);
    for(float k:{-1.f,1.f}){
        box(h.f,f.move(k*.583f*s,.369f*s),y+.036f*s,.251f*s,.1f*s,.256f*s,color);
        box(h.f,f.move(k*.583f*s,.369f*s),y+.017f*s,.247f*s,.028f*s,.269f*s,gold);
    }
}
void column(Site& h,Frame p,float y,float top,float r,Paint mat,bool stone=false,
            bool rich=false,bool collision=true,Paint foot=granite){
    if(collision)h.wall(p.p,p.p,r,y,top);
    if(stone)box(h.s,p,(top+y)*.5f,r*1.76f,top-y,r*1.76f,mat,15);
    else drum(h.s,p.p,y,top,r,r*.883f,10,mat);
    lathe(h.m,p.p,y,r,10,foot,{{0,1.47f},{.346f,1.49f},{.66f,1.24f},
        {.88f,1.41f},{1.26f,1.33f},{1.47f,1.018f}},2);
    if(rich){
        drum(h.d,p.p,y+1.48f*r,y+1.69f*r,r*1.07f,r*1.09f,12,brass,2);
        drum(h.d,p.p,top-2.53f*r,top-2.32f*r,r*.977f,r*.98f,12,brass,2);
    }
    if(!stone)box(h.m,p,top-.156f*r,2.36f*r,.6f*r,2.36f*r,mat);
}

template<class Surface>
void tileFan(Site& h,Surface point,float span,float rise,float run,RoofFinish style,
             bool primary=true){
    float s=style.scale;
    const int nx=primary?8:6,ny=run>5?5:4;
    auto gridS=[&](int i){return 2.f*i/nx-1;};
    // A shared strip per slope row. Unlike a flat texture the eave has real thickness.
    for(int i=0;i<nx;i++){
        float x0=gridS(i),x1=gridS(i+1);
        vec3 a=point(x0,0),b=point(x1,0);
        face(h.s,a,b,b-up*(.131f*s),a-up*(.131f*s),style.edge);
        plank(h.m,a-up*(.182f*s),b-up*(.182f*s),.116f*s,.132f*s,style.wood,51);
        if(style.lit){
            // The emitter is fixed to the outward face of the fascia.
            // Centring both the lamp and the wood on the eave line put
            // their visible faces behind one another at a low eye height.
            vec2 normal=turn(glm::normalize(xz(b-a)));
            float centre=.5f*(x0+x1);
            if(glm::dot(normal,xz(point(centre,.19f)-point(centre,0)))>0)normal=-normal;
            vec3 shift=at(normal*.065f*s,-.151f*s);
            auto glow=style.outline?brass:lamp;
            plank(h.m,a+shift,b+shift,.021f*s,(style.outline?.046f:.026f)*s,glow,51);
        }
        for(int j=0;j<ny;j++){
            float v0=float(j)/ny,v1=float(j+1)/ny;
            auto c=point(x0,v0),d=point(x1,v0),e=point(x1,v1),f=point(x0,v1);
            if(glm::distance(e,f)<.002f)tri(h.s,c,d,e,style.pan);
            else face(h.s,c,d,e,f,style.pan,1,.98f);
            if(v0<.45f){
                auto down=up*(.143f*s);
                face(h.m,d-down,c-down,f-down,e-down,style.wood.shade(.72f),.97f,.65f);
            }
        }
    }
    if(!style.detail)return;
    // Convex tile rolls, their round drip tiles and the lower tips of the rafters.
    int count=std::max(5,int(span/(.218f*s)));
    float r=.044f*s;
    int bands=run<2?3:4;
    auto side=glm::normalize(point(1,0)-point(-1,0));
    for(int i=0;i<count;i++){
        float x=(float(i)+.5f)*2/count-1;
        auto a=point(x,0),b=point(x,.105f);
        vec3 tangent=glm::normalize(b-a);
        auto c=a+up*.013f*s-tangent*.085f*s;
        auto tint=style.edge.shade(.878f+.152f*noise(i));
        tube(h.d,c,c+tangent*(.236f*s),.071f*s,.055f*s,7,tint,1);
        if(style.outline&&i%2==1){
            // Low-voltage grazers on the underside of the drip tiles.
            // Sample the same biased eave as the fascia, not a straight strip.
            float u=glm::clamp((x+1.f)*.5f*nx,0.f,nx-.0001f);
            auto eave=glm::mix(point(gridS(int(u)),0),point(gridS(int(u)+1),0),u-int(u));
            vec3 base=eave-up*(.179f*s)-tangent*(.118f*s);
            tube(h.m,base+tangent*(.082f*s),base,.057f*s,.062f*s,6,bronze,1);
            tube(h.m,base,base-tangent*(.014f*s),.051f*s,.048f*s,6,Paint(0xffdc97,Lantern,213),2);
        }
        // A raised central bead on the eave tile.
        if(primary&&i%2==0)tube(h.f,c-tangent*(.018f*s),c,.029f*s,.043f*s,6,
            style.lit?brass:tint.shade(1.12f),1);
        if(i%2==0){
            beam(h.d,a+tangent*(.024f*s)-up*(.217f*s),point(x,.321f)-up*(.211f*s),
                .074f*s,.078f*s,style.wood);
        }
        if(run<.9f)continue;
        for(int j=0;j<bands;j++){
            float t0=float(j)/bands,t1=float(j+1)/bands;
            auto p=point(x,t0),q=point(x,t1);
            float r0=r*(1-.395f*t0),r1=r*(1-.395f*t1);
            auto u=p+up*(1.21f*r0),v=q+up*(1.21f*r1);
            // For the lit hall keep the paired real barrel faces beyond
            // the terrace. Carry slope fraction and lamp offset on both
            // sides so light plays across the adjacent half round tiles.
            auto& skin=style.outline?h.m:h.d;
            size_t start=skin.vertices.size();
            if(style.outline)tint.t=215;
            face(skin,p-side*r0,u,v,q-side*r1,tint);
            face(skin,u,p+side*r0,q+side*r1,v,tint.shade(.91f));
            if(style.outline){
                for(auto k=start;k<skin.vertices.size();++k){
                    auto& uv=skin.vertices[k].uv;
                    bool right=k>=start+4;
                    float lamp=i%2?1.f:(right?.293f:.764f);
                    float facet=right?.653f:1.f;
                    uv={lamp*facet*(.831f+.31f*noise(i+937)),glm::mix(t0,t1,uv.y)};
                }
            }
        }
    }
    (void)rise;
}

template<class Curve>
void roofRidge(Site& h,Curve atPoint,float size,RoofFinish style,bool wings=false){
    float s=style.scale;
    vec3 first=atPoint(0),p=first;
    for(int j=1;j<=6;j++){
        vec3 q=atPoint(j/6.f);
        auto d=up*(size*.44f);
        beam(h.m,p+d,q+d,size,size,style.edge,51);
        beam(h.d,p+up*size,q+up*size,size*.72f,size*.29f,style.edge.shade(1.15f),51);
        p=q;
    }
    if(!wings)return;
    auto v=xz(first-atPoint(.2f));
    if(glm::dot(v,v)<.001f)return;
    auto out=at(glm::normalize(v));
    auto q=first+up*(size*.51f)-out*(size*.5f);
    for(int j=1;j<=4;j++){
        float t=j*.25f;
        vec3 next=first+up*(.48f*size+style.curl*(.164f*t+.547f*t*t))+
            out*(s*.37f*(1.45f*t-.45f*t*t)-size*.43f);
        beam(h.m,q,next,size*(1.09f-.917f*t),size*(1.2f-.86f*t),style.edge);
        q=next;
    }
    if(style.lit){
        auto tip=first-out*(.11f*s)-up*.21f*s;
        drum(h.d,xz(tip),tip.y-.15f*s,tip.y,.018f*s,.018f*s,5,brass);
        lathe(h.d,xz(tip),tip.y-.38f*s,s,7,brass,
            {{0,.094f},{.032f,.099f},{.081f,.068f},{.17f,.058f},{.23f,.012f}});
    }
}

float pitchProfile(float t){return t*(.485f+.515f*t);}
float endRise(float x){float t=std::max(0.f,(fabsf(x)-.44f)/.56f);return t*t*(.43f+.57f*t);}

// A polygonal roof can either converge to a central finial or leave an upper gallery above it.
// R and r denote the apothems. A side is centred on +v.
void radialRoof(Site& h,Frame f,int sides,float eave,float R,float r,float rise,RoofFinish style={}){
    float slope=tanf(pi/sides);
    for(int i=0;i<sides;i++){
        auto a=f.rotate(i*tau/sides);
        auto point=[&](float u,float t){
            float d=R+(r-R)*t;
            float y=eave+rise*pitchProfile(t)+style.curl*endRise(u)*sq(1-t);
            return a(u*slope*d,y,d);
        };
        tileFan(h,point,2*R*slope,rise,R-r,style,false);
        roofRidge(h,[&](float t){return point(1,t);},.164f*style.scale,style,true);
    }
    float top=eave+.11f*rise;
    if(r<.05f){
        float angle=atan2f(f.u.y,f.u.x)+pi*.5f-pi/sides;
        drum(h.m,f.p,top-.253f*style.scale,top-.209f*style.scale,.8f*R/cosf(pi/sides),
             .8f*R/cosf(pi/sides),sides,style.wood,1,angle,false);
    }
    h.roof(f,2*R,2*R,eave+.38f*rise);
}

// Hip-and-gable in four patches. At the saddle the two side planes terminate at the gable,
// while the two principal planes rise to a ridge. A straight upper board encloses the attic.
void xieshan(Site& h,Frame f,float eave,float w,float depth,float rise,RoofFinish style={},
             float gable=.59f,Paint wall=ivory){
    float W=w*.5f,D=depth*.5f,s=style.scale;
    float G=std::max(.18f*W,W-D*gable);
    float cut=std::max(.24f,std::min(.72f,gable-.15f));
    auto widthAt=[&](float t){return W+(G-W)*std::min(1.f,t/cut);};
    auto hAt=[&](float u,float t){
        float slope=style.outline?t*(.814f+.186f*t):pitchProfile(t);
        return eave+rise*slope+style.curl*endRise(u)*sq(std::max(0.f,1-t/cut));};
    for(float k:{-1.f,1.f}){
        auto mainPoint=[&](float u,float t){
            return f(k*u*widthAt(t),hAt(u,t),k*D*(1-t));
        };
        auto endPoint=[&](float u,float t){
            float q=t*cut;
            return f(k*widthAt(q),hAt(u,q),-k*u*D*(1-q));
        };
        tileFan(h,mainPoint,w,rise,D,style);
        tileFan(h,endPoint,depth,rise*cut,W-G,style,false);
        // Inclined seam tiles and swept-up corner ridges.
        for(float side:{-1.f,1.f}){
            roofRidge(h,[&](float t){return mainPoint(side,t*cut);},.154f*s,style,true);
            roofRidge(h,[&](float t){return mainPoint(side,cut+t*(1-cut));},.168f*s,style);
        }
        // The plaster tympanum is inboard of the ridge so the bargeboard casts a fine shadow.
        float x=k*(G-.098f*s),base=hAt(0,cut)-.074f*s;
        for(float side:{-1.f,1.f}){
            for(int j=0;j<4;j++){
                float t0=cut+(1-cut)*j/4,t1=cut+(1-cut)*(j+1)/4;
                float z=side*D*(1-t0),q=side*D*(1-t1);
                face(h.s,f(x,base,z),f(x,base,q),f(x,hAt(0,t1),q),f(x,hAt(0,t0),z),wall,.88f,.68f);
                beam(h.m,f(k*G,hAt(0,t0)-.055f*s,z),f(k*G,hAt(0,t1)-.055f*s,q),
                    .214f*s,.14f*s,style.wood,51);
                if(style.outline){
                    // Painted bargeboard with alternating recessed lights,
                    // bronze fillets, and dark end caps over the white gable.
                    vec3 outer=at(f.u)*k;
                    auto a=f(k*(G+.104f*s),hAt(0,t0)+.046f*s,z);
                    auto b=f(k*(G+.104f*s),hAt(0,t1)+.046f*s,q);
                    auto off=[&](float t,float d){return glm::mix(a,b,t)+outer*d*s;};
                    beam(h.m,off(0,0),off(1,0),.122f*s,.224f*s,Paint(0x354244,Lacquer),51);
                    beam(h.m,off(.08f,.07f),off(.92f,.07f),.028f*s,.143f*s,brass);
                    beam(h.m,off(.14f,.09f),off(.86f,.09f),.019f*s,.102f*s,Paint(0xe8a546,Lantern,218));
                    for(float t:{.08f,.5f,.92f})
                        beam(h.d,off(t-.019f,.112f),off(t+.019f,.112f),.017f*s,.184f*s,patina);
                }
            }
        }
        beam(h.m,f(k*G,base,-D*(1-cut)),f(k*G,base,D*(1-cut)),.123f*s,.166f*s,style.wood);
        if(style.lit){
            beam(h.m,f(k*(G+.08f*s),base,-D*(1-cut)),f(k*(G+.08f*s),base,D*(1-cut)),
                .044f*s,.04f*s,style.outline?Paint(0xffdfac,Lantern,211):lamp);
        }
    }
    auto crest=[&](float t){
        return f(G*t,eave+rise+endRise(t)*.189f*style.curl,0);
    };
    for(int i=-4;i<4;i++){
        vec3 a=crest(i*.25f),b=crest((i+1)*.25f);
        plank(h.s,a+up*.126f*s,b+up*.126f*s,.237f*s,.316f*s,style.edge,51);
        plank(h.m,a+up*.269f*s,b+up*.269f*s,.311f*s,.084f*s,style.edge.shade(1.1f));
        if(style.sealRidge){
            // The swept coping rises above the level saddle at the ends.
            // Bed its two sides down into the tiles instead of exposing sky.
            for(float k:{-1.f,1.f}){
                auto c=a+at(f.v)*(.097f*s*k),d=b+at(f.v)*(.097f*s*k);
                auto low=vec3(0,eave+rise-.143f*s,0);
                face(h.m,at(xz(c))+low,at(xz(d))+low,d+up*.014f,c+up*.014f,
                     style.edge.shade(.89f));
            }
        }
        if(style.lit)plank(h.m,a+up*.305f*s,b+up*.305f*s,.288f*s,.034f*s,lamp);
    }
    for(float k:{-1.f,1.f}){
        auto a=f.move(k*G,0);
        float y=crest(k).y+.1f*s;
        box(h.m,a,y+.14f*s,.174f*s,.411f*s,.334f*s,style.edge);
        for(float direction:{-1.f,1.f})
            beam(h.d,a(0,y+.29f*s,0),a(-k*.166f*s,y+.451f*s,.092f*direction*s),.094f*s,.104f*s,style.edge);
    }
    box(h.m,f,eave-.1f*s,w*.798f,.111f*s,depth*.809f,style.wood,32);
    h.roof(f,w,depth,eave+.355f*rise);
}


// Lattice panels. Thin strips are genuine openings wherever the patterned fret is used alone.
void fret(Site& h,Frame f,float y,float width,float height,Paint color,int pattern=0,
          bool medium=false){
    float limb=std::min(.043f,.067f*height),d=limb*1.52f;
    auto strip=[&](float a,float b,float x,float z){
        // Stiles and rails have the same dark end grain as the frame.
        box(medium?h.m:h.d,f.move((a+x)*.5f,0),y+(b+z)*.5f,fabsf(x-a)+limb,fabsf(z-b)+limb,d,color,3);
    };
    float W=width*.5f;
    box(h.m,f,y+height-.03f,width,.06f,.094f,color);
    strip(-W,0,W,0);
    int cells=std::max(1,int(std::round(width/(height*(pattern==2?1.65f:1.1f)))));
    float span=width/cells;
    for(int i=0;i<cells;i++){
        float a=-W+i*span,b=a+span,m=.5f*(a+b);
        if(pattern==1){
            for(float k:{-1.f,1.f}){
                strip(m+k*span*.31f,0,m+k*span*.31f,.723f*height);
                strip(m+k*span*.31f,.723f*height,m+k*.45f*span,.723f*height);
                strip(m+k*span*.17f,.26f*height,m+k*span*.17f,height);
                strip(m+k*span*.17f,.26f*height,m+k*.4f*span,.26f*height);
            }
            strip(a,height*.5f,b,height*.5f);
        }else{
            strip(a,.52f*height,b,.52f*height);
            for(float k:{-1.f,1.f}){
                strip(m+k*.185f*span,.22f*height,m+k*.185f*span,.8f*height);
                strip(m,.8f*height,m+k*.185f*span,.8f*height);
                strip(m,.22f*height,m+k*.185f*span,.22f*height);
                strip(m+k*.356f*span,0,m+k*.356f*span,.52f*height);
            }
            strip(m,.54f*height,m,height);
            if(pattern==2){
                for(int j=0;j<4;j++){
                    auto p=[&](int n){
                        float t=n*pi*.5f;
                        return f(m+.183f*span*cosf(t),y+height*(.51f+.28f*sinf(t)),.035f);
                    };
                    beam(h.f,p(j),p(j+1),.027f,.027f,color.shade(1.15f),51);
                }
            }
        }
    }
}

void screenWall(Site& h,Frame f,float y,float w,float ht,Paint wood,Paint field=glass,
                bool door=false,bool translucent=false,int density=1,bool handles=true,
                bool shareLeftStile=false){
    float threshold=door?.209f:std::min(.725f,ht*.27f);
    float transom=std::min(.51f,ht*.22f),upper=ht-transom;
    if(!translucent){
        // Separate screens belong to separate rooms. Keep the same radiance
        // for the entire bay and both faces, also for its bounced light.
        if(field.k==Window&&field.t<0){
            float room=noise(int(std::floor(f.p.x*1.81f))+int(std::floor(f.p.y*3.29f))*929+
                             int(std::floor(y*.61f))*1171);
            field.t=.048f+.962f*glm::smoothstep(.092f,.752f,room);
        }
        box(h.s,f.move(0,-.006f),y+ht*.5f,w,ht,.028f,field,3);
    }
    box(h.m,f,y+threshold*.5f,w,threshold,.154f,door?wood:ivory,31);
    h.wall(f(-w*.5f,0),f(w*.5f,0),.081f,y,y+ht);
    int n=std::max(2,int(w/(door?.7f:.732f)+.5f));
    for(int i=0;i<=n;i++){
        float x=w*(float(i)/n-.5f);
        if(i>0||!shareLeftStile)box(h.m,f.move(x,0),y+ht*.5f,.066f,ht,.169f,wood,15);
        if(i==n||density==0)continue;
        float dx=w/n;
        auto bay=f.move(x+.5f*dx,0);
        int bars=density==2?3:2;
        for(int j=1;j<=bars;j++){
            float q=x+float(j)*dx/(bars+1);
            box(h.d,f.move(q,0),y+(threshold+upper)*.5f,.025f,upper-threshold,.084f,wood,15);
        }
        float low=threshold+.064f;
        if(door){
            low+=.38f;
            box(h.m,bay,y+low*.5f,dx-.04f,low,.139f,wood);
            for(float k:{-1.f,1.f}){
                box(h.d,bay.move(0,k*.079f),y+low*.5f,dx-.153f,low-.092f,.031f,wood.shade(.878f));
                if(handles&&(i==n/2||i==n/2-1))
                    box(h.d,bay.move(k*dx*.32f,.104f),y+.977f,.042f,.164f,.044f,brass);
            }
        }
        for(float v:{low+.043f,low+.161f,upper-.172f})
            box(h.d,bay,y+v,dx,.024f,.097f,wood,3);
        if(density==2){
            for(int k=0;k<4;k++){
                float b=low+(upper-low)*(.31f+.103f*k);
                box(h.d,bay,y+b,dx,.032f,.096f,wood,3);
            }
        }
    }
    for(float v:{threshold,upper,ht})box(h.m,f,y+v,w,.096f,.163f,wood,51);
    if(density)fret(h,f.move(0,.03f),y+upper,w,transom,wood,1);
}

void woodGuard(Site& h,Frame f,float y,float w,float ht,Paint mat,bool ornate=false,bool collision=true){
    float H=ht;
    for(float q:{.13f,.91f})box(h.m,f,y+H*q,w,H*.109f,H*.143f,mat);
    int bays=std::max(1,int(w/1.62f+.25f));
    for(int i=0;i<=bays;i++){
        auto p=f.move(w*(float(i)/bays-.5f),0);
        box(h.m,p,y+H*.508f,H*.116f,H*1.016f,H*.118f,mat,31);
        box(h.d,p,y+H*1.023f,H*.149f,H*.092f,H*.153f,ornate?brass:mat);
        if(i==bays)continue;
        float step=w/bays;
        if(ornate)fret(h,p.move(step*.5f,0),y+H*.184f,step,H*.639f,mat);
        else for(int j=1;j<6;j++)
            box(h.d,p.move(j*step/6,0),y+H*.51f,.037f,H*.699f,.045f,mat,15);
    }
    if(collision)h.wall(f(-w*.5f,0),f(w*.5f,0),.066f,y,y+ht);
}

void bearing(Site& h,Frame f,float y,float width,float s,Paint mat,bool decorated=false){
    box(h.s,f,y-.117f*s,width,.294f*s,.246f*s,mat);
    box(h.m,f.move(0,.007f*s),y-.276f*s,width,.07f*s,.274f*s,mat.shade(1.18f));
    if(decorated)box(h.m,f.move(0,.127f*s),y-.156f*s,width,.046f*s,.044f*s,brass);
}

template<class PlacePost>
void framedHall(Site& h,Frame f,float y,float w,float depth,float wallHeight,int nx,int nz,
                Paint mat,float s,bool rich,PlacePost place){
    float top=y+wallHeight;
    for(int i=0;i<4;i++){
        auto side=f.rotate(pi*.5f*i);
        float width=(i%2)?depth:w;
        auto row=side.move(0,((i%2)?w:depth)*.5f);
        int n=(i%2)?nz:nx;
        bearing(h,row,top,width+.21f*s,s,mat,rich);
        for(int j=0;j<n;j++){
            auto p=row.move(width*(float(j)/n-.5f),0);
            place(p,i,j);
            bracket(h,p,top+.081f*s,.794f*s,mat,rich);
            vec3 post=p(0,top-.707f*s,0);
            for(float k:{-1.f,1.f})if(k>0||j>0)
                beam(h.d,post,p(k*.598f*s,top-.205f*s,0),.102f*s,.119f*s,mat,51);
        }
    }
}

void openHall(Site& h,Frame f,float y,float w,float depth,float wallHeight,int nx,int nz,
              Paint mat,float s=1,bool rich=false,bool stone=false,Paint foot=granite){
    framedHall(h,f,y,w,depth,wallHeight,nx,nz,mat,s,rich,[&](Frame p,int,int){
        column(h,p,y,y+wallHeight,.146f*s,stone?granite:mat,stone,rich,true,foot);
    });
}

void belvedere(Site& h,Frame f,float y,float R,int sides,float wallHeight,float eave,float rise,
               Paint paint,bool stone=false,bool twoTiers=false,bool decorated=false){
    float s=std::clamp(R*.392f,.63f,1.48f);
    float side=R*tanf(pi/sides);
    for(int i=0;i<sides;i++){
        auto b=f.rotate(i*tau/sides);
        auto p=b.move(-side,R);
        column(h,p,y,y+wallHeight,s*.148f,stone?granite:paint,stone,decorated);
        bracket(h,p,y+wallHeight,.88f*s,paint,decorated);
        bearing(h,b.move(0,R),y+wallHeight,side*2+.19f*s,s,paint,decorated);
        if(wallHeight>3.18f)fret(h,b.move(0,R),y+wallHeight-.721f*s,side*2-.21f*s,.415f*s,paint);
    }
    RoofFinish finish{tile,ridge,paint,.716f*s,s,decorated};
    float outer=R+eave;
    float top=y+wallHeight;
    if(twoTiers){
        radialRoof(h,f,sides,top,outer,R*.607f,rise*.384f,finish);
        float next=top+rise*.642f;
        float r=R*.705f;
        for(int i=0;i<sides;i++){
            auto b=f.rotate(i*tau/sides).move(0,r);
            float len=r*tanf(pi/sides)*2;
            box(h.s,b,.5f*(next+top)+.058f,len,.654f*rise,.103f,glass);
            fret(h,b.move(0,.065f),top+.243f*rise,len,.357f*rise,paint,2);
            box(h.m,b.move(-len*.5f,0),next-.205f*rise,.216f*s,.48f*rise,.228f*s,paint);
        }
        top=next;outer*=.776f;rise*=.684f;
        finish.curl*=.846f;
    }
    radialRoof(h,f,sides,top,outer,0,rise,finish);
    finial(h,f.p,top+rise,.77f*s,ridge);
}

void stoneRail(Site& h,Frame a,float y,float width,float ht=.78f,bool pierce=true,bool collision=true,
               Paint stone=granite,bool lights=false){
    float scale=ht/.78f;
    int count=std::max(1,int(std::round(width/(1.74f*scale))));
    float step=width/count;
    if(collision)h.wall(a(-width*.5f,0),a(width*.5f,0),.091f*scale,y,y+ht);
    box(h.s,a,y+.134f*scale,width,.203f*scale,.219f*scale,stone);
    box(h.s,a,y+.631f*scale,width,.126f*scale,.176f*scale,stone);
    for(int j=0;j<=count;j++){
        float x=j*step-width*.5f;
        auto p=a.move(x,0);
        box(h.m,p,y+.372f*scale,.218f*scale,.75f*scale,.211f*scale,stone);
        box(h.d,p,y+.765f*scale,.237f*scale,.061f*scale,.229f*scale,stone);
        if(lights&&j%2==1)ironLight(h,p,y+ht,2.41f,true);
        if(j==count)continue;
        if(pierce){
            cloud(h,p.move(step*.5f,0),y+.223f*scale,.376f*scale,.467f*scale,stone,true);
            box(h.m,p.move(step*.5f,0),y+.398f*scale,.174f*scale,.38f*scale,.126f*scale,stone,15);
        }else{
            box(h.m,p.move(step*.5f,0),y+.4f*scale,step-.19f*scale,.359f*scale,.128f*scale,stone.shade(.88f));
            box(h.d,p.move(step*.5f,0),y+.4f*scale,step-.284f*scale,.241f*scale,.142f*scale,stone);
        }
    }
}

// Built walkways are mitered at corners to allow clean intersections on the zigzag garden bridges.
// Width, freeboard, rail style, stilts and clear steps are specific to each route.
enum class Rail { None, Rock, Wood, Low };
void trestle(Site& h,vec2 start,vec2 end,float width,float y,float y2,Rail rail=Rail::Rock,
             bool lights=false,bool cap0=false,bool cap1=false,Paint dressed=granite,
             const std::array<vec2,2>* sideOpening=nullptr){
    float len=glm::distance(start,end);
    if(len<.09f)return;
    Frame f((start+end)*.5f,end-start);
    float W=.5f*width,side=W-.071f;
    auto p=at(start,y),q=at(end,y2);
    float d=y2-y;
    auto stone=rail==Rail::Wood?oak:dressed;
    plank(h.s,p-up*.153f,q-up*.153f,width,.306f,stone);
    h.floor(f,len+.036f,width,.5f*(y+y2),d/len);
    h.roof(f,len,width,.5f*(y+y2)-.28f);
    int n=std::max(1,int(ceilf(len/4.34f)));
    for(int i=0;i<=n;i++){
        float t=float(i)/n,x=(t-.5f)*len,z=y+d*t;
        auto support=f.move(x,0);
        if(i<n||cap1){
            box(h.m,support,z-.367f,.328f,.211f,width+.021f,stone.shade(.85f));
            for(float k:{-1.f,1.f}){
                auto leg=support.move(0,k*width*.305f);
                box(h.s,leg,(z-.775f)*.5f,.276f,z-.041f,.343f,stone.shade(.694f),15);
                box(h.d,leg,.074f,.315f,.215f,.38f,moss,31);
                box(h.d,leg,z-.617f,.294f,.167f,.409f,stone.shade(.81f),15);
            }
        }
    }
    if(cap0||cap1){
        for(bool left:{false,true})if((left&&cap0)||(!left&&cap1)){
            auto v=left?start:end;
            float level=left?y:y2;
            ledge(h,Frame(v,f.u),level+.005f,width,width,stone,.296f);
        }
    }
    int course=std::max(1,int(len/(rail==Rail::Wood?.23f:.69f)));
    for(int i=0;i<course;i++){
        float t=(i+.5f)/course;
        auto v=glm::mix(p,q,t)+up*.005f;
        vec3 wide=at(f.v)*(W-.04f),a=(q-p)*(.494f/course);
        face(h.d,v-wide-a,v+wide-a,v+wide+a,v-wide+a,stone.shade(.929f+.118f*noise(i)));
    }
    if(rail==Rail::None)return;
    auto guard=[&](vec3 a,vec3 b,float k){
        float ht=rail==Rail::Wood?.818f:rail==Rail::Low?.503f:.705f;
        auto mat=rail==Rail::Wood?beams:stone;
        plank(h.m,a+up*.074f,b+up*.074f,.172f,.135f,mat);
        plank(h.m,a+up*ht,b+up*ht,.134f,.132f,mat);
        if(lights)plank(h.d,a+up*.012f+at(f.v)*(.098f*k),b+up*.012f+at(f.v)*(.098f*k),.037f,.033f,lamp);
        float length=glm::distance(xz(a),xz(b));
        int panels=std::max(1,int(length/1.866f+.5f));
        for(int j=0;j<=panels;j++){
            auto q0=glm::mix(a,b,float(j)/panels);
            Frame post(xz(q0),f.u);
            float size=rail==Rail::Wood?.116f:.2f;
            box(h.m,post,q0.y+ht*.545f,size,ht*1.09f,size,mat,31);
            box(h.d,post,q0.y+ht*1.113f,size+.024f,.056f,size+.024f,mat);
            if(j==panels)continue;
            auto q1=glm::mix(a,b,float(j+1)/panels);
            h.wall(xz(q0),xz(q1),size*.5f,std::min(q0.y,q1.y),std::max(q0.y,q1.y)+ht);
            if(rail==Rail::Wood){
                for(int j=1;j<=5;j++){
                    auto p0=glm::mix(q0,q1,j/6.f);
                    box(h.d,Frame(xz(p0),f.u),p0.y+ht*.54f,.056f,.66f,.056f,mat,15);
                }
            }else{
                auto center=(q0+q1)*.5f;
                auto s=Frame(xz(center),f.u);
                box(h.d,s,center.y+ht*.56f,.15f,ht-.17f,.124f,mat,15);
                box(h.d,s,center.y+ht-.139f,.361f,.121f,.139f,mat,15);
            }
        }
    };
    for(float k:{-1.f,1.f}){
        auto margin=at(f.v)*(k*side);
        float l=cap0?std::min(W,len*.377f):0,r=cap1?std::min(W,len*.377f):0;
        auto a=p+margin+(q-p)*(l/len),b=q+margin-(q-p)*(r/len);
        if(k>0&&sideOpening){
            auto hinge=[&](vec2 position){
                return at(position,y+d*glm::dot(position-start,f.u)/len);
            };
            guard(a,hinge(sideOpening->front()),k);
            guard(hinge(sideOpening->back()),b,k);
        }else guard(a,b,k);
    }
}
void walkway(Site& h,std::initializer_list<vec2> points,float width,float y,
             Rail rail=Rail::Rock,bool lights=false){
    if(points.size()<2)return;
    auto end=points.end()-1;
    for(auto p=points.begin();p!=end;++p)
        trestle(h,*p,p[1],width,y,y,rail,lights,p!=points.begin(),p+1!=end);
    if(rail==Rail::None)return;
    float W=.5f*width,side=W-.071f;
    float ht=rail==Rail::Wood?.818f:rail==Rail::Low?.503f:.705f;
    auto mat=rail==Rail::Wood?beams:granite;
    for(auto p=points.begin()+1;p!=end;++p){
        auto before=*p-p[-1],after=p[1]-*p;
        float a=glm::length(before),b=glm::length(after);
        if(a<.09f||b<.09f)continue;
        auto u=before/a,v=after/b;
        if(glm::dot(u,v)<-.92f)continue;
        auto bisector=glm::normalize(u+v);
        float curve=glm::dot(turn(u),v);
        float radius=side/std::max(.7071f,glm::dot(bisector,u));
        for(float k:{-1.f,1.f}){
            // On the inside of a sharp corner the two existing end posts meet directly.
            // A junction onto another path keeps its opening, including the Kaiwang spur.
            bool inner=curve*k>0;
            if((inner&&glm::dot(u,v)<.28f)||
                (k<0&&glm::distance(*p,vec2(-390.48f,329.06f))<.09f))continue;
            auto left=*p+turn(u)*(k*side)-u*std::min(W,a*.377f);
            auto right=*p+turn(v)*(k*side)+v*std::min(W,b*.377f);
            auto bend=*p+turn(bisector)*(k*radius);
            if(inner&&glm::dot(right-left,bisector)<.11f)continue;
            float size=rail==Rail::Wood?.116f:.2f;
            auto vertex=Frame(bend,bisector);
            box(h.m,vertex,y+ht*.545f,size,ht*1.09f,size,mat,31);
            box(h.d,vertex,y+ht*1.113f,size+.024f,.056f,size+.024f,mat);
            for(auto q:{left,right}){
                float len=glm::length(q-bend);
                if(len<.084f)continue;
                h.wall(q,bend,.5f*size,y,y+ht);
                plank(h.m,at(q,y+.074f),at(bend,y+.074f),.172f,.135f,mat);
                plank(h.m,at(q,y+ht),at(bend,y+ht),.134f,.132f,mat);
                if(lights)plank(h.d,at(q,y+.012f),at(bend,y+.012f),.037f,.033f,lamp);
                int count=std::max(1,int(len/(rail==Rail::Wood?.29f:1.88f)+.5f));
                for(int j=0;j<count;j++){
                    auto s=Frame(glm::mix(bend,q,(j+.5f)/count),q-bend);
                    box(h.d,s,y+ht*.56f,size*.67f,ht-.121f,.92f*size,mat,15);
                    if(rail!=Rail::Wood)
                        box(h.d,s,y+ht-.139f,std::min(.361f,len*.69f),.121f,.139f,mat,15);
                }
            }
        }
    }
}

void stele(Site& h,Frame a,float y,float width,float ht,float deep,int id){
    float base=std::min(ht*.148f,.342f);
    float cap=id==1?0.f:ht*.148f;
    float top=y+ht;
    auto stone=Paint(id==1||id==8?0xbebeb5:0x9c998c);
    box(h.s,a,y+base*.37f,width+.461f,.74f*base,deep+.61f,ash);
    box(h.m,a,y+base*.805f,width+.35f,.31f*base,deep+.532f,granite);
    box(h.m,a,y+base*.945f,width+.219f,.143f*base,deep+.427f,stone);
    box(h.s,a,y+.5f*(ht+base),width,ht-base,deep,stone);
    h.wall(a(-width*.5f,0),a(width*.5f,0),deep*.52f,y,top);
    if(cap>0){
        box(h.m,a,top-.93f*cap,width+.122f,.143f*cap,deep+.17f,stone);
        box(h.m,a,top-.451f*cap,width+.092f,.755f*cap,deep+.125f,stone);
        for(int i=-5;i<=5;i++){
            float u=i/5.f;
            auto b=a.move(.45f*width*u,0);
            float rise=.14f*(1-u*u);
            box(h.d,b,top-.051f+rise*.41f,.13f*width,.11f+rise*.74f,deep+.074f,stone);
        }
        for(float k:{-1.f,1.f})for(int i=-4;i<=4;i++){
            auto p=a(i*.093f*width,top+(.143f*cosf(i*.67f)-.384f)*cap,k*(deep*.5f+.061f));
            tube(h.f,p,p+at(a.v)*(.042f*k),.089f,.058f,8,stone,2);
        }
    }
    for(float k:{-1.f,1.f}){
        auto side=a.face(0,deep*k*.5f,k);
        inscription(h,side,y+.5f*(ht-cap+base),std::min(width*.57f,(ht-cap-base)*.33f),
            ht-cap-base-.117f,id,stone,false,.0045f);
        for(float sign:{-1.f,1.f})
            box(h.d,a.move(sign*(width*.5f-.059f),k*(deep*.5f+.005f)),
                y+(ht-cap+base)*.5f,.012f,ht-cap-base-.073f,.009f,stone.shade(.73f),15);
    }
}

void monument(Model& model,Frame a,int id,float y){
    constexpr struct Shape{
        float side,height,steleWidth,steleHeight;
        int sides;
        bool stone;
    } shapes[]={
        {3.49f,4.8f,1.05f,2.56f,4,false},{3.69f,5,1.12f,2.33f,0,false},
        {3.9f,5.6f,1,2.55f,4,false},{2.94f,4.6f,.96f,2.34f,6,false},
        {3.59f,5.2f,1.07f,2.58f,0,false},{3.72f,5.01f,1.01f,2.6f,0,true},
        {5.07f,7.1f,1.11f,2.78f,8,false},{3.22f,4.2f,.9f,2.83f,6,true},
        {4.12f,5.93f,1.12f,2.66f,6,true},{3.76f,5.46f,1.07f,2.53f,6,true}};
    const auto& p=shapes[id];
    Site h(model);
    float floor=y+.142f;
    float r=p.side*.5f;
    auto wood=p.stone?pine:beams;
    if(p.sides>=6){
        float rot=atan2f(a.u.y,a.u.x)+pi*.5f-pi/p.sides;
        float R=(r+.36f)/cosf(pi/p.sides);
        drum(h.s,a.p,y-.335f,floor-.063f,R,R,p.sides,ash,0,rot,false);
        drum(h.s,a.p,floor-.068f,floor,R+.021f,R+.021f,p.sides,marble,2,rot,false);
        for(int j=0;j<p.sides/2;j++){
            auto slice=a.rotate(j*tau/p.sides);
            h.floor(slice,2*(r+.36f)*tanf(pi/p.sides),2*(r+.36f),floor);
        }
    }else{
        ledge(h,a,floor,p.side+.566f,p.side+.566f,granite,.517f);
    }
    if(p.sides==0){
        openHall(h,a,floor,p.side,p.side,3.08f,1,1,wood,.886f,false,p.stone);
        xieshan(h,a,floor+3.04f,p.side+1.54f,p.side+1.35f,p.height-3.4f,
                {tile,ridge,wood,.733f,.84f,false},.69f,ridge);
    }else{
        float wall=std::min(p.height*.651f,p.steleHeight+.668f);
        float rise=p.height-wall-.62f;
        if(p.sides==8)rise*=.76f;
        belvedere(h,a,floor,r,p.sides,wall,.754f,rise,wood,p.stone,p.sides==8);
    }
    stele(h,a,floor,p.steleWidth,p.steleHeight,.22f,id);
    float edge=p.sides>4?r*tanf(pi/p.sides):r;
    for(int j=0;j<std::max(4,p.sides);j++){
        auto side=a.rotate(j*tau/std::max(4,p.sides)).move(0,r);
        woodGuard(h,side,floor,edge*2,.76f,wood);
    }
    h.finish(985,234,62,23);
}
