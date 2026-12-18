// Distinct ways of training avenue trees. Coordinates are metres from an
// existing root. The first knot sets the top of the whitewashed cuff, and
// the index on each limb is its junction with the leader. Long scaffold
// limbs on the causeway bend across the road above the walking clearance.
// At Liulang the willow leaders stand up much straighter, with a high,
// relatively transparent veil of young switches between the outer rows.
namespace avenue {
enum Habit {Spire,Crook,Fork,Arch,Shawl,Snow,Blush,Green,Count};
struct Arm { int knot; vec3 elbow,tip; };
struct Tree {
    unsigned seed;
    float girth;
    std::array<vec3,7> leader;
    std::array<Arm,5> side;
};
constexpr Tree forms[Count]={
    {684115,.129f, // An upright pole with a kink just below the first fork
     {{{.071,1.132,-.038},{.074,2.14,-.13},{.245,3.235,-.21},{.173,3.972,.043},
       {.465,5.27,-.37},{.361,6.58,-.17},{.683,8.09,-.635}}},
     {{{2,{-.498,4.04,-.62},{-.851,6.71,-1.11}},
       {3,{.383,5.22,.57},{1.17,6.93,1.17}},
       {4,{1.395,6.12,-.68},{1.691,7.51,-.64}},
       {4,{-.634,6.51,.03},{-.97,7.56,.891}},
       {5,{.055,7.49,-1.36},{-.438,8.01,-1.71}}}}},
    {931388,.121f,
     {{{-.123,1.017,.061},{-.269,2.04,.11},{-.314,2.78,.174},{-.454,3.74,-.073},
       {-.035,4.94,-.362},{-.241,5.858,-.21},{-.819,7.14,-.373}}},
     {{{2,{.183,4.549,.56},{1.031,5.915,1.19}},
       {3,{-.944,4.93,-.61},{-1.623,6.44,-.162}},
       {3,{-.539,5.38,.711},{-1.015,7.09,1.33}},
       {4,{.743,5.83,-1.11},{1.516,6.68,-1.07}},
       {5,{.36,6.764,.448},{.765,7.79,.997}}}}},
    {27614,.142f,
     {{{-.037,1.114,-.057},{.092,1.952,-.156},{.14,2.617,.063},{.214,3.23,.43},
       {.109,4.515,.644},{.34,6.07,.289},{.856,7.435,.966}}},
     {{{1,{-.347,2.92,-.691},{-.089,5.78,-1.274}},
       {3,{1.318,5.31,-.441},{2.177,6.721,-.912}},
       {3,{-.618,4.911,.349},{-.76,6.31,-.47}},
       {4,{-.57,5.53,1.501},{-.668,6.77,1.917}},
       {5,{.842,6.54,-.778},{1.211,7.753,-1.289}}}}},
    {121136,.168f, // Broad, interlocking willow arches on the dyke
     {{{.113,1.09,.023},{.256,2.27,-.153},{.53,2.957,-.166},{.679,3.942,.037},
       {1.122,5.452,-.361},{1.784,6.424,-.25},{2.881,7.639,-.763}}},
     {{{1,{1.38,3.721,.261},{3.482,5.226,.837}},
       {2,{-.421,3.936,-1.041},{-1.391,5.476,-1.617}},
       {3,{.373,5.175,1.38},{-.557,6.455,2.391}},
       {3,{1.791,5.062,-1.492},{2.473,5.989,-2.614}},
       {4,{.473,6.922,-.832},{-.283,7.933,-.117}}}}},
    {86238,.163f,
     {{{-.094,1.08,.02},{-.188,2.159,.108},{.08,2.812,.231},{.226,3.749,.462},
       {.109,4.533,.19},{.224,5.95,.36},{-.622,7.088,.16}}},
     {{{2,{1.567,4.017,-.482},{3.091,4.632,-1.129}},
       {2,{-.618,3.956,-.28},{-1.91,5.311,-.876}},
       {3,{1.176,4.31,1.794},{1.821,5.649,2.421}},
       {4,{.807,5.443,-1.646},{.914,6.48,-2.582}},
       {5,{1.52,6.751,.327},{2.569,7.532,-.279}}}}},
    {151628,.123f, // The older pale peach sends one long, almost level arm
     {{{-.121,1.067,.038},{-.089,1.703,-.064},{.358,2.349,-.191},{.573,2.86,.03},
       {.988,3.237,.285},{1.169,4.073,.049},{1.839,4.815,.345}}},
     {{{1,{1.366,3.291,-.235},{3.747,3.952,-.282}},
       {2,{-.43,2.973,-.239},{-1.38,3.154,-.81}},
       {2,{.344,3.339,-.914},{.996,4.115,-1.632}},
       {3,{1.421,4.189,.092},{2.387,4.917,-.946}},
       {4,{1.356,3.599,1.269},{1.557,4.381,1.957}}}}},
    {379847,.151f,
     {{{.076,1.058,-.011},{.198,1.785,.157},{.102,2.302,-.046},{.226,3.043,-.381},
       {.735,3.592,-.415},{1.042,4.019,-.364},{1.192,4.948,-.954}}},
     {{{1,{-.636,2.509,.033},{-1.568,3.691,-.136}},
       {2,{.794,2.768,1.203},{1.674,3.81,1.739}},
       {3,{1.246,3.414,-.884},{2.468,3.943,-.317}},
       {3,{-.433,3.379,-1.082},{-.739,4.131,-1.954}},
       {4,{.34,4.248,.524},{.083,4.985,1.145}}}}},
    {7311,.156f,
     {{{-.077,1.067,-.026},{-.164,1.88,-.096},{-.32,2.487,.219},{-.007,3.157,.327},
       {-.051,4.239,.546},{.273,4.874,.365},{.555,5.764,.069}}},
     {{{2,{.896,3.343,-.143},{1.76,4.245,-1.147}},
       {2,{-.76,3.087,-.838},{-1.576,3.838,-1.34}},
       {3,{.915,3.637,.747},{2.532,4.098,1.232}},
       {3,{-.958,4.111,1.201},{-1.15,5.377,1.853}},
       {4,{.051,4.877,-.488},{-.395,5.489,-1.576}}}}}
};

struct Crown : Pen {
    const Habit habit;
    const Tree& tree;
    const int lod;
    const bool lane,peach;
    vec3 bark;
    Crown(Habit h,int quality):habit(h),tree(forms[h]),lod(quality),lane(h<Arch),peach(h>=Snow),
        bark(lane?vec3(.239,.232,.237):peach?vec3(.246,.21,.204):vec3(.219,.221,.193)) {}

