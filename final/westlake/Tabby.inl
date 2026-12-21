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
                .031f+.0605f*v-.017f*u*u*(1-v)-.0026f*u-.0021f*u*u*v*v,
                (.047f+.026f*v+u*(.0304f-.026f*v))*s);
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
            vec3 n=normalize(f+.68f*u*r+.53f*v*h);
            vec3 p=pupil+r*(.01455f*u)+h*(.00993f*v*(1-.374f*abs(u))+.00324f*u)+f*(.0086f-.00595f*radius*radius);
            const vec3 jade(.174f,.353f,.352f),gold(.871f,.823f,.51f);
            auto k=t.vertex(p,n,mix(jade,gold,clamp(.46f-.61f*v,0.f,1.f)),{u,v});
            if(i&&j)t.quad(k-50,k-1,k,k-49);
        }
        t.part=6;
        t.egg(pupil+f*.008f+h*.0039f-r*(s*.0029f),{.00083f,.00107f,.00131f},vec3(.841f,.938f,1.f),14,10);
        t.egg(pupil+f*.00824f+h*.0024f-r*(s*.0047f),vec3(.00039f),vec3(.73f,.916f,.97f),8,6);
        // Comb the whisker roots along three rows on the rounded pads.
        t.part=7;
        auto pad=skull+vec3(.0688f,-.0169f,.0131f*s);
        auto axes=vec3(.021f,.016f,.0216f);
        auto lip=[&](float y,float z){
            float x=std::sqrt(max(.0f,1-sq(vec2((y+.0169f)/axes.y,(z-.0131f)/axes.z))));
            return skull+vec3(.0688f+axes.x*x,y,z*s);
        };
        t.egg(pad,axes,vec3(.694f,.576f,.443f),42,24);
        t.part=8;
        for(int j=0;j<12;j++){
            float rank=float(j/4),col=float(j%4);
            float t0=(rank+.21f*col)/2.63f;
            float seed=2.356f*j+.59f*s;
            float z=.009f+.0058f*col+.0014f*rank;
            float y=-.0237f+.0042f*rank+.00073f*col+.00071f*sin(seed);
            vec3 a=lip(y,z);
            vec3 b=a+vec3(.011f+.003f*sin(seed),.0035f,.019f*s);
            vec3 c=a+vec3(.009f-.011f*col,-.0105f+.020f*t0,.049f*s);
            float reach=(.081f+.018f*cos(seed))*(.82f+.18f*t0);
            vec3 d=a+vec3(.017f*cos(seed)-.004f*col,-.074f+.059f*t0+.0073f*cos(seed),reach*s);
            t.egg(a,vec3(.00076f,.00062f,.00091f),dusk*.73f,8,5);
            line(a,b,c,d,.000215f+.000028f*cos(seed),.000036f,pale*(1.18f+.17f*sin(seed*1.11f)),18,5);
        }
        for(int j=0;j<4;++j){
            vec3 a=skull+vec3(.049f,.036f,(.015f+.0068f*j)*s);
            line(a,a+up*.024f,a+vec3(.014f,.039f,.014f*s),
                a+vec3(.008f,.032f-.0029f*j,(.019f+.006f*j)*s),.000184f,.000026f,warm*1.16f,11,4);
        }
        t.part=9;
        // The fine dark line forks below the septum and rolls around each lip.
        vec3 a=lip(-.0272f,0);
        for(int i=1;i<=16;++i){
            float u=i/16.f;
            vec3 b=lip(-.0272f-.0048f*sin(u*2.27f),.0294f*u);
            t.rod(a,b,.00076f-.00051f*u,.00071f-.00049f*u,dusk*.52f,6);
            a=b;
        }
        vec3 opening=skull+vec3(.091f,-.00547f,.00748f*s);
        t.egg(opening,{.00159f,.00187f,.00275f},shadow,18,10);
        line(opening,opening+vec3(0,.002f,.0025f*s),opening+vec3(-.001f,.002f,.004f*s),
            opening+vec3(-.0036f,.00076f,.005f*s),.0009f,.00019f,sable,9);
    }
    // A flattened triangular leather with two nostril wings, a shallow
    // central cleft and a warm highlight along the top.
    t.part=9;
    auto nose=[&](float u,float a){
        float v=sin(u);
        float halfWidth=.01386f*sqrt(max(.0f,1-v*v))*(.893f+.393f*v);
        float z=sin(a)*halfWidth;
        float bed=exp(-z*z*185000.f);
        float x=.08482f+.00741f*cos(u)*cos(a)-.00074f*bed;
        float y=-.00536f+.00679f*v+.00086f*(1-bed);
        return skull+vec3(x,y,z);
    };
    for(int i=0;i<=24;++i)for(int j=0;j<=48;++j){
        float u=(i/24.f-.5f)*3.138f,a=j*tau/48;
        auto d=nose(u+.0006f,a)-nose(u-.0006f,a);
        auto e=nose(u,a+.003f)-nose(u,a-.003f);
        vec3 n=normalize(cross(d,e));
        auto k=t.vertex(nose(u,a),n,mix(vec3(.124f,.092f,.096f),vec3(.378f,.241f,.224f),smoothstep(-1.1f,.82f,u)));
        if(i&&j)t.quad(k-50,k-1,k,k-49);
    }
    line(skull+vec3(.087f,-.0109f,0),skull+vec3(.084f,-.0142f,0),skull+vec3(.0875f,-.0227f,0),
         skull+vec3(.0792f,-.0274f,0),.00109f,.00041f,sable,14,8);
    t.egg(skull+vec3(.056f,-.0334f,0),{.0214f,.0085f,.0208f},shadow,34,18);
    t.part=10;
    t.egg(skull+vec3(.056f,-.0384f,0),{.025f,.014f,.0252f},vec3(.532f,.463f,.391f),36,18);
    t.part=11;
    // The tongue rides on the lower jaw but moves towards the viewer
    // during a call. Resting behind the lip it cannot protrude through it.
    t.egg(skull+vec3(.0637f,-.0323f,0),{.0097f,.0039f,.0114f},vec3(.746f,.267f,.31f),28,14);
    for(float s:{-1.f,1.f})t.egg(skull+vec3(.0677f,-.0314f,.0109f*s),{.0016f,.0029f,.0017f},pale,14,8);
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
            float mm=(.62f+.71f*random())*(face?.0038f:.0073f);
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
    // Consume the same brush samples as the original coat. Cull collapsed
    // faces only after sampling, without reordering or renumbering vertices.
    auto& indices=t.m.indices;
    auto position=[&](size_t i){return dvec3(t.m.vertices[indices[i]].p);};
    size_t used=0;
    for(size_t j=0;j<indices.size();j+=3){
        dvec3 a=position(j),b=position(j+1),c=position(j+2);
        dvec3 area=cross(b-a,c-a);
        if(dot(area,area)<=1.e-22)continue;
        for(int k=0;k<3;k++)indices[used++]=indices[j+k];
    }
    indices.resize(used);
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
    gaze("pinghu-portrait",.424f,.227f,.033f,-.010f,30);
}
