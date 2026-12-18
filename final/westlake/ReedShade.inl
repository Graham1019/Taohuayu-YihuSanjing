// Oilcloth stretched over bamboo. The existing skiff has a longitudinal
// spar just above 1.84 m and the pair of steel stays at the stern. Three
// of the moving craft receive this independent, instanced shade in addition
// to the open hull. The same roll and heave are applied in westShape.
Mesh reedShade(bool close){
    SkiffTool b;
    const vec3 indigo(.126f,.263f,.31f),tea(.622f,.387f,.206f),joint(.318f,.213f,.121f),
        saffron(.967f,.624f,.214f),undyed(.911f,.848f,.695f),sunlit(1.046f,.964f,.833f),
        cord(.85f,.717f,.583f),red(.688f,.209f,.131f),X(1,0,0),Z(0,0,1);
    // Four bowed transverse battens, sides held on the outer frames.
    constexpr float start=-1.757f,span=3.554f;
    auto bend=[&](float t,float q){
        float r=q*q;
        float wave=std::sin(t*tau*1.5f);
        float crown=1.897f-.064f*(t-.5f)*(t-.5f);
        return vec3(start+span*t,crown-.309f*r-.093f*r*r-wave*wave*(.012f+.043f*r),.909f*q);
    };
    b.part=11;
    int rows=close?36:9,steps=close?22:10;
    for(int i=0;i<=rows;++i){
        float t=float(i)/rows;
        for(int k=0;k<=steps;++k){
            float q=2.f*k/steps-1;
            auto p=bend(t,q);
            vec3 te=bend(t+.001f,q)-bend(t-.001f,q),ped=bend(t,q+.001f)-bend(t,q-.001f);
            vec3 n=normalize(cross(ped,te));
            float f=sin(t*tau*1.5f);
            auto id=b.vertex(p,n,mix(undyed,sunlit,.611f*f*f+.121f*q*q),{t,q});
            if(i&&k)b.quad(id-(steps+2),id-steps-1,id,id-1);
        }
    }
    for(float side:{1.f,-1.f}){
        b.part=11;
        auto drape=[&](float t,float drop){
            float scallop=.5f*(1.f-std::cos(t*tau*12));
            float hem=.124f+.046f*scallop;
            return bend(t,side)+drop*(Z*(.016f+.014f*scallop)*side-up*hem);
        };
        int parts=close?96:12;
        for(int i=0;i<parts;i++){
            float t=float(i)/parts,u=float(i+1)/parts;
            auto row=[&](float y0,float y1,vec3 col){
                b.face(drape(t,y0),drape(t,y1),drape(u,y1),drape(u,y0),col);
            };
            if(close){row(0,.55f,undyed);row(.55f,.68f,red);row(.68f,.76f,cord);row(.76f,1,indigo);}
            else row(0,1,indigo*1.38f);
        }
        b.part=0;
        for(int j=0;j<=3;j++){
            float t=j/3.f;
            vec3 p=bend(t,side)-up*.022f;
            // The aft hoop meets the existing after beam. The fwd foot
            // lands at the raised bow platform. Two shorter poles over
            // the gunwales leave the seats and table free.
            float z=j==0?.753f:j==3?.589f:.735f;
            vec3 foot(p.x,j==3?.323f:.304f,z*side);
            b.rod(foot,p,.024f,.017f,tea,close?9:5);
            if(close){
                auto stem=p-foot;
                for(float h:{.024f,.41f,.794f,.943f,.984f})
                    b.rod(foot+stem*(h-.007f),foot+stem*(h+.007f),.026f-.007f*h,.026f-.007f*h,joint,8);
                auto arm=foot+stem*.73f;
                b.rod(arm,bend(t,side*.64f)-up*.024f,.014f,.018f,tea,7);
                for(int k=0;k<3;k++)b.cord(13,.0058f,cord,[&](float u){
                    auto d=radial(tau*u);
                    return foot+.089f*stem+(d.x*X+d.y*Z)*.027f+up*(.011f*k);
                });
            }
        }
        b.cord(close?32:6,.018f,tea,[&](float t){
            return bend(t,side)-up*.022f;
        });
        if(close){
            for(float t:{.033f,.967f}){
                auto p=bend(t,side)-up*.116f+Z*(side*.014f);
                // Knotted red tie and a thin bound tail.
                b.cord(22,.0068f,red,[&](float q){
                    float u=q*tau;
                    return p+X*(.049f*std::sin(u))+up*(.026f*std::sin(2*u))+Z*(.014f*std::cos(u));
                });
                b.rod(p,p-up*.094f,.0045f,.005f,red,6);
                b.rounded(p-up*.094f,{.014f,.018f,.014f},saffron,7);
                b.rod(p-up*.102f,p-up*.204f,.009f,.021f,red,8);
            }
            // Rolled-up indigo side curtains tied to the empty sections.
            for(int j:{0,2}){
                auto beam=[&](float f){return bend((j+.043f+.913f*f)/3.f,side*.945f)-up*.141f;};
                b.cord(18,.061f,indigo,[&](float u){return beam(u);},10);
                for(float s:{.18f,.78f})b.cord(20,.006f,cord,[&](float t){
                    auto e=radial(tau*t);
                    return beam(s)+(e.x*up+e.y*Z)*.0635f;
                });
            }
        }
    }
    for(int j=0;j<=3;j++){
        float t=j/3.f;
        b.cord(close?22:10,.022f,tea,[&](float u){return bend(t,2*u-1)-up*.023f;},close?8:5);
        if(j==0||j==3){
            b.cord(close?22:10,.017f,red,[&](float u){return bend(t,2*u-1);});
            if(close)b.cord(23,.009f,saffron,[&](float u){return bend(t,2*u-1)-up*.055f;});
        }
    }
    return std::move(b.m);
}