    void shaft() {
        const auto& p=tree.leader;
        auto u=p.front();
        // Two adjacent sections carry a broken brush edge without a white
        // strip on a transparent surface. The trunk continues below grade.
        std::array<vec3,11> knots{{-.23f*u,{0,.055,0},u*.473f,u-Y*.016f,u+Y*.014f,
                                    p[1],p[2],p[3],p[4],p[5],p[6]}};
        if(lod<=1){
            auto upper=smoothPath(p);
            std::array<vec3,17> q{};
            std::copy_n(knots.begin(),5,q.begin());
            std::copy(upper.begin()+1,upper.end(),q.begin()+5);
            branch(q,tree.girth,.011f,lod==0?15:8,bark,Trunk,-1,true);
        }else if(lod==2)branch(knots,tree.girth,.014f,5,bark,Trunk,-1,true);
        else {
            stem(knots[0],p[0],tree.girth*1.18f,tree.girth*.917f,bark);
            stem(p[0],p[2],tree.girth*.917f,tree.girth*.792f,bark);
            stem(p[2],p[4],tree.girth*.792f,tree.girth*.471f,bark);
            stem(p[4],p[6],tree.girth*.471f,.022f,bark);
        }
        if(lod<=2){
            for(auto& v:mesh.vertices)if(v.p.y<.331f) {
                float t=(1.f-smoothstep(.03f,.331f,v.p.y));
                float a=v.uv.y/tree.girth;
                float root=t*(.132f*std::cos(5.f*a)+.052f*std::sin(3.f*a));
                v.p+=lift(flat(v.p))*root;
                v.n=unit(v.n+Y*root);
            }
        }
        if(lane) {
            size_t count=lod<3?4*(lod==0?16u:lod==1?9u:6u):8u;
            for(size_t i=0;i<count;i++){
                auto& v=mesh.vertices[i];
                float t=std::sin(v.uv.y*58.7f)+std::cos(v.uv.y*89.4f);
                v.color=vec3(.818,.847,.911)*(.962f+t*.033f);
                if(lod<3&&v.p.y>u.y-.091f)v.p.y+=t*.009f;
            }
        }
    }
    // On the old pale peach each cup has its own axis, short darker
    // throat and five curled petals. A single seasonal key is shared by
    // the whole flower. Limit the flutter at the edges to a few mm.
    void peachCup(Seed r,vec3 p,vec3 n,float radius,bool small=false) {
        float phase=r(0,tau),part=r();
        vec3 u=tangent(n),w=cross(n,u);
        vec3 pink(.737,.722,.808),veil(.876,1.263,1.264);
        float bud=r(),rise=bud<.154f?.844f:r(.182f,.441f);
        float open=bud<.154f?.418f:1.f;
        vec3 tint=mix(pink,veil,open*r(.873f,1.f));
        if(lod==2) {
            vec3 axis=u*(radius*open),side=w*(radius*open);
            auto k=v(p-axis,n,tint,PeachPetal,{},part);
            v(p-side,n,tint,PeachPetal,{},part);
            v(p+axis,n,tint,PeachPetal,{},part);
            v(p+side,n,tint,PeachPetal,{},part);
            quad(k,k+1,k+2,k+3);
            return;
        }
        auto base=v(p,n,pink,PeachPetal,{},part);
        for(int i=0;i<5;i++) {
            auto uv=spin(phase+tau*.2f*i);
            vec3 a=uv.x*u+uv.y*w,b=cross(n,a);
            vec3 d=open*r(.881f,1.117f)*a;
            float bend=rise*r(.771f,1.27f);
            vec3 normal=unit(n*open-a*bend);
            auto petal=[&](float x,float y,float h) {
                vec3 q=p+radius*(x*d+y*open*b+h*bend*n);
                return v(q,normal+b*y*.79f+a*(.47f-x)*.47f,tint,PeachPetal,{x*.24f,.5f+y},part);
            };
            if(!lod&&!small&&open>.67f){
                auto k=petal(.489f,-.329f,.55f);
                petal(.839f,-.37f,.931f);
                petal(1.f,-.178f,1.02f);
                petal(.949f,0,.784f);
                petal(1.f,.197f,1.16f);
                petal(.758f,.386f,.936f);
                petal(.443f,.278f,.493f);
                tri(base,k,k+6);
                quad(k,k+1,k+3,k+6);
                tri(k+1,k+2,k+3);
                quad(k+3,k+4,k+5,k+6);
            }else if(!lod){
                auto k=petal(.513f,-.348f,.439f);
                petal(.921f,-.237f,.973f);
                petal(.967f,.203f,1.038f);
                petal(.528f,.417f,.674f);
                tri(base,k,k+3);
                quad(k,k+1,k+2,k+3);
            }else{
                auto k=petal(.917f,-.589f,.873f);
                petal(.976f,.541f,.914f);
                tri(base,k,k+1);
            }
            if(!small&&!lod&&open>.64f&&i%2==0) {
                auto tip=p+radius*(n*(.36f+.043f*i)+.236f*a);
                stem(p,tip,.028f*radius,.064f*radius,{.953,.74,.273},PeachPetal,part,1);
            }
        }
    }

