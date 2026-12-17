    // One low limb of the mooring tree stretches towards the water. Its
    // smaller branches descend in short pinnate sprays while the upper
    // crown keeps the same wind field as the other autumn broadleaves.
    void landingLimb() {
        if(lod>2)return;
        vec3 o=main[3];
        std::array<vec3,8> branchLine{ o,o+vec3(.434f,.328f,-.062f),
            o+vec3(1.098f,.819f,.012f),o+vec3(1.714f,1.242f,.184f),
            o+vec3(2.474f,1.539f,.11f),o+vec3(3.463f,1.562f,-.099f),
            o+vec3(4.297f,1.168f,.053f),o+vec3(5.134f,.728f,.267f)};
        if(lod<=1) {
            auto sweep=smoothPath(branchLine);
            branch(sweep,.116f,.018f,lod==0?10:6,bark);
            if(lod==0)snowRidge(sweep,.116f,.018f);
        }else branch(branchLine,.117f,.017f,4,bark);
        Seed limbs{1343121};
        for(int i=0;i<15;++i) {
            vec3 start=branchLine[2+i%6];
            float sign=i%2==0?1.f:-1.f;
            vec3 turn(limbs(.334f,.967f),limbs(-.772f,.985f),sign*limbs(.356f,1.13f));
            vec3 joint=start+turn*.466f+.138f*Y;
            vec3 end=start+turn;
            float width=limbs(.019f,.044f);
            if(lod==0)branch(smoothPath(std::array<vec3,3>{{start,joint,end}}),width,.005f,5,bark);
            else stem(start,joint,width,.009f,bark,Trunk,-1,1);
            if(lod>0)stem(joint,end,.01f,.004f,bark,Trunk,-1,1);
            Seed tips(limbs.next());
            if(i%2==0)fan(tips,joint,unit(turn),.672f,.862f,3,lod==0?2:1);
            int n=lod==0?6:lod==1?4:2;
            for(int k=0;k<n;++k) {
                float a=k*phyllo+i*.624f;
                vec3 tip=k%3?end:joint;
                vec3 reach=unit(turn+direction(a)*.921f-Y*tips(.031f,.924f));
                vec3 last=tip+reach*tips(.323f,.723f);
                vec3 tangent=unit(cross(reach,Y));
                vec3 mid=mix(tip,last,.53f)+.11f*Y;
                if(lod<=1) {
                    stem(tip,mid,.0071f,.0046f,bark,Trunk,-1,1);
                    stem(mid,last,.0046f,.002f,bark,Trunk,-1,1);
                }
                int sprays=lod==0?4:lod==1?3:2;
                for(int j=0;j<sprays;++j) {
                    vec3 p=j<2?mid:last;
                    auto d=unit(reach*.59f+direction(j*phyllo+k)*.56f-Y*tips(.276f,1.337f));
                    float length=tips(.39f,.871f)*(lod==0?1.f:lod==1?1.173f:1.47f);
                    vec3 q=p+d*length;
                    q.y=std::max(q.y,.869f);
                    vec3 width=unit(tangent+direction(.762f*i+j)*.781f+Y*tips(-.514f,.529f));
                    width*=length*tips(.473f,.762f);
                    float lum=tips(.578f,.937f);
                    vec3 c=vec3(1.f,tips(.752f,.987f),.864f)*lum;
                    spray(p,q,width,.079f*Y,unit(Y*.693f+d*.47f),c,GoldLeaf,j%2?10:14,tips(),lod==0?3:1,1);
                    if(lod==0) {
                        vec3 petiole=mix(p,q,.81f)+.044f*Y;
                        stem(p,petiole,.0021f,.0011f,bark,Trunk,-1,1);
                        blade(petiole,q,unit(width)*.027f,unit(Y+d*.817f),c,Blade,tips());
                    }
                }
            }
        }
    }
