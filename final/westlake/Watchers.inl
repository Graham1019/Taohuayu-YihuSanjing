// Five quiet moments along the lake. All measurements here are in millimetres.
// +X follows the gaze, +Z is the visitor's right. The origin lies between soles.
// Part tens select the visitor, units select shoes/trousers (0), torso (1),
// head (2), hands/props (3), parasol or fan (4), loose fabric (5), coat and sleeves (6,7), pen (8).
struct LakesideFigure : SkiffTool {
    const int who;
    const bool fine, photographer, lady;
    const vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
    const vec3 ivory{.948f,.904f,.803f},brass{.869f,.61f,.297f},ink{.097f,.105f,.117f},
        chestnut{.464f,.239f,.148f},jade{.189f,.449f,.434f},silk{.722f,.844f,.738f};
    const vec3 skin,hair,pants,coat;
    LakesideFigure(int type,bool detail)
        : who(type),fine(detail),photographer(type==0),lady(type==2||type==4),
          skin(lady?vec3(.971f,.728f,.595f):photographer?vec3(.869f,.583f,.407f):vec3(.916f,.646f,.487f)),
          hair(type==3?vec3(.107f,.081f,.07f):type==4?vec3(.21f,.126f,.096f):lady?vec3(.157f,.107f,.101f):photographer?vec3(.129f,.101f,.093f):vec3(.196f,.17f,.156f)),
          pants(type==3?vec3(.196f,.225f,.218f):lady?jade:photographer?vec3(.227f,.266f,.287f):vec3(.692f,.606f,.448f)),
          coat(lady?vec3(.975f,.872f,.724f):photographer?vec3(.895f,.371f,.155f):vec3(.196f,.293f,.389f)){
        kind=Kind(25);
        m.vertices.reserve(fine?10600:2000);
        m.indices.reserve(fine?54000:9000);
    }
    void wear(int slot){part=float(10*who+slot);}
    int count(int nearCount,int farCount)const{return fine?nearCount:farCount;}
    static vec3 arc(vec3 a,vec3 b,vec3 c,float t){
        return mix(mix(a,b,t),mix(b,c,t),t);
    }