    void lateFlowers(Seed r,vec3 a,vec3 b) {
        auto axis=unit(b-a),u=tangent(axis),w=cross(axis,u);
        float phase=r(0,tau);
        int count=3+r.index(4);
        for(int i=0;i<count;++i) {
            auto p=mix(a,b,(i+r(.051f,.921f))/count);
            vec2 angle=spin(phase+phyllo*i);
            vec3 dir=unit(axis*r(-.259f,.418f)+u*angle.x+w*angle.y);
            float radius=r(.0161f,.0287f);
            peachCup(Seed(r.next()),p,dir,radius,true);
        }
    }
    // Lateral shoots emerge in pairs or singly, on alternating sides
    // of the parent. Preserve their nodes when thinning the mesh.
    void floweringSpur(unsigned seed,const std::array<vec3,5>& path,float radius,int density) {
        Seed r(seed);
        vec3 wood=bark*vec3(1.21,.844,.79);
        branch(path,radius,.0028f,lod?3:5,wood);
        for(int i=0;i<4;++i){
            vec3 a=path[i],b=path[i+1],d=unit(b-a),side=tangent(d);
            for(int j=0;j<density;++j) {
                auto base=mix(a,b,(j+r(.097f,.93f))/density);
                float sign=(j+i*density)%2?-1.f:1.f;
                vec3 turn{r(.076f,1.39f),r(.249f,1.27f),r(-.221f,1.474f)};
                auto tip=base+r(.135f,habit==Green?.31f:.473f)*unit(d*turn.x+sign*side*turn.y+Y*turn.z);
                auto mid=mix(base,tip,.51f)+side*r(-.041f,.042f);
                mid-=Y*r(-.007f,.054f);
                if(lod==0)branch(std::array<vec3,3>{{base,mid,tip}},.0049f,.0014f,3,wood);
                else {
                    stem(base,mid,.005f,.0031f,wood,Trunk,-1,lod==1?2:1);
                    stem(mid,tip,.0031f,.0019f,wood,Trunk,-1,1);
                }
                vec3 axis=unit(tip-base),u=tangent(axis),w=cross(axis,u);
                float phase=r(0,tau);
                int count=3+r.index(5);
                for(int n=0;n<count;n++) {
                    float t=(n+r(.067f,.915f))/count;
                    vec3 p=t<.5f?mix(base,mid,t*2):mix(mid,tip,t*2-1);
                    auto angle=spin(phase+phyllo*n);
                    vec3 dir=unit(axis*r(-.33f,.76f)+u*angle.x+w*angle.y);
                    float size=r(.0181f,.0311f);
                    peachCup(Seed(r.next()),p,dir,habit==Green?.862f*size:size,size<.0248f);
                }
                auto end=tip+axis*.128f;
                spray(mix(mid,tip,.663f),end,u*.139f,Y*.019f,unit(w+Y),{.391,.571,.94},PeachLeaf,14,r(),1,1);
            }
        }
    }
    void floweringSpars(int index,vec3 j) {
        if(habit==Green) {
            if(index==2&&lod<2)
                floweringSpur(34712,{{j,{1.862,3.862,1.084},{1.956,3.75,1.111},
                                        {2.038,3.738,1.153},{2.16,3.82,1.251}}},.008f,1);
            return;
        }
        const auto& arm=tree.side[index];
        if(index==0){
            floweringSpur(4831,{{j,{2.93,3.65,-.37},{3.25,3.64,-.48},{3.63,3.61,-.56},
                                    {3.84,3.73,-.65}}},.014f,3);
            floweringSpur(5646,{{arm.elbow,{1.883,3.53,-.065},{2.187,3.78,-.019},
                                    {2.917,4.149,-.048},{3.624,4.387,.16}}},.019f,4);
        }else if(index==1) {
            floweringSpur(3835,{{j,{-.988,3.314,-.539},{-1.263,3.491,-.451},
                                    {-1.577,3.567,-.324},{-1.818,3.846,-.068}}},.009f,2);
        }else if(index==2) {
            floweringSpur(57813,{{arm.tip,{1.26,4.08,-1.81},{1.51,3.945,-1.796},
                                    {1.81,3.898,-1.663},{2.301,3.947,-1.77}}},.009f,4);
            floweringSpur(2475,{{arm.tip,{1.14,4.116,-1.901},{1.31,4.049,-2.32},
                                    {1.543,3.987,-2.458},{1.671,3.896,-2.554}}},.008f,3);
            floweringSpur(9174,{{j,{.85,3.711,-1.619},{1.423,3.648,-1.577},
                                    {1.883,3.662,-1.717},{2.236,3.761,-1.823}}},.011f,4);
        }else if(index==3) {
            floweringSpur(6761,{{j,{2.163,4.486,-.597},{2.478,4.387,-.519},
                                    {2.837,4.379,-.694},{3.197,4.528,-.79}}},.012f,3);
            floweringSpur(4668,{{arm.tip,{2.652,4.979,-1.441},{2.901,5.032,-1.789},
                                    {3.232,5.017,-1.877},{3.521,4.846,-2.159}}},.009f,3);
            floweringSpur(7482,{{j,{2.015,4.675,-.882},{2.07,4.919,-1.338},
                                    {2.329,5.04,-1.81},{2.622,5.043,-2.062}}},.011f,2);
        }else if(index==4){
            floweringSpur(9822,{{arm.elbow,{1.158,3.733,1.36},{.871,3.804,1.582},
                                    {.597,3.747,1.535},{.243,3.874,1.547}}},.011f,3);
        }
    }
    // The scaffold redivides before the last hanging shoots. Small
    // fans fill the joins but leave gaps to see the twigs against the sky.
    void leafFork(Seed r,vec3 base,vec3 tip,float length) {
        vec3 d=unit(tip-base),side=tangent(d);
        vec3 along=unit(d+Y*r(-.313f,.436f));
        vec3 width=unit(side+Y*r(-.839f,.767f));
        vec3 green=vec3(.612,.744,1.136)*r(.742f,1.147f);
        bool dense=r()<.481f;
        int cell=dense?9:r.index(2)?10:14;
        if(lod==2)length*=1.23f;
        vec3 n=unit(cross(d,width));
        if(n.y<0)n=-n;
        auto end=tip+along*(length*.378f);
        spray(base,end,width*length*(dense?1.261f:.949f),Y*.073f,unit(n+Y*.34f),green,
              WillowLeaf,cell,r(),lod==0?2:1,lod==0?2:1);
        if(lod>1||(lod&&dense))return;
        vec3 offset{r(-.617f,.684f),r(.599f,.918f),r(-.149f,.427f)};
        vec3 bud=unit(d*offset.x+side*offset.y+Y*offset.z);
        auto p=tip+length*.608f*bud;
        stem(tip,p,.0038f,.0013f,bark,Trunk,-1,lod?1:2);
        spray(tip,p+bud*.163f,tangent(bud)*length*.717f,{},unit(Y+side*.413f),green,
              WillowLeaf,14,r(),lod==0?2:1,1);
    }
    void arcade(unsigned seed,std::array<vec3,6> path,float radius) {
        Seed r(seed);
        branch(path,radius,.0043f,lod==0?5:3,bark);
        for(int i=0;i<5;i++){
            vec3 a=path[i],b=path[i+1],d=unit(b-a),side=tangent(d);
            vec3 span=cross(d,side);
            for(int j=0;j<3;j++) {
                float sign=(i+j)%2?1.f:-1.f;
                vec3 base=mix(a,b,(j+r(.043f,.941f))/3.f);
                vec3 turn{r(.172f,1.173f),r(.359f,1.184f),r(-.757f,1.341f)};
                vec3 tip=base+unit(d*turn.x+side*sign*turn.y+span*turn.z)*r(.346f,.873f);
                auto mid=mix(base,tip,.56f)+Y*r(-.049f,.116f);
                if(lod<=1) {
                    stem(base,mid,.008f,.005f,bark,Trunk,-1,lod?1:2);
                    stem(mid,tip,.005f,.0015f,bark,Trunk,-1,1);
                }else stem(base,tip,.0088f,.002f,bark,Trunk,-1,1);
                float l=r(.386f,.691f);
                if(radius>.014f&&(lod<=1||j))leafFork(Seed(r.s^0x7d3029u),lod<=1?mid:base,tip,l);
                Seed buds(r.s^0x710d54u);
                if(lod>1)continue;
                vec3 axis=unit(tip-mid);
                for(int k=0;k<4;++k){
                    auto at=k==0?tip:mix(mid,tip,buds(.04f,.839f));
                    vec3 delta{buds(-.238f,1.44f),buds(.16f,1.04f),buds(-.141f,1.25f)};
                    vec3 dir=unit(axis*delta.x+tangent(axis)*delta.y*(k%2?-1.f:1.f)+Y*delta.z);
                    float length=buds(.225f,.641f);
                    vec3 end=at+length*dir;
                    if(!lod||k!=2)stem(at,end,.0041f,.0009f,bark,Trunk,-1,1);
                    if(k==2||(radius<.014f&&k>0))continue;
                    int cell=buds.index(3)==0?9:14;
                    vec3 shade=vec3(.721,.791,1.128)*buds(.726f,1.171f);
                    spray(at,end+dir*.082f,tangent(dir)*length,Y*.037f,unit(Y+side),shade,
                          WillowLeaf,cell,buds(),lod==0?2:1,1);
                }
            }
        }
    }
    void upperBranches() {
        const auto& p=tree.leader;
        if(habit==Arch) {
            arcade(45101,{{p[5],{2.469,6.673,-.416},{3.165,6.898,-.307},
                              {3.672,7.324,-.583},{4.275,7.621,-.689},{4.892,7.977,-.636}}},.03f);
            arcade(35781,{{p[6],{3.312,7.861,-.421},{3.859,7.976,.19},
                              {4.24,7.838,.483},{4.587,7.683,.933},{4.869,7.794,1.172}}},.018f);
            arcade(1784,{{tree.side[0].tip,{3.609,5.619,.671},{3.864,5.872,.761},
                              {4.066,6.249,.944},{4.152,6.717,1.249},{4.334,7.227,1.779}}},.013f);
            arcade(9071,{{p[4],{1.199,6.15,-.178},{1.23,6.673,-.042},
                              {1.324,7.418,.151},{1.516,8.124,.029},{1.762,8.867,-.207}}},.054f);
            arcade(4168,{{p[5],{2.147,6.873,-.067},{2.594,7.143,.367},
                              {2.766,7.699,.842},{3.064,8.116,1.069},{3.372,8.384,1.369}}},.026f);
            arcade(76709,{{tree.side[3].tip,{2.431,6.338,-2.559},{2.528,6.675,-2.517},
                              {2.763,7.055,-2.187},{3.17,7.371,-2.041},{3.328,7.86,-1.671}}},.016f);
        }
    }

