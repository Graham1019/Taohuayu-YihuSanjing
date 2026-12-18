    // Continue the built-in abutment masonry south through north. Limits
    // are along the fixed axis of each of the six spans. The first grass
    // roots stand beyond the built apron. Neither the earth triangles nor
    // the width of the original navigable opening are changed.
    template<class Plant,class Vacancy>
    void causewayEdges(Plant&& plant,Vacancy&& vacant){
        for(int i=0;i<6;++i){
            const auto& bridge=spans[i];
            const auto u=unit(bridge.axis),v=perp(u);
            float half=.5f*bridge.width,clear=.5f*bridge.clear;
            for(float side:{-1.f,1.f})for(float bank:{-1.f,1.f}){
                vec2 out=v*side,land=u*bank;
                Seed r(salt(bridge.center+out+land*.48f,143791));
                bool jinsha=i==4&&bank<0.f;
                // Continue the two apron edges around the lying trunk.
                // The original water contacts next to the arch stay put.
                bool cove=i==5&&side<0.f;
                float end=jinsha&&side<0.f?35.15f:cove?(bank<0.f?23.f:14.f):8.f;
                for(float margin=.712f;margin<end;){
                    auto point=[&](float x){return bridge.center+out*(half+margin)+x*land;};
                    // Follow the actual zero level. Stop at the first
                    // island of land rather than jumping across a spit.
                    float lo=clear+.002f,hi=lo+.113f;
                    float step=jinsha?r(.557f,.867f):r(.681f,.979f);
                    if(margin<.76f)step=.712f;
                    if(ground(point(lo))<.0f){
                        while(hi<bridge.length&&ground(point(hi))<0){lo=hi;hi+=.113f;}
                        if(hi>=bridge.length){margin+=step;continue;}
                        for(int n=0;n<11;++n){
                            float m=.5f*(lo+hi);
                            if(ground(point(m))<.0f)lo=m;else hi=m;
                        }
                    }else hi=lo;
                    float rim=hi;
                    // Three quarters of a metre behind the water the
                    // exposed shoulder turns back to turf. Estimate its
                    // height and the run of the slope from this transect.
                    float rise=ground(point(rim+.78f));
                    bool first=margin<.76f;
                    bool coveEnd=cove&&margin>=6.83f;
                    bool patch=jinsha||margin<4.1f||r()>(coveEnd?.141f:.481f);
                    auto away=[&](float x,vec2 p){
                        // The old path index extends *under* the deck.
                        // Alongside it the physical curb is the limit.
                        return x<bridge.length*.5f-.47f||pathDistance(p)>.12f||
                               (x<bridge.length*.5f-.054f&&ground(p)<.59f);
                    };
                    float angle=yaw(out);
                    if(patch&&rise>.05f){
                        float roll=r();
                        EdgeForm shape=first?Heel:roll<.36f?Cleave:roll<.517f?Tread:
                                       roll<.684f?Heel:roll<.84f?Slanted:Bluff;
                        float s=first?.921f:shape==Cleave?r(.837f,1.21f):
                                shape==Heel?r(.799f,1.086f):shape==Tread?r(.843f,1.324f):r(.611f,.893f);
                        float turn=first?r(-.029f,.035f):r(-.31f,.294f);
                        float depth=shape==Heel?.292f:shape==Cleave?.356f:shape==Tread?.345f:.619f;
                        float length=shape==Heel?.354f:shape==Cleave?.471f:shape==Tread?.552f:.997f;
                        // Conservative clearance of every LOD using the
                        // largest measured section along and across bed.
                        float dx=depth+length*std::abs(turn);
                        float dz=length+depth*std::abs(turn);
                        s=std::min(s,(margin-.353f)/dz);
                        float slip=first?.206f:r(-.022f,.227f);
                        float x=std::max(rim+slip,clear+.053f+s*dx);
                        vec2 p=point(x);
                        float h=ground(p);
                        float offset=(shape==Heel?.053f:shape==Cleave?.038f:-.046f)*s;
                        float y=std::min(h+offset,rise-(shape==Heel?.29f:.26f)*s);
                        if(h>-.115f&&y>-.133f&&away(x,p)&&vacant(p,.332f,true))
                            plant(shape,p,y,s,angle+turn+(r()<.427f?pi:0));
                    }
                    if(patch&&rise>.279f&&(first||r()<(jinsha||coveEnd?.818f:.571f))){
                        // Discontinuous upper lip set back into the same
                        // slope, with smaller steps next to the wall.
                        float s=first?.632f:r(.487f,.941f);
                        float x=rim+(first?.417f:r(.283f,.482f));
                        vec2 p=point(x)+(first?.103f:r(-.187f,.311f))*out;
                        float h=ground(p);
                        if(h>.17f&&away(x,p)&&vacant(p,.157f,true))
                            plant(first||r()<.617f?Tread:Shelf,p,h-.073f*s,s,angle+r(-.267f,.282f));
                    }
                    if(!first&&patch&&rim>clear+.37f&&r()>.273f){
                        float s=r(.51f,.837f),x=std::max(clear+.441f*s+.051f,rim+r(-.131f,.064f));
                        vec2 p=point(x)-out*r(.164f,.393f);
                        float h=ground(p);
                        if(h>-.134f&&h<.341f&&away(x,p)&&vacant(p,.244f,true))
                            plant(Shingle,p,h-.038f*s,s,angle+r(-.219f,.207f));
                    }
                    // Chips washed out of the open joints collect low on
                    // the hard bank, in smaller clusters under the shrubs.
                    if(jinsha||first||coveEnd){
                        Seed chips(salt(point(rim),682193));
                        int n=first?2:chips.index(4);
                        for(int j=0;j<n;++j){
                            float s=chips(.234f,.521f);
                            float x=std::max(rim+chips(-.143f,.054f),clear+.059f+.533f*s);
                            vec2 p=point(x)+out*chips(first?-.024f:-.36f,.369f);
                            float h=ground(p);
                            if(h<-.128f*s||h>.287f||!away(x,p)||!vacant(p,.113f,true))continue;
                            plant(chips()<.591f?Cleave:Shingle,p,h-.033f*s,s,
                                  angle+chips(-.973f,1.063f));
                        }
                    }
                    int count=margin<3.68f||coveEnd?r.index(3)+3:r.index(4);
                    for(int j=0;j<count;++j){
                        float width=margin+r(-.247f,.281f);
                        float size=r(.467f,1.027f);
                        auto type=(!first&&j==0&&r()<.127f)?SpikedGrass:
                                  r()<.549f?ShortGrass:BladeTuft;
                        float rad=type==SpikedGrass?.72f:.52f;
                        size=std::min(size,(width-.156f)/rad);
                        float x=std::max(clear+rad*size+.092f,rim+r(.214f,.923f));
                        vec2 p=point(x)+(width-margin)*out;
                        float h=ground(p);
                        if(h<.097f||h>1.122f||!away(x,p)||
                           !room(p,.245f)||!vacant(p,.156f,false))continue;
                        plant(type,p,h-.037f*size,size,angle+r(-1.93f,1.97f));
                    }
                    margin+=step;
                }
            }
        }
    }
