// The original 4640 x 6960 photograph shows six posts, hence five double-eye panels on the
// flat portion. Cut two full-depth chamfered openings into each guard slab.
void yudaiRail(Site& h,Frame bridge,vec3 p,vec3 q,int count,Paint granite,Paint shale){
    h.wall(xz(p),xz(q),.109f,std::min(p.y,q.y),std::max(p.y,q.y)+.87f);
    plank(h.s,p+.081f*up,q+.081f*up,.24f,.167f,shale);
    plank(h.s,p+.727f*up,q+.727f*up,.226f,.134f,granite);
    plank(h.m,p+.812f*up,q+.812f*up,.244f,.046f,granite.shade(1.12f),19);
    int step=q.x<p.x?-1:1;
    auto normal=at(bridge.v)*float(step);
    for(int i=0;i<=count;i++){
        auto a=glm::mix(p,q,float(i)/count);
        if(count==5||i>0){
            Frame post(xz(a),bridge.u);
            box(h.m,post,a.y+.429f,.202f,.862f,.242f,granite);
            box(h.d,post,a.y+.109f,.266f,.219f,.289f,shale,31);
            box(h.d,post,a.y+.821f,.224f,.071f,.252f,granite);
            lathe(h.m,post.p,a.y+.844f,1.12f,9,granite,{
                {0,.108f},{.046f,.086f},{.09f,.092f},{.154f,.073f},{.188f,.028f}});
            drum(h.d,post.p,a.y+.882f,a.y+.911f,.096f,.101f,9,shale);
        }
        if(i==count)continue;
        auto b=glm::mix(p,q,float(i+1)/count);
        float len=glm::length(xz(b-a));
        vec3 axis=(b-a)/len;
        float half=.25f*(len-.18f);
        // The jambs follow the slope with the same vertical cut as the end posts.
        for(float s:{-1.f,1.f}){
            auto c=.5f*(a+b)+s*half*axis+up*.412f;
            auto ray=[&](int j,float w,float height,float z,float corner){
                static constexpr int x[8]={-1,0,1,1,1,0,-1,-1};
                static constexpr int y[8]={-1,-1,-1,0,1,1,1,0};
                float t=(j%2)?1.f:corner;
                return c+axis*(w*x[j]*t)+up*(height*y[j]*t)+normal*z;
            };
            auto outside=[&](int j,float k){return ray(j,half,.256f,k*.083f,1);};
            auto lip=[&](int j,float k){return ray(j,.177f,.174f,k*.083f,.813f);};
            auto inside=[&](int j,float k){return ray(j,.151f,.153f,k*.062f,.783f);};
            for(int j=0;j<8;j++){
                int n=(j+1)%8;
                for(float k:{-1.f,1.f}){
                    face(h.m,outside(j,k),outside(n,k),lip(n,k),lip(j,k),granite,.91f,.99f);
                    face(h.m,lip(j,k),lip(n,k),inside(n,k),inside(j,k),granite,.97f,.79f);
                }
                face(h.m,inside(j,-1),inside(n,-1),inside(n,1),inside(j,1),shale.shade(.83f));
            }
        }
    }
}

// The shoreward return slopes continuously down to the water. A stepped set
// of boxes here left wedges of daylight directly below the inclined slab.
void yudaiAbutment(Site& h,Frame a,float k,float x0,float w,float y0,float slope,Paint mat){
    auto crown=[&](float x){return y0-slope*(x-x0);};
    auto block=[&](float x,float v,float z){return a(x*k,v,z);};
    float W=.5f*w;
    for(float side:{-1.f,1.f}){
        float z=side*(W-.062f);
        face(h.s,block(x0,-.41f,z),block(16,-.41f,z),block(16,crown(16),z),
            block(x0,y0,z),mat.shade(.713f));
    }
    for(float x:{x0,16.f})
        face(h.s,block(x,-.41f,.062f-W),block(x,-.41f,W-.062f),
            block(x,crown(x),W-.062f),block(x,crown(x),.062f-W),mat.shade(.731f));
    for(int i=0;i<9;i++){
        float bottom=-.117f+.349f*i,limit=std::min(16.f,x0+(y0-bottom)/slope);
        if(limit<x0+.033f)break;
        auto tint=i==0?moss:mat.shade(.86f+.175f*noise(122+i));
        float top=std::min(y0,bottom+.337f);
        box(h.m,a.move(k*(x0+.061f),0),.5f*(bottom+top),.236f,
            top-bottom,w-.061f,tint,31);
        for(float side:{-1.f,1.f}){
            float z=side*(W-.017f);
            float l=x0;
            for(int j=0;l<limit-.03f;j++){
                float d=std::min(limit,l+.899f+.513f*noise(i*318+j));
                float v0=std::min(top,crown(l));
                float v1=std::max(bottom+.003f,std::min(top,crown(d-.009f)));
                face(h.m,block(l,bottom,z),block(d-.009f,bottom,z),
                    block(d-.009f,v1,z),block(l,v0,z),tint.shade(.927f+.109f*noise(i*31+j)));
                l=d;
            }
        }
    }
}