    void blossom(Seed r,vec3 p,vec3 dir,float scale) {
        if(habit==Snow) {
            peachCup(r,p,dir,scale,true);
            return;
        }
        const vec3 u=tangent(dir),v=cross(dir,u);
        float roll=r(0,tau),part=r(.21f,.84f);
        for(int i=0;i<5;++i){
            vec2 a=spin(roll+tau*i*.2f);
            vec3 d=a.x*u+a.y*v;
            vec3 b=unit(cross(dir,d));
            vec2 size{r(.861f,1.09f),r(.15f,.37f)};
            vec3 tip=p+scale*(d*size.x+dir*size.y);
            blade(p,tip,scale*.44f*b,unit(dir-d*.27f),vec3(.829,1.038,1.141),PeachPetal,part);
        }
        if(!lod) {
            auto o=p+.16f*dir*scale;
            stem(p,o+scale*.24f*dir,scale*.193f,scale*.125f,{1,.787,.186},PeachPetal,part);
        }
    }
    void twig(Seed r,vec3 a,vec3 tip,vec3 span,int type,float length,float width,float shade) {
        auto axis=unit(tip-a);
        auto side=unit(cross(axis,span),Y);
        if(side.y<0)side=-side;
        vec3 col=vec3(.552f,.711f,1.187f)*shade;
        bool pale=type==PeachBloom;
        if(pale)col=(habit==Snow?vec3(.747,.976,1.034):vec3(.79,.957,1.015))*shade;
        int cell=pale?3:r.index(2)?10:14;
        if(!lane&&cell==10)cell=9;
        float part=pale?r(.515f,.893f):r();
        auto end=a+axis*length;
        if(!pale||lod>0)
            spray(a,end,unit(span)*width,Y*(-.082f*length),unit(side+.426f*Y),col,type,cell,part,
                  lod<2?2:1,lod==0?2:1);
        if(lod==0) {
            // A short extension of the supporting wood remains visible
            // after petal fall and connects the separate terminal leaves.
            stem(a,mix(a,end,.918f),.0037f,.0012f,bark,Trunk,-1,1);
            if(pale) {
                for(int i=0;i<4;i++) {
                    vec3 q=mix(a,end,r(.25f,.83f));
                    float t=r(-.77f,.77f);
                    auto d=unit(Y*.69f+side*t+unit(span)*(i%2?1.f:-1.f));
                    auto p=q+r(.045f,.087f)*d;
                    stem(q,p,.0026f,.0017f,bark,Trunk,-1,1);
                    Seed bloom(r.next());
                    blossom(bloom,p,d,r(.019f,.034f));
                }
            }else {
                for(int i=0;i<6;i++){
                    vec3 p=mix(a,end,r(.25f,.91f));
                    vec3 shape{r(.27f,1.3f),r(-.35f,.27f),r(.061f,.142f)};
                    auto d=unit(unit(span)*(i%2?1.f:-1.f)+axis*shape.x+Y*shape.y);
                    blade(p,p+d*shape.z,unit(cross(d,side))*.014f,side,col,Blade,r());
                }
            }
        }
    }
    void peachTwig(Seed r,vec3 a,vec3 b,vec3 d) {
        vec3 side=cross(d,Y);
        bool show=r()<(habit==Snow?.683f:habit==Blush?.442f:.173f);
        float leaf=r(.87f,1.18f);
        float q=lod<2?1.f:lod==2?1.12f:1.21f;
        for(int k=0;k<(lod>=3?2:4);++k) {
            vec3 offset{r(.11f,.78f),r(.28f,.71f),r(.16f,.67f)};
            vec3 dir=unit(d*offset.x+side*(k%2?1.f:-1.f)*offset.y+Y*offset.z);
            auto p=mix(a,b,k==0?1.f:k==1?.414f:k==2?.753f:.248f);
            vec3 span=unit(cross(dir,Y)+Y*r(-.84f,.62f));
            bool bloom=show&&(k==0||k==2);
            int type=bloom?PeachBloom:k==1&&habit!=Snow?GoldLeaf:PeachLeaf;
            float extent=(bloom?r(.187f,.439f):r(.529f,.954f))*q;
            extent*=bloom?.736f:.718f;
            float width=extent*(bloom?1.02f:1.139f);
            twig(Seed(r.next()),p,p+dir,span,type,extent,width,bloom?1.f:leaf);
        }
    }

