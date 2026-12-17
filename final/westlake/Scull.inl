// The utility boat and its anonymous rower are modelled in hull coordinates.
// The waterline, gunwales and scull pin share the earlier surveyed placement.
struct SkiffTool : Tool {
    struct Ring {
        vec3 center,a,b,pigment;
        float bone=-1;
    };
    SkiffTool(){kind=Hull;}

    // An elliptical loft with optional rounded-square sections. The paired axes
    // can turn at a knee or an elbow without a ball joint poking through a sleeve.
    void cloth(std::initializer_list<Ring> rows,int sides,float power=1.f,bool close=true){
        const Ring* row=rows.begin();
        int count=int(rows.size());
        const auto base=unsigned(m.vertices.size());
        auto profile=[&](float t){
            if(power==1.f)return t;
            return std::copysign(std::pow(std::abs(t),power),t);
        };
        for(int i=0;i<count;i++){
            auto& s=row[i];
            for(int j=0;j<sides;j++){
                float angle=tau*j/sides;
                auto point=s.center+profile(std::cos(angle))*s.a+profile(std::sin(angle))*s.b;
                auto k=vertex(point,up,s.pigment,{float(j)/sides,float(i)/(count-1)});
                if(s.bone>=0)m.vertices[k].part=s.bone;
            }
        }
        auto index=[&](int i,int j){return base+unsigned(i*sides+(j+sides)%sides);};
        auto point=[&](int i,int j){return m.vertices[index(i,j)].p;};
        for(int i=0;i<count;i++){
            for(int j=0;j<sides;j++){
                vec3 tangent=point(i,j+1)-point(i,j-1);
                vec3 axis=point(std::min(i+1,count-1),j)-point(std::max(0,i-1),j);
                vec3 radial=point(i,j)-row[i].center;
                auto n=cross(tangent,axis);
                bool reverse=dot(n,radial)<0;
                m.vertices[index(i,j)].n=dot(n,n)>1.e-16f?normalize(reverse?-n:n):normalize(radial);
                if(!i)continue;
                auto a=index(i-1,j),b=index(i-1,j+1),c=index(i,j+1),d=index(i,j);
                if(reverse)quad(d,c,b,a);else quad(a,b,c,d);
            }
        }
        if(close)for(int i:{0,count-1}){
            vec3 n=normalize(row[i].center-row[i?i-1:1].center);
            auto k=vertex(row[i].center,n,row[i].pigment);
            if(row[i].bone>=0)m.vertices[k].part=row[i].bone;
            for(int j=0;j<sides;j++){
                unsigned a=index(i,j),b=index(i,j+1);
                if(dot(cross(point(i,j)-row[i].center,point(i,j+1)-row[i].center),n)<0)
                    std::swap(a,b);
                m.indices.insert(m.indices.end(),{a,b,k});
            }
        }
    }
    // Small rounded forms avoid repeated coincident vertices at the poles.
    void rounded(vec3 p,vec3 radii,vec3 color,int sides){
        vec3 x(radii.x,0,0),y(0,radii.y,0),z(0,0,radii.z);
        cloth({
            {p-.924f*y,.383f*x,.383f*z,color*.79f},
            {p-.556f*y,.831f*x,.831f*z,color*.912f},
            {p,x,z,color},
            {p+.556f*y,.831f*x,.831f*z,color},
            {p+.924f*y,.383f*x,.383f*z,color}
        },sides);
    }
    // Fine ropes and bindings run through one continuous tube. Parallel transport
    // keeps the section stable at a change in slope or a bend over the gunwale.
    template<class Curve>
    void cord(int steps,float radius,vec3 color,Curve path,int sides=5){
        vec3 x(0);
        for(int i=0;i<=steps;i++){
            float t=i/float(steps),h=.32f/steps;
            vec3 axis=normalize(path(std::min(1.f,t+h))-path(std::max(0.f,t-h)));
            if(!i)x=normalize(cross(axis,abs(axis.y)<.887f?up:vec3(1,0,0)));
            vec3 z=normalize(cross(axis,x));
            x=cross(z,axis);
            vec3 p=path(t);
            auto base=unsigned(m.vertices.size());
            for(int j=0;j<sides;j++){
                auto uv=radial(tau*j/sides);
                auto n=x*uv.x+z*uv.y;
                vertex(p+radius*n,n,color,{t,float(j)/sides});
                if(i){
                    auto a=base+unsigned(j),b=base+unsigned((j+1)%sides);
                    quad(a-sides,b-sides,b,a);
                }
            }
        }
    }
    void bail(vec3 a,vec3 b,vec3 offset,float radius,vec3 color,int steps=8){
        cord(steps,radius,color,[&](float t){return mix(a,b,t)+4*t*(1-t)*offset;});
    }
};
Mesh lightCraft(bool detail){
    SkiffTool b;
    constexpr vec3 X(1,0,0),Z(0,0,1);
    const vec3 pitch(.188f,.145f,.131f),rim(.387f,.211f,.114f),tan(.702f,.446f,.249f),
        crate(.748f,.482f,.243f),hemp(.714f,.596f,.403f),black(.104f,.094f,.088f),
        white(.813f,.768f,.648f),vest(.932f,.314f,.059f),skin(.663f,.399f,.267f),
        pants(.086f,.137f,.183f),rope(.549f,.418f,.239f),iron(.161f,.176f,.175f),
        green(.107f,.269f,.276f),reeds(.732f,.582f,.354f);
    auto hull=[](float u,float side,float h){
        float x=u*(3.124f+.254f*h);
        float w=.837f-.252f*u*u-.382f*u*u*u*u;
        float sheer=.336f+.239f*u*u*u*u;
        return vec3(x,mix(-.272f+.11f*u*u,sheer,h),side*w*(.677f+.323f*h));
    };
    const int stations=detail?30:16;
    for(int i=0;i<stations;++i){
        float s=2.f*i/stations-1.f,t=2.f*(i+1)/stations-1.f;
        b.face(hull(s,-1,0),hull(s,1,0),hull(t,1,0),hull(t,-1,0),pitch);
        for(float side:{-1.f,1.f}){
            for(int j=detail?0:3;j<6;j++){
                float k=(!detail&&j==3)?0.f:j/6.f,l=(j+1)/6.f;
                b.face(hull(s,side,k),hull(s,side,l),hull(t,side,l),hull(t,side,k),
                       j<4?pitch:j==4?rim:tan*.767f);
            }
            b.plank(hull(s,side,1),hull(t,side,1),.019f,.027f,rim);
        }
        if(detail&&(i%3)==1){
            float inset=.949f-.236f*std::pow(s,6.f);
            b.plank(hull(s,inset,.86f),hull(s,-inset,.86f),.027f,.109f,tan*.88f);
            for(float side:{-1.f,1.f})b.rod(hull(s,side*.829f,.06f),hull(s,side*.864f,.96f),.025f,.037f,rim);
        }
    }
    for(float end:{-1.f,1.f})
        b.face(hull(end,1,0),hull(end,-1,0),hull(end,-1,1),hull(end,1,1),rim);
    // Raised floorboards cover the bilge, between the ribs and the thwarts.
    if(!detail)b.box({0,.12f,0},X*2.17f,up*.02f,Z*.534f,rim);
    else for(int j=-5;j<=5;j++){
        float end=2.906f-.045f*j*j;
        b.box({0,.115f,j*.108f},X*end,up*.026f,Z*.052f,rim*(.817f+.063f*(j*j%5)));
    }
    for(float sign:{-1.f,1.f}){
        b.plank({-2.976f,.238f,.119f*sign},{-2.487f,.238f,.119f*sign},.033f,.117f,rim);
        b.plank({-2.387f,.277f,.41f*sign},{-2.387f,.571f,.396f*sign},.036f,.088f,rim);
    }
    b.plank({-2.387f,.537f,-.516f},{-2.387f,.537f,.516f},.031f,.187f,tan);
    b.plank({-2.387f,.565f,-.414f},{-2.387f,.565f,.414f},.019f,.159f,rim*.811f);

    // The trousers bend at the knee. The lower cuff falls over the top of
    // soft work shoes, both soles resting on a raised board.
    for(float sign:{-1.f,1.f}){
        vec3 hp(-2.323f,.699f,.104f*sign);
        vec3 knee(-2.711f,.667f,.154f*sign);
        vec3 foot(-2.77f+.032f*sign,.323f,.139f*sign);
        b.cloth({
            {hp+X*.107f,up*.059f,Z*.071f,pants*.72f},
            {hp,up*.126f,Z*.107f,pants},
            {mix(hp,knee,.48f),up*.108f,Z*.105f,pants*1.19f},
            {mix(hp,knee,.79f),up*.096f,Z*.096f,pants},
            {knee,(up-X)*.073f,Z*.094f,pants*1.23f},
            {knee-up*.078f,-X*.091f,Z*.089f,pants*.83f},
            {knee-up*.107f-X*.011f,-X*.096f,Z*.09f,pants*1.148f},
            {foot+up*.102f,-X*.069f,Z*.07f,pants},
            {foot+up*.082f,-X*.077f,Z*.072f,pants*1.163f},
            {foot+up*.048f,-X*.072f,Z*.069f,pants*.69f}
        },detail?12:8,.91f);
        b.cloth({
            {foot-up*.052f,X*.116f,Z*.068f,black*.604f},
            {foot-up*.039f,X*.126f,Z*.073f,black},
            {foot-up*.011f,X*.124f,Z*.07f,pitch},
            {foot+up*.014f+X*.024f,X*.095f,Z*.067f,black},
            {foot+up*.073f+X*.035f,X*.059f,Z*.066f,black}
        },10,.707f);
    }
    // Floating, open-front vest over a loose shirt, leaning forward from the hip.
    b.part=4;
    const vec3 hip(-2.343f,.746f,0),backbone=normalize(vec3(-.442f,1,0));
    const vec3 front(-backbone.y,backbone.x,0);
    auto body=[&](float y,float f=0.f,float z=0.f){return hip+y*backbone+f*front+z*Z;};
    auto dye=white*.763f;
    b.cloth({
        {body(-.049f,-.032f),front*.167f,Z*.177f,dye},
        {body(-.035f,-.032f),front*.167f,Z*.18f,white},
        {body(.024f,-.012f),front*.149f,Z*.175f,white*.87f},
        {body(.083f),front*.147f,Z*.151f,dye},
        {body(.103f),front*.139f,Z*.153f,white},
        {body(.213f),front*.125f,Z*.146f,white},
        {body(.35f),front*.131f,Z*.178f,white*.845f},
        {body(.437f),front*.118f,Z*.187f,white},
        {body(.486f),front*.108f,Z*.16f,white},
        {body(.516f),front*.086f,Z*.075f,white*.891f}
    },detail?17:10,.788f);
    auto deep=vest*vec3(.672f,.597f,.477f);
    // Each side has a padded front panel over the shoulder and a separate armhole.
    for(float sign:{-1.f,1.f}){
        vec3 across=Z*sign;
        b.cloth({
            {body(.073f,.072f,sign*.089f),front*.097f,across*.086f,deep},
            {body(.096f,.075f,sign*.089f),front*.106f,across*.087f,vest},
            {body(.219f,.079f,sign*.086f),front*.095f,across*.084f,vest*.934f},
            {body(.239f,.093f,sign*.083f),front*.072f,across*.083f,deep*1.211f},
            {body(.252f,.101f,sign*.081f),front*.079f,across*.079f,vest},
            {body(.349f,.116f,sign*.075f),front*.066f,across*.071f,vest*1.024f},
            {body(.429f,.093f,sign*.095f),front*.062f,across*.06f,vest},
            {body(.503f,.067f,sign*.109f),front*.06f,across*.051f,vest*.937f},
            {body(.534f,.001f,sign*.103f),front*.074f,across*.053f,vest},
            {body(.508f,-.076f,sign*.101f),backbone*.051f,across*.058f,vest},
            {body(.449f,-.125f,sign*.092f),front*.039f,across*.065f,vest*.926f}
        },detail?12:8,.633f);
        if(detail){
            b.box(body(.439f,.153f,sign*.098f),front*.011f,backbone*.035f-front*.013f,Z*.024f,white);
            auto hem=[&](float y,float f,float z){return body(y,f,z*sign);};
            b.cord(15,.0045f,deep,[&](float t){
                // The binding follows the actual changing thickness of the vest.
                vec3 a=hem(.088f,.154f,.014f),b=hem(.221f,.15f,.014f);
                vec3 c=hem(.337f,.162f,.019f),d=hem(.419f,.15f,.054f);
                return t<.4f?mix(a,b,t/.4f):t<.73f?mix(b,c,(t-.4f)/.33f):mix(c,d,(t-.73f)/.27f);
            });
        }
    }
    b.cloth({
        {body(.126f,-.141f),front*.043f,Z*.161f,deep},
        {body(.139f,-.147f),front*.051f,Z*.169f,vest},
        {body(.302f,-.146f),front*.045f,Z*.158f,vest*.926f},
        {body(.314f,-.141f),front*.037f,Z*.156f,deep},
        {body(.33f,-.14f),front*.044f,Z*.158f,vest},
        {body(.443f,-.117f),front*.046f,Z*.156f,vest},
        {body(.51f,-.081f),front*.058f,Z*.148f,vest},
        {body(.531f,-.027f),front*.048f,Z*.122f,deep*1.116f}
    },detail?14:8,.587f);
    b.cloth({
        {body(.139f),front*.202f,Z*.187f,deep},
        {body(.148f),front*.203f,Z*.188f,white*.912f},
        {body(.184f),front*.202f,Z*.188f,white},
        {body(.192f),front*.201f,Z*.187f,deep}
    },detail?20:10,.617f,false);
    b.box(body(.166f,.202f),Z*.045f,backbone*.031f,front*.013f,iron);
    if(detail)b.box(body(.168f,.215f),Z*.029f,backbone*.019f,front*.004f,black);
    b.rod(body(.468f),body(.606f,.022f),.064f,.069f,skin*.841f);
    b.cloth({
        {body(.479f),front*.103f,Z*.095f,dye},
        {body(.532f),front*.088f,Z*.082f,white*1.069f},
        {body(.544f),front*.083f,Z*.079f,dye}
    },detail?16:9,.885f,false);
    // Head turned slightly toward the open lake. The brim, crown and straw
    // ribs share a single inclined plane instead of intersecting pairs of cones.
    vec3 head(-2.638f,1.337f,.015f);
    vec3 across(.392f,0,.92f),ahead(-across.z,0,across.x);
    vec3 sight=normalize(ahead-.164f*up),axis=normalize(cross(sight,across));
    auto face=[&](float h,float f,float z=0.f){return head+axis*h+sight*f+across*z;};
    b.cloth({
        {face(-.121f,.051f),sight*.027f,across*.039f,skin*.614f},
        {face(-.104f,.033f),sight*.068f,across*.061f,skin*.723f},
        {face(-.072f,.009f),sight*.098f,across*.082f,skin*.897f},
        {face(-.026f,.002f),sight*.107f,across*.096f,skin},
        {face(.009f,0),sight*.105f,across*.094f,skin*.882f},
        {face(.051f,-.006f),sight*.11f,across*.097f,skin*.759f},
        {face(.092f,-.012f),sight*.085f,across*.087f,skin*.684f},
        {face(.125f,-.016f),sight*.048f,across*.059f,black}
    },detail?20:12);
    b.cloth({
        {face(-.065f,-.071f),sight*.026f,across*.064f,black*.824f},
        {face(-.012f,-.062f),sight*.064f,across*.09f,black},
        {face(.058f,-.036f),sight*.094f,across*.107f,black*1.214f},
        {face(.094f,-.022f),sight*.093f,across*.097f,black},
        {face(.147f,-.014f),sight*.057f,across*.048f,black}
    },detail?17:10);
    b.cloth({
        {face(-.047f,.101f),sight*.007f,across*.013f,skin*.756f},
        {face(-.04f,.109f),sight*.017f,across*.018f,skin},
        {face(-.033f,.114f),sight*.019f,across*.015f,skin*1.056f},
        {face(.023f,.102f),sight*.006f,across*.009f,skin*.941f}
    },detail?9:6);
    for(float sign:{-1.f,1.f}){
        vec3 a=face(-.026f,-.018f,.091f*sign);
        if(detail){
            b.rounded(a,{.016f,.03f,.012f},skin*.952f,8);
            b.rounded(a+across*(.009f*sign),{.009f,.016f,.006f},skin*.738f,7);
            b.bail(face(.024f,.103f,.017f*sign),face(.022f,.071f,.071f*sign),
                   axis*.011f+sight*.004f,.0034f,black,5);
        }
        // Slim dark glasses echo the boatman's silhouette in the photograph.
        vec3 optic=face(.008f,.101f,.043f*sign);
        auto rim=normalize(sign*across-.374f*sight);
        b.cloth({
            {optic-sight*.004f,rim*.046f,axis*.025f,iron},
            {optic,rim*.047f,axis*.027f,black},
            {optic+sight*.004f,rim*.043f,axis*.022f,vec3(.096f,.124f,.139f)}
        },detail?13:7,.701f);
        b.rod(optic+rim*.041f,face(.015f,-.027f,.106f*sign),.005f,.004f,black,5);
        if(detail)b.bail(face(.093f,-.046f,.105f*sign),face(-.119f,.027f,.044f*sign),
            sign*across*.031f+sight*.016f,.0036f,rope,9);
    }
    b.rod(face(.011f,.118f,-.014f),face(.011f,.118f,.014f),.004f,.004f,black,5);
    b.bail(face(-.069f,.101f,-.026f),face(-.068f,.101f,.026f),-axis*.004f+sight*.007f,
        .0026f,skin*vec3(.612f,.457f,.42f),6);
    auto cap=[&](float a,float r,float h){return face(h,r*std::cos(a),r*std::sin(a));};
    const int hatSides=detail?44:21;
    b.cloth({
        {face(.144f,0),sight*.107f,across*.107f,rope*.669f},
        {face(.059f,0),sight*.262f,across*.262f,rope*.791f},
        {face(.05f,0),sight*.29f,across*.29f,rope},
        {face(.061f,0),sight*.292f,across*.292f,reeds*1.15f},
        {face(.084f,0),sight*.238f,across*.238f,reeds},
        {face(.161f,0),sight*.098f,across*.098f,reeds*1.039f},
        {face(.193f,0),sight*.054f,across*.054f,reeds},
        {face(.213f,0),sight*.021f,across*.021f,rope}
    },hatSides);
    b.rod(face(.207f,0),face(.219f,0),.027f,.019f,rope*.887f,12);
    if(detail){
        for(int i=0;i<32;i++){
            float a=tau*i/32;
            b.rod(cap(a,.112f,.137f),cap(a,.281f,.054f),.0032f,.0026f,rope*.726f,4);
            b.bail(cap(a,.03f,.209f),cap(a+.06f,.289f,.062f),-axis*.013f,.00171f,
                reeds*(i%3==0?.847f:1.119f),5);
        }
        for(int j=0;j<7;j++){
            float r=.049f+.039f*j;
            float h=(r<.098f?.201f-(r-.049f)*.762f:r<.238f?.164f-(r-.098f)*.55f:.087f-(r-.238f)*.431f);
            b.cord(40,j==6?.0034f:.0018f,rope*(j%2?.96f:1.094f),[&](float t){return cap(t*tau,r,h);},4);
        }
    }
    const vec3 pin(-2.689f,.576f,.597f),reach(.281f,-.774f,1.274f);
    const vec3 shaft=normalize(reach);
    const vec3 pull=normalize(X-shaft*dot(X,shaft)),over=cross(shaft,pull);
    auto lever=[&](float t){return pin+t*reach;};
    for(float sign:{-1.f,1.f}){
        bool nearSide=sign>0;
        vec3 shoulder=body(.416f,0,.191f*sign);
        vec3 elbow(nearSide?-2.514f:-2.558f,nearSide?.929f:.96f,.246f*sign);
        float grip=nearSide?-.302f:-.514f;
        vec3 hand=lever(grip);
        vec3 wrist=hand+pull*.088f+over*.012f;
        auto upper=normalize(elbow-shoulder),lower=normalize(wrist-elbow);
        auto fold=normalize(upper+lower);
        auto section=[&](vec3 p,vec3 axis,float w,float d,float shade,float bone){
            vec3 side=normalize(cross(Z,axis));
            return SkiffTool::Ring{p,side*w,cross(axis,side)*d,white*shade,bone};
        };
        // Keep the shoulder and elbow with the torso (4). Only one continuous
        // strip spans the two transforms. It stretches between two cloth folds.
        // The entire cuff, wrist and fingers share the exact oar transform (5).
        b.cloth({
            section(shoulder-upper*.079f-Z*(.052f*sign),upper,.045f,.055f,.877f,4),
            section(shoulder-upper*.053f-Z*(.017f*sign),upper,.085f,.081f,.981f,4),
            section(shoulder,upper,.097f,.086f,1.023f,4),
            section(shoulder+upper*.073f,upper,.085f,.078f,.97f,4),
            section(shoulder+upper*.092f,upper,.08f,.076f,.814f,4),
            section(shoulder+upper*.105f,upper,.084f,.078f,1.f,4),
            section(elbow-upper*.042f,normalize(upper+fold*.364f),.067f,.069f,.837f,4),
            section(elbow,fold,.082f,.078f,.986f,4),
            section(elbow+lower*.034f,normalize(fold+lower),.072f,.069f,.803f,4),
            section(elbow+lower*.048f,lower,.075f,.071f,1.002f,4),
            section(wrist-lower*.033f,lower,.061f,.059f,.956f,5),
            section(wrist-lower*.022f,lower,.064f,.063f,.762f,5),
            section(wrist+lower*.006f,lower,.064f,.061f,.987f,5),
            section(wrist+lower*.008f,lower,.049f,.045f,.606f,5)
        },detail?13:8,.892f);
        b.part=5;
        // A rounded palm, separate thumb and four curled fingers enclose the
        // shaft. No masked contact or camera-facing hand surfaces are needed.
        b.cloth({
            {wrist+pull*.038f,shaft*.039f,over*.032f,skin*.679f},
            {wrist,shaft*.034f,over*.028f,skin*.889f},
            {hand+pull*.054f+over*.018f,shaft*.047f,over*.031f,skin},
            {hand+pull*.02f+over*.025f,shaft*.049f,over*.024f,skin},
            {hand+over*.032f,shaft*.042f,over*.016f,skin*.893f}
        },detail?10:7,.814f);
        if(!detail){b.part=4;continue;}
        for(int j=0;j<4;j++){
            float t=(j-1.5f)*.0212f;
            float radius=.0109f-abs(t)*.044f;
            b.cord(9,radius,skin*(.886f+.033f*(j%3)),[&](float u){
                float a=.726f+3.412f*u;
                return hand+shaft*(t+.002f*u*sign)+
                    (.034f+.005f*(1-u))*(over*std::sin(a)+pull*std::cos(a));
            },7);
        }
        auto thumb=hand-pull*.021f-over*.021f-shaft*(.023f*sign);
        b.bail(hand+pull*.061f-shaft*(.029f*sign),thumb,
            -over*.019f-shaft*(.013f*sign),.016f,skin*.963f,6);
        b.rounded(thumb,{.013f,.014f,.014f},skin,7);
        b.part=4;
    }
    // A short wooden outrigger seats the pin on the raised gunwale.
    b.part=0;
    b.plank({-2.689f,.448f,.351f},{-2.689f,.448f,.648f},.042f,.061f,rim);
    b.rod({-2.682f,.334f,.372f},{-2.683f,.43f,.58f},.029f,.027f,tan,8);
    b.rod(pin-up*.141f,pin+up*.074f,.031f,.022f,iron,10);
    b.rod(pin-up*.092f,pin-up*.057f,.048f,.047f,rope,9);
    b.part=5;
    b.rod(lever(-.589f),lever(1.179f),.0245f,.031f,vec3(.561f,.355f,.209f),12);
    for(float t:{-.514f,-.302f}){
        b.rod(lever(t-.059f),lever(t+.059f),.027f,.027f,green,10);
        for(float k:{-1.f,1.f}){
            float r=t+k*.057f;
            b.rod(lever(r-.003f),lever(r+.003f),.028f,.028f,hemp,9);
        }
    }
    b.rod(lever(-.601f),lever(-.584f),.028f,.033f,rim,9);
    b.cloth({
        {lever(.696f),pull*.029f,over*.024f,rim},
        {lever(.746f),pull*.066f,over*.021f,tan*.858f},
        {lever(.832f),pull*.081f,over*.018f,rim*1.22f},
        {lever(1.187f),pull*.076f,over*.013f,rim},
        {lever(1.223f),pull*.063f,over*.013f,pitch},
        {lever(1.231f),pull*.033f,over*.012f,pitch}
    },detail?14:8,.578f);
    b.rod(lever(.745f),lever(1.169f),.028f,.014f,tan*.923f,9);
    if(detail)for(int i=-1;i<=1;i++)
        b.cord(13,.0057f,rope,[&](float t){
            return lever(i*.0067f)+.038f*(pull*std::cos(tau*t)+over*std::sin(tau*t));
        },4);
    b.part=0;
    // Boat furniture follows the two low framed side panels, facing
    // passenger seats and blue printed cushions in photograph _K1A1526.
    const vec3 indigo(.101f,.258f,.321f),glaze(.632f,.748f,.74f);
    auto sideboard=[&](float x,float length,float sign){
        const float h=length*.5f;
        vec3 D=Z*sign;
        vec3 p(x,.558f,.701f*sign);
        // Tenoned frame and shallow inset panels. The feet run down to the
        // transverse supporting rail, leaving a slot above the gunwale.
        b.box(p,X*h,up*.106f,D*.019f,crate*.856f);
        b.box(p-up*.209f,X*(h+.009f),up*.044f,D*.032f,rim*.892f);
        for(float k:{-1.f,1.f}){
            b.box(p+up*(k*.112f),X*h,up*.022f,D*.032f,crate);
            b.box(p+X*(k*(h-.027f))-up*.058f,X*.027f,up*.196f,D*.036f,crate*.952f);
            if(!detail)continue;
            b.box(p+X*(k*h*.197f),X*.019f,up*.106f,D*.031f,tan*1.087f);
            b.box(p+up*(k*.081f),X*(h-.037f),up*.006f,D*.024f,rim*.966f);
            b.box(p+up*(k*.073f),X*(h-.038f),up*.004f,D*.023f,crate*1.022f);
            for(float v:{-.109f,.108f}){
                vec3 q=p+X*(k*(h-.027f))+up*v+D*.033f;
                b.rod(q,q+D*.008f,.009f,.007f,pitch,7);
            }
        }
    };
    for(float sign:{-1.f,1.f}){
        sideboard(-1.394f,.954f,sign);
        sideboard(.667f,1.139f,sign);
        b.box({.027f,.272f,sign*.594f},X*1.921f,up*.027f,Z*.042f,rim);
    }
    // Seat backs are clothed on both sides. Small pale prints are attached
    // to their flat faces only in the near mesh.
    auto seat=[&](float x,float sign){
        vec3 outward=X*sign;
        vec3 slope=normalize(up+.216f*outward),normal=normalize(outward-up*.216f);
        vec3 base(x,.294f,0);
        b.box(base-outward*.111f,X*.251f,up*.042f,Z*.695f,rim);
        b.box(base-outward*.118f+up*.056f,X*.264f,up*.021f,Z*.688f,crate*.821f);
        b.cloth({
            {base+up*.052f-outward*.149f,X*.178f,Z*.578f,indigo*.814f},
            {base+up*.095f-outward*.149f,X*.221f,Z*.602f,indigo},
            {base+up*.119f-outward*.149f,X*.216f,Z*.597f,indigo*1.117f},
            {base+up*.128f-outward*.149f,X*.188f,Z*.561f,indigo*.93f}
        },detail?16:8,.381f);
        auto pad=base+up*.31f;
        b.box(pad,normal*.043f,slope*.218f,Z*.598f,indigo);
        b.rod(pad+slope*.21f-Z*.607f,pad+slope*.21f+Z*.607f,.049f,.049f,
              indigo*1.138f,detail?13:7);
        for(float side:{-1.f,1.f}){
            vec3 edge=pad+side*.591f*Z;
            b.rod(edge-slope*.224f,edge+slope*.223f,.049f,.051f,indigo*1.118f,9);
            b.rod(base+side*.642f*Z,base+side*.642f*Z+slope*.492f,.022f,.023f,rim,7);
            if(!detail)continue;
            b.bail(edge-side*.011f*Z-slope*.184f+normal*.044f,
                   edge-side*.011f*Z+slope*.194f+normal*.044f,normal*.003f,.0042f,glaze*.718f);
            // Off-white, staggered plum motifs in the blue cotton.
            for(int j=-2;j<=2;j++)for(int k=-6;k<=6;k++){
                vec3 c=pad+side*normal*.045f+slope*(j*.079f)+Z*(k*.085f+.032f*(j%2));
                for(int i=0;i<4;i++){
                    auto a=radial(i*tau*.25f+.12f*(k+j));
                    auto r=(Z*a.x+slope*a.y)*.013f;
                    auto s=(Z*a.y-slope*a.x)*.009f;
                    b.face(c+r*.251f,c+r+s,c+r*1.821f,c+r-s,
                           glaze*((k+j)%2?.826f:.628f));
                }
            }
        }
    };
    seat(-.842f,-1.f);
    seat(1.178f,1.f);
    // A spare jacket over one seat, padded panels with black webbing.
    for(float side:{-1.f,1.f}){
        vec3 p(-.842f,.56f,.267f+.129f*side);
        auto jacket=[&](float x,float y,float rx,float rz,vec3 c){
            return SkiffTool::Ring{p+up*y-X*x,X*rx,Z*rz,c};
        };
        b.cloth({
            jacket(-.182f,-.148f,.065f,.109f,deep),
            jacket(-.142f,-.112f,.092f,.123f,vest),
            jacket(-.071f,.006f,.063f,.132f,vest),
            jacket(-.053f,.047f,.063f,.129f,deep*1.143f),
            jacket(-.047f,.063f,.066f,.134f,vest),
            jacket(-.009f,.248f,.062f,.148f,vest*.969f),
            jacket(.03f,.293f,.088f,.149f,vest),
            jacket(.08f,.32f,.065f,.124f,vest*1.055f),
            jacket(.087f,.331f,.038f,.105f,deep*1.121f)
        },detail?14:9,.612f);
        b.cloth({
            jacket(.182f,-.014f,.039f,.127f,deep),
            jacket(.172f,.023f,.054f,.129f,vest),
            jacket(.153f,.218f,.05f,.136f,vest*.865f),
            jacket(.138f,.282f,.068f,.136f,vest),
            jacket(.094f,.313f,.063f,.112f,vest)
        },detail?10:7,.59f);
        if(detail){
            for(float k:{-.054f,.172f}){
                vec3 q=p+X*(k<0?.177f:.098f)+k*up;
                b.bail(q-Z*.122f,q+Z*.122f,X*.01f,.012f,iron,8);
                b.bail(q+side*Z*.122f,q-X*.069f+side*Z*.129f,
                       side*Z*.008f,.011f,iron,4);
                b.box(q-Z*side*.122f,X*.011f,up*.017f,Z*.024f,iron*.754f);
            }
        }
    }
    // Lidded enamel box with a folding handle. A wrapped roll, stowed
    // behind the backrest, shares its forward shelf.
    b.box({1.783f,.319f,0},X*.437f,up*.027f,Z*.589f,tan*.926f);
    vec3 bin(1.712f,.503f,.249f);
    b.cloth({
        {bin-up*.156f,X*.22f,Z*.176f,glaze*.78f},
        {bin-up*.136f,X*.242f,Z*.182f,white},
        {bin+up*.122f,X*.262f,Z*.201f,white*1.071f},
        {bin+up*.13f,X*.267f,Z*.209f,glaze*.693f},
        {bin+up*.14f,X*.273f,Z*.213f,white},
        {bin+up*.161f,X*.272f,Z*.21f,white*1.125f},
        {bin+up*.17f,X*.256f,Z*.194f,white}
    },detail?20:12,.268f);
    vec3 roll(1.81f,.509f,-.252f);
    b.rod(roll-X*.412f,roll+X*.403f,.172f,.157f,green*.907f,detail?17:9);
    for(float k:{-1.f,1.f}){
        vec3 q=roll+X*(k*.227f);
        b.rod(q-X*.021f,q+X*.021f,.172f-.004f*k,.171f-.004f*k,hemp,10);
        if(detail){
            vec3 cleat=bin+Z*(k*.2f);
            b.box(cleat+up*.106f,X*.043f,up*.039f,Z*.013f,glaze*.732f);
            b.box(cleat+up*.132f,X*.03f,up*.018f,Z*.017f,iron);
            b.box(cleat-up*.078f,X*.207f,up*.008f,Z*.004f,green);
            vec3 end=roll+X*(k>0?.405f:-.414f);
            b.cord(41,.008f,glaze*.584f,[&](float t){
                auto a=radial(2.67f*tau*t);
                return end+(a.x*up+a.y*Z)*(.041f+t*.093f);
            },4);
        }
    }
    if(detail){
        for(float k:{-1.f,1.f})b.rod(bin+X*(k*.073f)+up*.171f,bin+X*(k*.073f)+up*.19f,
                                     .009f,.009f,iron,6);
        b.rod(bin-X*.073f+up*.19f,bin+X*.073f+up*.19f,.011f,.011f,iron,8);
    }
    // An everyday tea service on the low table in the central gap.
    vec3 tray(.111f,.481f,.062f);
    b.box(tray,X*.284f,up*.021f,Z*.353f,rim);
    b.box(tray+up*.025f,X*.267f,up*.006f,Z*.337f,tan*.918f);
    for(float k:{-1.f,1.f}){
        b.box(tray+Z*(k*.26f)-up*.151f,X*.207f,up*.142f,Z*.022f,rim);
        b.box(tray+Z*(k*.336f)+up*.031f,X*.269f,up*.012f,Z*.012f,rim);
        b.box(tray+X*(k*.267f)+up*.031f,X*.012f,up*.012f,Z*.346f,rim);
    }
    vec3 tea=tray+vec3(.057f,.031f,-.076f);
    if(!detail){
        b.rod(tea,tea+up*.118f,.075f,.062f,green,6);
        for(float k:{-1.f,1.f}){
            vec3 cup=tray+vec3(k*.083f,.031f,.126f-.028f*k);
            b.rod(cup,cup+up*.069f,.029f,.042f,white,5);
        }
    }else{
        b.cloth({
            {tea,X*.052f,Z*.052f,green*.647f},
            {tea+up*.017f,X*.071f,Z*.071f,green},
            {tea+up*.048f,X*.078f,Z*.078f,green*1.154f},
            {tea+up*.083f,X*.072f,Z*.072f,green},
            {tea+up*.107f,X*.049f,Z*.049f,green*.727f},
            {tea+up*.114f,X*.054f,Z*.054f,green*1.164f},
            {tea+up*.127f,X*.039f,Z*.039f,green}
        },16);
        b.rod(tea+up*.123f,tea+up*.146f,.011f,.016f,rope,9);
        b.rod(tea+vec3(.042f,.043f,0),tea+vec3(.097f,.066f,0),.031f,.018f,green,9);
        b.rod(tea+vec3(.092f,.061f,0),tea+vec3(.121f,.116f,0),.018f,.012f,green,9);
        b.cord(13,.009f,rope,[&](float t){
            float a=t*3.1415926f;
            return tea+up*(.067f+.14f*std::sin(a))+Z*(.081f*std::cos(a));
        });
        for(float k:{-1.f,1.f}){
            vec3 cup=tray+vec3(k*.083f,.031f,.126f-.028f*k);
            b.cloth({
                {cup,X*.029f,Z*.029f,glaze*.841f},
                {cup+up*.004f,X*.044f,Z*.044f,glaze},
                {cup+up*.016f,X*.06f,Z*.06f,glaze*1.031f},
                {cup+up*.019f,X*.059f,Z*.059f,glaze*1.163f},
                {cup+up*.013f,X*.031f,Z*.031f,glaze*.898f},
                {cup+up*.018f,X*.024f,Z*.024f,white},
                {cup+up*.024f,X*.024f,Z*.024f,white*.845f},
                {cup+up*.036f,X*.036f,Z*.036f,white*1.116f},
                {cup+up*.064f,X*.042f,Z*.042f,white*1.153f},
                {cup+up*.067f,X*.043f,Z*.043f,glaze*.712f},
                {cup+up*.071f,X*.044f,Z*.044f,white*1.164f},
                {cup+up*.072f,X*.04f,Z*.04f,white},
                {cup+up*.056f,X*.038f,Z*.038f,white*.833f}
            },19,1.f,false);
            b.rod(cup+up*.053f,cup+up*.057f,.038f,.0385f,rim*.82f,19);
        }
    }
    // A bamboo spar extends above the two thin iron hoops. The far support
    // stays behind the seated rower. No opaque canopy obscures the open boat.
    auto spar=[](float t){
        return vec3(-3.09f+6.137f*t,1.731f+.388f*t*(1-t)+.032f*t,-.084f);
    };
    for(int i=0;i<12;i++){
        vec3 a=spar(i/12.f),c=spar((i+1)/12.f);
        b.rod(a,c,.032f-.0007f*i,.0318f-.0007f*i,tan*(.812f+.046f*(i%3)),detail?10:6);
        if(detail)b.rod(a-X*.006f,a+X*.006f,.035f-.0007f*i,.035f-.0007f*i,rim,8);
    }
    for(float end:{-1.f,1.f}){
        vec3 top=end<0?spar(.217f):spar(.962f);
        auto hatch=[&](float z,float y,float along){
            return vec3(top.x+along*end,y,z);
        };
        for(float sign:{-1.f,1.f}){
            float d=end<0?.747f:.365f;
            auto a=hatch(sign*d,end<0?.365f:.444f,.131f);
            auto c=hatch(sign*d*.773f,top.y-.207f,.019f);
            auto e=hatch(sign*d*.643f,top.y-.037f,0);
            b.rod(a,c,.0097f,.0087f,iron,7);
            b.bail(c,e,sign*Z*.019f+up*.024f,.009f,iron,6);
            b.rod(a,a+normalize(c-a)*.112f,.015f,.014f,rim,7);
        }
        auto u=hatch(end<0?.48f:.234f,top.y-.037f,0);
        b.rod(u,vec3(u.x,u.y,-u.z),.011f,.011f,iron,7);
        if(detail)for(int i=-2;i<=2;i++){
            b.cord(13,.0061f,i%2?rope:hemp,[&](float t){
                auto a=radial(tau*t);
                return top+X*(i*.012f)+up*(.046f*a.x-.009f)+Z*(.034f*a.y);
            });
        }
    }
    // Coiled bow line and belaying pin. A free end leads back over the rim.
    vec3 coil(2.458f,.391f,.053f);
    b.box(coil-up*.049f,X*.251f,up*.031f,Z*.402f,rim);
    b.box({2.911f,.394f,0},X*.202f,up*.024f,Z*.29f,rim*.885f);
    vec3 bitt(2.931f,.414f,.156f);
    b.rod(bitt,bitt+up*.131f,.027f,.025f,iron,9);
    b.rod(bitt+up*.114f-X*.101f,bitt+up*.114f+X*.101f,.024f,.022f,pitch,7);
    if(!detail)b.rod(coil-up*.016f,coil+up*.01f,.168f,.155f,rope,9);
    else{
        b.cord(96,.0136f,hemp,[&](float t){
            auto a=radial(tau*(4.162f*t+.891f));
            return coil+(a.x*X+a.y*Z)*(.055f+.131f*t)+up*(.004f*a.y);
        });
        b.bail(coil+X*.175f+Z*.058f,bitt+up*.026f-Z*.031f,up*.021f,.0128f,rope,6);
        b.cord(36,.0122f,rope,[&](float t){
            auto a=radial(tau*(2.87f*t-.25f));
            return bitt+(a.x*X+a.y*Z)*.034f+up*(.028f+.057f*t);
        });
        b.bail(bitt+up*.082f-X*.027f-Z*.024f,{2.823f,.435f,-.115f},-up*.016f,.0118f,rope,8);
        b.bail({2.823f,.435f,-.115f},{2.604f,.386f,-.171f},Z*.033f+up*.001f,.0118f,rope,8);
    }
    // Slim sacrificial rubbing strake, bronze nail heads and a dark blue
    // bow plate, deliberately without invented registration lettering.
    if(detail)for(float sign:{-1.f,1.f}){
        for(int i=0;i<30;i++){
            float s=i/15.f-1.f,t=(i+1)/15.f-1.f;
            vec3 a=hull(s,sign,.811f),c=hull(t,sign,.811f);
            b.plank(a,c,.014f,.017f,tan*.798f);
            if(i%2==1){
                auto n=normalize(cross(c-a,up))*sign;
                b.rod(a+n*.01f,a+n*.024f,.009f,.006f,pitch,6);
            }
        }
        auto plate=[&](float s,float h){return hull(s,sign,h)+sign*.018f*Z;};
        for(float a:{.7333333f,.8f}){
            float d=a<.8f?.8f:.842f;
            b.face(plate(a,.848f),plate(d,.848f),plate(d,.948f),plate(a,.948f),indigo*.661f);
        }
        for(float s:{.741f,.834f}){
            auto p=plate(s,.896f);
            b.rod(p-Z*sign*.021f,p+Z*sign*.004f,.011f,.008f,hemp,7);
        }
    }
    return std::move(b.m);
}
void mooredBoat(Model& m){
    // The surveyed bridge and viewpoint stay fixed. The little boat is an
    // artistic addition anchored in open water, outside the passenger route.
    vec2 mooring(-1207.213f,-811.903f),heading=normalize(vec2(.809f,.588f));
    for(float s:{-3.5f,0.f,3.5f})if(ground(mooring+s*heading)>-.37f)
        throw std::runtime_error("Workboat outside West Lake");
    auto skiff=object(lightCraft(true),vec3(0,.59f,0),4.35f,152);
    skiff.levels.push_back({lightCraft(false),152,720,true});
    skiff.instances.push_back({vec4(at(mooring,0),1),faceAlong(heading),{0,0,2.87f,0}});
    m.groups.push_back(std::move(skiff));
    m.views.push_back({"skiff",at(mooring+vec2(-5.5f,7.7f),1.29f),at(mooring,.86f),31});
}
