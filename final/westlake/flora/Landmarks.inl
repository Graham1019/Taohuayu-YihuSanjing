    static float yaw(vec2 d) {return std::atan2(d.y,d.x);}
    Group climbingRoses;
    void transplantRoses() {
        auto& g=climbingRoses;
        const float cuts[]={0,7.4f,22.f,115.f};
        g.center=Y*.57f;
        for(int j=0;j<3;++j){
            Border plant(Rosebush,j);
            plant.roses(true);
            for(auto& vertex:plant.mesh.vertices)
                g.radius=std::max(g.radius,length(vertex.p-g.center)+.28f);
            g.levels.push_back({std::move(plant.mesh),cuts[j],cuts[j+1],true});
        }
        world.groups.push_back(std::move(g));
    }
    void terraces() {
        // Winter overhang, T04, along the north-bank plane-tree avenue.
        place(Overhang,{108,-1865.4f},1.053f,.925f,1.393f,.181f,0.f);
        // These unsurveyed individual trees borrow the edge light and
        // branching from _K1A1365 / 1398 / 1404, not their camera location.
        vec2 maple(-931.4f,1368.2f),ginkgo(-972.4f,1354.6f),gold(-977.6f,1345.6f);
        place(PoolMaple,maple,ground(maple)-.023f,1.f,yaw(vec2(-.968f,-.25f)),.332f,1);
        place(Yellow,ginkgo,ground(ginkgo)-.047f,.914f,-1.153f,.948f);
        place(Avenue,gold,ground(gold)-.057f,.893f,.628f,.894f);
        // Pinghu, O03 / D10. Slots are in the constructed terrace rather
        // than in the submerged terrain underneath the floor.
        vec2 room(-342.56f,-1039.71f),u=unit(vec2(1,-1)),v=perp(u);
        vec2 tray(-334.782f,-1031.932f);
        place(TeaMaple,tray-1.221f*u+.517f*v,1.737f,1.f,yaw(u),.553f);
        place(Terrace,room-8.3f*u+8.5f*v,1.139f,.929f,-1.378f,.315f,-2.f);
        place(Terrace,room-8.3f*u+11.84f*v,1.139f,1.071f,.829f,.74f,-2.f);
        place(Terrace,room+8.3f*u+14.7f*v,1.139f,1.135f,1.713f,.646f,-2.f);
        place(WindowMaple,room-5.39f*u-9.946f*v,1.341f,1.f,yaw(u),.664f);
        place(PoolMaple,room-2.61f*u-9.812f*v,1.341f,.647f,yaw(u)+.254f,.991f,-1); // unpainted amber crown
        // Huagang T06. First three branches reach over the western coping.
        // The south pots remain below the eyeline of a walking visitor.
        vec2 rim(-871.37f,1351.6f),ex=unit(vec2(.986f,-.166f)),ez=perp(ex);
        const float size[]={1.31f,1.58f,1.18f,1.516f,.839f,.816f,.918f,.823f};
        const float interval[]={-2.74f,-1.11f,.958f,-4.08f,-2.627f,-1.29f,-.081f,.854f};
        for(int i=0;i<8;++i) {
            // Use the axes of the masonry, including the .14 m skew
            // across each pot, for the low stems that cascade below it.
            float spin=dice(-.164f,.164f),dist=.237f*size[i];
            vec2 p=i<3?rim-ex*(4.485f-dist)+ez*interval[i]:rim+ex*interval[i]+ez*(4.907f-dist);
            float angle=yaw(i<3?-ex:ez)+spin;
            place(Rosebush,p,1.04f,size[i],i==3?1.727f:angle,i<3?.829f:dice(.133f,.817f));
            if(i==1||i==3) {
                auto& pots=groups[Rosebush].instances;
                climbingRoses.instances.push_back(pots.back());
                pots.pop_back();
            }
        }
        // Leave an open bay between the rose and the corner pot for
        // the pedestrian looking down at the shoal from the coping.
        place(Rosebush,rim-4.19f*ex+2.083f*ez,1.04f,1.081f,yaw(-ex)+.059f,.727f);
        // Stagger the small bowls along the base of the pavilion.
        vec2 bay(-864.692f,1357.956f),fwd=unit(vec2(.961f,-.275f));
        for(int k=0;k<2;k++) {
            float s=(k%2?.783f:.646f);
            place(Rosebush,bay-(3.86f-.225f*s)*fwd+(2.584f+.792f*k)*perp(fwd),
                  1.104f,s,yaw(-fwd)+(k-1)*.092f,k%2?.263f:.72f);
        }
        for(int k=0;k<5;k++){
            float s=k%2?.692f:.834f;
            place(Rosebush,vec2(-864.676f,1366.465f)-(2.602f-.222f*s)*ex+(-2.89f+1.14f*k)*ez,
                  1.096f,s,yaw(-ex)-k*.021f,.152f+.081f*k);
        }
        // Finish the low white pots in the last bay. Keep clear of its
        // projecting hexagonal post at the midpoint of the western face.
        vec2 end(-863.421f,1372.301f),axis=unit(vec2(.982f,-.188f));
        for(float v:{-2.38f,-1.143f,1.092f,2.304f}){
            float scale=v<0?.783f:.704f;
            place(Rosebush,end-(3.2235f-.237f*scale)*axis+v*perp(axis),
                  1.122f,scale,yaw(-axis)+v*.087f,v<0?.771f:.428f);
        }
        // Rock and sedge fringe in the exposed pocket between masonry
        // platforms. Each basal clump follows the submerged terrain.
        Seed pocket{73168};
        for(int j=0;j<41;++j) {
            vec2 q{-871.21f+2.53f*pocket(),1356.41f+1.54f*pocket()};
            float h=ground(q),a=pocket(0,tau);
            if(h<-.13f||h>.89f||occupied(q,.036f))continue;
            if(h<.194f&&j%2==0){
                float size=pocket(.416f,.818f);
                place(j%6==0?Cairn:MossRock,q,h-size*.113f,size,a);
            }else if(h>.026f){
                place(h<.29f&&j%3==1?Rush:Tussock,q,h-.017f,pocket(.63f,1.087f),a);
                if(j%4==3)place(Hedge,q,h-.063f,pocket(.569f,.943f),a);
            }
        }
        // Giant evergreen reaching over the gate at Jingci, O09.
        vec2 court(-70.55f,1484.96f),east=unit(vec2(.992f,-.126f)),north=-perp(east);
        // The paving leaves 0.78 m to the trunk, enough for the buttress
        // to flare without crossing the edge of the shallow landing.
        auto elder=court-5.6f*east+25.9f*north;
        if(!occupied(elder,.672f))place(Forecourt,elder,ground(elder)-.031f,1.f,-.126f,.39f,1);
        tree(Camphor,{-91.22f,1495.62f},1.144f,-1.163f,.528f,0);
        tree(Camphor,court+11.f*east+18.3f*north,1.109f,3.357f,.693f,1);
    }

    void willows() {
        // Liulang T05. Mature trees flank the actual 55 m diagonal path.
        // The pale trunk zone, exposed soil and low stone lining follow the
        // walkway. No continuous hedge between the lake and the viewer.
        vec2 start(575.94f,379.38f),bridge(540.06f,337.52f);
        vec2 u=unit(bridge-start),v=perp(u);
        float length=distance(bridge,start);
        for(int row=-3;row<=2;++row)if(row) {
            float sign=row<0?-1.f:1.f;
            float side=sign*(2.943f+3.37f*(std::abs(row)-1));
            float shift=dice(.873f,2.48f);
            for(float s=-14.f+shift;s<length+4.f;s+=dice(3.35f,4.46f)) {
                vec2 p=start+u*s+v*(side+dice(-.204f,.217f));
                Form f=std::abs(row)<=2?Streamer:dice.index(3)?Willow:Streamer;
                float scale=dice(.913f,1.146f);
                float angle=yaw(v*sign)+dice(-2.713f,2.317f);
                tree(f,p,scale,angle,dice(.415f,.893f),1,2.43f);
                for(int i=0;i<5;++i) {
                    vec2 pos=p+spin(i*phyllo)*dice(.124f,.621f);
                    under(Tussock,pos,dice(.455f,.887f),i*phyllo);
                }
            }
        }
        for(float s=-11.f;s<length-2;s+=dice(.553f,.914f)) {
            vec2 p=start+s*u+(2.596f+dice(-.079f,.124f))*v;
            if(room(p,.44f))under(MossRock,p,dice(.579f,.982f),yaw(u)+dice(-.438f,.448f));
            for(int j=0;j<3;++j) {
                vec2 a=p+v*dice(.141f,.839f)+u*dice(-.361f,.388f);
                under(Tussock,a,dice(.651f,1.431f),float(j)*phyllo);
            }
            if(dice.index(3)==0)under(Hedge,p+1.023f*v,dice(.453f,.979f),s);
            if(dice.index(2))under(Litter,p-v*dice(.421f,1.113f),.896f,s);
        }
        // The promenade and the winding stream are less formal than the
        // axial walk, with room for gaps, bridges and views of the water.
        for(auto& route:paths()) {
            vec2 p=.5f*(route.a+route.b);
            if(p.x<387||p.x>807||p.y<126||p.y>510||route.route!=3)continue;
            vec2 axis=unit(route.b-route.a);
            for(float d=dice(1,4);d<distance(route.a,route.b);d+=dice(5.1f,7.7f)) {
                for(float sign:{-1.f,1.f})if(dice()<.844f) {
                    vec2 across=perp(axis)*sign;
                    vec2 pt=route.a+d*axis+(.5f*route.width+dice(.83f,1.669f))*across;
                    float angle=yaw(across)+dice(-1.23f,1.24f);
                    tree(dice.index(2)?Willow:Streamer,pt,dice(.822f,1.196f),angle,-1,1,3.7f);
                }
            }
        }
    }
    bool bridgeEnd(vec2 p)const {
        for(auto& b:spans) {
            vec2 d=p-b.center;
            if(std::abs(dot(d,b.axis))<b.length*.5f+1.2f&&
               std::abs(dot(d,perp(b.axis)))<b.width*.5f+4.133f)return true;
        }
        return false;
    }
    void causeways() {
        for(const auto& route:paths()) {
            if(route.route!=1&&route.route!=2)continue;
            bool su=route.route==1;
            vec2 u=unit(route.b-route.a),v=perp(u);
            float span=distance(route.a,route.b);
            int steps=std::max(1,int(std::round(span/(su?5.38f:5.07f))));
            for(float sign:{-1.f,1.f}) {
                vec2 out=v*sign;
                float direction=yaw(out);
                for(int i=0;i<steps;++i) {
                    float s=(i+.5f+dice(-.115f,.115f))*span/steps;
                    vec2 at=route.a+u*s;
                    float offset=su?4.21f:6.11f;
                    vec2 p=at+out*(offset+dice(-.219f,.238f));
                    if(bridgeEnd(p))continue;
                    bool peach=(i&1)==int(sign<0);
                    Form cultivar=peach?Peach:Streamer;
                    float scale=dice(.858f,1.223f)*(peach?1.084f:1.f);
                    float angle=direction+(peach?pi:0.f)+dice(-1.376f,1.331f);
                    bool first=tree(cultivar,p,scale,angle,-1,0,3.355f);
                    if(!first&&!su) {
                        p+=out*2.213f;
                        first=tree(cultivar,p,scale,angle,-1,0,3.524f);
                    }
                    // A broader old canopy covers sections of Su Causeway.
                    if(su&&dice()<.641f) {
                        vec2 a=at+out*dice(7.13f,9.63f)+u*dice(-2.19f,2.15f);
                        float t=dice();
                        Form f=t<.41f?Avenue:t<.78f?Camphor:Yellow;
                        if(!bridgeEnd(a))tree(f,a,dice(.784f,1.14f),direction+pi,-1,0,4.95f);
                    }
                    if(!first)continue;
                    if(dice()<.518f)under(Litter,p+u*.553f,dice(.641f,.969f),s);
                    int n=detail(p)?8:2;
                    for(int j=0;j<n;++j) {
                        vec2 a=p+u*dice(-2.05f,2.05f)+out*dice(-.707f,1.244f);
                        under(Tussock,a,dice(.481f,1.001f),s+j);
                    }
                    if(dice()<.364f)under(Hedge,p+out*dice(1.1f,2.8f),dice(.656f,1.279f),s);
                }
            }
        }
    }
    // Small groups follow the silhouette and aspect of the gardens, with
    // individual trunk locations varying but never overriding deck tests.
    void group(Form f,vec2 at,vec2 spread,int count,float size,float hue=-1,float paint=0) {
        for(int i=0;i<count;++i) {
            float scale=size*dice(.774f,1.194f);
            float angle=dice(0,tau);
            vec2 p=at+spread*spin(i*phyllo+angle*.131f)*std::sqrt((i+.022f)/count);
            float value=hue<0?-1:clamp(hue+dice(-.167f,.184f),.04f,.988f);
            tree(f,p,scale,angle,value,paint,f==Cypress?2.73f:3.746f);
        }
    }
    void groves() {
        // _K1A1566 and 1575. Copper spires above the evergreen belt, a
        // taller cluster on the eastern corner, opening beside the pavilion.
        tree(Willow,{-1675.6f,-892.8f},1.32f,1.742f,.688f);
        for(int i=0;i<71;++i) {
            float x=dice(-1720,-1658),z=dice(-895.77f,-892.31f);
            vec2 p{x,z};
            float scale=dice(.734f,1.732f);
            // Reserve the two-metre approach in line with the south door.
            // Draw the size even for skipped shrubs to keep the grove seed.
            vec2 forecourt=p-vec2(-1685.56f,-904.17f);
            if(std::abs(dot(forecourt,unit(vec2(.998f,.058f))))>1.13f+1.13f*scale)
                under(Hedge,p,scale,i*phyllo);
        }
        group(Cypress,{-1689,-926},{52,12},64,.857f,.398f);
        group(Cypress,{-1667,-905},{9,16},21,.969f,.411f);
        group(Cypress,{-1723,-905},{21,9},17,.729f,.809f);
        group(Camphor,{-1703,-906},{19,11},28,.902f,.556f);
        group(Camphor,{-1674,-894},{11,9},16,.937f,.577f);
        group(Camphor,{-1684,-913},{19,7},18,.838f,.621f);
        group(Yellow,{-1718,-910},{21,12},23,.932f,.674f);
        group(Maple,{-1669,-892},{8,4},6,.823f,.882f);
        // _K1A1595. Low, broad eastern bank and spires on the west side.
        tree(Elder,{-1373,-577},.811f,.29f,.59f);
        tree(Camphor,{-1368,-571},.967f,.78f,.704f);
        tree(Elder,{-1328,-580},.957f,2.79f,.49f);
        group(Camphor,{-1315,-588},{20,11},28,1.032f,.594f);
        group(Avenue,{-1308,-591},{27,13},22,1.097f,.357f);
        group(Camphor,{-1377,-575},{18,7},15,.829f,.442f);
        group(Cypress,{-1402,-569},{24,10},26,1.047f,.601f);
        // The plane trees beside Xiling, _K1A1526.
        group(Avenue,{-1047,-975},{16,14},18,1.173f,.193f);
        group(Yellow,{-1098,-1027},{21,19},23,1.117f,.148f);
        group(Willow,{-1106,-1009},{18,9},11,.925f,.55f);
        group(Avenue,{136,-1871},{84,9},34,.993f,.28f,1);
        group(Camphor,{-364,-1065},{31,25},41,1.087f,.49f);
        // Low spreading maples after _K1A1365 / 1398 / 1404.
        group(Maple,{-884,1377},{31,18},31,1.046f,.387f);
        group(Yellow,{-865,1378},{31,17},23,1.173f,.791f);
        group(Camphor,{-866,1324},{17,31},27,1.112f,.653f);
        group(LowMaple,{-968,1358},{62,48},75,1.129f,.312f);
        group(Cypress,{13,1194},{49,18},31,.984f,.779f);
        group(Camphor,{12,1232},{74,43},107,1.089f,.486f);
        group(Elder,{-72,1527},{73,71},73,1.231f,.36f);
        group(Maple,{-2589,-545},{62,42},67,.889f,.442f);
        tree(Willow,{-460.87f,537.81f},.83f,-1.52f,.67f);
        group(Willow,{-423,421},{135,132},149,.843f,.622f);
    }