    void switchlet(Seed r,vec3 a,vec3 d,float shade,int index) {
        vec3 side=cross(d,Y);
        float reach=lane?r(1.475f,4.195f):r(1.08f,2.57f);
        if(!lane)reach*=habit==Arch?.611f:.473f;
        reach=std::min(reach,a.y-(lane?3.275f:3.55f));
        if(reach<.46f)return;
        vec4 curve{r(.11f,.359f),r(-.16f,.16f),r(.063f,.257f),r(-.174f,.133f)};
        vec3 tip=a+d*curve.x-Y*reach+side*curve.y;
        vec3 bend=d*curve.z+side*curve.w;
        float angle=r(-1.36f,1.36f);
        vec3 front=unit(d*std::cos(angle)+side*std::sin(angle));
        float width=(lane?r(.268f,.428f):r(.231f,.414f))*(lod<2?1.f:1.167f);
        vec3 col=vec3(.553,.715,1.194)*shade;
        float part=r();
        std::array<vec3,5> q{{a,mix(a,tip,.25f)+.75f*bend,mix(a,tip,.5f)+bend,
                              mix(a,tip,.75f)+.75f*bend,tip}};
        if(!lod){
            branch(q,.0026f,.00107f,3,bark*1.38f);
            for(int i=0;i<12;i++){
                auto f=side*(i%2?1.f:-1.f);
                float t=r(.16f,.81f);
                auto p=mix(q[i/3],q[i/3+1],t);
                blade(p,p+f*r(.048f,.076f)-Y*.095f,d*.009f,unit(f+Y*.46f),col,Blade,part);
            }
        }else if(lod<2){
            for(int i=0;i<4;i++){
                float radius=.0029f-.0004f*i;
                stem(q[i],q[i+1],radius,radius-.0004f,bark*1.38f,Trunk,-1,1);
            }
        }
        spray(a,tip,cross(front,Y)*width,bend,unit(front+Y*.28f),col,WillowLeaf,
              lane&&lod<3?4:index%3?4:5,part,lod==0?5:lod==1?3:lod==2?2:1,1);
    }

    void tassel(Seed r,vec3 a,vec3 d) {
        // Young willow switches develop in uneven sets at the knees
        // of last year's growth. A few are still visibly bare in spring.
        vec3 side=cross(d,Y);
        float drop=std::min(a.y-3.15f,r(1.12f,3.81f));
        if(drop<.53f)return;
        int count=lod==0?4:lod==1?3:1;
        for(int i=0;i<count;i++){
            float len=drop*r(.612f,1.061f);
            vec3 dir=unit(d+side*r(-1.54f,1.62f));
            vec3 tip=a+dir*r(.193f,.598f)-Y*len;
            vec3 bend=dir*.24f+side*r(-.142f,.151f);
            vec3 across=unit(cross(dir,Y)+d*.23f);
            vec3 col=vec3(.618f,.734f,1.129f)*r(.884f,1.15f);
            float part=r();
            float width=lod<2?r(.136f,.24f):.416f;
            spray(a,tip,across*width,bend,unit(dir+.37f*Y),col,WillowLeaf,4,part,
                  lod==0?6:lod==1?3:2,1);
            if(lod>=2)continue;
            vec3 last=a;
            float w=lod==0?.0021f:.0026f;
            int n=lod==0?8:3;
            for(int j=1;j<=n;j++){
                float t=float(j)/n;
                vec3 p=mix(a,tip,t)+4.f*t*(1.f-t)*bend;
                stem(last,p,w*(1.f-.56f*t),w*(1.f-.66f*t),bark*1.27f,Trunk,-1,1);
                if(lod==0){
                    auto g=across*(j%2?1.f:-1.f);
                    blade(p,p+g*.06f-Y*.118f,dir*.0093f,unit(g+.17f*Y),col,Blade,part);
                }
                last=p;
            }
        }
    }

    void pendant(Seed r,vec3 a,vec3 b,vec3 d) {
        float value=r(.829f,1.126f);
        int count=lane?2:3;
        for(int i=0;i<count;i++) {
            auto p=mix(a,b,i==0?1.f:i==1?.429f:.76f);
            switchlet(Seed(r.next()),p,d,value,i);
        }
        if(!lane||r()<.624f) {
            vec3 side=cross(d,Y);
            vec2 orientation{r(.03f,.36f),r(-.973f,.92f)};
            vec3 normal=unit(d+Y*orientation.x+side*orientation.y);
            float length=(lane?.81f:.617f)*r(.77f,1.38f);
            Seed shoot(r.next());
            twig(shoot,a,a+normal,side+Y*r(-.471f,.68f),WillowLeaf,
                 length,(lane?.784f:1.08f)*length,value);
        }
    }
    // Thin, three-dimensional fans of last year's wood must survive
    // leaf fall. Their contours are shared with the reflected trees.
    void fingers(Seed r,vec3 a,vec3 b,vec3 d) {
        vec3 side=cross(d,Y);
        int count=lod==0?5:lod==1?4:lod==2?2:1;
        for(int k=0;k<count;++k) {
            vec3 p=k?mix(a,b,r(.11f,.776f)):b;
            float sign=(k%2)?1.f:-1.f;
            float az=sign*r(.17f,1.31f);
            vec3 n=unit(d*std::cos(az)+side*std::sin(az)+Y*r(-.186f,1.42f));
            auto tip=p+n*r(.255f,.79f);
            vec2 bow{r(-.073f,.076f),r(-.066f,.016f)};
            auto m=mix(p,tip,.471f)+side*bow.x+Y*bow.y;
            vec3 wood=bark*r(.876f,1.308f);
            float width=r(.0056f,.0086f);
            if(!lod)branch(smoothPath(std::array<vec3,3>{{p,m,tip}}),width,.0017f,3,wood);
            else if(lod==1) {
                stem(p,m,width,.0049f,wood);
                stem(m,tip,.0049f,.0016f,wood);
            }else stem(p,tip,width,.0019f,wood);
            if(habit==Snow&&lod<2&&k<=2)lateFlowers(Seed(r.s^0xad6e1u),m,tip);
            if((habit==Arch||habit==Shawl)&&lod<3&&k<2&&p.y>4.251f)
                leafFork(Seed(r.s^0x8ac7u),p,tip,.516f);
            if(lod>1)continue;
            vec2 delta{r(-1.87f,1.287f),r(.048f,.82f)};
            vec3 lateral=unit(n+side*delta.x+Y*delta.y);
            auto end=m+r(.145f,.31f)*lateral;
            stem(m,end,.0047f,.0013f,wood,Trunk,-1,lod?1:2);
            if(lod==0){
                vec3 bud=unit(lateral+side*sign*r(.31f,.86f));
                stem(mix(m,end,.63f),end+bud*.093f,.0029f,.0007f,wood,Trunk,-1,1);
            }
        }
    }
    void shoots(Seed r,vec3 a,vec3 b,vec3 d) {
        vec3 side=cross(d,Y);
        float rad=peach?.0125f:.016f;
        vec2 bend{r(-.114f,.113f),r(-.054f,.066f)};
        vec3 c=mix(a,b,.542f)+side*bend.x+Y*bend.y;
        if(lod==0)branch(std::array<vec3,3>{{a,c,b}},rad,.004f,6,bark);
        else if(lod==1)branch(std::array<vec3,3>{{a,c,b}},rad,.005f,3,bark);
        else{
            c=mix(a,b,.542f);
            stem(a,b,rad,.005f,bark,Trunk,-1,1);
        }
        vec3 turn=unit(side*r(-1.161f,1.35f)+d);
        if(peach)peachTwig(Seed(r.next()),c,b,turn);
        else pendant(Seed(r.next()),c,b,turn);
        fingers(Seed(r.next()),c,b,turn);
    }

