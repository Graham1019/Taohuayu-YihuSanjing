    Form woods(vec2 p,float x,float band,bool edge,float y)const {
        if(p.x>80&&p.x<223&&p.y<-1826)return Avenue;
        bool willow=p.x>374&&p.x<898&&p.y>41&&p.y<733;
        bool pond=p.x>-1241&&p.x<-723&&p.y>1037&&p.y<1664;
        bool orchard=p.x>-1894&&p.x<-1313&&p.y>-1027&&p.y<-471;
        bool island=p.x>-618&&p.x<-220&&p.y>239&&p.y<578;
        if(willow) {
            if(x<.34f)return Streamer;
            if(x<.68f)return Willow;
        }
        if(pond) {
            if(x<.28f)return edge?LowMaple:Maple;
            if(x<.53f)return x<.32f?Maple:Yellow;
        }
        if(orchard) {
            if(x<.245f)return Cypress;
            if(x<.33f)return Yellow;
            if(x<.64f)return Camphor;
        }
        if(edge) {
            if(x<(island?.42f:.29f))return x<.133f?Streamer:Willow;
            if(x<.492f)return LowMaple;
            if(x<.612f)return Yellow;
            if(x<.758f)return Elder;
            if(x<.83f)return Cypress;
            return Camphor;
        }
        if(y>6) {
            float patch=.493f+.276f*std::sin(p.x*.0092f+p.y*.0161f)
                       +.154f*std::sin(p.x*.0211f-p.y*.0186f)+.049f*band;
            if(patch>.842f&&x<.225f)return Cypress;
            if(patch>.637f&&x<.374f)return Yellow;
            if(patch>.713f&&x>.819f)return Maple;
            return x<.346f?Elder:Camphor;
        }
        if(x<.097f)return Maple;
        if(x<.122f)return Peach;
        if(x<.157f)return Cypress;
        if(x<.279f)return Yellow;
        if(x<.351f)return Avenue;
        if(x<.561f)return Elder;
        return Camphor;
    }

    void beach(vec2 p,vec2 land,float rate) {
        if(accessLane(p)||occupied(p,.375f)||bridgeEnd(p))return;
        if(p.x>78&&p.x<189&&p.y<-1852)return;
        if(p.x> -938.f&&p.x< -922.f&&p.y>1355&&p.y<1373) {
            float angle=yaw(perp(land));
            for(int j=0;j<3;++j) {
                vec2 a=p+land*dice(-.267f,.462f)+perp(land)*(.476f*(j-1));
                float h=ground(a);
                if(h<-.416f||h>1.f)continue;
                bool tall=dice()<.327f;
                place(tall?Cairn:MossRock,a,clamp(.197f+.462f*h,.061f,.456f),
                      dice(.682f,1.158f),angle+dice(-.541f,.419f));
                under(Tussock,a+land*dice(.339f,1.214f),dice(.684f,1.383f),angle+j);
            }
            vec2 q=p-land*dice(.965f,4.281f);
            if(ground(q)<-.14f)place(Flotsam,q,0,dice(.576f,1.343f),angle);
            return;
        }
        bool close=detail(p);
        float band=variation(p);
        bool avenue=p.x>382&&p.x<682&&p.y>64&&p.y<584;
        if(dice()<rate*(close?.223f:.126f)) {
            vec2 a=p+land*dice(1.213f,3.899f);
            Form f=woods(a,dice(),band,true,1);
            float angle=yaw(-land)+dice(-.846f,.79f);
            float scale=dice(.767f,1.16f);
            tree(f,a,scale,angle,-1,avenue?1.f:0.f,4.613f);
        }
        if(dice()<rate*(close?.44f:.154f)) {
            vec2 a=p+land*dice(.876f,2.447f);
            under(Hedge,a,dice(.623f,1.436f),yaw(-land));
        }
        // Pools, exposed soil and quiet stretches of unbroken turf between
        // the denser beds. No uniform continuous edging around the lake.
        float rough=std::sin(p.x*.115f+p.y*.221f+1.367f*band);
        float angle=yaw(perp(land))+dice(-.541f,.394f);
        if(dice()<rate*(close?.562f:.116f) && rough>-.732f) {
            int count=close?2:1;
            for(int j=0;j<count;++j) {
                vec2 a=p+perp(land)*(.647f*j)+land*dice(-.098f,.481f);
                bool tall=band>.42f&&dice()<.413f;
                float s=dice(.582f,1.246f);
                float y=ground(a);
                if(y>-.29f&&y<.78f) {
                    y=std::max(y-.045f,-.087f);
                    place(tall?Cairn:MossRock,a,y,s,angle+.441f*j);
                }
            }
        }
        if(rough<.52f && dice()<rate*(close?.77f:.093f)) {
            bool reed=band<.396f;
            int count=close?3:2;
            for(int k=0;k<count;++k) {
                vec2 a=p+land*dice(.134f,.931f)+perp(land)*dice(-.517f,.542f);
                float y=ground(a);
                if(y<-.132f||pathDistance(a)<.12f)continue;
                place(reed?Rush:Tussock,a,y-.027f,dice(.654f,1.423f),angle+k);
            }
        }
        if(close&&dice()<rate*.177f) {
            vec2 a=p-land*dice(.981f,3.771f);
            if(bankDistance(a)<-.59f)place(Flotsam,a,0,dice(.631f,1.182f),angle);
        }
    }
    void fringe() {
        // Recover the exact tessellated shoreline on its submerged side.
        // This avoids a second shoreline file, interpolation errors along
        // narrow embankments, and duplicate land/water edge registrations.
        for(auto& batch:world.batches) {
            auto& m=batch.mesh;
            if(m.vertices.empty() || m.vertices.front().kind>Paving)continue;
            for(size_t j=0;j<m.indices.size();j+=3) {
                auto& a=m.vertices[m.indices[j]];
                if(a.kind!=Earth||a.part!=3.f)continue;
                std::array<vec3,3> q={a.p,m.vertices[m.indices[j+1]].p,m.vertices[m.indices[j+2]].p};
                for(int k=0;k<3;++k) {
                    vec3 x=q[k],y=q[(k+1)%3],other=q[(k+2)%3];
                    if(std::abs(x.y)>.012f||std::abs(y.y)>.012f||other.y>-.012f)continue;
                    vec2 d=flat(y-x),p=flat(x),shore=perp(unit(d));
                    if(dot(shore,flat(other-x))>0)shore=-shore;
                    float len=length(d);
                    wetMargin(p+.5f*d,shore,len);
                    dice=Seed(salt(p,8109681u));
                    int n=std::max(1,int(std::ceil(len/(detail(p)?1.284f:3.719f))));
                    for(int i=0;i<n;++i) {
                        float t=(i+dice(.11f,.909f))/n;
                        beach(p+d*t,shore,len/n);
                    }
                }
            }
        }
    }
    void stand(vec2 p,bool distant) {
        float y=ground(p);
        if(y<.91f)return;
        if(p.x>80&&p.x<139&&p.y<-1857&&p.y>-1876)return;
        bool close=detail(p);
        float band=variation(p);
        if(distant) {
            if(y<17||p.x>1632)return;
        }else if(!close&&p.x>822&&y<9&&bankDistance(p)>67)return;
        if(!close&&p.y<-2070&&y<4)return;
        // Ridges and selected walks have shorter spacing. In the eastern
        // city the planting falls away beyond the public lakeside strip.
        float w=close?.91f:y>17?.826f:.47f;
        if(!close&&y<2&&bankDistance(p)>72)w=.287f;
        if(dice()>w*mix(.526f,1.365f,band))return;
        float scale=dice(.824f,1.286f)*(distant?1.262f:y>8?1.139f:1.f);
        Form f=woods(p,dice(),band,false,y);
        if(y>9.f&&!close&&(f==Camphor||f==Elder))scale*=1.117f;
        float hue=band*.495f+dice(.023f,.502f);
        if(y>6.f)hue*=.484f;
        float angle=dice(0,tau);
        if(!tree(f,p,scale,angle,hue,0,close?4.226f:5.742f))return;
        if(distant)return;
        if(close) {
            int n=2+dice.index(4);
            for(int j=0;j<n;++j) {
                vec2 d=spin(j*phyllo+angle);
                vec2 q=p+d*dice(.748f,3.862f);
                Form plant=dice.index(3)?Tussock:Hedge;
                under(plant,q,dice(.763f,1.395f),angle+j);
            }
            if(dice()<.764f)under(Litter,p+spin(angle)*dice(.74f,2.131f),1.f,angle);
        }else if(y<6&&dice()<.104f)under(Hedge,p+spin(angle)*1.366f,dice(.791f,1.336f),angle);
    }
    void hinterland() {
        // Jitter only chooses candidates: slope, path, tree, camera and
        // building constraints determine which ones become final trunks.
        for(float z=-2360;z<2160;z+=11.36f)for(float x=-2980;x<1510;x+=11.36f) {
            vec2 p(x,z);
            dice=Seed(salt(p,6882401u));
            int n=detail(p)?3:1;
            for(int i=0;i<n;++i)stand(p+vec2{dice(-6.74f,6.74f),dice(-6.74f,6.74f)},false);
        }
        for(float z=-2970;z<3410;z+=24.57f)for(float x=-5670;x<1720;x+=24.57f) {
            if(x>=-2980&&x<=1510&&z>=-2360&&z<=2160)continue;
            dice=Seed(salt({x,z},5054291u));
            stand({x+dice(-14.11f,14.11f),z+dice(-14.11f,14.11f)},true);
        }
    }

    void carpet() {
        auto patch=[&](vec2 p,float radius) {
            float angle=dice(0,tau);
            for(int i=0;i<8;++i) {
                vec2 a=p+spin(i*phyllo+angle)*radius*std::sqrt(i*.125f);
                under(Sward,a,dice(.59f,1.341f),angle+i*phyllo);
            }
            if(dice()<.172f)under(Litter,p,dice(.711f,1.17f),angle);
        };
        vec2 origin(575.94f,379.38f),u=unit(vec2(540.06f,337.52f)-origin);
        for(int i=0;i<417;++i) {
            float t=dice(-8,51),v=dice(2.113f,6.491f)*(i%2?1:-1);
            patch(origin+u*t+perp(u)*v,dice(.428f,.983f));
        }
        for(int i=0;i<552;++i) {
            vec2 p={dice(-933.73f,-921.13f),dice(1356.81f,1372.51f)};
            if(ground(p)<.03f)continue;
            patch(p,dice(.297f,.813f));
            if(dice()<.47f)under(Litter,p,dice(.73f,1.281f),dice(0,tau));
        }
        for(int j=0;j<=PoolMaple;++j)for(auto& t:groups[j].instances) {
            vec2 p=flat(vec3(t.posScale));
            if(!detail(p)||dice()>.063f)continue;
            patch(p+spin(dice(0,tau))*dice(.282f,1.844f),dice(.516f,1.046f));
        }
    }
