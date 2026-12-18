    // YH-02. The golden margin behind the bridge is at a separate bend
    // of Su Causeway, across 323 m of open water. Find the soil contour
    // on the existing causeway cross section. The passage itself stays bare.
    template<class Plant>
    void behindYudai(Plant&& plant){
        const vec2 north=spans[3].axis,east=perp(north);
        struct Reach {float from,to;};
        for(auto arc:{Reach{119.8f,176.6f},Reach{230.3f,258.4f}}){
            for(int i=0;arc.from+i*.284f<arc.to;++i){
                Seed r(salt(spans[3].center+north*(arc.from+i*.284f),681745u));
                float s=arc.from+(i+r(-.351f,.391f))*.284f;
                float band=.581f+.257f*std::sin(.633f*s)+.174f*std::sin(.264f*s-.76f)
                           +.124f*std::cos(2.349f*s);
                if(r()>band+.08f)continue;
                auto at=[&](float t){return spans[3].center+north*s+east*t;};
                float lo=-41.f,hi=-7.f;
                if(ground(at(lo))>-.012f||ground(at(hi))<.081f)continue;
                for(int j=0;j<14;++j){
                    float test=.5f*(lo+hi);
                    if(ground(at(test))<.021f)lo=test;
                    else hi=test;
                }
                for(int j=0;j<(band>.571f?2:1);++j) {
                    vec2 p=at(hi+(j?r(.137f,.397f):r(-.057f,.063f)));
                    float y=ground(p),size=r(.531f,.947f)*(.738f+.463f*band);
                    if(y<-.167f||y>.586f||pathDistance(p)<.742f||occupied(p,.466f)||
                       !room(p,.326f)||bridgeEnd(p))continue;
                    plant(GoldRush,p,y-.017f,size,r(0,tau));
                }
            }
        }
    }