    // Peach flowers open directly on the previous year's reddish spurs.
    // The long branch has both laterals and upright shoots. Its flowers
    // are broken into small sprays, each carried by actual woody geometry.
    template<size_t N>
    void spurs(Seed r,const std::array<vec3,N>& path,vec3 d) {
        vec3 side=cross(d,Y);
        int count=habit==Snow?11:habit==Blush?7:4;
        for(int i=0;i<count;i++) {
            float t=.364f+(.61f/count)*(i+r(.08f,.998f));
            float t0=float(N-1)*t;
            int n=int(t0);
            auto a=mix(path[n],path[n+1],t0-n);
            float angle=i%2?1.f:-1.f;
            float length=r(.324f,.863f)*(habit==Snow?1.16f:.871f);
            vec3 orientation{r(.137f,.78f),r(.187f,.769f),r(.138f,.617f)};
            vec3 outward=unit(d*orientation.x+side*angle*orientation.y+Y*orientation.z);
            vec3 b=a+outward*length;
            vec2 bow{r(-.081f,.07f),r(-.114f,.079f)};
            vec3 m=mix(a,b,.47f)+side*bow.x+Y*bow.y;
            vec3 wood=bark*vec3(1.13,.89,.78);
            if(lod==0)branch(std::array<vec3,3>{{a,m,b}},.0084f,.0021f,3,wood);
            else if(lod==1){
                stem(a,m,.0095f,.005f,wood);stem(m,b,.005f,.0028f,wood);
            }else{
                m=mix(a,b,.47f);
                stem(a,b,.01f,.003f,wood,Trunk,-1,1);
            }
            bool bloom=r()<(habit==Snow?.867f:habit==Blush?.561f:.298f);
            int type=bloom?PeachBloom:GoldLeaf;
            int k=habit==Snow?3:2;
            for(int j=0;j<k;j++) {
                vec3 q=j==0?m:j==1?mix(m,b,.596f):mix(a,m,.51f);
                vec2 delta{r(.25f,1.09f),r(-.861f,.842f)};
                vec3 growth=unit(outward+Y*delta.x+side*delta.y);
                float l=r(.117f,.348f)*(bloom?1.f:1.471f);
                l*=bloom?.717f:.816f;
                vec3 span=unit(cross(growth,Y)+Y*r(-.739f,.817f));
                vec3 col=bloom?vec3(.738,.979,1.094):vec3(.611,.791,1.007);
                if(habit==Snow&&bloom&&!lod) {
                    float part=r(.457f,.971f);
                    Seed spur(r.s);
                    if(j!=1){
                        auto node=q+growth*(l*.288f);
                        spray(node,q+growth*l,span*(.526f*l),Y*.012f,unit(growth+Y),col,type,3,
                              part,2,1);
                    }
                    auto stemEnd=q+growth*l;
                    stem(q,stemEnd,.0037f,.0017f,wood);
                    for(int n=0;n<3;n++){
                        vec3 node=mix(q,stemEnd,(n+spur(.246f,.921f))/3.f);
                        auto dir=unit(growth*.78f+span*(n%2?-1.f:1.f)+Y*spur(-.317f,.931f));
                        float size=spur(.0181f,.0291f);
                        peachCup(Seed(spur.next()),node,dir,size,true);
                    }
                    continue;
                }
                spray(q,q+growth*l,span*l*.962f,Y*.017f,unit(growth+Y),col,type,bloom?3:14,
                      r(.457f,.971f),lod==0?2:1,lod==0?2:1);
                if(j==0)stem(q,q+growth*l*.883f,.004f,.0015f,wood,Trunk,-1,1);
            }
            if(bloom&&lod<=1){
                Seed flowers(r.s^0x16fc7u);
                for(int j=0;j<(lod==0?4:1);j++){
                    auto p=mix(m,b,flowers(.27f,.959f));
                    vec2 tilt{flowers(-.839f,1.09f),flowers(.08f,.791f)};
                    auto n=unit(outward+side*tilt.x+Y*tilt.y);
                    float len=flowers(.018f,.029f);
                    blossom(Seed(flowers.next()),p,n,len);
                }
            }
        }
    }
    void limb(Seed r,int index,float radius) {
        const auto& arm=tree.side[index];
        auto a=tree.leader[arm.knot],m=arm.elbow,b=arm.tip;
        vec3 d=lift(unit(flat(b-a))),side=cross(d,Y);
        vec4 offset{r(-.179f,.148f),r(-.081f,.095f),r(-.24f,.21f),r(-.069f,.115f)};
        vec3 h=mix(a,m,.465f)+side*offset.x+Y*offset.y;
        vec3 j=mix(m,b,.532f)+side*offset.z+Y*offset.w;
        if((habit==Snow||habit==Green)&&lod<3)floweringSpars(index,j);
        std::array<vec3,5> path{{a,h,m,j,b}};
        if(lod<=1) {
            auto g=smoothPath(path);
            Seed local(r.s^0x21af33u);
            for(int i=1;i<9;i+=2) {
                vec2 bend{local(-.071f,.065f),local(-.059f,.061f)};
                g[i]+=side*bend.x+Y*bend.y;
            }
            if(lod==0){
                auto rail=smoothPath(g);
                branch(rail,radius,.01f,7,bark);
                if(peach)spurs(Seed(r.s^0x97d611u),rail,d);
            }else{
                branch(g,radius,.012f,4,bark);
                if(peach)spurs(Seed(r.s^0x97d611u),g,d);
            }
        } else if(lod==2){
            branch(path,radius,.014f,3,bark);
            if(peach)spurs(Seed(r.s^0x97d611u),path,d);
        }else {
            stem(a,m,radius,.59f*radius,bark);
            stem(m,b,.59f*radius,.018f,bark);
        }
        if(!lane&&!peach&&lod<=2) {
            if(arm.knot<=2) {
                Seed maturing(r.s^0x7d13851u);
                vec3 offset=d*.178f+side*maturing(-.579f,.584f)+Y*.839f;
                vec3 s=h;
                auto tip=s+offset+Y*.246f;
                shoots(maturing,s,tip,d);
                if(habit==Arch&&arm.knot==1) {
                    auto a=j+d*.948f+Y*1.219f+side*.752f;
                    auto b=mix(j,a,.514f)+d*.094f+Y*.086f;
                    if(lod<=1)branch(std::array<vec3,3>{{j,b,a}},.035f,.009f,lod==0?5:3,bark);
                    else{
                        b=mix(j,a,.514f);
                        stem(j,a,.036f,.008f,bark);
                    }
                    shoots(Seed(r.s^0x85951u),a,a+d*.711f+side*.086f+Y*.436f,d);
                    shoots(Seed(r.s^0x91136u),b,b-side*.427f+Y*.362f,d);
                }
            }
            Seed elbow(r.s^0x7534fu);
            vec2 turn{elbow(.327f,.76f),elbow(-.519f,.742f)};
            vec3 tip=m+d*turn.x+side*turn.y+Y*.437f;
            shoots(elbow,m,tip,d);
        }
        if(lane&&lod<3){
            tassel(Seed(r.s^0x57938d3u),j,d);
            if(m.y>4.51f)tassel(Seed(r.s^0x19fed2du),m,d);
        }
        for(int i=0;i<(lod<3?3:2);++i) {
            vec3 start=i==0?b:i==1?m:j;
            float up=lane?r(.749f,1.72f):peach?r(.179f,.735f):r(.35f,1.057f);
            float dist=lane?r(.352f,.716f):peach?r(.356f,.917f):r(.548f,1.22f);
            vec3 dir=unit(d*(i==0?1.f:r(-.46f,.79f))+side*(i==0?r(-.46f,.46f):i==1?1.f:-1.f));
            auto tip=start+up*Y+dist*dir;
            shoots(Seed(r.next()),start,tip,dir);
        }
    }
    // A slow lean and a quicker counter-bend affect every part of the
    // plant, including the twig ends and the back of a folded leaf. The
    // inverse transpose of this shear keeps the bark normals attached.
    void grain() {
        // Ease the leaning leader back inside the walker's clearance at
        // eye height. The shear moves each ring and its attached twigs
        // together. It vanishes at the root and before the upper crown.
        const vec2 correction[Count]={{-.011f,.088f},{.249f,-.138f},{-.044f,.148f},
            {-.218f,.034f},{.119f,-.039f},{.095f,.028f},{-.241f,-.105f},{.177f,.055f}};
        float lower=habit==Green?.414f:.686f;
        vec2 offset=correction[habit];
        float crest=habit==Blush?1.816f:1.966f;
        float returnHeight=habit==Blush?2.482f:3.341f;
        float phase=float(tree.seed%57)*.146f;
        for(auto& v:mesh.vertices) {
            float y=v.p.y,angle=y*3.161f+phase;
            float a=lane?.069f:.072f;
            float onset=smoothstep(.011f,2.81f,y);
            float f=clamp((y-.011f)/2.799f,0.f,1.f);
            float derivative=6.f*f*(1.f-f)/2.799f;
            vec2 curve(a*std::sin(angle)+.083f*std::cos(angle*.496f),
                       .056f*std::sin(1.213f*angle)+.084f*std::cos(.78f*angle));
            vec2 tangent=3.161f*vec2(a*std::cos(angle)-.0412f*std::sin(angle*.496f),
                              .068f*std::cos(1.213f*angle)-.0655f*std::sin(.78f*angle));
            v.p+=lift(curve)*onset;
            v.n.y-=dot(flat(v.n),derivative*curve+onset*tangent);
            if(habit==Green && v.p.x<-.274f) {
                v.p.x=-.274f+(v.p.x+.274f)*.623f;
                v.n.x/=.623f;
            }
            float span=y<crest?crest-lower:crest-returnHeight;
            float u=clamp(1.f+(y-crest)/span,0.f,1.f);
            v.p+=lift(offset)*(u*u*(3.f-2.f*u));
            v.n.y-=dot(flat(v.n),offset)*6.f*u*(1.f-u)/span;
            if(v.kind==Trunk&&v.part>.025f){
                float s=v.uv.y*67.19f+.63f*std::sin(v.uv.x*4.316f);
                float ridge=std::sin(s)+.713f*std::cos(s*2.11f)+.549f*std::sin(s*.613f);
                v.color*=1.f+.067f*ridge;
            }
            if((habit==Arch||habit==Shawl)&&(v.kind==WillowLeaf||v.kind==Blade))
                v.color*=vec3(.674,.726,.739);
            if(peach&&(v.kind==PeachLeaf||v.kind==Blade||v.kind==GoldLeaf))
                v.color*=vec3(.546,.664,.779);
            if(peach&&v.kind==PeachBloom)v.color*=vec3(.641,.704,.737);
            v.n=unit(v.n);
        }
    }

