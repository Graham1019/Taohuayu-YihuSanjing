// The short stone arch and the two level approaches are one structure. The
// spandrels, stair nosings and side caps all meet the same surveyed stations.
void lotusStoneBridge(Site& h,Frame b,float north,float south,bool eastern){
    constexpr float level=1.078f;
    const float crest=eastern?1.887f:1.836f,cap=eastern?2.471f:2.406f;
    const float half=eastern?.751f:.776f,run=eastern?1.803f:1.744f,foot=half+run;
    const float width=eastern?1.18f:1.057f,out=width+.108f,side=width-.082f;
    const float spring=-.385f,r=eastern?1.765f:1.684f,R=r+.211f;
    const Paint gray(0x676960),soot(0x444842),rail(0x64665f),wet(0x4a5845,Moss);
    auto deck=[&](float x){
        float t=std::clamp((std::abs(x)-half)/run,0.f,1.f);
        return glm::mix(crest,level,t);
    };
    auto stone=[&](int i,float a=1){return gray.shade(a*(.914f+.158f*noise(307+i*643)));};
    // Six rises. The walking plane tracks the middle of each tread, within
    // half a riser of the stone surface, and meets both landings without a lip.
    h.floor(b,2*half+.003f,2*out,crest);
    ledge(h,b,crest,2*half,2*side,stone(5),.193f,false);
    for(float k:{-1.f,1.f}){
        h.floor(b.move(k*(foot+half)*.5f,0),run+.003f,2*out,(crest+level)*.5f,k*(level-crest)/run);
        auto ramp=[&](float t,float y,float z){return b(k*(half+run*t),y,z);};
        for(int j=0;j<=6;j++){
            float x=std::max(0.f,(j-.5f)/6),z=std::min(1.f,(j+.5f)/6);
            float y=glm::mix(crest,level,j/6.f);
            auto a=ramp(x,y,-side),d=ramp(z,y,-side),c=ramp(z,y,side),p=ramp(x,y,side);
            face(h.s,a,p,c,d,stone(j+17*int(k)));
            if(j<6){
                auto drop=up*((crest-level)/6);
                face(h.s,d,c,c-drop,d-drop,stone(j,.83f));
                plank(h.d,d-up*.024f,c-up*.024f,.022f,.045f,stone(j,1.075f),51);
                plank(h.f,d-up*.057f,c-up*.057f,.007f,.013f,soot,51);
            }
        }
        for(float sign:{-1.f,1.f}){
            // A thin continuous side fascia closes the stair ends above the barrel.
            float z=sign*side;
            for(int j=0;j<6;j++){
                float t0=j/6.f,t1=(j+1)/6.f;
                float y0=glm::mix(crest,level,t0),y1=glm::mix(crest,level,t1);
                face(h.s,ramp(t0,y0+.075f,z),ramp(t1,y1+.075f,z),
                    ramp(t1,y1-.205f,z),ramp(t0,y0-.205f,z),gray);
            }
        }
    }
    auto capstone=[&](float x,float z,float y,float top,int idx,bool end){
        float size=end?.193f:.169f;
        auto f=b.move(x,z);
        Paint material=rail.shade(.937f+.122f*noise(611+idx));
        box(h.m,f,.5f*(y+top)-.0195f,size,top-y+.009f,size,material,15);
        box(h.m,f,top-.027f,size+.013f,.024f,size+.013f,material.shade(1.031f),31);
        squareCoping(h,f,top-.015f,size+.013f,material);
        box(h.d,f,y+.074f,size+.03f,.124f,size+.03f,material.shade(.93f),31);
        box(h.d,f,y+.143f,size+.011f,.018f,size+.011f,material,15);
    };
    auto panel=[&](float x0,float x1,float z,float t0,float t1,bool solid){
        float y0=deck(x0),y1=deck(x1);
        vec3 p=b(x0,y0,z),q=b(x1,y1,z);
        h.wall(xz(p),xz(q),.086f,std::min(y0,y1)-.042f,std::max(t0,t1));
        plank(h.s,p-up*.078f,q-up*.078f,.227f,.306f,rail,51);
        plank(h.m,p-up*.193f,q-up*.193f,.246f,.082f,stone(61,.87f),51);
        plank(h.d,p+up*.059f,q+up*.059f,.236f,.034f,stone(8,1.086f),51);
        auto a=b(x0,t0-.194f,z),d=b(x1,t1-.194f,z);
        if(eastern&&solid&&x0==-half&&x1==half&&z<0){
            // The photographed crest. A single mortised block rather than an
            // opaque infill, with an undercut coping. Keep the collision rail.
            appendStudio(h.world,h.s,"panel/lotus-crest",b(0,crest,z),b.u);
        }else if(solid){
            // The short raised panel has a shallow opening underneath it.
            plank(h.s,a,d,.139f,.249f,rail.shade(.948f),51);
            plank(h.m,a+.107f*up,d+.107f*up,.159f,.056f,gray,51);
            plank(h.d,a-.117f*up,d-.117f*up,.157f,.033f,rail.shade(.906f),51);
        }else{
            auto rise=up*.055f;
            plank(h.m,a+rise,d+rise,.158f,.147f,rail,51);
            plank(h.d,a+up*.116f,d+up*.116f,.167f,.031f,gray.shade(1.058f),51);
        }
    };

    constexpr int joints=29;
    auto radial=[&](float j,float radius,float z){
        float angle=pi*(j/joints-.5f);
        return b(radius*std::sin(angle),spring+radius*std::cos(angle),z);
    };
    for(int j=0;j<joints;j++){
        float theta=pi*(j/float(joints)-.5f),theta2=pi*((j+1)/float(joints)-.5f);
        auto x=r*sinf(theta),x2=r*sinf(theta2);
        h.roof(b.move(.5f*(x+x2),0),x2-x+.001f,2*side,spring+.5f*r*(cosf(theta)+cosf(theta2)));
        // The inner curved vault is visible from the low camera and in reflections.
        // Use the same transverse depth and arc-length coordinates as the
        // causeway bridges, so the light reflected by the water is continuous.
        auto vault=stone(144+j,.748f);
        vault.t=60;
        auto start=h.s.vertices.size();
        face(h.s,radial(j,r,-side),radial(j,r,side),radial(j+1,r,side),
             radial(j+1,r,-side),vault,.94f,1);
        for(auto i=start;i<h.s.vertices.size();i++){
            auto& uv=h.s.vertices[i].uv;
            uv=vec2(2*uv.x-1,r*pi*(j+uv.y)/joints);
        }
        if(j>0)plank(h.d,radial(j,r,-side),radial(j,r,side),.009f,.012f,soot,51);
    }
    for(float k:{-1.f,1.f}){
        const float z=k*side;
        for(int j=0;j<joints;j++){
            float l=pi*(j/float(joints)-.5f),rgt=pi*((j+1)/float(joints)-.5f);
            float x=R*sinf(l),x1=R*sinf(rgt);
            auto peak=[&](float u){return b(u,deck(u)-.159f,z);};
            auto out0=radial(j,R,z),out1=radial(j+1,R,z);
            auto q=peak(x),p=peak(x1);
            // Ends of the row are clipped to the circumference, rather than
            // hidden behind a second wall crossing the mouth of the arch.
            face(h.s,out0,out1,p,q,gray.shade(.83f),.83f,1);
            face(h.s,radial(j,r,z),radial(j+1,r,z),out1,out0,soot);
            bool key=j==joints/2;
            float a=j+.018f,b1=j+.982f,skin=k*(side+(key?.044f:.026f));
            auto st=stone(116+j,key?1.13f:1);
            auto q0=radial(a,r,skin),q1=radial(b1,r,skin);
            auto q2=radial(b1,R,skin),q3=radial(a,R,skin);
            face(h.m,q0,q1,q2,q3,st);
            face(h.m,q0,radial(a,r,z),radial(b1,r,z),q1,st.shade(.64f));
            face(h.m,q2,radial(b1,R,z),radial(a,R,z),q3,st.shade(1.036f));
            face(h.d,q1,radial(b1,r,z),radial(b1,R,z),q2,st.shade(.81f));
            face(h.d,q0,q3,radial(a,R,z),radial(a,r,z),st.shade(.91f));
            face(h.f,radial(a,R-.026f,skin),radial(b1,R-.026f,skin),
                 radial(b1,R-.013f,skin+k*.004f),radial(a,R-.013f,skin+k*.004f),st.shade(1.073f));
        }
        for(float sign:{-1.f,1.f}){
            float t=sign*foot,p=sign*R;
            auto a=b(t,spring,z),d=b(t,level-.159f,z);
            face(h.s,b(p,spring,z),a,d,b(p,deck(p)-.159f,z),gray.shade(.91f));
            // Dressed blocks in courses where the abutments meet the lake.
            for(int j=0;j<4;j++){
                float y=j*.249f-.093f,y1=y+.239f;
                float x=std::sqrt(std::max(0.f,R*R-sq(y-spring)));
                float x1=std::sqrt(std::max(0.f,R*R-sq(y1-spring)));
                auto blockPoint=[&](float u,float Y){return b(sign*(u+.012f),Y,z+k*.015f);};
                face(h.d,blockPoint(x,y),blockPoint(foot-.031f,y),
                    blockPoint(foot-.031f,y1),blockPoint(x1,y1),j?stone(j+221,.912f):wet);
            }
            face(h.s,a,d,b(t,level-.159f,0),b(t,spring,0),gray.shade(.784f));
        }

        float railZ=k*width;
        panel(-half,half,railZ,cap,cap,true);
        for(float sign:{-1.f,1.f}){
            capstone(sign*half,railZ,crest,cap,3+int(sign),true);
            capstone(sign*foot,railZ,level,1.769f,7+int(sign),true);
            panel(sign*half,sign*foot,railZ,cap,1.769f,true);
        }
    }
    // The square pier line continues in both directions, without a railing
    // across the landing or an extra span through the open water south of the hall.
    for(float direction:{-1.f,1.f}){
        float end=direction<0?north:south;
        auto walk=b.move((end+foot)*.5f*direction,0);
        h.floor(walk,end-foot+.003f,out*2,level);
        h.roof(walk,end-foot,out*2,level-.239f);
        float distance=end-foot;
        box(h.s,walk,level-.121f,distance,.242f,out*2,stone(23,.9f));
        int slabs=int(std::round(distance/.834f));
        for(int i=0;i<slabs;i++){
            auto x=direction*(foot+(i+.5f)*distance/slabs);
            box(h.d,b.move(x,0),level+.003f,distance/slabs-.012f,.009f,2*side,stone(82+i),16);
        }
        float last=foot;
        bool shortRun=distance<4.83f;
        int count=shortRun?std::max(1,int(std::round(distance/1.78f))):
                  2+int(std::round((distance-3.45f)/2.011f));
        for(int j=1;j<=count;j++){
            float x=shortRun?foot+distance*j/count:
                j==1?foot+1.39f:foot+3.45f+(distance-3.45f)*(j-2)/(count-2);
            for(float k:{-1.f,1.f}){
                panel(direction*last,direction*x,k*width,j==1?1.769f:1.741f,1.741f,false);
                capstone(direction*x,k*width,level,1.741f,90+j,j==count);
            }
            if(j%2==1||j==count){
                auto pier=b.move(x*direction,0);
                box(h.m,pier,level-.289f,.327f,.155f,2*out-.063f,gray.shade(.86f));
                for(float k:{-1.f,1.f}){
                    auto p=pier.move(0,k*(width-.123f));
                    box(h.s,p,.188f,.253f,1.256f,.312f,stone(j,.82f),15);
                    box(h.d,p,.058f,.277f,.242f,.334f,wet,15);
                    box(h.d,p,.696f,.296f,.13f,.361f,gray.shade(.81f),15);
                }
            }
            last=x;
        }
    }
}
