// Measured walking, parapet and shelter proxies for the two short crossings.
// Source frames and tread profiles: art/bridges/short_arch.py. Their origin
// is at the original lake level, never at the height of the terrain sample.
void lotusStoneBridge(Site& h,Frame b,float north,float south,bool eastern){
    constexpr float level=1.078f, spring=-.385f;
    const float crest=eastern?1.887f:1.836f,cap=eastern?2.471f:2.406f;
    const float half=eastern?.751f:.776f,run=eastern?1.803f:1.744f,foot=half+run;
    const float width=eastern?1.18f:1.057f,out=width+.108f,side=width-.082f;
    const float r=eastern?1.765f:1.684f;

    // Real openings and their occluders are in the permanent silhouette.
    // The close and fine western pieces share one draw, like its other walks.
    const std::string asset=eastern?"bridges/east-":"bridges/west-";
    const auto origin=b(0,0,0);
    appendStudio(h.world,h.s,asset+"s",origin,b.u);
    appendStudio(h.world,h.m,asset+"m",origin,b.u);
    appendStudio(h.world,h.d,asset+"d",origin,b.u);
    appendStudio(h.world,eastern?h.f:h.d,asset+"f",origin,b.u);
    if(eastern)appendStudio(h.world,h.s,"panel/lotus-crest",b(0,crest,-width),b.u);

    // Each of the six risers straddles the inclined walk plane. Maximum
    // step-to-plane deviation is one half rise, under 68 mm on both spans.
    h.floor(b,2*half+.003f,out*2,crest);
    for(float k:{-1.f,1.f}){
        const float end=k<0?north:south;
        h.floor(b.move(k*(foot+half)*.5f,0),run+.003f,out*2,(crest+level)*.5f,k*(level-crest)/run);
        auto walk=b.move(k*(end+foot)*.5f,0);
        h.floor(walk,end-foot+.003f,out*2,level);
        h.roof(walk,end-foot,out*2,level-.242f);
        const float z=k*width;
        h.wall(b(-half,z),b(half,z),.086f,crest-.042f,cap);
        for(float sign:{-1.f,1.f}){
            h.wall(b(k*half,sign*width),b(k*foot,sign*width),.086f,level-.042f,cap);
            h.wall(b(k*foot,sign*width),b(k*end,sign*width),.086f,level-.042f,1.769f);
        }
    }
    // The dressed intrados follows the original circular clear span. Sample
    // its height three times per nominal voussoir instead of flattening it.
    constexpr int slices=87;
    for(int j=0;j<slices;j++){
        float a=pi*(j/float(slices)-.5f),c=pi*((j+1)/float(slices)-.5f);
        float x=r*sinf(a),x1=r*sinf(c);
        h.roof(b.move(.5f*(x+x1),0),x1-x+.001f,2*side,spring+.5f*r*(cosf(a)+cosf(c)));
    }
}