// Open lozenges, two inset relief stones and return keys at the ridge ends.
// These belong in the medium mesh: the 1595 axis is over 300 m from the roof.
void yudaiCrest(Site& h,Frame a,float top,Paint stone){
    const Paint grey(0x414746,Tile);
    auto knot=[&](float x,float y,float dx,float dy,float z){
        for(int j=0;j<4;j++){
            auto atCorner=[&](int index){
                float angle=index*pi*.5f;
                return a(x+dx*cosf(angle),y+dy*sinf(angle),z);
            };
            beam(h.m,atCorner(j),atCorner(j+1),.066f,.048f,grey,51);
        }
    };
    for(int j=-7;j<=7;j++){
        if(std::abs(j)==3||std::abs(j)==4)continue;
        knot(j*.302f,top,.151f,.152f,0);
    }
    box(h.m,a,top-.164f,4.583f,.065f,.172f,grey);
    box(h.m,a,top+.163f,4.646f,.079f,.163f,grey);
    for(float sign:{-1.f,1.f}){
        auto p=a.move(sign*1.057f,0);
        box(h.m,p,top,.604f,.316f,.122f,grey);
        box(h.m,p,top,.511f,.257f,.154f,stone,3);
        box(h.m,a.move(2.248f*sign,0),top,.083f,.378f,.151f,grey);
        for(int j=0;j<3;j++){
            auto end=a.move(sign*(2.306f+.214f*j),0);
            float y=top+.151f+(j==1?.15f:.062f);
            for(float k:{-1.f,1.f}){
                box(h.m,end.move(k*.102f,0),y,.054f,.259f,.107f,grey);
                box(h.m,end,y+k*.106f,.219f,.051f,.103f,grey);
            }
        }
    }
}

