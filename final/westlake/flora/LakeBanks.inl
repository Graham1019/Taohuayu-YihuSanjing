    // Understorey between trunks. A longer final LOD is confined to these
    // few clumps so the hedges elsewhere still disappear at their old range.
    void copse(vec2 p,vec2 axis,float halfLength,float spread,float scale) {
        Seed patch(salt(p,21071991u));
        for(float s=-halfLength;s<halfLength;s+=patch(.611f,1.316f)) {
            vec2 q=p+axis*s+perp(axis)*patch(-spread,spread);
            float y=ground(q),size=scale*patch(.581f,1.218f);
            float hue=patch(.061f,.24f);
            float turn=patch(0,tau);
            if(y<.182f||occupied(q,1.12f*size)||accessLane(q)
               ||pathDistance(q)<.716f*size||!sight(q,y,size*1.27f))continue;
            place(BankShrub,q,y-.073f,size,turn,hue);
        }
    }

    // The shore gardens are the last pass. No rejected tree here can
    // consume a draw from the original woodland or change another shore.
    void lakeBanks() {
        vec2 bridge=anchor("yudai"),axis=unit(vec2(.955f,-.298f));
        auto bank=[&](float along,float across){return bridge+axis*along+perp(axis)*across;};
        float angle=yaw(axis);
        // Keep the actual footings, scales and collision cylinders. These
        // two conifer forms share Cypress's trunk and height. The row
        // beside the dam is in shade, the open-water grove in the north
        // sheds its copper foliage in winter.
        auto& old=groups[Cypress].instances;
        old.erase(std::remove_if(old.begin(),old.end(),[&](Instance i){
            vec2 p(i.posScale.x,i.posScale.z);
            float along=dot(p-bridge,axis),across=dot(p-bridge,perp(axis));
            bool west=along< -32&&along> -104&&across> -24&&across<14;
            bool court=p.x> -1712&&p.x< -1611&&p.y> -969&&p.y< -890;
            if(!west&&!court)return false;
            Form type=west?LakeFir:Redwood;
            if(west)i.info.x*=.184f;
            i.info.w=float(shapeOf(type).material);
            groups[type].instances.push_back(i);
            return true;
        }),old.end());

        // Three slivers between a trestle and the bank, and a position
        // outside the centre of the pavilion forecourt, have been checked
        // individually. Only the exposed flank of the trestle uses less
        // than the usual 2.55 m setback for roof overhangs.
        auto narrow=[&](vec2 p,float scale,float turn,float hue,bool trestle){
            float y=ground(p);
            if(y<.59f||pathDistance(p)<.74f||accessLane(p)||!room(p,3.28f)
               ||occupied(p,trestle?.9f:-1.f)||!sight(p,y,scale*16.f))return;
            place(LakeCamphor,p,y-.035f,scale,turn,hue);
        };
        narrow(bank(-20.5f,-5.83f),1.056f,angle-.323f,.193f,true);
        narrow(bank(-26.6f,-6.32f),.876f,angle-1.19f,.124f,true);
        narrow(bank(18.9f,-5.94f),1.016f,angle-2.73f,.247f,true);
        tree(LakeCamphor,bank(17.15f,7.51f),1.053f,angle+2.74f,.224f);
        tree(LakeCamphor,bank(24.3f,9.38f),1.325f,angle+1.511f,.149f);
        tree(LakeCamphor,bank(31.75f,-9),1.041f,angle-1.793f,.084f);
        tree(LakeCamphor,bank(41,-7),1.418f,angle-1.18f,.316f);
        tree(LakeCamphor,bank(51,-10.5f),1.541f,angle-1.88f,.169f);
        tree(LakeCamphor,bank(55,1.75f),1.127f,angle+2.931f,.376f);
        tree(LakeCamphor,bank(62.5f,-10.5f),1.372f,angle-2.812f,.288f);
        tree(LakeCamphor,bank(70,-5),1.442f,angle-.433f,.129f);
        tree(LakeCamphor,bank(77,-4),1.088f,angle+.15f,.07f);
        tree(LakeCamphor,bank(81.25f,-10.75f),.832f,angle-2.84f,.158f);
        tree(LakeCamphor,bank(73.5f,-10.5f),.643f,angle-.212f,.115f);
        tree(LakeCamphor,bank(-36.5f,.5f),.866f,angle+.762f,.296f);
        tree(LakeCamphor,bank(-39,-8.5f),.972f,angle-1.21f,.184f);
        tree(LakeCamphor,bank(-51.5f,-8.5f),.907f,angle-1.82f,.162f);
        tree(LakeCamphor,bank(-64.75f,-10.75f),1.124f,angle-.631f,.238f);
        tree(LakeCamphor,bank(-72,-11),.721f,angle-2.903f,.123f);
        tree(LakeFir,bank(-44,-8.75f),1.282f,1.66f,.097f);
        tree(LakeFir,bank(-52,-2),1.829f,.419f,.209f);
        tree(LakeFir,bank(-61.25f,-.25f),1.666f,2.955f,.219f);
        tree(LakeFir,bank(-68,-3),1.473f,3.155f,.157f);
        tree(LakeFir,bank(-74.75f,-5.25f),1.368f,1.79f,.146f);
        tree(LakeFir,bank(-79,-7),1.866f,-.333f,.128f);
        tree(LakeFir,bank(-85.25f,-3.5f),1.654f,-2.766f,.132f);

        // Yingxun. The side branches overhang the south bank. Taller
        // spires grow behind the hall or on the opposite peninsula.
        narrow({-1680.54f,-892.36f},.954f,.682f,.671f,false);
        // A small row of willows growing clear of the approach and
        // the sightline through the centre of the arched bridge.
        tree(Willow,{-1673.f,-890.5f},2.245f,1.78f,.341f,0,2.2f);
        tree(Willow,{-1677.75f,-891.125f},1.849f,1.331f,.528f,0,2.72f);
        tree(Willow,{-1667.625f,-890.f},2.115f,2.617f,.184f,0,2.7f);
        tree(LakeCamphor,{-1698.75f,-904},.846f,-2.377f,.65f);
        tree(LakeCamphor,{-1696.25f,-917},1.161f,-2.471f,.719f);
        tree(LakeCamphor,{-1687.5f,-917.9f},1.155f,-2.294f,.622f);
        tree(LakeCamphor,{-1669.25f,-898.75f},1.19f,2.041f,.682f);
        tree(Redwood,{-1697.75f,-928.75f},1.114f,-2.391f,.665f);
        tree(Redwood,{-1691,-929},1.157f,1.618f,.483f);
        tree(Redwood,{-1684,-926},1.079f,-2.32f,.384f);
        tree(Redwood,{-1679,-927},1.169f,1.13f,.572f);
        tree(Redwood,{-1683.15f,-922.03f},1.254f,.763f,.653f);
        tree(Redwood,{-1679.75f,-923.07f},1.215f,-1.316f,.473f);
        tree(Redwood,{-1674.75f,-923.75f},1.218f,.056f,.719f);
        tree(Redwood,{-1668.75f,-894},1.223f,-.569f,.562f);
        tree(Redwood,{-1661,-904},1.501f,2.813f,.492f);
        tree(Redwood,{-1664.75f,-890.5f},1.916f,1.313f,.642f);
        tree(Redwood,{-1656.5f,-895},1.828f,-.356f,.471f);
        tree(Redwood,{-1636.25f,-920.5f},1.994f,1.369f,.639f);
        tree(Redwood,{-1627.75f,-913.5f},2.049f,-1.921f,.397f);
        tree(Redwood,{-1643,-928.25f},1.931f,-2.972f,.559f);
        tree(Redwood,{-1644.75f,-920.25f},1.611f,1.485f,.431f);

        // Xiling. Framing trees stay outside the through route and a
        // stretch of open water under the arch leads to the distant hill.
        vec2 origin=anchor("xiling"),u=unit(vec2(.6796f,.7336f));
        auto avenue=[&](float x,float z){return origin+x*u+z*perp(u);};
        tree(LakePlane,avenue(-34,-15),2.116f,2.472f,.128f);
        tree(LakePlane,avenue(-31,-21),1.551f,-2.917f,.258f);
        tree(LakeCamphor,avenue(-29,-13),.974f,-.642f,.145f);
        tree(LakePlane,avenue(36,-9),1.671f,.342f,.184f);
        tree(LakePlane,avenue(41,-10),1.507f,1.411f,.343f);
        tree(LakePlane,avenue(53,16),1.571f,2.924f,.207f);
        tree(LakePlane,avenue(38,22),1.404f,-.531f,.139f);
        tree(LakeCamphor,avenue(49,19.25f),.794f,2.88f,.152f);
        tree(LakeCamphor,avenue(49.25f,31.5f),.707f,-2.755f,.142f);

        copse(bank(-36,-7.73f),axis,8.1f,1.38f,1.89f);
        copse(bank(-24.4f,-6.36f),axis,6.f,.57f,1.261f);
        copse(bank(-47,-2.4f),axis,9.6f,1.21f,2.951f);
        copse(bank(-73,-8.4f),axis,23.3f,3.92f,2.634f);
        copse(bank(32,-8.05f),axis,12.1f,1.661f,2.481f);
        copse(bank(56,-5.3f),axis,25.21f,3.31f,3.454f);
        copse(bank(76,-7.37f),axis,10.3f,1.43f,2.731f);
        copse({-1712,-908},{1,0},17.45f,3.118f,2.671f);
        copse({-1703,-900},{1,0},9.61f,1.222f,2.563f);
        copse({-1671,-901},{1,0},10.27f,2.824f,2.714f);
        copse({-1664,-893},{1,0},7.45f,1.192f,1.964f);
        copse({-1633,-921},{1,0},11.61f,2.493f,2.883f);
        copse(avenue(46,19),u,15.452f,4.11f,2.731f);
        copse(avenue(40,-8.9f),u,11.37f,1.26f,2.571f);
        copse(avenue(-35,-11),u,9.18f,2.16f,2.34f);
    }
