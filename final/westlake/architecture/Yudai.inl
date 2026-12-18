// The original 4640 x 6960 photograph shows six double-eye panels on the
// flat portion. Cut two full-depth chamfered openings into each guard slab.
void yudaiRail(Site& h,Frame bridge,vec3 p,vec3 q,int count,Paint granite,Paint shale){
    h.wall(xz(p),xz(q),.109f,std::min(p.y,q.y),std::max(p.y,q.y)+.87f);
    plank(h.s,p+.081f*up,q+.081f*up,.24f,.167f,shale);
    plank(h.s,p+.646f*up,q+.646f*up,.212f,.151f,granite);
    int step=q.x<p.x?-1:1;
    auto normal=at(bridge.v)*float(step);
    for(int i=0;i<=count;i++){
        auto a=glm::mix(p,q,float(i)/count);
        if(count==6||i>0){
            Frame post(xz(a),bridge.u);
            box(h.m,post,a.y+.383f,.221f,.789f,.265f,granite);
            box(h.d,post,a.y+.109f,.266f,.219f,.289f,shale,31);
            box(h.d,post,a.y+.729f,.242f,.061f,.288f,granite);
            lathe(h.m,post.p,a.y+.769f,1,7,granite,{
                {0,.108f},{.046f,.086f},{.09f,.092f},{.154f,.073f},{.188f,.028f}});
            drum(h.d,post.p,a.y+.801f,a.y+.824f,.096f,.101f,9,shale);
        }
        if(i==count)continue;
        auto b=glm::mix(p,q,float(i+1)/count);
        float len=glm::length(xz(b-a));
        vec3 axis=(b-a)/len;
        float half=.25f*(len-.18f);
        // The jambs follow the slope with the same vertical cut as the end posts.
        for(float s:{-1.f,1.f}){
            auto c=.5f*(a+b)+s*half*axis+up*.366f;
            auto ray=[&](int j,float w,float height,float z,float corner){
                static constexpr int x[8]={-1,0,1,1,1,0,-1,-1};
                static constexpr int y[8]={-1,-1,-1,0,1,1,1,0};
                float t=(j%2)?1.f:corner;
                return c+axis*(w*x[j]*t)+up*(height*y[j]*t)+normal*z;
            };
            auto outside=[&](int j,float k){return ray(j,half,.219f,k*.083f,1);};
            auto lip=[&](int j,float k){return ray(j,.164f,.157f,k*.083f,.813f);};
            auto inside=[&](int j,float k){return ray(j,.147f,.139f,k*.062f,.783f);};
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
// These belong in the medium mesh: the 1603 axis is over 300 m from the roof.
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