// Inner cheeks, stone cutwaters and the turned-down course ends are
// continuous through the waterline. An extra shoe bears on the lake bed.
void yudaiPier(Site& h,Frame a,float w,Paint mat,Paint trim,int index){
    constexpr float sx=.918f;
    float edge=w*.5f+.018f;
    box(h.s,a,1.304f,1.79f,4.861f,w-.057f,mat.shade(.671f));
    box(h.s,a,-.841f,2.221f,1.376f,w+.179f,moss);
    box(h.m,a,-.046f,2.168f,.254f,w+.077f,mat.shade(.48f));
    for(int row=0;row<=12;row++){
        float y0=.066f+.267f*row,y1=y0+.256f;
        auto colour=mat.shade((row==0?.617f:1.f)*(.915f+.139f*noise(row*73+index)));
        for(float k:{-1.f,1.f}){
            // Tapered nose at either end. Continue its bond around each
            // cheek by alternating a header and a stretcher.
            auto c=a.face(0,edge*k,k);
            auto point=[&](float s,float t){
                return c(s*sx,t,(1.f-fabsf(s))*1.016f);
            };
            for(float s:{-1.f,1.f}){
                float cut=(row%2?.695f:.409f);
                for(int j=0;j<2;++j){
                    float lo=j?cut+.004f:0,hi=j?1:cut-.004f;
                    auto tile=colour.shade(.95f+.115f*noise(517+3*row+j));
                    face(h.m,point(lo*s,y0),point(hi*s,y0),point(hi*s,y1),point(lo*s,y1),tile,.928f,1.f);
                    for(float t:{y0,y1})
                        face(h.d,point(lo*s,t),point(hi*s,t),point(hi*s,t)-at(c.v)*.03f,
                             point(lo*s,t)-at(c.v)*.03f,mat.shade(.72f));
                    float e=hi*s;
                    face(h.d,point(e,y0),point(e,y1),point(e,y1)-at(c.v)*.033f,
                         point(e,y0)-at(c.v)*.033f,tile.shade(.64f));
                }
                auto d=at(c.v)*.036f;
                face(h.s,point(0,y0)-d,point(s,y0)-d,point(s,y0+.27f)-d,
                    point(0,y0+.27f)-d,mat.shade(.572f));
            }
            if(row==12)tri(h.s,point(0,y1),point(1,y1),point(-1,y1),trim);
            if(!row){
                h.wall(c(-sx,0),c(0,1.016f),.043f,-1,3.7f);
                h.wall(c(0,1.016f),c(sx,0),.043f,-1,3.7f);
                h.wall(a(k*sx,-edge),a(k*sx,edge),.036f,-1,3.78f);
            }
            for(int j=0;j<9;++j){
                auto seam=[&](int i){
                    return edge*((i/4.5f)-1.f)+(i&&i<9?.345f*(row%2?1:-1):0.f);
                };
                float b=seam(j),e=seam(j+1);
                box(h.m,a.move((sx-.038f)*k,.5f*(b+e)),.5f*(y0+y1),
                    .076f,y1-y0,e-b-.012f,colour.shade(.932f+.138f*noise(908+23*row+j)));
            }
        }
    }
    box(h.s,a,3.644f,2.244f,.252f,w+.108f,mat.shade(.816f));
    for(float k:{-1.f,1.f}){
        auto f=a.face(0,(edge+.062f)*k,k);
        // Splayed beams over the bearing stones and five scalloped ends.
        box(h.m,f,3.673f,2.37f,.173f,.617f,trim);
        for(int j=-2;j<=2;++j){
            auto g=f.move(j*.446f,0);
            box(h.m,g,3.568f,.28f,.119f,.584f,mat.shade(.672f));
            tube(h.d,g(0,3.601f,.209f),g(0,3.601f,.326f),.093f,.08f,8,trim,2);
        }
        for(float s:{-1.f,1.f})
            beam(h.m,f(s*.83f,3.661f,.132f),f(s*1.073f,4.047f,.132f),.327f,.372f,mat);
    }
}

