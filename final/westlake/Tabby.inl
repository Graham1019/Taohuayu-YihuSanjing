// The travelling photographer's tabby. A small bronze-brown guest on a
// lakeside bench, after _K1A1438 and _K1A1443. All distances are metres.
// +X points through the nose, +Y up, +Z to one side. The head is rigged at
// the nape, the jaw opens about the rear of the cheek, and the lashes,
// glints and pupils follow the eyelid stroke in every rendering pass.
Mesh companion(){
    Tool t;t.kind=Tabby;
    const vec3 cinnamon(.533f,.459f,.391f),warm(.631f,.55f,.453f),pale(.767f,.704f,.614f),
               dusk(.254f,.204f,.183f),sable(.096f,.077f,.075f),shadow(.071f,.058f,.063f);
    const vec3 skull(.119f,.303f,0);
    auto line=[&](vec3 a,vec3 b,vec3 c,vec3 d,float r,float end,vec3 tint,int n=9,int sides=6){
        vec3 last=a;float prev=r;
        for(int i=1;i<=n;i++){
            float h=float(i)/n,g=1-h,radius=mix(r,end,h);
            vec3 p=a*(g*g*g)+b*(3*g*g*h)+c*(3*g*h*h)+d*(h*h*h);
            t.rod(last,p,prev,radius,tint,sides);
            last=p;prev=radius;
        }
    };
    // Asymmetric loft from the sitting pad to the nape.
    const float ranks[][4]={
        {.005f,-.049f,.106f,.064f},{.019f,-.059f,.14f,.084f},
        {.047f,-.053f,.158f,.098f},{.095f,-.043f,.168f,.106f},
        {.134f,-.029f,.164f,.097f},{.164f,-.006f,.151f,.089f},
        {.193f,.018f,.135f,.083f},{.219f,.043f,.113f,.08f},
        {.246f,.064f,.091f,.077f},{.268f,.086f,.071f,.066f},
        {.291f,.099f,.054f,.053f},{.322f,.114f,.026f,.032f}};
    auto skin=[&](int i,int j){
        auto r=ranks[clamp(i,0,11)];
        float v=float(j)/48,a=tau*v;
        return vec3(r[1]+r[2]*cos(a),r[0],r[3]*sin(a));
    };
    for(int i=0;i<12;++i)for(int j=0;j<=48;++j){
        vec3 p=skin(i,j);
        auto n=normalize(cross(skin(i+1,j)-skin(i-1,j),skin(i,j+1)-skin(i,j-1)));
        auto k=t.vertex(p,n,cinnamon);
        if(i&&j)t.quad(k-50,k-1,k,k-49);
    }
    for(float s:{-1.f,1.f}){
        t.part=0;
        t.egg({-.107f,.076f,.057f*s},{.088f,.081f,.059f},cinnamon,42,22);
        t.egg({-.048f,.026f,.076f*s},{.071f,.025f,.032f},warm,32,16);
        t.part=1;
        t.egg({.099f,.101f,.037f*s},{.0326f,.098f,.032f},warm,28,20);
        t.egg({.122f,.025f,.035f*s},{.045f,.025f,.028f},warm,28,16);
        for(int i=-1;i<=1;i++)t.egg({.151f-.004f*abs(i),.016f,.036f*s+i*.0145f},{.02f,.0158f,.0118f},warm,20,12);
    }
    // Tapered striped tail. Use longitudinal distance for both the bands
    // and animation, so its ripple stays attached at the pelvis.
    auto tail=[](float u){
        float x=-.174f-.063f*sin(min(1.f,u*2)*tau*.5f)+.287f*u*u;
        float z=.168f*sin(u*1.78f);
        return vec3(x,.029f+.034f*exp(-u*7)+.031f*pow(u,6.f),z);
    };
    t.part=2;
    for(int i=0;i<=44;++i){
        float u=float(i)/44;
        vec3 along=normalize(tail(u+.004f)-tail(u-.004f)),z=normalize(cross(along,up)),y=cross(z,along);
        for(int j=0;j<=18;++j){
            float a=j*tau/18;
            vec3 n=cos(a)*y+sin(a)*z;
            float r=(.025f-.007f*u)*(1-.99f*smoothstep(.95f,1.023f,u));
            auto k=t.vertex(tail(u)+n*r,n,cinnamon,{u,a});
            if(i&&j)t.quad(k-20,k-1,k,k-19);
        }
    }
    // The wider cheeks taper towards a stout, gently flattened crown.
    t.part=3;
    auto head=[&](float a,float b){
        float y=sin(a);
        vec3 q=vec3(cos(a)*cos(b),y,cos(a)*sin(b));
        q.z*=.076f+.0065f*exp(-sq(vec2((y+.23f)*3.3f,0)));
        q.x*=.069f+.006f*y;q.y*=.065f;
        if(q.x>0){
            float socket=sq((vec2(abs(q.z),q.y)-vec2(.029f,.012f))/vec2(.018f,.014f));
            q.x-=.009f*exp(-socket*1.59f);
            q.x+=.013f*exp(-sq(vec2(q.z/.019f,(q.y+.007f)/.031f)));
        }
        return q;
    };
    for(int i=0;i<=64;++i)for(int j=0;j<=112;++j){
        float a=(i/64.f-.5f)*3.14153f,b=tau*j/112;
        vec3 p=head(a,b),du=head(a+.001f,b)-head(a-.001f,b),dv=head(a,b+.001f)-head(a,b-.001f);
        vec3 n=i&&i<64?normalize(cross(du,dv)):up*(i?1.f:-1.f);
        auto k=t.vertex(skull+p,n,warm);
        if(i&&j)t.quad(k-114,k-1,k,k-113);
    }
    for(float s:{-1.f,1.f}){
        // A cupped pinna with a raised rim, an inner face and a convex back.
        auto ear=[&](float u,float v,bool back){
            float spread=(1-u*u)*(.99f-.94f*v);
            return skull+vec3(.009f-.026f*u-.011f*v+
                (back?-.014f:.0137f)*(1.f-.78f*v)-spread*(back?.013f:.029f),
                .031f+.063f*v-.017f*u*u*(1-v)-.003f*u,
                (.047f+.031f*v+u*(.0304f-.028f*v))*s);
        };
        for(int half=0;half<2;++half){
            t.part=4;
            for(int i=0;i<=18;++i)for(int j=0;j<=20;++j){
                float u=(j-10)*.1f,v=i/18.f;
                vec3 p=ear(u,v,half);
                auto n=normalize(cross(ear(u,v+.002f,half)-p,ear(u+.001f,v,half)-p))*s*(half?-1.f:1.f);
                float rim=smoothstep(.59f,.985f,abs(u))+.55f*v;
                auto c=half?dusk:mix(vec3(.522f,.318f,.274f),dusk,min(1.f,rim));
                auto k=t.vertex(p,n,c);
                if(i&&j)t.quad(k-22,k-1,k,k-21);
                // Join the edge below, keeping the vertex rings contiguous.
            }
        }
        for(float u:{-1.f,1.f}){
            for(int i=0;i<18;i++){
                float a=i/18.f,b=(i+1)/18.f;
                t.face(ear(u,a,0),ear(u,b,0),ear(u,b,1),ear(u,a,1),dusk);
                t.rod(ear(u,a,0),ear(u,b,0),.0028f,.00255f,dusk,6);
            }
        }
        for(int i=-10;i<10;++i){
            float a=i*.1f,b=a+.1f;
            t.face(ear(a,1,0),ear(b,1,0),ear(b,1,1),ear(a,1,1),dusk);
        }
        for(int i=0;i<23;i++){
            float u=-.935f+.114f*std::cos(i*1.7f),v=.07f+i*.024f;
            vec3 a=ear(u,v,0);
            t.rod(a,a+vec3(.0064f,.014f+.005f*sin(7.26f*i),.009f*s),.00068f,.00009f,pale,4);
        }
        // Almond eye with its own limbus, a polished iris and a sharp glint.
        vec3 pupil=skull+vec3(.0591f,.0119f,.0282f*s);
        vec3 f=normalize(vec3(1,.086f,.343f*s)),r=normalize(cross(f,up))*s,h=normalize(cross(r,f))*s;
        t.part=5;
        for(int i=0;i<=16;i++)for(int j=0;j<=48;j++){
            float radius=i/16.f,u=radius*cos(tau*j/48.f),v=radius*sin(tau*j/48.f);
            vec3 n=normalize(f+.6f*u*r+.46f*v*h);
            vec3 p=pupil+r*(.0151f*u)+h*(.0112f*v*(1-.33f*abs(u))+.0031f*u)+f*(.0086f-.006f*radius*radius);
            auto k=t.vertex(p,n,mix(vec3(.274f,.421f,.337f),vec3(.772f,.844f,.528f),.5f-.5f*v),{u,v});
            if(i&&j)t.quad(k-50,k-1,k,k-49);
        }
        t.part=6;
        t.egg(pupil+f*.00805f+h*.0048f-r*.0027f,vec3(.00142f),vec3(1.f,.982f,.901f),14,10);
        // Front lip, chin and vibrissae. Vary thickness as well as curvature.
        t.part=7;
        auto pad=skull+vec3(.0688f,-.0185f,.0142f*s);
        t.egg(pad,{.021f,.0168f,.0215f},pale,42,24);
        t.part=8;
        for(int j=0;j<14;j++){
            float t0=float(j)/13;
            vec3 a=pad+vec3(.0176f-.0047f*(j%3),-.011f+t0*.016f,(.009f+.0037f*(j%3))*s);
            vec3 b=a+vec3(.021f,.004f,.019f*s);
            vec3 c=a+vec3(.018f,-.01f+.026f*t0,.075f*s);
            vec3 d=a+vec3(.021f*cos(j*2.45f),-.08f+.085f*t0,.088f*s*(1+.27f*sin(2.95f*j)));
            t.egg(a,vec3(.0011f),dusk,7,4);
            line(a,b,c,d,.00036f,.00006f,pale*1.16f,8,4);
        }
        for(int j=0;j<6;++j){
            vec3 a=skull+vec3(.049f,.037f,(.018f+.004f*j)*s);
            line(a,a+up*.031f,a+vec3(.015f,.049f,.022f*s),
                a+vec3(.008f,.044f-.004f*j,(.022f+.005f*j)*s),.00023f,.00004f,pale,6,4);
        }
        t.part=9;
        t.egg(skull+vec3(.0898f,-.0067f,.0068f*s),{.0025f,.0027f,.0036f},sable,12,8);
    }
    t.part=9;
    t.egg(skull+vec3(.0846f,-.005f,0),{.0075f,.0067f,.013f},vec3(.357f,.212f,.204f),24,16);
    t.rod(skull+vec3(.0894f,-.007f,0),skull+vec3(.0865f,-.0262f,0),.0013f,.0011f,sable);
    t.egg(skull+vec3(.059f,-.032f,0),{.0184f,.006f,.021f},shadow,32,14);
    t.part=10;
    t.egg(skull+vec3(.052f,-.038f,0),{.025f,.0157f,.028f},pale,36,14);
    t.egg(skull+vec3(.0627f,-.0315f,0),{.0123f,.0044f,.012f},vec3(.832f,.381f,.41f),20,10);
    // Comb individual guard hairs on the surface, weighted by triangle
    // area and local follicle density. Curled around the cheek, shorter
    // around the eyes and downwards on the breast, without alpha planes.
    std::mt19937 brush(14431438);
    auto random=[&](){return std::generate_canonical<float,24>(brush);};
    const auto meshCount=t.m.indices.size();
    for(std::size_t tri=0;tri<meshCount;tri+=3){
        auto a=t.m.vertices[t.m.indices[tri]];
        if(a.part>4&&a.part!=7&&a.part!=10)continue;
        auto b=t.m.vertices[t.m.indices[tri+1]],c=t.m.vertices[t.m.indices[tri+2]];
        bool face=a.part>=3;
        float area=.5f*length(cross(b.p-a.p,c.p-a.p));
        int blades=int(area*(face?211000:75100)+random());
        for(int k=0;k<blades;k++){
            float u=sqrt(random()),y=u*random(),x=u-y,z=1-u;
            vec3 p=a.p*x+b.p*y+c.p*z,n=normalize(a.n*x+b.n*y+c.n*z);
            vec2 uv=a.uv*x+b.uv*y+c.uv*z;
            if(p.y<.015f||!std::isfinite(n.x))continue;
            vec3 q=p-skull;
            if(face&&q.x>.017f&&sq((vec2(abs(q.z),q.y)-vec2(.029f,.012f))/vec2(.018f,.014f))<1.27f)continue;
            vec3 comb(-1,-1.25f,n.z*.39f);
            if(face)comb={-1.f,q.y*22.f-.4f,n.z*1.04f};
            if(a.part==1)comb={.08f,-1,.13f};
            if(a.part==2)comb=tail(uv.x+.018f)-tail(uv.x);
            comb=normalize(comb);
            vec3 axis=normalize(comb-dot(comb,n)*n+vec3(.001f,.0013f,.0007f));
            float mm=(.62f+.71f*random())*(face?.0038f:.0076f);
            if(face&&q.x>.034f)mm*=.58f;
            vec3 tip=p+mm*(axis*(.6f+.32f*random())+n*(.29f+.51f*random()));
            vec3 width=normalize(cross(n,axis))*(face?.000396f:.000617f);
            vec3 tint=(.69f+.54f*random())*(a.color*x+b.color*y+c.color*z);
            t.part=a.part;
            auto j=t.vertex(p-width-.00048f*n,n,tint,uv);
            t.vertex(p+width-.00048f*n,n,tint,uv);
            t.vertex(tip,n,tint*1.11f,uv);
            t.m.indices.insert(t.m.indices.end(),{j,j+1,j+2});
        }
    }
    return std::move(t.m);
}
void byTheWindow(World& w){
    vec2 u=normalize(vec2(1,-1)),v=perpendicular(u);
    vec3 p=at(vec2(-342.56f,-1039.71f)+u*5.17f+v*6.073f,1.639f);
    w.cat=p+at(u*.119f,.303f);
    w.catGroup=unsigned(w.model.groups.size());
    Group pet=object(companion(),{0,.19f,0},.368f,68);
    pet.instances.push_back({vec4(p,1),faceAlong(u),{}});
    w.model.groups.push_back(std::move(pet));
    auto gaze=[&](const char* id,float d,float side,float height,float aim,float fov){
        w.model.views.push_back({id,w.cat+at(u*side+v*d,height),w.cat+up*aim,fov});
    };
    gaze("pinghu-cat",.783f,.438f,.126f,-.096f,31);
    gaze("pinghu-portrait",.424f,.227f,.018f,-.011f,26);
}
