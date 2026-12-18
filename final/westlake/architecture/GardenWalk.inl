// The low crossings on the lotus pond and at Changqiao are built from the
// survey centreline. Both edges meet at one miter. No rectangular end caps
// project into the lake or interrupt the rails at a change of direction.
struct GardenStation {
    vec2 p;
    float width;
};

// An oblique side arm opens in the south rail of the walk across Yue Lake.
// Side edges and post centres are intersected separately at their true offsets.
struct GardenBranch {
    int index;
    vec2 junction,end;
    float width;
};
void gardenWalk(Site& h,std::initializer_list<GardenStation> path,float y,GardenStone style,
                int arch=-1,const Frame* pavilion=nullptr,const GardenBranch* spur=nullptr){
    const bool lit=style==GardenStone::Sunset;
    const Paint stone(lit?0x73736e:0x5c6159),rail(lit?0x646561:0x50554e);
    const Paint edge(lit?0x545653:0x474b46);
    const Paint glow(0xffbd66,Lantern);
    const auto* pt=path.begin();
    int last=int(path.size())-1;
    if(last<1)return;
    auto dir=[&](int i){return glm::normalize(pt[i+1].p-pt[i].p);};
    auto normal=[&](int i){
        auto u=dir(std::max(0,i-1)),v=dir(std::min(i,last-1));
        return turn(u+v)/(1+glm::dot(u,v));
    };
    constexpr float inset=.108f;
    auto guard=[&](vec2 a,vec2 b,float k,bool firstPost,bool lastPost,int count){
        Frame f((a+b)*.5f,b-a);
        float distance=glm::length(b-a);
        if(distance<.05f)return;
        vec3 p=at(a,y),q=at(b,y),out=at(f.v)*k;
        float head=lit?.508f:.445f,top=head+(lit?.136f:.129f);
        h.wall(a,b,.1f,y,y+top);
        plank(h.m,p+up*.047f,q+up*.047f,.178f,.093f,rail.shade(.89f));
        plank(h.m,p+up*head,q+up*head,.152f,.126f,rail);
        plank(h.d,p+up*(head+.047f),q+up*(head+.047f),.162f,.029f,rail.shade(1.064f));
        if(lit){
            vec3 c=up*(head-.076f);
            plank(h.d,p+c,q+c,.118f,.03f,edge);
            // The lamp sits inside a shallow slot below the handrail, never
            // on the centreline of a solid curb at the outside of the bend.
            vec3 d=up*(head-.095f);
            plank(h.d,p+d,q+d,.129f,.033f,glow);
        }
        for(int s=firstPost?0:1;s<=count-(lastPost?0:1);s++){
            auto post=Frame(glm::mix(a,b,float(s)/count),f.u);
            bool end=s==0||s==count;
            float pw=end?.226f:.195f,cap=top+(end?.024f:0);
            auto mat=rail.shade(.958f+.084f*noise(623+s+int(distance*9)));
            box(h.m,post,y+cap*.5f,pw,cap,pw,mat,31);
            squareCoping(h,post,y+cap,pw,mat);
            box(h.d,post,y+.059f,pw+.027f,.117f,pw+.027f,mat.shade(.93f),31);
            // The post continues below the fascia in front of the beam.
            if(lit){
                auto d=at(post.p,y-.139f)-out*.012f;
                block(h.m,d,at(f.u)*(.54f*pw),up*.142f,out*(.47f*pw),mat.shade(.871f),15);
            }
        }
    };
    auto slab=[&](vec2 l,vec2 r,vec2 s,vec2 t){
        // The top courses end at the exact oblique joint at each station.
        auto a=at(l,y),b=at(r,y),c=at(s,y),d=at(t,y);
        const auto drop=up*.264f;
        face(h.s,a,b,d,c,edge);
        face(h.s,b-drop,a-drop,c-drop,d-drop,edge.shade(.77f));
        for(auto side:{std::make_pair(a,c),std::make_pair(d,b)}){
            auto p=side.first,q=side.second;
            face(h.s,p,p-drop,q-drop,q,stone,.98f,.74f);
            plank(h.m,p-.072f*up,q-.072f*up,.048f,.103f,stone.shade(1.035f),51);
            plank(h.d,p-.20f*up,q-.20f*up,.053f,.034f,edge,51);
        }
        float length=glm::distance((l+r)*.5f,(s+t)*.5f);
        int n=std::max(1,int(std::round(length/.752f)));
        for(int j=0;j<n;j++){
            float x=(j+.009f)/n,z=(j+.991f)/n;
            vec3 v=up*.008f;
            face(h.m,glm::mix(a,c,x)+v,glm::mix(b,d,x)+v,
                glm::mix(b,d,z)+v,glm::mix(a,c,z)+v,stone.shade(.94f+.093f*noise(j+623)));
        }
    };
    // At Xiying, open the western parapet at the T instead of building a
    // railing across the branch. Intersect both edges for a flush junction.
    auto branch=[&](int sign,float margin){
        auto v=dir(sign<0?0:1);
        auto p=pt[1].p+turn(v)*(pt[1].width*.5f-margin);
        float d=(sign*(1.182f-margin)-glm::dot(p-pavilion->p,pavilion->v))/glm::dot(v,pavilion->v);
        return p+v*d;
    };
    if(pavilion){
        auto f=*pavilion;
        vec2 a=branch(-1,0),b=branch(1,0),c=pt[1].p-normal(1)*(.5f*pt[1].width);
        tri(h.s,at(a,y),at(b,y),at(c,y),stone);
        tri(h.s,at(b,y-.264f),at(a,y-.264f),at(c,y-.264f),edge);
        slab(f(4.071f,-1.182f),f(4.071f,1.182f),a,b);
        h.floor(f.move(3.941f,0),3.933f,2.364f,y);
        h.roof(f.move(4.435f,0),.753f,2.364f,y-.25f);
        for(int k:{-1,1})
            guard(f(4.04f,k*(1.182f-inset)),branch(k,inset),float(k),true,false,1);
    }
    for(int i=0;i<last;i++){
        if(i==arch)continue;
        auto a=pt[i].p,b=pt[i+1].p;
        auto u=dir(i),n=normal(i),m=normal(i+1);
        float w0=.5f*pt[i].width,w1=.5f*pt[i+1].width;
        auto side=[&](float k,float border){
            auto from=a+n*(k*(w0-border)),to=b+m*(k*(w1-border));
            if(pavilion&&k>0){
                if(i==0)to=branch(-1,border);
                if(i==1)from=branch(1,border);
            }

            return std::make_pair(from,to);
        };
        auto l=side(-1,0),r=side(1,0);
        slab(l.first,r.first,l.second,r.second);
        if(i==0||i==last-1){
            auto x=at(i==0?l.first:r.second,y),z=at(i==0?r.first:l.second,y);
            face(h.s,x,z,z-up*.264f,x-up*.264f,edge);
        }
        float len=glm::distance(a,b);
        Frame walk(.5f*(a+b),u);
        h.floor(walk,len+.024f,w0+w1,y);
        h.roof(walk,len,w0+w1,y-.251f);
        if(i>0&&i!=arch+1)h.floor(Frame(a,-turn(n)),2*w0,2*w0,y);
        int count=std::max(1,int(std::round(len/(lit?2.082f:2.033f))));
        for(float k:{-1.f,1.f}){
            auto railEnds=side(k,inset);
            if(!spur||i!=spur->index||k<0){
                guard(railEnds.first,railEnds.second,k,arch<0||i!=arch+1,
                    i==last-1||(pavilion&&i==0&&k>0),count);
                continue;
            }
            auto stem=glm::normalize(spur->end-spur->junction);
            auto across=turn(stem),v=turn(u);
            float half=spur->width*.5f;
            auto intersection=[&](float sign,float margin){
                auto p=spur->junction+across*(sign*(half-margin));
                auto t=glm::dot(a+v*(w0-margin)-p,v)/glm::dot(stem,v);
                return p+stem*t;
            };
            auto post1=intersection(1,inset),post2=intersection(-1,inset);
            auto sections=[](vec2 p,vec2 q){return std::max(1,int(std::round(glm::distance(p,q)/2.035f)));};
            guard(railEnds.first,post1,k,true,false,sections(railEnds.first,post1));
            guard(post2,railEnds.second,k,false,false,sections(post2,railEnds.second));
            slab(intersection(-1,0),intersection(1,0),spur->end-across*half,spur->end+across*half);
            auto spurWalk=Frame((spur->junction+spur->end)*.5f,stem);
            float span=glm::distance(spur->junction,spur->end);
            h.floor(spurWalk,span+.024f,spur->width,y);
            h.roof(spurWalk,span,spur->width,y-.251f);
            for(float sign:{-1.f,1.f}){
                auto p=intersection(sign,inset),q=spur->end+across*(sign*(half-inset));
                guard(p,q,sign,true,true,sections(p,q));
            }
            int piers=std::max(1,int(std::round(span/3.83f)));
            for(int j=1;j<=piers;j++){
                auto f=Frame(glm::mix(spur->junction,spur->end,float(j)/piers),stem);
                box(h.m,f,y-.32f,.333f,.175f,spur->width,edge);
                for(float sign:{-1.f,1.f}){
                    auto d=f.move(0,sign*(half-.252f));
                    box(h.s,d,.5f*y-.304f,.274f,y-.134f,.288f,edge,15);
                    box(h.d,d,.035f,.297f,.236f,.314f,moss,15);
                }
            }
        }
        for(int j=0;j<count;j++){
            if(i==arch+1&&!j)continue;
            float t=float(j)/count,W=glm::mix(w0,w1,t);
            Frame pier(glm::mix(a,b,t),j==0?-turn(n):u);
            box(h.m,pier,y-.313f,.298f,.166f,W*1.967f,edge);
            for(float k:{-1.f,1.f}){
                auto post=pier.move(0,k*(W-.24f));
                box(h.s,post,.5f*y-.304f,.248f,y-.142f,.286f,edge,15);
                box(h.d,post,y-.437f,.281f,.124f,.335f,stone.shade(.84f),15);
                box(h.d,post,.035f,.273f,.236f,.312f,moss,31);
            }
        }
    }
}