// Four non-uniform bays, an open clerestory and a ventilated ridge. A
// single solid cap on the lower roof would obscure all the upper tracery.
void yudaiHall(Site& h,Frame a,float y,Paint guard,Paint wood,Paint beamWood){
    constexpr float posts[]={-3.732f,-1.872f,1.872f,3.732f};
    float head=y+3.445f;
    // Each bay has its own fret spacing. The centre pair frames the
    // water and the two sides stay open on the bridge axis.
    for(float k:{-1.f,1.f}){
        Frame row=a.face(0,k*3.016f,k);
        bearing(h,row,head,7.795f,1.079f,wood);
        bearing(h,a.rotate(-k*pi*.5f).move(0,3.732f),head,6.213f,1.021f,wood);
        for(int i=0;i<4;++i){
            auto p=row.move(posts[i],0);
            column(h,p,y,head,.162f,wood,false,false,true,guard);
            bracket(h,p,head+.047f,.799f,wood);
            if(i==3)continue;
            auto panel=row.move(.5f*(posts[i]+posts[i+1]),.008f);
            float w=posts[i+1]-posts[i]-.234f;
            fret(h,panel,y+2.741f,w,.387f,beamWood,1,true);
            for(float side:{-1.f,1.f})
                beam(h.d,panel(side*w*.5f,y+2.419f,0),
                     panel(side*(w*.5f-.363f),y+2.787f,0),.086f,.062f,wood);
        }
        for(int i=0;i<2;++i){
            auto r=i?a.rotate(k*pi*.5f).move(0,3.129f):a.face(0,k*1.898f,k);
            float span=i?3.795f:6.256f;
            box(h.m,r,9.012f,span+.083f,.217f,.152f,wood);
            box(h.m,r,9.106f,span+.126f,.059f,.196f,wood.shade(1.245f));
            box(h.m,r,9.741f,span+.108f,.142f,.188f,wood);
            // Open key pattern. Keep a clear gap for the second row to
            // be seen through the first from an oblique direction.
            int cells=i?9:14;
            for(int m=0;m<cells;++m){
                auto q=r.move(((m+.5f)/cells-.5f)*span,0);
                box(h.m,q,9.392f,span/cells,.023f,.049f,wood,3);
                for(float s:{-1.f,1.f}){
                    box(h.m,q.move(.119f*s,.003f),9.389f+s*.134f,.027f,.31f,.039f,beamWood,3);
                    box(h.m,q.move(.156f*s,.003f),9.396f+s*.073f,.086f,.023f,.04f,beamWood,3);
                }
            }
            for(float u:{-1.f,1.f}){
                box(h.s,r.move(u*span*.5f,0),9.395f,.156f,1.109f,.172f,beamWood);
                if(!i)box(h.s,r.move(u*1.643f,0),9.382f,.169f,1.081f,.172f,beamWood);
            }
        }
    }
    const Paint grey(0x53534d,Tile,235),darkPan(0x38403e,Tile,235);
    auto roof=[&](bool upper){
        float W=upper?4.443f:5.891f,D=upper?3.368f:4.629f;
        float G=upper?2.226f:3.117f,B=upper?0.f:1.898f;
        float tEnd=upper?.563f:1.f;
        float eave=upper?9.983f:7.942f,rise=upper?1.689f:.997f;
        RoofFinish style{darkPan,grey,beamWood,upper?.507f:.702f,1.071f};
        auto width=[&](float t){return W+(G-W)*std::min(1.f,t/tEnd);};
        auto depth=[&](float t){return D+(B-D)*t;};
        auto yAt=[&](float t,float s){
            return eave+rise*t*(.538f+.462f*t)+style.curl*endRise(s)*sq(std::max(0.f,1-t/tEnd));};
        for(float k:{-1.f,1.f}){
            auto front=[&](float s,float t){
                return a(s*k*width(t),yAt(t,s),k*depth(t));};
            auto side=[&](float s,float u){
                float t=tEnd*u;
                return a(k*width(t),yAt(t,s),-k*s*depth(t));};
            tileFan(h,front,W*2,rise,D-B,style);
            tileFan(h,side,D*2,rise*tEnd,W-G,style,false);
            for(float u:{-1.f,1.f}){
                roofRidge(h,[&](float t){return front(u,t*tEnd);},.137f,style,true);
                // The upturned wire at each extremity extends past the
                // thicker bed of the hip. No dangling finial on this roof.
                vec3 p=front(u,0),dir=glm::normalize(at(xz(p-front(u,.126f))));
                vec3 tip=p+up*(style.curl*.715f+.069f)+dir*.346f;
                tube(h.m,tip-up*.091f-dir*.056f,tip+dir*.191f+up*.223f,.037f,.023f,7,grey,2);
                tube(h.m,tip+dir*.191f+up*.223f,tip+dir*.263f+up*.197f,.022f,.016f,7,grey,2);
            }
            if(!upper)continue;
            float b=yAt(tEnd,0),M=depth(tEnd);
            for(float u:{-1.f,1.f}){
                // Open lozenges along the rake below a stone weather bar.
                auto edge=[&](float t,float off){
                    return a(k*G,b+(eave+rise-b)*t+off,u*M*(1-t));};
                beam(h.m,edge(0,.082f),edge(1,.082f),.165f,.183f,grey);
                beam(h.m,edge(0,.448f),edge(1,.448f),.132f,.054f,grey);
                for(int j=0;j<6;++j)for(float s:{-1.f,1.f}){
                    vec3 p=edge((j+.5f)/6,.309f+.143f*s);
                    for(int v:{0,1})
                        beam(h.d,p,edge((j+v)/6.f,.309f),.032f,.026f,grey,51);
                }
                for(int j=0;j<4;++j){
                    float lo=j/4.f,hi=(j+1)/4.f;
                    face(h.s,edge(lo,-.047f),edge(hi,-.047f),
                         a(k*G,b-.159f,u*M*(1-hi)),a(k*G,b-.159f,u*M*(1-lo)),
                         guard.shade(.598f));
                }
            }
            box(h.m,a.move(k*G,0),b-.093f,.246f,.166f,2*M+.214f,beamWood);
        }
    };
    roof(false);roof(true);
    box(h.s,a,11.788f,4.678f,.228f,.293f,grey);
    yudaiCrest(h,a,12.085f,guard);
    h.roof(a,11.782f,9.258f,8.179f);
}