    // Shared seam vertices give the drape a continuous normal around the body.
    // Open pieces (lapels, eyes, the bill of a cap) keep their free edges.
    struct Stitch {vec3 point,color;};
    template<class Pattern>
    void panel(int rows,int segments,bool wrap,Pattern pattern){
        auto base=unsigned(m.vertices.size());
        int cols=segments+(wrap?0:1);
        auto atSeam=[&](int i,int j){
            int col=wrap?(j+cols)%cols:std::clamp(j,0,cols-1);
            return base+unsigned(std::clamp(i,0,rows-1)*cols+col);
        };
        auto pos=[&](int i,int j){return m.vertices[atSeam(i,j)].p;};
        for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){
            float u=float(i)/(rows-1),v=float(j)/segments;
            Stitch s=pattern(i,v);
            vertex(s.point,up,s.color,{v,u});
        }
        for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){
            vec3 n=cross(pos(i+1,j)-pos(i-1,j),pos(i,j+1)-pos(i,j-1));
            m.vertices[atSeam(i,j)].n=dot(n,n)>1e-10f?normalize(n):Y;
            if(i && (wrap||j))quad(atSeam(i-1,j-1),atSeam(i,j-1),atSeam(i,j),atSeam(i-1,j));
        }
    }
    // A tapering curved stroke with an elliptical section. The initial axis
    // gives the broad face of the ribbon, parallel transported around the bend.
    void stroke(vec3 a,vec3 b,vec3 c,vec3 axis,vec3 radii,float thickness,vec3 dye,int steps=5,int sides=6){
        std::vector<vec3> centres,side,back;
        for(int i=0;i<=steps;++i){
            float t=float(i)/steps;
            vec3 dir=normalize(mix(b-a,c-b,t));
            vec3 crossAxis=cross(dir,axis);
            if(dot(crossAxis,crossAxis)<.00001f)crossAxis=cross(dir,abs(dir.y)<.8f?Y:X);
            crossAxis=normalize(crossAxis);
            axis=cross(crossAxis,dir);
            float width=mix(mix(radii.x,radii.y,t),mix(radii.y,radii.z,t),t);
            centres.push_back(arc(a,b,c,t));
            side.push_back(axis*width);
            back.push_back(-crossAxis*(thickness*width));
        }
        panel(steps+1,sides,true,[&](int i,float t){
            vec2 u=radial(t*tau);
            return Stitch{centres[i]+side[i]*u.x+back[i]*u.y,dye*(.935f+.065f*u.x)};
        });
    }
    // Direction-dependent radius of a rounded rectangle. Unlike a power on
    // each coordinate, the corners and centreline stay stable at both LODs.
    static vec2 section(float a,float strength){
        auto u=radial(a);
        return u*mix(1.f,1.f/std::sqrt(std::sqrt(dot(u*u,u*u))),strength);
    }
    struct Row {
        vec3 p;
        float d,w,shade,slope=0;
        bool crease=false;
    };
    static vec3 cut(const Row& r,float a,float square,float tuck=0){
        auto u=section(a,square);
        return r.p+vec3(u.x*r.d*(1+tuck),u.x*r.slope,u.y*r.w*(1+tuck));
    }
    void weave(std::initializer_list<Row> rows,int sides,vec3 dye,float square,float gather=0,bool seal=false,bool piping=false){
        std::vector<Row> keep;
        for(auto& r:rows)if(fine||!r.crease)keep.push_back(r);
        auto seam=[&](int i,float t){
            auto& r=keep[i];
            float angle=t*tau;
            float fold=gather*(std::cos(5*angle+r.p.y*.006f)+.61f*std::sin(7*angle-r.p.y*.003f));
            return Stitch{cut(r,angle,square,fold),dye*(r.shade+fold)};
        };
        panel(int(keep.size()),sides,true,seam);
        if(piping&&fine)for(int side:{-1,1}){
            int column=side<0?3*sides/4:sides/4;
            panel(int(keep.size()),2,false,[&](int i,float t){
                int j=t<.5f?column-1:column+1;
                auto stitch=seam(i,float(column)/sides);
                stitch.point=mix(stitch.point,seam(i,float(j)/sides).point,.123f*abs(t-.5f))+Z*(side*.63f);
                stitch.color*=.751f;
                return stitch;
            });
        }
        if(seal)for(int side:{-1,1}){
            int i=side<0?0:int(keep.size())-1;
            auto root=vertex(keep[i].p,Y*float(side),dye*keep[i].shade);
            for(int j=0;j<sides;j++){
                auto pt=seam(i,float(j)/sides);
                vertex(pt.point,Y*float(side),pt.color);
            }
            for(int j=0;j<sides;j++){
                unsigned a=root+1+j,b=root+1+(j+1)%sides;
                if(side>0)std::swap(a,b);
                m.indices.insert(m.indices.end(),{root,a,b});
            }
        }
    }

    // Feet are set apart, with weight through the back heel and one toe out.
    vec3 foot(float s)const{
        return {s*(who==3?58.f:who==4?-23.f:photographer?-99.f:lady?46.f:-52.f),0,s*(photographer?148.f:lady?91.f:114.f)};
    }
    vec3 shoeAxis(float s)const{
        float toeOut=photographer?.21f+.115f*s:lady?.09f-.035f*s:.176f+.091f*s;
        return normalize(X+Z*(s*toeOut));
    }
    vec3 ankle(float s)const{return foot(s)-shoeAxis(s)*(lady?43.f:52.f)+Y*95.f;}
    void shoe(float s){
        vec3 f=foot(s),x=shoeAxis(s),z=cross(x,Y);
        float w=lady?42.f:photographer?55.f:49.f,l=lady?119.f:photographer?138.f:129.f;
        auto at=[&](float u,float y,float v=0.f){return f+x*u+Y*y+z*(v*s);};
        auto sole=photographer?vec3(.808f,.777f,.696f):vec3(.152f,.107f,.089f);
        auto upper=photographer?vec3(.322f,.354f,.305f):lady?vec3(.548f,.274f,.166f):vec3(.32f,.16f,.104f);
        if(fine){
            cloth({
                {at(0,0),x*(l-4),z*(w-3),ink*.62f},
                {at(0,10),x*l,z*w,ink*.677f},
                {at(0,14),x*(l+1),z*(w+1),sole*.519f},
                {at(0,photographer?28:18),x*l,z*w,sole}
            },18,.683f);
        }else cloth({{at(0,0),x*l,z*w,ink},{at(0,photographer?24:15),x*l,z*w,sole}},8,.67f);
        float h=photographer?25.f:15.f;
        cloth({
            {at(0,h),x*(l-1),z*(w-2),upper*.817f},
            {at(-2,h+19),x*(l-4),z*(w-3),upper},
            {at(-8,h+32),x*(l-11),z*(w-5),upper*1.138f},
            {at(-35,h+47),x*(l*.624f),z*(w-6),upper},
            {at(-48,h+78),x*(l*.436f),z*(w-5),upper*.726f}
        },count(16,7),.739f);
        if(fine&&!lady){
            // Cross laces span the sloping instep, ending just inside the welt.
            auto lace=photographer?ivory*.991f:upper*.528f;
            for(int k=0;k<4;++k){
                float u=l*.624f-17.f-k*14;
                float y=h+(k==0?44.f:k==1?48.f:k==2?55.f:66.f);
                float side=k%2?1.f:-1.f;
                bail(at(u+1,y-6,-27*side),at(u-7,y-2,27*side),Y*8.f,2.11f,lace,5);
            }
            if(photographer){
                for(float side:{-1.f,1.f}){
                    vec3 a=at(-95,h+17,side*(w-16)),b=at(38,h+23,side*(w-8));
                    stroke(a,at(-36,h+31,side*(w+8)),b,Y,{5,11,3},.28f,sole,5,4);
                }
                for(int k=-4;k<=4;++k){
                    float u=25.f*k;
                    box(at(u,3),x*6.f,Y*2.95f,z*(w-4-.0009f*u*u),ink*.86f);
                }
            }
        }
    }
    void lower(){
        wear(0);
        for(float s:{-1.f,1.f}){
            shoe(s);
            vec3 a=ankle(s);
            vec3 knee(photographer?-3.f:lady?-27.f:-34.f,487,s*(photographer?125.f:104.f));
            knee.x-=s*(who==3?-33.f:who==4?13.f:photographer?56.f:lady?-25.f:29.f);
            vec3 hip(photographer?-51.f:-63.f,903,s*75.f+(photographer?3.f:18.f));
            auto rise=[&](float h){
                return h<knee.y?mix(a,knee,(h-a.y)/(knee.y-a.y)):mix(knee,hip,(h-knee.y)/(hip.y-knee.y));
            };
            if(lady){
                vec3 x=shoeAxis(s),z=cross(x,Y);
                cloth({{a-6.f*Y-x*5.f,x*52.f,z*37.f,chestnut*.857f},
                       {rise(117),x*46.f,z*37.f,chestnut*.953f},{rise(173),x*44.f,z*36.f,chestnut},
                       {rise(205),x*46.f,z*39.f,chestnut*.801f},{rise(210),x*46.f,z*39.f,chestnut*1.153f}},
                      count(16,7),.739f);
                if(fine){
                    rod(rise(174)+Z*(s*35.f),rise(174)+Z*(s*40.f),6,6,brass,7);
                    bail(rise(126)+Z*(s*37.f),rise(203)+Z*(s*42.f),X*4.f,1.45f,chestnut*.6f,4);
                }
                cloth({{rise(181),X*34.f,Z*31.f,ink},{rise(338),X*48.f,Z*43.f,ink*1.6f},
                       {rise(534),X*52.f,Z*46.f,ink}},count(10,6));
                continue;
            }
            float fullness=photographer?0.f:7.f;
            weave({
                {rise(80),67+fullness,62+fullness,.688f,6},
                {rise(91),72+fullness,64+fullness,.913f,7,true},
                {rise(107),69+fullness,62+fullness,.983f,8},
                {rise(132)-X*4.f,65+fullness,57+fullness,.754f,-10,true},
                {rise(161)+X*5.f,69+fullness,61+fullness,1.048f,17},
                {rise(205),65+fullness,59+fullness,.941f,4,true},
                {rise(316)-X*6.f,74+fullness,65+fullness,.975f},
                {rise(405),72+fullness,66+fullness,.898f,20,true},
                {rise(436)-X*3.f,74+fullness,69+fullness,.983f,-16},
                {rise(461)-X*4.f,71+fullness,65+fullness,.816f,8,true},
                {knee+X*5.f,77+fullness,69+fullness,1.051f,9},
                {rise(543),81+fullness,71+fullness,.958f,-19,true},
                {rise(636),92,81,.979f,7},
                {rise(763),96,83,.898f},
                {rise(815)+X*4.f,94,84,.948f,-22,true},
                {rise(878),84,77,.752f},
                {rise(924),73,69,.734f}
            },count(16,8),pants,.274f,.028f,true,true);
            if(fine){
                auto outside=[&](float h){
                    float width=h<485?63+fullness:mix(70+fullness,95.f,(h-485)/389);
                    return rise(h)+s*Z*(width+1.6f);
                };
                if(photographer){
                    vec3 pocket=outside(648)+s*Z*4.f;
                    box(pocket,X*59.f,Y*61.f,(Z*10.f+s*Y*2.f),pants*.91f);
                    box(pocket+Y*48.f+Z*(s*9.f),X*62.f,Y*16.f,Z*5.f,pants*1.013f);
                    rod(pocket+Y*42.f+Z*(s*14.f),pocket+Y*42.f+Z*(s*17.f),5,5,ink,6);
                }
            }
        }
    }
    // Long stitched gores. The flare and the off-centre fall of the hem survive
    // the distant cut. Narrow secondary folds are confined to the close cut.
    void skirt(){
        wear(5);
        struct Band {float h,depth,width,tone;};
        const Band bands[]={{246,217,258,.604f},{251,219,261,.92f},{261,218,260,.92f},
            {266,217,259,1},{273,216,257,.76f},{292,213,254,1},{305,211,252,.88f},
            {319,209,250,.98f},{505,177,218,.937f},{706,158,196,.989f},
            {878,116,160,.935f},{991,69,103,.69f}};
        auto n=count(64,24);
        panel(count(12,6),n,true,[&](int i,float t){
            constexpr int coarse[]={0,2,5,8,10,11};
            int k=fine?i:coarse[i];
            auto b=bands[k];
            float a=t*tau,l=(1040-b.h)/800;
            float fold=std::cos(a*10+.28f*l+.35f*std::sin(3*a));
            float fluting=fine?.038f*std::cos(20*a+.53f*l):0.f;
            float tuck=(.37f+.63f*l)*(.055f*fold+fluting+.053f*std::sin(3*a+.9f*l));
            Row row={{-52.f-16*l,b.h+14*l*std::sin(a*3)+31*l*std::cos(a),-18.f+19*l*l},b.depth,b.width,1};
            auto c=k==3?brass:k==5?mix(silk,jade,.68f):jade;
            if(who==4)c=k==3?brass:k==5?silk:vec3(.246f,.296f,.438f);
            return Stitch{cut(row,a,.137f,tuck),c*(b.tone+.079f*fold)};
        });
    }
    vec3 neck()const{
        return photographer?vec3(30,1460,0):lady?vec3(-29,1460,-10):vec3(-44,1460,5);
    }
    vec3 shoulder(float s)const{
        if(photographer)return {-4+9*s,1361,169*s};
        if(lady)return {-42-s*14,1352+s*7,-10+s*153};
        return {-61-16*s,1338-11*s,s*155+2};
    }
    void jacket(){
        const vec3 n=neck();
        wear(1);
        float throat=photographer?55.f:lady?45.f:49.f;
        cloth({{n-Y*91.f,X*64.f,Z*64.f,skin*.76f},{n-Y*35.f,X*throat,Z*throat,skin*.786f},
               {n,X*(throat-2),Z*(throat-3),skin*.84f},
               {n+Y*67.f+X*18.f,X*throat,Z*throat,skin*.756f}},count(15,7));
        wear(6);
        std::vector<Row> body;
        auto add=[&](float y,float d,float w,float center,float shade,float slope=0,bool crease=false){
            if(fine||!crease)body.push_back({{center,y,n.z},d,w,shade,slope});
        };
        if(photographer){
            add(798,147,190,-57,.718f,12);add(814,149,192,-56,.931f,11,true);
            add(848,144,186,-53,1,13);add(888,135,179,-47,.902f,-11,true);
            add(984,127,164,-40,.913f,15);add(1032,128,162,-34,.823f,-13,true);
            add(1067,135,170,-33,1.034f,19);add(1103,129,166,-32,.968f,2,true);
            add(1226,134,182,-21,1);add(1318,127,192,-12,.958f,9);
            add(1372,110,186,-4,1.017f);add(1400,90,150,8,.936f);
        }else if(lady){
            add(918,136,182,-55,.813f,12);add(931,138,184,-55,.98f,12,true);
            add(954,126,170,-53,1,9);add(993,113,153,-51,.972f,4,true);
            add(1043,105,141,-51,.92f);add(1079,110,144,-50,.969f,-9,true);
            add(1122,107,145,-49,.926f,4,true);
            add(1162,111,148,-45,.996f,8);add(1209,120,152,-41,.99f,7,true);
            add(1245,121,155,-40,1.012f,1);add(1278,116,163,-41,.99f,5,true);
            add(1321,105,174,-44,.959f);add(1340,102,172,-44,.98f,1,true);
            add(1360,94,166,-44,1);add(1391,82,132,-41,.992f);
        }else{
            add(721,152,197,-68,.832f,17);add(734,153,198,-68,1,17,true);
            add(852,145,194,-65,.962f,8);add(957,132,174,-60,.914f,-8);
            add(1018,130,168,-59,.946f,5,true);add(1066,131,168,-58,1.032f,-21,true);
            add(1092,130,170,-59,.92f);add(1135,129,172,-57,.978f,14,true);
            add(1212,131,176,-52,1);add(1281,121,182,-56,.967f,3);
            add(1327,113,181,-60,1.012f,1,true);add(1358,103,172,-59,1);
            add(1380,91,146,-57,.988f,6,true);add(1400,79,118,-52,.938f);
        }
        add(1425,72,91,n.x-6,.778f,2);
        add(1432,47,47,n.x,.634f);
        int rows=int(body.size());
        auto cutCoat=[&](int i,float a){
            Row r=body[i];
            float fall=1-smoothstep(952.f,1300.f,r.p.y);
            if(who==1)r.p.z+=fall*19.f;
            float waist=std::exp(-.000089f*(r.p.y-1072)*(r.p.y-1072));
            float fold=(.015f+.021f*fall)*(std::sin(5*a+.012f*r.p.y)+.46f*std::cos(8*a-.016f*r.p.y));
            fold+=waist*(.029f*std::sin(6*a+.004f*r.p.y)+.026f*std::cos(3*a+.036f*r.p.y));
            float roll=std::cos(6*a+.004f*r.p.y)*smoothstep(1170.f,1298.f,r.p.y);
            fold+=.016f*roll;
            vec3 p=cut(r,a,.287f,fold);
            p.y+=waist*14.f*std::sin(2*a+r.p.y*.006f)+roll*5.6f;
            p.x+=.064f*p.z*(photographer?1.f:-1.f)*smoothstep(1034.f,1388.f,r.p.y);
            p.y+=(lady?.046f:photographer?-.035f:-.072f)*p.z+fall*5.f*std::sin(4*a-.15f);
            float tuck=smoothstep(.393f,.988f,abs(std::sin(a)))*smoothstep(1003.f,1328.f,r.p.y);
            return Stitch{p,coat*(r.shade+1.334f*fold-.123f*tuck)};
        };
        // Both fronts stop at the placket. Their boundary points are shared
        // with the inset shirt, including on the asymmetrical, bound neckline.
        auto opening=[&](int i,float v){
            float y=body[i].p.y;
            float width=photographer?.043f:lady?.038f:.186f+.286f*smoothstep(1132.f,1420.f,y)
                +.134f*(1-smoothstep(800.f,975.f,y));
            float shift=lady?.533f*smoothstep(1122.f,1264.f,y)*(1-smoothstep(1292.f,1413.f,y)):0;
            return shift+v*width;
        };
        int around=count(lady?26:36,12);
        auto angle=[&](int i,float t){
            float a=t*tau;
            float falloff=1.f-smoothstep(0.f,1.822f,std::min(a,tau-a));
            return a+opening(i,t<.5f?1.f:-1.f)*falloff;
        };
        panel(rows,around,false,[&](int i,float t){return cutCoat(i,angle(i,t));});
        auto underside=[&](int i,Stitch edge){
            if(!i)edge.point=mix(edge.point,body[0].p+19.f*Y,.34f);
            edge.color*=i?.867f:.516f;
            return edge;
        };
        panel(2,around,false,[&](int i,float t){
            return underside(i,cutCoat(0,angle(0,t)));
        });
        wear(1);
        auto placket=[&](int i,float v,float raise){
            return cutCoat(i,opening(i,v)).point+X*raise;
        };
        auto lining=photographer?ink:lady?jade:ivory;
        auto front=[&](int i,float t){
            float v=2*t-1;
            return Stitch{placket(i,v,0),lining*(.851f+.133f*(1-v*v))};
        };
        panel(rows,count(8,3),false,front);
        panel(2,count(8,3),false,[&](int i,float t){return underside(i,front(0,t));});
        if(fine){
            wear(6);
            // Twin-needle topstitching follows the actual asymmetric hem.
            panel(2,around,false,[&](int i,float t){
                auto bottom=cutCoat(0,angle(0,t));
                auto above=cutCoat(1,angle(1,t));
                vec3 p=mix(bottom.point,above.point,i?.711f:.527f);
                p+=1.5f*normalize(p-body[0].p);
                return Stitch{p,bottom.color*(i?1.18f:.72f)};
            });
            for(float s:{-1.f,1.f}){
                panel(who==1?rows-2:rows,2,false,[&](int i,float t){
                    float y=body[i].p.y;
                    float width=photographer?.892f:lady?.86f:.727f+.24f*smoothstep(1220.f,1331.f,y);
                    float lapel=who==1?10.f*smoothstep(1112.f,1290.f,y):0.f;
                    vec3 p=placket(i,s*(.961f+width*t),3.f-4.8f*t+lapel*std::sin(t*3.14159f));
                    return Stitch{p,coat*(.718f+.324f*t+.014f*lapel)};
                });
            }
            wear(1);
            if(who==1){
                // A soft band of cotton with shell buttons, framed by the lapels.
                panel(5,4,false,[&](int i,float t){
                    vec3 p=placket(8+i,(2*t-1)*.185f,1.831f);
                    return Stitch{p,ivory*(.723f+.249f*std::sin(t*3.14159f))};
                });
                for(int j:{8,10,12}){
                    vec3 p=placket(j,0,2);
                    rod(p,p+X*3.f,5,5,brass*.823f,9);
                    rod(p+X*3.f,p+X*4.f,4,4,ivory,9);
                }
            }
            if(!photographer){
                for(int i=2;i<rows-3;i+=3){
                    vec3 p=placket(i,lady?.973f:-1.21f,1);
                    if(lady){
                        vec3 b=placket(i,-1.51f,1);
                        bail(p,b,X*3.f,2.4f,jade,4);
                        bail(b,placket(i,-3.5f,1),X*2.f+Y*4.f,1.8f,jade,4);
                        bail(b,placket(i,-3.5f,1),X*2.f-Y*4.f,1.8f,jade,4);
                        rounded(p+2.f*X,{4,5,6},brass,6);
                    }else{
                        rod(p-X,p+5.f*X,8,8,ink,9);
                        rod(p+5.f*X,p+6.f*X,5,4.5f,chestnut*.641f,8);
                    }
                }
            }else{
                vec3 zip=placket(rows-3,0,4);
                box(zip-14.f*Y,X*3.f,Y*16.f,Z*5.f,brass);
                box(zip-23.f*Y+X*3.f,X*2.f,Y*5.f,Z*3.f,ink);
            }
            wear(6);
            // Short yoke seam, sloping with the shoulder blades at the back.
            if(!lady)panel(3,18,false,[&](int i,float t){
                float a=2.17f+t*1.943f;
                int row=photographer?9:10;
                auto p=cutCoat(row,a);
                p.point+=vec3(-2.6f,i*4.f-7.f,0);
                return Stitch{p.point,p.color*(i==0?.723f:1.022f)};
            });
            // Pockets follow the front quarter of the cut, through all folds.
            if(!lady)for(float s:{-1.f,1.f}){
                constexpr int bottom=2;
                auto normal=normalize(X+.771f*s*Z);
                float edge=.491f;
                panel(5,7,false,[&](int i,float t){
                    int k=bottom+std::min(i,3);
                    float arcAngle=s*(edge+.526f*t);
                    float rise=std::sin(3.14159f*t)*std::sin(.817f*i);
                    auto p=cutCoat(k,arcAngle).point+normal*(7.f*rise+1.f);
                    if(i==4)p+=Y*5.f;
                    return Stitch{p,coat*(i==3?.693f:i==0?.758f:.91f)};
                });
                panel(3,7,false,[&](int i,float t){
                    float a=s*(edge-.023f+.571f*t);
                    auto p=cutCoat(3+bottom,a).point;
                    float foot=std::sin(3.14159f*t);
                    p+=normal*((i==2?1.f:7.f)*foot+4.1f)+Y*(11.5f*i-16.f);
                    return Stitch{p,coat*(i?.994f:.784f)};
                });
            }
        }
        // Standing collar, raised at the nape, with an inset layer of cotton.
        wear(1);
        if(who==1){
            weave({{n-57.f*Y,70,78,.566f,-5},{n-51.f*Y,82,84,.996f,-5},
                   {n-23.f*Y,77,72,.931f,-5},{n-15.f*Y,73,69,1,-5},
                   {n-16.f*Y,45,44,.71f,-5}},count(24,10),ivory,0);
            if(fine){
                vec3 button=n+vec3(79,-41,0);
                rod(button,button+X*4.f,5,5,brass*.883f,8);
                rod(button+X*4.f,button+X*5.f,3.7f,3.6f,ivory,8);
            }
        }else{
            auto c=photographer?ink:jade;
            cloth({{n-52.f*Y,77.f*X,82.f*Z,c*.699f},
                   {n-19.f*Y,65.f*X,63.f*Z,c*.958f},
                   {n-11.f*Y,62.f*X,61.f*Z,c},
                   {n-12.f*Y,X*(throat-3),Z*(throat-4),c*.683f}},count(17,9),.891f,false);
        }
        wear(6);
        float edge=photographer?.297f:lady?.098f:.454f;
        panel(count(6,3),count(22,10),false,[&](int i,float t){
            float f=std::min(1.f,float(i)/count(4,2));
            float a=edge+t*(tau-2*edge);
            vec3 p=n+X*((91-14*f)*std::cos(a))+Z*((108-25*f)*std::sin(a))
                +Y*(-58.f+f*(photographer?71.f:lady?49.f:46.f)-std::cos(a)*9.f);
            if(who==1){
                float roll=smoothstep(.47f,.868f,std::cos(a));
                p+=X*(11.f*roll)+Y*(3.f*roll*f);
            }
            if(i==5)p=mix(p,n-Y*25.f,.267f);
            return Stitch{p,coat*(i==5?.66f:.73f+.251f*f)};
        });
    }
    // Work in a head frame, with the eyes on y = 0. The same transverse
    // profiles place the eyelids, brows and lip line on the cheek surface.
    void portrait(){
        wear(2);
        auto first=m.vertices.size();
        struct Profile {float y,front,back,width,nose,tone;bool closeOnly=false;};
        const Profile cuts[]={
            {-103,72,47,13,0,.826f},{-101,77,29,23,0,.881f,true},
            {-98,81,10,31,0,.93f},{-93,82,-12,39,0,.97f,true},
            {-87,82,-29,48,0,.98f,true},{-80,81,-47,55,0,.971f},
            {-73,83,-65,59,0,.98f,true},{-63,86,-80,64,0,.974f},
            {-52,86,-90,68,0,.994f,true},{-43,86,-97,71,4,.99f},
            {-38,86,-100,72,13,1.003f,true},{-33,86,-102,73,17,1.019f},
            {-27,86,-104,74,16,1.01f,true},{-20,86,-105,75,13,.996f,true},
            {-10,85,-106,76,10,.981f},{-1,84,-107,76,9,.961f,true},
            {9,85,-107,76,6,.971f,true},{18,87,-106,76,2,.999f},{33,88,-104,76,0,1,true},
            {55,84,-97,72,0,.956f},{77,73,-88,65,0,.82f},
            {95,54,-67,49,0,.737f,true},{109,22,-49,33,0,.72f}
        };
        auto shape=[&](Profile r,float c,float s){
            float w=r.width*(lady?.948f:1.f);
            float z=s*w;
            float x=mix(r.back,r.front,.5f+.5f*c);
            float socket=std::exp(-.0042f*r.y*r.y-.0031f*(abs(z)-31)*(abs(z)-31));
            if(c>0){
                float nose=r.nose*(lady?.916f:1.079f)*std::exp(-.0062f*z*z);
                x+=c*(18.f*s*s+nose-socket*2.19f);
                if(lady)x-=3.3f*(1-smoothstep(-96.f,-40.f,r.y));
            }
            float cheek=std::exp(-.00119f*(r.y+26)*(r.y+26)-.00172f*(abs(z)-41)*(abs(z)-41));
            vec3 warmth(1.015f,lady?.881f:.914f,.932f);
            vec3 color=skin*r.tone*mix(vec3(1),warmth,cheek)*(1-.102f*socket);
            float root=18.f+51.f*c-26.f*smoothstep(.866f,.988f,-c);
            color=mix(color,hair,smoothstep(root+3.f,root+13.f,r.y));
            float jaw=smoothstep(-106.f,-77.f,r.y)*(1-smoothstep(-76.f,-34.f,r.y));
            float temple=1.f-.123f*smoothstep(46.f,78.f,abs(z))-.101f*smoothstep(34.f,64.f,r.y);
            float y=r.y+jaw*(1-c)*6.1f;
            return Stitch{{x,y,z},color*temple};
        };
        std::vector<Profile> head;
        for(auto r:cuts)if(fine||!r.closeOnly)head.push_back(r);
        panel(int(head.size()),count(36,14),true,[&](int i,float t){
            float a=tau*t;
            a-=(fine?.566f:.36f)*std::sin(a);
            return shape(head[i],std::cos(a),std::sin(a));
        });
        auto chin=vertex({57,-104,0},-Y,skin*.811f);
        for(int i=0;i<count(36,14);++i)
            m.indices.insert(m.indices.end(),{chin,unsigned(first+i),unsigned(first+(i+1)%count(36,14))});
        auto face=[&](float y,float z,float lift=1.12f){
            int i=1;
            while(head[i].y<y && i+1<int(head.size()))++i;
            auto on=[&](Profile r){
                float s=clamp(z/(r.width*(lady?.948f:1.f)),-1.f,1.f);
                return shape(r,std::sqrt(1-s*s),s).point;
            };
            return mix(on(head[i-1]),on(head[i]),(y-head[i-1].y)/(head[i].y-head[i-1].y))+lift*X;
        };
        auto lip=skin*(lady?vec3(.812f,.499f,.513f):vec3(.807f,.657f,.617f));
        for(float s:{-1.f,1.f}){
            vec3 ear(-6,-16,s*(lady?71.f:76.f));
            rounded(ear,{14,28,11},skin*.943f,count(8,5));
            if(fine){
                rounded(ear+Z*(8.f*s)+2.f*Y,{8,17,4},skin*vec3(.807f,.697f,.637f),7);
                stroke(ear+X*4.f-Z*s*2.f-Y*19.f,ear+Z*13.f*s-X*5.f,
                       ear+X*5.f+Y*16.f+Z*s*4.f,Y,{2,4,2},.83f,skin,5,5);
            }
            if(fine&&lady){
                vec3 lobe=ear-Y*20.f+Z*s*8.f;
                rounded(lobe,{4,4,4},brass,6);
                rod(lobe,lobe-Y*13.f,1,1,brass,5);
                rounded(lobe-Y*15.f,{3.6f,6,4},silk,7);
            }
            if(!fine){
                panel(2,4,false,[&](int i,float t){
                    float y=2*t+i*(1.06f+4.4f*std::sin(3.14159f*t));
                    return Stitch{face(y-2,s*(16+30*t),2.061f),hair};
                });
                panel(2,4,false,[&](int i,float t){
                    float y=14+6*std::sin(t*2.6f)+i*(4.85f-3*t);
                    return Stitch{face(y,s*(12+43*t),2.08f),hair*1.31f};
                });
                continue;
            }
            // The visible part of each iris is clipped by both lids. Dark
            // lash and a tiny highlight keep the expression at a small scale.
            auto eye=[&](float t,float v,float lift){
                float z=s*(15.f+31.f*t);
                float opening=.128f+std::sin(t*3.14159f);
                float y=-1.28f+(lady?2.07f:.932f)*t+.33f*s;
                vec3 p=face(0,z,lift+.9f+.39f*opening);
                p.y=y+opening*v;
                return p;
            };
            panel(2,10,false,[&](int i,float t){
                return Stitch{eye(t,i?4.64f:-3.59f,1.04f),ivory*(i?.688f:.852f)};
            });
            panel(3,8,false,[&](int i,float t){
                float u=t*2-1;
                float v=.489f+.181f*u;
                float edge=std::sqrt(1-u*u+.01f);
                vec3 pupil=eye(v,.65f+(i-1)*4.24f*edge,1.57f);
                return Stitch{pupil,i==0?hair*1.41f:ink*.729f};
            });
            panel(2,11,false,[&](int i,float t){
                return Stitch{eye(t,i?5.71f:3.39f,2.1f),hair*.729f};
            });
            panel(2,8,false,[&](int i,float t){
                vec3 lid=eye(t,i?8.43f:7.45f,.64f);
                return Stitch{lid,mix(lip,skin,.358f)};
            });
            auto glint=eye(.489f+.063f*s,1.4f,2.27f);
            rounded(glint,{.75f,1.06f,1.06f},ivory*.934f,5);
            panel(2,10,false,[&](int i,float t){
                float y=(lady?14.9f:15.8f)+4.216f*std::sin(3.51f*t)-.4f*t+.547f*s;
                float height=(lady?4.08f:6.89f)*(1-t*t*.962f)*(.319f+.681f*smoothstep(0.f,.21f,t));
                return Stitch{face(y+height*i,s*(12+43*t),1.147f),hair*(1+.47f*t)};
            });
            panel(2,4,false,[&](int i,float t){
                float h=-40.f+.89f*std::sin(t*3.14159f)+i*1.233f;
                return Stitch{face(h,s*(5+5*t),1.8f),lip*.787f};
            });
        }
        if(fine){
            panel(4,16,false,[&](int i,float t){
                float u=2*t-1,v=.012f+1-u*u;
                float y=-61.8f+(lady?4.31f:2.04f)*u*u-.52f*u;
                if(i==0)y-=v*(lady?5.21f:4.06f);
                if(i==2)y+=v*1.466f;
                if(i==3)y+=v*(4.895f-1.73f*std::exp(-37*u*u));
                auto color=i==0?mix(lip,skin,.781f):i==1?lip*.756f:i==2?lip*.741f:mix(lip,skin,.323f);
                return Stitch{face(y,(lady?22.f:23.f)*u,i==0||i==3?.55f:1.81f),color};
            });
        }
        else panel(2,6,false,[&](int i,float t){
            float u=2*t-1;
            return Stitch{face(-63+u*u*2.471f+i*(4.07f-2*u*u),21*u,2.107f),lip*.83f};
        });
        coiffure();
        if(photographer||who==3)cap();
        else if(!lady)glasses();
        vec3 pivot=photographer?vec3(75,1567,0):lady?vec3(-2,1575,-12):vec3(-12,1570,4);
        float yaw=who==3?-.074f:who==4?.222f:photographer?0.f:lady?-.126f:.182f;
        float pitch=who==3?-.332f:who==4?-.06f:photographer?-.044f:lady?.003f:.016f;
        vec3 facing(std::cos(yaw),0,std::sin(yaw)),lateral=cross(facing,Y);
        auto transform=[&](vec3 v){
            return facing*(v.x*std::cos(pitch)-v.y*std::sin(pitch))
                +Y*(v.x*std::sin(pitch)+v.y*std::cos(pitch))+lateral*v.z;
        };
        for(auto i=first;i<m.vertices.size();++i){
            auto& v=m.vertices[i];
            v.p=pivot+transform(v.p);
            v.n=transform(v.n);
        }
    }
    void glasses(){
        vec3 metal(.435f,.312f,.196f);
        for(float s:{-1.f,1.f}){
            auto frame=[&](float t){
                auto u=section(t*tau,.426f);
                return vec3(94-5*u.x,-1+16*u.y,s*(34+24*u.x));
            };
            cord(count(22,8),fine?1.53f:2.05f,metal,frame,count(5,3));
            vec3 hinge=frame(0);
            bail(hinge,{-4,8,85*s},{9,4,s*7},1.88f,metal,count(6,2));
            if(fine)rounded(hinge,{2.7f,2.5f,3},brass,5);
        }
        bail({99,2,-10},{99,2,10},{3,6,0},1.49f,metal,count(6,2));
    }
    void coiffure(){
        // Each section runs from the hairline to the crown. A shallow part
        // separates the two sweeps, with short silver locks at the temples.
        int layers=count(photographer?9:12,6),sides=count(photographer?32:42,14);
        const float split=lady?-.573f:.551f;
        auto comb=[&](int i,float t){
            float f=std::max(0.f,float(i-1)/(layers-2));
            float a=t*tau,c=std::cos(a),s=std::sin(a);
            float front=std::max(0.f,c),back=std::max(0.f,-c);
            float parting=std::exp(-66.f*(1-std::cos(a-split)))*front;
            float temple=std::exp(-41.f*(c-.37f)*(c-.37f));
            float line=8+47*c-12*back*back-18*temple+4*std::cos(3*a);
            if(lady)line+=11*parting-17*back-8.6f*std::sin(a*3)*front-8;
            else if(!photographer){
                float nape=smoothstep(.037f,.295f,back)*(1-smoothstep(.498f,.972f,back));
                line+=11*parting-16.7f*front+1.7f*std::sin(a*7)-20*nape+3.9f;
                line+=s*front*15+3.7f*std::cos(5*a+.691f)+1.f;
            }
            auto flow=std::sin(f*3.14159f);
            float crest=(photographer||who==3)?0.f:front*(1-parting*.926f)*(1.f-.181f*s)*flow;
            float y=mix(line,126.85f,1-(1-f)*(1-f));
            float r=std::sqrt(std::max(0.f,1-(y-5)*(y-5)/14884.f));
            float ripple=std::sin(19*a+3.3f*f)+.653f*std::cos(12*a+1.89f*f);
            float trim=(lady?.71f:1.f)*(1-smoothstep(.024f,.442f,f))*(1-smoothstep(.16f,.84f,c));
            float wave=(1+.015f*ripple+.015f*std::cos(5*a-2*f))*(1+.088f*smoothstep(80.f,128.f,y));
            wave*=1-.064f*trim;
            float turn=a+(lady?-.16f:.158f)*flow;
            float d=-10+(c>0?115.f:116.f)*std::cos(turn)*r*wave+9*crest+4*back*trim;
            float ridge=(lady?1.f:-1.f)*s*front*flow;
            vec3 p(d,y+9.f*crest+9.2f*ridge,(lady?90:89)*std::sin(turn)*r*wave);
            if(!photographer)p.z+=(lady?1.f:-1.f)*flow*front*(4+3*ripple);
            if(i==1)p.y+=1.861f*ripple;
            if(i==0)p=mix(p,vec3(-5,4,0),.283f);
            vec3 tint=hair*(.974f+.13f*ripple+.097f*flow-.224f*parting);
            if(who==1){
                float silver=s*s*(1-f)*(1-f)*(.79f+.283f*ripple+.136f*std::sin(8*a-.14f));
                tint=mix(tint,vec3(.621f,.589f,.567f),std::min(silver,1.f));
            }
            return Stitch{p,tint};
        };
        panel(layers,sides,true,comb);
        auto crown=vertex({-10,128,0},Y,hair);
        for(unsigned j=0;j<unsigned(sides);++j){
            unsigned start=crown-unsigned(sides);
            m.indices.insert(m.indices.end(),{crown,start+(j+1)%sides,start+j});
        }
        for(float s:{-1.f,1.f}){
            if(who==1){
                stroke({39,44,s*53},{23,6,84*s},{16,-15,s*71},X,{14,12,2},.592f,hair*1.58f,count(6,3),count(6,4));
                if(fine)stroke({35,45,s*59},{22,17,78*s},{21,-9,s*74},X,{11,9,1},.482f,hair*1.97f,6,5);
            }else stroke({52,44,s*57},{24,5,84*s},{17,-19,s*71},X,{15,14,2},.633f,hair,count(6,3),count(6,4));
        }
        if(photographer)return;
        // A front lock sweeps into the longer side, away from the part.
        float k=lady?1.f:-1.f;
        stroke({82,lady?51.f:53.f,-33*k},{110,50,26*k},{32,17,73*k},
               Y,{3,22,1},.675f,hair*.831f,count(10,5),count(7,5));
        if(fine){
            stroke({79,lady?49.f:53.f,-36*k},{110,47,36*k},{33,20,69*k},
                   Y,{1,6,1},.89f,hair*1.218f,9,5);
            stroke({78,lady?51.f:49.f,-30*k},{77,48,-66*k},{26,8,-73*k},
                   Y,{4,12,1},.788f,hair*.876f,7,6);
        }
        if(!lady)return;
        // A twisted loop of hair at the nape, pinned by a single jade bead.
        rounded({-96,-37,-4},{53,51,56},hair,count(16,8));
        if(!fine)return;
        cord(39,6.2f,hair*1.238f,[&](float f){
            auto q=radial(2.23f*tau*f);
            float r=44-28*f;
            return vec3(-93-52*std::sqrt(1-r*r/2809),-37+r*q.x,-4.f+r*q.y);
        },6);
        rod({-94,-67,61},{-106,5,-71},1.2f,2.7f,brass,6);
        rounded({-106,5,-71},{7,7,7},jade,8);
        for(float s:{-1.f,1.f}){
            stroke({47,26,67*s},{24,-21,87*s},{20,-63+7*s,63*s},X,{6,4,1},.69f,hair,8,5);
            stroke({30,22,71*s},{21,-13,81*s},{28,-41-5*s,74*s},X,{3,2,.51f},.763f,hair*.866f,6,4);
        }
    }
    void cap(){
        vec3 canvas(.134f,.259f,.243f),ribbon(.52f,.593f,.517f);
        if(who==3)canvas=vec3(.654f,.438f,.262f);
        cloth({{{-9,34,0},X*111.f,Z*91.f,canvas*.739f},{{-9,43,0},X*114.f,Z*94.f,canvas*.961f},
               {{-9,89,0},X*102.f,Z*87.f,canvas},{{-9,116,0},X*77.f,Z*73.f,canvas},
               {{-9,132,0},X*39.f,Z*41.f,canvas*.837f},{{-9,135,0},X*12.f,Z*12.f,canvas}},
              count(22,10),.944f);
        rounded({-9,135,0},{9,6,9},canvas*.86f,count(8,5));
        auto visor=[&](float t,float f){
            float u=2*t-1;
            return vec3(mix(68.f,171.f,f)-(43+78*f)*u*u,
                        49+9*f-21*u*u,(82-5*f)*u);
        };
        panel(4,count(18,8),false,[&](int i,float t){
            vec3 p=visor(t,i==0||i==3?0.f:1.f);
            if(i>=2)p.y+=4;
            return Stitch{p,i<2?canvas*.646f:canvas};
        });
        if(fine){
            cord(18,1.63f,ribbon,[&](float t){return visor(t,1)+Y*2.f;},5);
            for(float s:{-1.f,1.f}){
                stroke({87,52,s*50},{76,127,s*47},{0,136,0},X,{1.3f,2,1},.816f,canvas*.76f,7,4);
                rounded({57,93,66*s},{3,4,4},ribbon*.724f,6);
            }
            // Embroidered twin peaks on the crown.
            for(float s:{-1.f,1.f}){
                vec3 high(93,99,7*s);
                rod(high,{101,76,23*s},2,2.6f,ivory,5);
                rod(high,{101,78,-7*s},2,2.6f,ivory,5);
            }
        }
    }
    vec3 wrist(float s)const{
        if(who==3)return s>0?vec3(214,1177,123):vec3(257,1082,-172);
        if(photographer)return s>0?vec3(182,1490,111):vec3(254,1462,-28);
        if(lady)return s>0?vec3(129,1167,220):vec3(-22,843,-237);
        return s>0?vec3(-236,910,28):vec3(-261,960,-82);
    }
    vec3 elbow(float s)const{
        if(who==3)return s>0?vec3(30,1074,252):vec3(3,1073,-224);
        if(photographer)return s>0?vec3(242,1324,299):vec3(247,1263,-174);
        if(lady)return s>0?vec3(-110,1116,237):vec3(-50,1079,-221);
        return s>0?vec3(-184,1071,196):vec3(-214,1117,-219);
    }
    void sleeve(float s){
        wear(7);
        // Round the elbow with a constant-radius bend. Cross-sections are
        // normal to the arm, so even the camera pose has no exposed joints.
        auto sh=shoulder(s),el=elbow(s),wr=wrist(s);
        vec3 a=normalize(el-sh),b=normalize(wr-el),axis=normalize(cross(a,b));
        float size=lady?.855f:photographer?.966f:.936f;
        float radius=72*size;
        vec3 pivot=el+radius*(cross(axis,a)-a*(length(cross(a,b))/(1+dot(a,b))));
        auto bend=[&](vec3 d){return pivot-radius*cross(axis,d);};
        vec3 upper=bend(a),lower=bend(b);
        std::vector<Ring> arm;
        auto span=[&](vec3 p,vec3 d,float r,float dye,float flatten=1.f){
            arm.push_back({p,cross(axis,d)*(r*size*flatten),-axis*(r*size),coat*dye});
        };
        span(sh-a*51.f-Z*(s*44.f),a,1,.913f);
        span(sh-a*43.f-Z*(s*23.f),a,48,.968f);
        if(fine)span(sh-a*26.f-Z*(s*9.f),a,62,.981f);
        span(sh,a,69,1.013f);
        if(fine)span(mix(sh,upper,.226f),a,74,.986f);
        span(mix(sh,upper,.677f),a,64,.967f);
        if(fine){
            span(mix(sh,upper,.775f),a,66,.989f);
            span(mix(sh,upper,.869f),a,61,.853f);
        }
        span(upper,a,62,.949f);
        int bends=count(dot(a,b)>.75f?2:7,2);
        for(int j=1;j<bends;++j){
            float t=float(j)/bends;
            auto d=normalize(mix(a,b,t));
            span(bend(d),d,59.f+2.f*std::sin(t*12),j%2?.959f:.923f);
        }
        span(lower,b,58,.926f);
        if(fine){
            span(mix(lower,wr,.137f),b,54,.847f);
            span(mix(lower,wr,.217f),b,58,1.032f);
        }
        span(mix(lower,wr,.439f),b,54,.986f);
        if(fine)span(mix(lower,wr,.679f),b,50,.967f);
        span(wr-38.f*b,b,lady?55.f:49.f,.911f);
        if(fine){
            span(wr-32.f*b,b,lady?55.f:48.f,.842f);
            span(wr-24.f*b,b,lady?57.f:45.f,.981f);
        }
        span(wr-4.f*b,b,lady?57.f:44.f,.947f);
        span(wr-3.f*b,b,27,.613f);
        panel(int(arm.size()),count(14,8),true,[&](int i,float t){
            auto& r=arm[i];
            float u=float(i)/(arm.size()-1);
            float h=std::sin(u*3.14159f);
            vec2 v=section(tau*t,.206f*h);
            float pinch=.034f*std::sin(3*tau*t+22*u)*h;
            float wrinkle=std::exp(-41.f*(u-.686f)*(u-.686f));
            pinch+=wrinkle*.045f*std::cos(t*tau+43*u);
            vec3 p=r.center+(v.x*r.a+v.y*r.b)*(1+pinch);
            p+=mix(a,b,u)*((4*h+5*wrinkle)*std::sin(t*tau-u*11.5f));
            return Stitch{p,r.pigment*(1+1.551f*pinch)};
        });
        if(fine){
            vec3 end=wr-b*16.f;
            vec3 outside=normalize(Z*s-b*dot(b,Z*s));
            wear(3);
            if(lady)rod(wr-b*20.f,wr-b*14.f,51,51,jade,15);
            else rod(end+outside*42.f,end+outside*48.f,6.5f,6.5f,ink,7);
        }
        wear(3);
        rod(wr-b*36.f,wr+b*9.f,34*size,29*size,skin*.887f,count(11,6));
    }
    void digit(vec3 a,vec3 b,vec3 c,float r=8.f){
        if(!fine)return;
        vec3 d=normalize(c-a);
        auto axis=abs(d.y)>.87f?X:Y;
        stroke(a,b,c,axis,{r*1.124f,r,r*.73f},.957f,skin,5,6);
        rounded(c,{r*.706f,r*.72f,r*.718f},skin*.971f,5);
    }
    // Palm broadens from the sleeve to the knuckles. The thumb has its
    // own path and the supporting hand is rotated under the lens.
    void palm(float s,vec3 knuckles,vec3 wide,float width){
        vec3 a=wrist(s),d=normalize(knuckles-a);
        vec3 q=normalize(cross(d,wide)),w=cross(q,d);
        cloth({{a-d*9.f,w*29.f,q*19.f,skin*.902f},
               {mix(a,knuckles,.48f),w*(width*.957f),q*21.f,skin*.996f},
               {knuckles,w*width,q*16.f,skin},
               {knuckles+d*9.f,w*(width*.902f),q*13.f,skin*.922f}
            },count(10,6),.738f);
    }
    void camera(){
        wear(3);
        auto rubber=vec3(.083f,.086f,.094f),graphite=vec3(.172f,.18f,.193f),
             nickel=vec3(.668f,.674f,.631f),blue=vec3(.088f,.256f,.307f);
        // Viewfinder on the right eye. The thumb reaches back beside the
        // finder, with the forefinger lying over the raised shutter release.
        palm(1,{239,1536,109},Y,35);
        palm(-1,{310,1477,21},X,38);
        if(fine){
            for(int j=0;j<4;++j){
                float y=1508.f+16*j;
                if(j<3)digit({248-6.f*j,y,106},{271,y+3,96},{250,y,72},7.9f);
                else digit({218,1560,105},{248,1583,103},{239,1573,80},8.3f);
                float x=293.f+16*j;
                digit({x,1482,23-5.f*j},{x+12,1480,59},{x+8,1517-3.f*j,68-2.f*j},7.8f);
            }
            digit({201,1519,106},{176,1527,89},{182,1552,71},9.9f);
            digit({275,1471,-13},{270,1498,-34},{278,1536,-25},9.9f);
        }else{
            rounded({246,1534,89},{17,34,23},skin,6);
            rounded({316,1493,46},{32,17,21},skin,6);
        }
        box({210,1530,23},23.f*X,37.f*Y,70.f*Z,rubber);
        box({211,1562,23},23.f*X,7.f*Y,71.f*Z,nickel);
        box({220,1530,82},29.f*X,36.f*Y,15.f*Z,graphite);
        box({211,1572,29},24.f*X,10.f*Y,22.f*Z,graphite);
        box({181,1564,29},11.f*X,13.f*Y,18.f*Z,rubber);
        if(fine){
            box({186,1530,11},3.f*X,24.f*Y,44.f*Z,graphite);
            box({182,1530,11},2.f*X,21.f*Y,41.f*Z,blue*.593f);
            box({213,1583,29},9.f*X,1.8f*Y,13.f*Z,nickel);
            for(float z:{-29.f,65.f}){
                rod({204,1569,z},{204,1577,z},12,12,rubber,12);
                rod({204,1577,z},{204,1579,z},10,10,graphite,12);
                box({204,1579,z+6},1.f*X,1.f*Y,3.f*Z,ivory);
            }
            rod({239,1566,80},{239,1573,80},7,6,nickel,10);
            rod({232,1552,-29},{236,1552,-29},5,5,vec3(.785f,.164f,.121f),9);
        }
        // A stepped barrel with focus and zoom rings. The nested deep glass
        // surface and annular lip leave an opening under the lens hood.
        auto lens=[](float x){return vec3(x,1530,22);};
        if(fine){
            cloth({{lens(229),Y*39.f,Z*39.f,nickel},{lens(243),Y*41.f,Z*41.f,graphite},
                {lens(248),Y*45.f,Z*45.f,rubber},{lens(281),Y*46.f,Z*46.f,graphite},
                {lens(285),Y*44.f,Z*44.f,rubber},{lens(299),Y*44.f,Z*44.f,rubber},
                {lens(303),Y*46.f,Z*46.f,graphite},{lens(337),Y*46.f,Z*46.f,rubber},
                {lens(342),Y*45.f,Z*45.f,graphite},{lens(344),Y*45.f,Z*45.f,brass},
                {lens(348),Y*45.f,Z*45.f,rubber},{lens(363),Y*46.f,Z*46.f,graphite},
                {lens(397),Y*52.f,Z*52.f,rubber},{lens(397),Y*49.f,Z*49.f,graphite},
                {lens(366),Y*42.f,Z*42.f,rubber},{lens(366),Y*36.f,Z*36.f,ink},
                {lens(361),Y*34.f,Z*34.f,blue},{lens(366),Y*27.f,Z*27.f,blue*.662f},
                {lens(369),Y*19.f,Z*19.f,rubber},{lens(370),Y*7.f,Z*7.f,ink*.592f}
            },24);
            for(int i=0;i<24;++i){
                auto p=radial(tau*i/24);
                vec3 rim=p.x*Y+p.y*Z;
                box(lens(321)+46.f*rim,X*14.f,rim*.747f,cross(X,rim)*2.71f,graphite*.79f);
            }
            rounded(lens(369)+Y*16.f-Z*15.f,{3,7,5},vec3(.412f,.629f,.762f),8);
            rounded(lens(370)+Y*21.f-Z*7.f,{2,2,2},ivory,6);
        }else{
            rod(lens(228),lens(397),42,51,rubber,10);
            rod(lens(397),lens(398),33,32,blue*.803f,9);
        }
    }
    void cameraBag(){
        wear(1);
        const vec3 canvas(.179f,.299f,.264f),web(.129f,.153f,.147f),suede(.622f,.342f,.184f);
        weave({{{-223,899,0},52,121,.68f},{{-239,918,0},79,144,.847f},{{-245,949,0},85,151,1},
               {{-229,1182,0},86,149,.962f},{{-215,1264,0},86,144,.918f,7,true},
               {{-193,1318,0},78,140,.982f},{{-171,1361,0},59,120,.943f},
               {{-161,1373,0},38,93,.848f,0,true}},count(16,8),canvas,.821f,.01f,true);
        weave({{{-292,1149,0},25,121,.754f},{{-289,1163,0},31,134,1},
               {{-264,1297,0},36,137,1.068f},{{-214,1357,0},48,130,.974f},
               {{-177,1377,0},49,99,1.016f}},count(16,8),canvas,.846f,0,true);
        if(fine){
            bail({-156,1367,-51},{-156,1367,51},{9,47,0},8.1f,web,8);
            weave({{{-317,957,0},19,103,.676f},{{-322,965,0},25,116,.862f},{{-322,1079,0},24,112,.953f},
                   {{-319,1094,0},21,108,1},{{-317,1100,0},14,92,.789f}},14,canvas,.872f,0,true);
            bail({-343,1083,-89},{-343,1083,89},{-4,-4,0},2.89f,web,10);
            box({-346,1070,76},3.f*X,14.f*Y,4.f*Z,brass);
            box({-316,1241,0},X*6.f-Y*1.f,Y*14.f+X*2.66f,Z*34.f,suede);
            for(float s:{-1.f,1.f}){
                vec3 a(-324,1247,s*6),b(-328,1237,s*16);
                rod(a,b,1.4f,1.55f,suede*.482f,5);
                rod(a,b-Z*(22*s),1.4f,1.55f,suede*.482f,5);
            }
        }
        for(float s:{-1.f,1.f}){
            auto z=s*Z;
            // The webbing crosses the shoulder and returns under the arm.
            cloth({
                {{-163,1326,92*s},Y*15.f,z*29.f,web},
                {{-75,1401,102*s},Y*17.f,z*30.f,web},
                {{27,1418,105*s},(Y+X*.2f)*14.f,z*32.f,canvas},
                {{84+5*s,1401,103*s},(X+Y)*11.f,z*29.f,web},
                {{110+5*s,1365,103*s},(X+Y*.6f)*14.f,z*29.f-X*9.f,web},
                {{113+6*s,1313,104*s},(X+z*.3f)*14.f,z*29.f-X*11.f,web},
                {{108+6*s,1226,107*s},(X+z*.43f)*14.f,z*27.f-X*13.f,web},
                {{97+5*s,1170,121*s},(X+z*.58f)*13.f,z*22.f-X*14.f,web},
                {{78+5*s,1112,147*s},(X+z*.82f)*11.f,z*13.f-X*16.f+Y*4.f,web},
                {{38+5*s,1066,161*s},z*8.f+X*4.f,Y*14.f-X*8.f,web},
                {{-66,1022,175*s},z*7.f,Y*13.f,web},
                {{-192,981,136*s},z*9.f,Y*15.f,web}
            },count(9,5),.541f);
            if(!fine)continue;
            box({-315,1218,s*83},X*5.f,Y*68.f+X*11.f,Z*10.f,suede);
            box({-322,1129,s*83},X*7.f,Y*29.f,Z*10.f,suede*.823f);
            box({-328,1155,s*83},X*6.f,Y*16.f,Z*15.f,brass);
            box({-332,1155,s*83},X*3.f,Y*9.f,Z*9.f,suede);
            vec3 normal=normalize(X+z*.581f),tangent=normalize(z-X*.581f);
            vec3 buckle(105+5*s,1176,s*124);
            box(buckle,normal*11.f,Y*17.f,tangent*32.f,ink);
            box(buckle+normal*11.f,normal*3.f,Y*9.f,tangent*19.f,canvas);
            box({-256,975,148*s},X*51.f,Y*34.f,Z*8.f,canvas*.896f);
            box({-256,1005,150*s},X*53.f,Y*6.f,Z*8.f,web);
        }
    }
    void guidebook(){
        wear(3);
        // The left hand cups the other wrist. The book hangs by the upper
        // margin of the cover and tilts slightly outward under its weight.
        palm(1,{-259,865,-22},Z,39);
        palm(-1,{-269,935,-8},Y,34);
        if(fine){
            for(int j=0;j<4;++j){
                float u=j*16.f;
                digit({-261,871,8-u},{-267,843,5-u},{-256,819+abs(1-j)*6.f,-u},7.91f);
                digit({-267,913+u,-14},{-286,903+u*.856f,37},{-257,902+u*.826f,50},7.89f);
            }
            digit({-237,903,3},{-207,873,-15},{-225,850,-40},10);
            digit({-263,963,-46},{-222,961,-28},{-219,938,0},10);
        }else{
            rounded({-259,841,-23},{15,25,36},skin,6);
            rounded({-258,934,22},{21,30,22},skin,6);
        }
        vec3 h=normalize(vec3(.084f,1,-.232f)),w=normalize(cross(X,h)),d=cross(h,w);
        vec3 origin(-244,767,-2),binding(.169f,.327f,.319f),paper(.914f,.843f,.682f);
        auto page=[&](float x,float y,float z){return origin+d*x+h*y+w*z;};
        box(origin,d*10.f,h*100.f,w*70.f,paper);
        for(float s:{-1.f,1.f})box(origin+s*d*11.f,d*1.7f,h*103.f,w*73.f,binding);
        box(origin+w*68.f,d*12.f,h*103.f,w*7.f,binding*.83f);
        if(!fine)return;
        // Thread binding, a narrow silk label, a red seal and a wash of hills.
        for(int i=0;i<6;++i){
            float y=-87.f+i*34;
            rod(page(-13,y,55),page(-13,y,74),1.6f,1.6f,ivory,5);
            rod(page(-13,y,74),page(13,y,74),1.6f,1.6f,ivory,5);
        }
        rod(page(-13,-88,55),page(-13,84,55),1.38f,1.38f,ivory,5);
        box(page(-13,29,-43),d*.58f,h*49.f,w*12.f,paper);
        box(page(-13,-77,-48),d*.67f,h*6.f,w*6.f,vec3(.847f,.312f,.154f));
        for(int j=0;j<3;++j)panel(2,18,false,[&](int i,float t){
            float z=123*t-70;
            float y=-24-14*j+11*std::sin(t*9+j*2.f)+4*std::cos(t*16+j*1.4f);
            return Stitch{page(-13.5f-.23f*j,i?y:-94.f,z),mix(silk,binding,.338f+j*.243f)};
        });
    }
    void satchel(){
        wear(3);
        palm(-1,{-6,778,-267},X,34);
        if(fine){
            for(int j=0;j<4;++j){
                float x=-29+j*15.f;
                digit({x,782,-269},{x+2,732,-271},{x,745,-236},7.48f);
            }
            digit({9,805,-245},{34,787,-228},{21,755,-237},9);
        }else rounded({-6,758,-252},{33,19,21},skin,6);
        const vec3 leather(.548f,.269f,.155f),tan(.704f,.404f,.203f);
        weave({{{-8,496,-268},98,39,.679f},{{-8,508,-268},118,44,1},
               {{-8,562,-265},126,44,1},{{-8,634,-262},106,39,.938f},
               {{-8,646,-262},93,32,.83f,0,true}},count(16,8),leather,.738f,0,true);
        bail({-87,636,-264},{71,636,-264},{0,121,10},8,leather,count(12,5));
        if(fine){
            weave({{{-8,558,-300},101,13,.848f},{{-8,573,-300},118,15,1},
                   {{-8,635,-293},109,14,1},{{-8,649,-269},92,32,.958f}},12,tan,.741f,0,true);
            box({-8,569,-314},X*18.f,Y*11.f,Z*4.f,brass);
            rod({-8,569,-316},{-8,569,-323},7,6,chestnut,8);
            for(float x:{-87.f,71.f})rod({x,643,-268},{x,654,-268},10,10,brass,7);
        }
    }
    void handle(vec3 grip,vec3 a){
        wear(3);
        // The hand and the runner share this point. A shallow cant carries
        // the crown towards the middle of the shoulders, clear of the hair.
        const vec3 u=normalize(cross(a,Z)),v=cross(u,a);
        auto shaft=[&](float h){return grip+a*h;};
        cloth({
            {wrist(1)-u*8.f,a*26.f,v*17.f,skin*.871f},
            {wrist(1)+u*18.f+a*4.f,a*30.f,v*19.f,skin*.986f},
            {shaft(-5)-u*17.f+v*20.f,a*34.f,v*17.f,skin},
            {shaft(-2)+u*4.f+v*19.f,a*31.f,v*13.f,skin},
            {shaft(-2)+u*12.f+v*19.f,a*23.f,v*8.f,skin*.94f}
        },count(11,6),.931f);
        if(fine){
            for(int j=0;j<4;++j){
                auto p=shaft(j*15.2f-25.f);
                float curl=j==0?0.f:std::sin(j*.862f);
                digit(p+u*(2.f+2*curl)+v*20.f,p+u*(33.f+4*curl)+v*14.f+a*(3-j*1.f),
                      p+u*(13-5*curl)-v*14.f-a*(3-j*.91f),j==0?6.95f:8.23f);
            }
            stroke(shaft(-6)-u*42.f+v*17.f,shaft(17)-u*28.f-v*8.f,
                   shaft(22)-u*21.f-v*14.f,a,{15,20,9},.837f,skin*.986f,4,6);
            digit(shaft(16)-u*28.f-v*7.f,shaft(30)-u*21.f-v*24.f,shaft(25)-v*17.f+u*4.f,9.88f);
        }else rounded(grip+u*11.f,{19,32,19},skin,6);
    }
    void parasol(){
        const vec3 grip(185,1190,191),a=normalize(vec3(-.238f,1,-.188f));
        const vec3 u=normalize(cross(a,Z)),v=cross(u,a);
        auto shaft=[&](float h){return grip+a*h;};
        handle(grip,a);
        wear(4);
        const vec3 lacquer(.541f,.155f,.091f),bamboo(.744f,.435f,.212f),
                   paper(.921f,.254f,.176f),gilt(.998f,.764f,.401f);
        rod(shaft(-153),shaft(849),10,7,bamboo,count(12,7));
        rod(shaft(-153),shaft(59),14,12,lacquer,count(12,7));
        rod(shaft(771),shaft(836),22,18,lacquer,count(10,6));
        if(fine){
            for(float h:{-151.f,-64.f,57.f,591.f,834.f})rod(shaft(h-3),shaft(h+3),15,15,brass,9);
            rod(shaft(566),shaft(636),17,20,bamboo,12);
            rod(shaft(567),shaft(582),19,19,lacquer,12);
            auto knot=shaft(-146)-u*11.f;
            bail(knot,knot-10.f*u-11.f*v,-58.f*Y-27.f*u,2.2f,lacquer,9);
        }
        constexpr int ribs=28;
        int sectors=count(ribs*2,ribs);
        auto paperPoint=[&](float t,float f){
            float r=512*f;
            float pleat=.5f-.5f*std::cos(t*tau*ribs);
            vec2 rad=radial(t*tau);
            float depth=117*f+63*f*f+pleat*4.4f*f;
            return shaft(817-depth)+(rad.x*u+rad.y*v)*(r*(1-.006f*pleat));
        };
        constexpr float rings[]={.034f,.105f,.162f,.357f,.591f,.742f,.813f,.832f,.851f,.946f,.961f,.986f,1.f};
        constexpr int distant[]={0,2,5,9,12};
        panel(count(13,5),sectors,true,[&](int i,float t){
            int k=fine?i:distant[i];
            auto c=k==0||k==1||k==11?lacquer:k==7||k==12?gilt:k==10?mix(gilt,paper,.62f):paper;
            float fold=std::cos(t*tau*ribs);
            if(!fine)c=(k==0?lacquer:k==12?mix(lacquer,gilt,.37f):paper);
            return Stitch{paperPoint(t,rings[k]),c*(.941f+.051f*fold+.026f*std::cos(5*t*tau))};
        });
        if(!fine){
            for(int j=0;j<ribs;j+=2){
                float t=float(j)/ribs;
                vec3 seam=normalize(cross(a,paperPoint(t,1)-grip))*3.f;
                vec3 foot=shaft(595);
                auto stem=paperPoint(t,.591f)-a*3.1f;
                face(foot-seam,foot+seam,stem+seam,stem-seam,bamboo);
                auto outer=paperPoint(t,1)-a*3.1f;
                face(stem-seam,stem+seam,outer+seam,outer-seam,bamboo);
            }
            return;
        }
        for(int j=0;j<ribs;++j){
            float t=float(j)/ribs;
            cord(4,3.24f,bamboo,[&](float f){
                return paperPoint(t,.032f+f*.989f)-2.8f*a;
            },4);
            cord(1,2.76f,bamboo,[&](float f){
                return mix(shaft(595),paperPoint(t,.422f)-a*4.f,f);
            },4);
            if(j%2==0)rod(paperPoint(t,.968f)-2.f*a,paperPoint(t,1.022f)-3.f*a,4.21f,3.39f,lacquer,4);
        }
        cord(56,3.53f,lacquer,[&](float t){return paperPoint(t,1);},4);
        // One flowering branch across the canopy. In the unfolded sheet the
        // two coordinates are forward and sideways distances from its centre.
        auto paint=[&](vec2 q,float lift){
            float angle=std::atan2(q.y,q.x)/tau;
            return paperPoint(angle,length(q)/512)+a*lift;
        };
        auto branch=[&](vec2 start,vec2 control,vec2 tip,float width){
            panel(2,9,false,[&](int i,float t){
                vec2 tangent=normalize(mix(control-start,tip-control,t));
                vec2 center=mix(mix(start,control,t),mix(control,tip,t),t);
                vec2 q=center+perpendicular(tangent)*((i-.5f)*width*(1-.923f*t));
                return Stitch{paint(q,3.68f),lacquer*.81f};
            });
        };
        branch({-408,117},{-223,362},{116,312},12);
        branch({-317,207},{-219,207},{-86,112},7);
        branch({-194,274},{-142,347},{-29,387},5);
        branch({-56,307},{84,277},{164,217},6);
        for(vec2 q:{vec2(-306,215),vec2(-219,192),vec2(-160,162),vec2(-119,135),vec2(-131,331),
                    vec2(-77,370),vec2(-46,308),vec2(18,314),vec2(69,313),vec2(102,268),vec2(164,217)}){
            float angle=.29f*q.x;
            float size=13.f+6.f*std::sin(q.y);
            auto root=vertex(paint(q,5.f),a,gilt);
            for(int j=0;j<20;j++){
                float theta=tau*j/20.f;
                float r=size*(.79f+.226f*std::sin(5*theta));
                vec2 edge=q+r*radial(theta+angle);
                vertex(paint(edge,5.f),a,ivory*.986f);
            }
            for(unsigned j=0;j<20;++j)m.indices.insert(m.indices.end(),{root,root+1+(j+1)%20,root+1+j});
        }
    }
#include "Sketchers.inl"
    Mesh finish(){
        lower();
        if(lady)skirt();
        jacket();
        portrait();
        for(float s:{-1.f,1.f})sleeve(s);
        if(photographer){camera();cameraBag();}
        else if(who==3)sketch();
        else if(who==4){satchel();fan();}
        else if(lady){satchel();parasol();}
        else guidebook();
        float k=photographer?.001036f:lady?.000961f:.000991f;
        for(auto& v:m.vertices){
            v.p*=k;
            v.color=clamp(v.color,vec3(0),vec3(1));
        }
        // All panels keep the winding of their normals, including mirrored
        // trim on the opposite sleeve and the cylindrical shafts.
        for(size_t i=0;i<m.indices.size();i+=3){
            auto& a=m.vertices[m.indices[i]];
            auto& b=m.vertices[m.indices[i+1]];
            auto& c=m.vertices[m.indices[i+2]];
            if(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0)std::swap(m.indices[i+1],m.indices[i+2]);
        }
        return std::move(m);
    }
};
Mesh observer(int type,bool detail){return LakesideFigure(type,detail).finish();}
