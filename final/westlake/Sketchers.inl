    // Seated on the palm, the long edge of the block is parallel to Z.
    // Keep the pencil and the page in one coordinate frame. The shaft is
    // animated around a point near the middle finger with its tip on paper.
    void sketch(){
        wear(3);
        const vec3 upPage=normalize(vec3(.727f,.686f,0)),n=cross(Z,upPage);
        auto page=[&](float x,float y,float z=0.f){
            return vec3(332,1178,-20)+x*Z+y*upPage+z*n;
        };
        auto wood=vec3(.652f,.435f,.267f),paper=vec3(.971f,.932f,.834f);
        box(page(0,0,-8.75f),Z*135.f,upPage*102.f,n*2.25f,wood);
        box(page(0,0,-3.25f),Z*128.f,upPage*95.f,n*3.25f,paper);
        if(fine){
            for(int j=-6;j<=6;++j){
                auto origin=page(j*18.f,93,-6);
                cord(12,1.2f,ink,[&](float t){
                    return origin+upPage*(13.f*std::cos((t-.5f)*4.1f))+n*(9.5f*std::sin((t-.5f)*4.1f));
                },5);
                rod(page(j*18.f,87,.2f),page(j*18.f,87,-.2f),2.36f,2.36f,ink,6);
            }
            vec3 line=vec3(.221f,.251f,.265f);
            auto mark=[&](float a,float b,float c,float d,float w=1.f){
                rod(page(a,b,.24f),page(c,d,.24f),w,.73f*w,line,4);
            };
            // One bend of the causeway and an offset pagoda. Real tapered
            // strokes read at grazing incidence, too.
            vec2 p(-109,3);
            for(vec2 q:{vec2(-89,6),vec2(-77,20),vec2(-63,17),vec2(-41,27),vec2(-15,18),
                        vec2(-5,7),vec2(31,10),vec2(53,-8),vec2(83,3),vec2(91,-4),vec2(111,2)}){
                mark(p.x,p.y,q.x,q.y,.91f);
                p=q;
            }
            for(int j=0;j<5;++j){
                float h=21+7*j,w=10-j*.97f;
                mark(-33-w,h,-33,h+3,1.35f);
                mark(-33+w,h,-33,h+3,1.13f);
                for(float s:{-1.f,1.f})mark(-33+s*.57f*w,h,-33+s*.62f*w,h-4);
            }
            mark(-33,51,-33,64,1.55f);
            mark(-92,-37,-21,-17,1.83f);
            mark(-21,-17,36,-14,1.5f);
            mark(36,-14,105,-33,1.73f);
            mark(-100,-41,-13,-39,1.63f);
            mark(105,-39,27,-39,1.63f);
            for(int j=0;j<14;++j){
                float a=j*3.14159f/14,b=(j+1)*3.14159f/14;
                mark(7+20*std::cos(a),-39+16*std::sin(a),7+20*std::cos(b),-39+16*std::sin(b),1.32f);
            }
            for(int j=0;j<11;++j){
                float z=-94+j*17.f,h=-47-8*(j%4);
                mark(z,h,z+(j%3+1)*8,h+.8f,.88f);
            }
            box(page(96,53,.30f),Z*4.f,upPage*9.f,.3f*n,vec3(.746f,.215f,.123f));
        }
        palm(-1,page(-98,-46,-22),Z,34);
        palm(1,{268,1207,70},Y,37);
        auto lead=page(37,0,.17f);
        auto pen=[&](float t){return lead+normalize(n+.26f*upPage+.764f*Z)*t;};
        if(fine){
            for(int j=0;j<4;++j){
                float z=-122+16*j;
                digit(page(z,-46,-24),page(z,-14,-28),page(z+5,8,-17),7.85f);
            }
            digit({232,1102,-164},page(-139,-58,16),page(-107,-29,7),10);
            digit({259,1227,81},pen(69)+Y*7.f,pen(45)-Y*3.f,8.62f);
            digit({273,1216,61},pen(55)+Z*17.f,pen(37)-Y*9.f);
            digit({269,1200,68},pen(45)+Z*13.f-Y*21.f,pen(42)-Y*19.f,7.56f);
            digit({259,1186,72},{292,1170,70},{299,1175,49},6.95f);
            digit({252,1210,68},{250,1225,32},pen(51)-Z*10.f,10);
        }else{
            rounded(page(-94,-17,-24),{20,21,32},skin,6);
            rounded(pen(56),{20,23,20},skin,6);
        }
        wear(8);
        rod(pen(0),pen(5),.8f,1.9f,ink,5);
        rod(pen(5),pen(16),1.9f,4.8f,wood*1.18f,6);
        rod(pen(16),pen(159),4.8f,4.8f,vec3(.146f,.327f,.313f),6);
        rod(pen(159),pen(168),5,5,brass,7);
        rod(pen(168),pen(174),4,4,chestnut,7);
        wear(3);
        // Oilcloth portfolio with two shoulder straps and a brass clasp.
        vec3 canvas(.267f,.338f,.273f);
        weave({{{-245,908,12},43,122,.49f},{{-254,942,12},78,152,.91f},
               {{-251,1206,10},76,148,1},{{-241,1309,7},62,141,.91f},
               {{-216,1342,5},31,90,.72f}},count(20,8),canvas,.644f,0,true);
        weave({{{-308,1117,9},33,143,.69f},{{-306,1141,9},36,149,.97f},
               {{-292,1295,8},28,150,1.06f},{{-242,1333,5},56,121,.96f},
               {{-212,1348,5},39,100,.90f}},count(18,8),canvas,.719f,0,true);
        box({-341,1136,9},X*3.f,Y*22.f,Z*14.f,chestnut);
        box({-345,1139,9},X*2.f,Y*9.f,Z*17.f,brass);
        for(float s:{-1.f,1.f}){
            vec3 high(-60,1404,108*s),front(55,1251,105*s);
            stroke({-208,1293,107*s},{-175,1426,115*s},high,Z,{16,23,21},.291f,chestnut,count(9,3),count(6,4));
            stroke(high,{48,1392,101*s},front,Z,{21,23,19},.291f,chestnut,count(11,4),count(6,4));
            stroke(front,{50,1012,164*s},{-233,1013,127*s},Z,{19,17,15},.319f,chestnut,count(10,4),count(6,4));
        }
    }
    void fan(){
        const vec3 grip(185,1190,191),a=normalize(vec3(.102f,1,-.548f));
        const vec3 u=normalize(cross(a,Z)),v=cross(u,a);
        handle(grip,a);
        wear(4);
        const vec3 wood(.607f,.332f,.136f),paper(.972f,.895f,.683f),dusk(.132f,.439f,.531f);
        constexpr int ribs=17;
        auto blade=[&](float t,float r,float lift=0.f){
            float rad=2.213f*(t-.5f);
            vec3 dir=a*std::cos(rad)+v*std::sin(rad);
            return grip-27.f*a+r*dir+lift*u;
        };
        auto base=grip-27.f*a;
        rod(base-a*27.f,base+a*64.f,12,8,chestnut,count(12,6));
        rod(base-u*14.f,base+u*16.f,7,7,brass,count(10,6));
        for(int i=0;i<ribs;i+=count(1,2)){
            float t=float(i)/(ribs-1);
            bool edge=i==0||i+1==ribs;
            rod(base,blade(t,edge?297.f:161.f,4.f),edge?5.f:2.17f,edge?3.94f:2.29f,edge?chestnut:wood,count(6,4));
        }
        // Each pleat has its own mountain ridge. A narrow gilded line
        // follows the creased rim. Both sides are seen when the wrist turns.
        panel(9,2*(ribs-1),false,[&](int i,float t){
            float hill=std::sin(19*t)+.917f*std::cos(40*t)+.477f*std::sin(63*t);
            float snow=std::cos(21*t)+.677f*std::cos(33*t)+.327f*std::sin(70*t);
            float band[]={140,146,174+9*hill,207+15*hill,211+15*hill,243+12*snow,283,286,293};
            vec3 cold[]={chestnut,wood,dusk*.79f,dusk*1.22f,mix(dusk,paper,.48f),
                         mix(paper,dusk,.11f),paper,brass,chestnut};
            int j=int(t*(2*ribs-2)+.5f);
            float pleat=j%2?-.018f:.018f;
            return Stitch{blade(t,band[i],band[i]*pleat),cold[i]*(j%2?.879f:1.f)};
        });
        if(!fine)return;
        vec3 silk(.612f,.142f,.095f);
        for(int i=1;i<ribs-1;++i){
            float t=float(i)/(ribs-1);
            rod(blade(t,144,2.88f),blade(t,272,5.39f),1.21f,.747f,wood,5);
        }
        vec3 knot=base-a*73.f+u*6.f;
        bail(base-24.f*a,knot,-v*9.f-u*4.f,2.28f,silk,11);
        rounded(knot,{6,9,6},brass,7);
        auto drop=knot-63.f*Y;
        cloth({{knot,X*5.f,Z*5.f,silk*.73f},{knot-Y*14.f,X*9.f,Z*8.f,silk},
               {drop,X*14.f,Z*12.f,silk*1.13f}},13);
        for(int j=0;j<11;++j){
            auto p=drop+vec3(12*std::cos(j*2.4f),0,10*std::sin(j*2.4f));
            rod(p,p-vec3(2,7.f+j%6,1),2.3f,1.4f,silk,4);
        }
    }