    Mesh grow() {
        shaft();
        Seed r(tree.seed);
        auto& axis=tree.leader;
        if(lod<4) {
            int index=0;
            if(lod<=2)upperBranches();
            for(auto& a:tree.side){
                ++index;
                if((habit==Spire&&index==2)||(habit==Crook&&index==3))continue;
                float radius=tree.girth*((lane?.527f:.479f)-.052f*a.knot);
                limb(Seed(r.next()),index-1,radius);
            }
            if(lane&&lod<3) {
                tassel(Seed(r.s^0x51f723u),axis[4],direction(.76f));
                tassel(Seed(r.s^0x853112u),axis[5],direction(4.107f));
            }
            for(int i=0;i<3;++i) {
                vec3 a=axis[i<2?6:5],d=direction(i*phyllo+r(-.29f,.29f));
                vec2 length{r(.241f,.838f),r(.328f,.931f)};
                vec3 b=a+Y*length.x+d*length.y;
                shoots(Seed(r.next()),a,b,d);
            }
        }else{
            for(int i=0;i<5;i++) {
                vec3 d=direction(i*phyllo),side=cross(d,Y);
                auto q=tree.side[i].tip;
                float width=peach?2.47f:2.819f;
                auto anchor=tree.side[i].elbow;
                size_t bottom=mesh.vertices.size();
                spray(anchor,q+Y*.786f,side*width*1.5f,{},d,vec3(.803,.872,1.03),
                      peach?PeachLeaf:WillowLeaf,8,r(),1,1);
                // Keep the low edge of the distant clusters between the
                // rising arms. Their full width belongs at the tips.
                if(habit==Arch)for(size_t j=bottom;j<bottom+2;++j)
                    mesh.vertices[j].p=mix(anchor,mesh.vertices[j].p,.47f);
                if(peach&&i%2==0)spray(q-Y*.41f,q+Y*.818f,side*1.716f,{},d,vec3(.962,1.12,1.23),PeachBloom,3,.914f,1,1);
            }
        }
        grain();
        return std::move(mesh);
    }
};

Group cultivar(Habit h) {
    Group g;
    float radii[]{0,5.09f,22.36f,65.f,191.f,3430.f};
    float ymax=0;
    for(int lod=0;lod<5;++lod){
        Mesh m=Crown(h,lod).grow();
        for(auto& v:m.vertices)ymax=std::max(ymax,v.p.y);
        g.levels.push_back({std::move(m),radii[lod],radii[lod+1],lod!=4});
    }
    g.center=Y*(.49f*ymax);
    float r2=0;
    for(auto& level:g.levels)for(auto& v:level.mesh.vertices) {
        vec3 q=v.p-g.center;
        r2=std::max(r2,dot(q,q));
    }
    g.radius=std::sqrt(r2)+1.47f;
    return g;
}
// Keep sowing, ground occlusion and collision invariant. Only the trained
// crowns at existing positions change group. All choices are in local
// metres on the road or bridge axes and have no view-dependent state.
void train(Model& model,size_t first) {
    std::array<Group,Count> trees;
    std::vector<Instance> pruned;
    for(int i=0;i<Count;i++)trees[i]=cultivar(Habit(i));
    const auto bridge=anchor("yadi"),axis=spans[3].axis;
    const vec2 start=willowLane::origin,walk=unit(willowLane::endPoint-start);
    for(size_t k=first;k<model.groups.size();k++) {
        auto& row=model.groups[k].instances;
        // A low, spreading camphor behind the footbridge leaves
        // an opening between the willow crowns.
        if(!row.empty()&&row.front().info.w==Live) {
            row.erase(std::remove_if(row.begin(),row.end(),[&](const Instance& plant) {
                vec2 d=vec2(plant.posScale.x,plant.posScale.z)-start;
                float s=dot(d,walk),v=dot(d,perp(walk));
                if(s<81||s>87||std::abs(v)>2.15f||plant.posScale.w<1.36f)return false;
                pruned.push_back(plant);return true;
            }),row.end());
        }
        // At the limewashed trunks the left verge is trodden in patches.
        // The opposite bank keeps its longer sedges and the stone lining.
        if(!row.empty()&&row.front().info.w==Meadow&&!model.groups[k].levels.empty()) {
            const auto& m=model.groups[k].levels.front().mesh;
            if(!m.vertices.empty()&&m.vertices.front().kind==Sedge){
                for(auto& a:row) {
                    vec2 p(a.posScale.x,a.posScale.z);
                    float x=dot(p-start,walk),z=dot(p-start,perp(walk));
                    if(x<.81f||x>48.f||z> -2.17f||z< -8.27f)continue;
                    Seed r(Garden::salt(p,6121547u));
                    float patch=smoothstep(-.623f,.984f,std::sin(x*1.119f+z*.837f));
                    vec2 height{r(.208f,.417f),r(.583f,.779f)};
                    a.posScale.w*=mix(height.x,height.y,patch);
                }
            }
            // Clear the three long courses of limestone. Some plants can
            // grow in the gravel against the edge and spill over its lip.
            float radius=0;
            for(auto& a:m.vertices)radius=std::max(radius,length(flat(a.p)));
            row.erase(std::remove_if(row.begin(),row.end(),[&](Instance& a){
                vec2 d=vec2(a.posScale.x,a.posScale.z)-start;
                float x=dot(d,walk),z=dot(d,perp(walk));
                if(x<willowLane::start-.27f||x>willowLane::end+.27f||z> -3.1f||z< -8.93f)return false;
                float space=willowLane::clearance(z);
                if(space<.025f)return true;
                if(radius>.001f)a.posScale.w=std::min(a.posScale.w,(space+.028f)/radius);
                return false;
            }),row.end());
        }
        if(row.empty()||(row.front().info.w!=WillowLeaf&&row.front().info.w!=PeachLeaf))continue;
        row.erase(std::remove_if(row.begin(),row.end(),[&](Instance a){
            vec2 p(a.posScale.x,a.posScale.z);
            float u=dot(p-bridge,axis),v=dot(p-bridge,perp(axis));
            float x=dot(p-start,walk),z=dot(p-start,perp(walk));
            Seed r(Garden::salt(p,8211538u));
            Habit h;
            float angle;
            bool approach=u> -154.f&&u< -19.f&&std::abs(v)<10.f;
            bool farPeach=u>19.f&&u<154.f&&std::abs(v)<7.f&&a.info.w==PeachLeaf;
            if((approach||farPeach)&&a.info.z==0){
                float inward=std::atan2(axis.x,-axis.y)+(v<0?0:pi);
                if(a.info.w==PeachLeaf){
                    h=r()<.691f?Green:Blush;
                    if(v>0&&u< -114.f&&u> -124.f)h=Snow;
                    if(v>0&&u< -107.f&&u> -114.f)h=Blush;
                    if(v>0&&u> -79.f&&u< -75.f)h=Snow;
                    if(v<0&&u> -70.f&&u< -58.f)h=Snow;
                    a.info.x=h==Snow?r(.837f,.936f):h==Green?r(.781f,.968f):r(.742f,.918f);
                    angle=inward+(h==Snow?.072f:r(-1.251f,1.234f));
                    // Keep the low espalier arms on the open side of the
                    // existing bronze lamps, even when seen in silhouette.
                    for(const auto& lamp:model.pathLights){
                        vec2 away=p-vec2(lamp.x,lamp.z);
                        if(dot(away,away)>15.21f)continue;
                        h=Green;
                        angle=std::atan2(away.y,away.x)+(length(away)<1.62f?.268f:.541f);
                        break;
                    }
                }else{
                    h=r()<.563f?Arch:Shawl;
                    angle=inward+r(-1.086f,1.151f);
                    // Water-facing leaders near the second pair of lamps
                    // give way to the spreading crowns farther down the walk.
                    if(v>0&&u> -138.f&&u< -132.f){h=Arch;angle=inward+3.10f;}
                    if(v>0&&u> -128.f&&u< -122.f)angle=inward+1.766f;
                    if(v<0&&u> -143.f&&u< -139.f)angle=inward-1.649f;
                    if(v<0&&u> -123.f&&u< -118.f)angle=inward-.827f;
                    if(v<0&&u> -99.f&&u< -96.f)angle=inward-.877f;
                }
            }else if(x> -13.f&&x<66.f&&std::abs(z)<11.37f&&a.info.z>0&&a.info.w==WillowLeaf){
                int j=int(std::round(x*.251f));
                int offset=int(std::round(3.f*std::abs(z)))+int(z>0);
                h=Habit((j+12+offset+r.index(2))%3);
                angle=r(0,tau);
                // The older pollards lean in different directions along
                // the path. The limewash follows each trunk ring.
                if(z<0&&z> -3.43f){
                    if(x>21.f&&x<24.f)h=Spire;
                    if(x>24.f&&x<28.f){h=Crook;angle=-.368f;}
                    if(x>29.f&&x<32.f){h=Spire;angle=2.528f;}
                    if(x>34.f&&x<36.f){h=Fork;angle=-.342f;}
                }
                a.info.z=0;
            }else return false;
            auto q=angleAxis(-angle,Y);
            a.rotation={q.x,q.y,q.z,q.w};
            trees[h].instances.push_back(a);
            return true;
        }),row.end());
    }
    for(auto& g:trees)if(!g.instances.empty())model.groups.push_back(std::move(g));
    if(!pruned.empty()){
        Group c;
        const float limits[]{0.f,5.9f,24.f,74.f,210.f,3980.f};
        c.instances=std::move(pruned);
        c.center=vec3(0,3.68f,0);
        c.radius=0;
        for(int lod=0;lod<5;lod++){
            Sapling tree(Camphor,lod);
            tree.s.height=7.414f;
            tree.s.trunk=.274f;
            tree.s.branchStart=.316f;
            tree.s.limbs=7;
            auto m=tree.grow();
            for(auto& v:m.vertices)c.radius=std::max(c.radius,distance(v.p,c.center)+.84f);
            c.levels.push_back({std::move(m),limits[lod],limits[lod+1],lod<4});
        }
        model.groups.push_back(std::move(c));
    }
}
} // namespace avenue
