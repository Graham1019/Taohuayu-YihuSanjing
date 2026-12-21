// A stand of emergent sedges on the southwest bank of Huxinting Island.
// Each tuft has its own root on the triangulated bed. The existing Sedge
// material supplies the seasonal tint and wind in all three passes.
struct IslandSedge : Pen {
    Mesh grow(int lod) {
        Seed rng(0x25271b88u);
        constexpr vec3 green(.248f,.352f,.143f), russet(.456f,.304f,.126f);
        for(int j=0;j<5;++j){
            vec3 root=direction(j*phyllo)*rng(.008f,.051f)-Y*.12f;
            float height=rng(1.23f,1.965f), run=rng(-.04f,.786f), side=rng(-.374f,.43f);
            vec3 tip=root+vec3(run,1.136f*height+.12f,side);
            vec3 bend{rng(.092f,.326f),0,rng(-.072f,.066f)};
            vec3 tint=green*rng(.69f,1.11f);
            auto point=[&](float t){return mix(root,tip,t)+bend*(t*t-t);};
            if(!lod)branch<5>({root,point(.25f),point(.5f),point(.75f),tip},.0068f,.0023f,5,tint,Sedge,0);
            else stem(root,tip,.0088f,.0036f,tint,Sedge,0,2);

            // Unequal rays carry the pendent, open seed sprays.
            for(int arm=0;arm<6;++arm){
                vec3 dir=direction(j+.6f+arm*phyllo);
                float spread=rng(.025f,.112f),rise=rng(.012f,.089f);
                vec3 knuckle=tip+dir*spread+Y*rise;
                float span=rng(.017f,.083f),fall=rng(.007f,.117f);
                vec3 end=knuckle+dir*span-Y*fall;
                stem(tip,knuckle,.00185f,.00128f,tint,Sedge,0,lod?1:2);
                if(!lod)stem(knuckle,end,.00128f,.00094f,tint,Sedge,0);
                for(int k=0;k<5;++k){
                    vec3 a=mix(knuckle,end,.2f*k);
                    vec3 ray=direction(k*phyllo+.57f*j+arm);
                    vec3 b=a+(ray*.69f+dir*.55f-Y*.98f)*rng(.012f,.031f);
                    if(!lod)blade(a,b,cross(ray,Y)*.0038f,Y+dir*.83f,mix(tint,russet,.34f+.1f*k),Sedge,0);
                }
                if(lod)blade(knuckle,end,cross(dir,Y)*.011f,Y+dir*.3f,mix(tint,russet,.34f),Sedge,0);
            }
        }
        for(int j=0;j<(lod?9:22);++j){
            float a=j*phyllo;
            vec3 side=direction(a),axis=cross(side,Y);
            float h=rng(1.413f,2.085f),lean=rng(.26f,.56f);
            vec3 origin=axis*rng(.025f,.075f)-Y*.12f;
            vec3 tint=green*rng(.54f,1.24f);
            float bow=rng(.106f,.417f);
            int rows=lod?2:6;
            for(int i=0;i<=rows;++i){
                float u=float(i)/rows,w=(.0065f+.0018f*(j%3))*(1.f-u*u*u);
                vec3 p=origin+axis*(lean*u*u)+Y*h*(u-bow*u*u*u);
                vec3 n=Y*(1.05f*u*u)-axis;
                auto k=v(p-w*side,n-side*.26f,tint*(.32f+.68f*u),Sedge,{u,0});
                v(p+w*side,n+side*.26f,tint*(.38f+.71f*u),Sedge,{u,1});
                if(i)quad(k-2,k-1,k+1,k);
            }
        }
        return std::move(mesh);
    }
};
void islandSedges(Model& model){
    Group g;g.center=Y*.88f;g.radius=1.86f;
    g.levels.push_back({IslandSedge{}.grow(0),0,12,true});
    g.levels.push_back({IslandSedge{}.grow(1),12,58,false});
    const vec2 tangent=normalize(vec2(-1.88f,-3.32f)),lakeward=-perp(tangent);
    auto stand=[&](float along,float off,float size,float yaw){
        vec2 p=vec2(-528.6f,-349.92f)+tangent*along+lakeward*off;
        float bed=ground(p);
        if(bed<-.46f||bed>.15f)return;
        float a=(-std::atan2(-tangent.y,-tangent.x)+yaw)*.5f;
        g.instances.push_back({vec4(lift(p,bed),size),vec4(0,sin(a),0,cos(a)),{.43f,fract(along*.731f),0,Meadow}});
    };
    stand(1.13f,.068f,.634f,-.715f); stand(1.24f,.162f,.545f,.395f);
    stand(1.58f,.165f,.772f,-.43f); stand(1.94f,.117f,.864f,.95f);
    stand(2.22f,.117f,.772f,.23f); stand(2.54f,.134f,.801f,-.78f);
    stand(2.86f,.095f,.85f,.815f); stand(3.04f,.064f,.901f,-.199f);
    stand(3.46f,.083f,1.008f,.326f); stand(3.79f,.077f,.973f,-.881f);
    stand(4.29f,.39f,.76f,.32f);
    stand(1.34f,.269f,.369f,-.93f); stand(2.66f,.281f,.494f,1.963f);
    stand(3.52f,.354f,.56f,-.806f);
    model.groups.push_back(std::move(g));
}
