    // Plants at the two timber piers. Positive u points inland. Every edge
    // sample intersects the actual triangulated terrain, even where the
    // retaining slope turns sharply across the dock. The centre is left
    // clear from the water to the footpath, including the mooring posts.
    void landingBank(vec2 boat,vec2 inland,int index) {
        vec2 side=perp(inland);
        float angle=yaw(side);
        auto point=[&](float u,float v){return boat+u*inland+v*side;};
        auto shore=[&](float v){
            float lo=-4.f,hi=17.f;
            for(int i=0;i<12;++i) {
                float u=.5f*(lo+hi);
                if(ground(point(u,v))>0.f)hi=u;
                else lo=u;
            }
            return .5f*(lo+hi);
        };
        auto tuft=[&](Form f,float u,float v,float s,float a){
            vec2 p=point(u,v);
            float margin=(f==Hedge?.716f:f==Plume?.532f:f==Litter?.598f:.358f)*s;
            if(std::abs(v)<1.32f+margin||occupied(p,.23f)||pathDistance(p)<margin)return;
            if(u<.92f&&std::abs(v)<5.69f)return;
            float y=ground(p);
            if(f==Flotsam) {
                if(y<-.052f&&bankDistance(p)<-.37f&&std::abs(v)>2.61f&&u>.78f)
                    place(Flotsam,p,0,s,a);
                return;
            }
            if(y<-.083f)return;
            if(f==Litter||f==Sward) {
                vec3 n=slope(p,.239f);
                if(n.y>(f==Litter?.988f:.762f))place(f,p,y+.004f,s,a,-1,0,n);
            }else place(f,p,y-.029f*s,s,a);
        };
        for(float sign:{-1.f,1.f}) {
            float reach=index==0?(sign<0?17.8f:11.53f):14.68f;
            for(float t=1.634f;t<reach;t+=dice(.412f,.777f)) {
                float v=sign*t,u=shore(v);
                if(u<-.5f||u>14.f)continue;
                float bed=.44f*std::sin(1.26f*t+sign)+.392f*std::sin(.72f*t+index*4.1f);
                float outcrop=.62f+.267f*std::sin(1.133f*t+sign*1.28f)+.145f*std::sin(2.421f*t);
                // A stepped toe of partly submerged stones with small
                // breaks where reeds and low ground cover reach the water.
                for(int row=0;row<3;++row) {
                    if(row==2&&dice()>.542f)continue;
                    if(row==0&&dice()<.198f+.179f*bed)continue;
                    float offset=row==0?dice(-.627f,.211f):row==1?dice(.238f,.726f):dice(.857f,1.294f);
                    float span=u+offset,splay=v+dice(-.197f,.206f);
                    if(std::abs(splay)<1.593f||span<.831f)continue;
                    vec2 p=point(span,splay);
                    float y=ground(p);
                    if(y<-.62f||y>1.24f||occupied(p,.247f))continue;
                    bool tall=row==1&&(bed<-.191f||outcrop>.765f)&&dice()>.394f;
                    float size=dice(.544f,1.217f)*(.649f+.687f*outcrop);
                    size=std::min(size,(std::abs(splay)-1.24f)/(tall?.88f:.57f));
                    if(size<.41f)continue;
                    float base=row==0?clamp(.084f+y*.418f,-.139f,.211f):
                           y+size*(tall?-.117f:dice(-.103f,.049f));
                    place(tall?Cairn:MossRock,p,base,size,angle+dice(-.871f,.656f));
                }
                for(int j=0;j<9;++j) {
                    float a=dice(.652f,2.539f),vv=v+dice(-.371f,.334f);
                    Form plant=j%3?Sward:Tussock;
                    float size=dice(.719f,1.44f)*(j%3?1.087f:1.27f);
                    tuft(plant,u+a,vv,size,dice(0,tau));
                }
                if(outcrop<.749f)for(int j=0;j<4;++j)
                    tuft(Tussock,u+dice(.078f,.729f),v+dice(-.32f,.31f),dice(1.12f,1.867f),t+j);
                if(bed>.126f&&t>2.55f) {
                    for(int j=0;j<5;++j) {
                        float size=dice(.644f,1.394f)*(.889f+.258f*bed);
                        tuft(Plume,u+dice(.079f,1.229f),v+dice(-.524f,.477f),size,dice(0,tau));
                    }
                }
                if(bed<.43f&&t>3.1f) {
                    tuft(Hedge,u+dice(1.51f,2.974f),v,dice(.767f,1.529f),dice(0,tau));
                    if(dice()<.63f)tuft(Hedge,u+3.21f,v+dice(-.581f,.569f),dice(.88f,1.45f),angle);
                }
                if(dice()<.821f)tuft(Flotsam,u-dice(.687f,2.038f),v,dice(.729f,1.14f),angle+t);
                if(dice()<.39f&&t>4.f)tuft(Flotsam,u-dice(2.036f,3.717f),v,dice(.783f,1.34f),t);
                // Shadows under each branch are dotted with dry leaves.
                for(int j=0;j<4;++j) {
                    float up=u+dice(2.269f,6.415f);
                    tuft(Litter,up,v+dice(-.4f,.442f),dice(.736f,1.147f),dice(0,tau));
                    tuft(Sward,up,v+dice(-.39f,.378f),dice(.723f,1.097f),dice(0,tau));
                }
            }
        }
    }
    void landings() {
        tree(ShoreAlder,{-514.21f,531.06f},1.165f,.418f,.693f,0,3.42f);
        tree(Willow,{-497.16f,535.24f},.846f,2.122f,.706f,0,3.23f);
        tree(ShoreAlder,{-894.87f,652.87f},.893f,-.754f,.876f,0,3.11f);
        tree(Willow,{-894.74f,634.81f},1.026f,.66f,.731f,0,3.11f);
        landingBank({-502,543},{0,-1},0);
        landingBank({-884,644},{-1,0},1);
    }
