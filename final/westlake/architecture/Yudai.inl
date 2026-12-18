// The hall is kept on its 8.90 m centre deck. The three bearing openings
// and the new cutwaters use the same local frame as the two approach paths.
void jadeCrossing(Model& model,Frame a,float y,float base,float width){
    constexpr float half=4.45f,outer=16.f,pier=3.386f,cheek=.598f,depth=4.718f;
    const float edge=width*.5f-.134f,step=(outer-half)/7.f,drop=(y-base)/7.f;
    Site h(model);
    studioBase(h,a,"bridges/yudai-");
    h.floor(a,2*half,width,y);
    h.roof(a,2*half,width,y-.887f);
    for(float k:{-1.f,1.f}){
        h.floor(a.move(k*(half+outer)*.5f,0),outer-half+.02f,width,(y+base)*.5f,
                k*(base-y)/(outer-half));
        h.wall(a(-half,k*edge),a(half,k*edge),.114f,y-.02f,y+.89f);
        const auto p=a.move(k*pier,0);
        for(float t:{-1.f,1.f}){
            // Keep the slimmer middle cheeks and the wider shoe separate.
            h.wall(p(t*cheek,-depth),p(t*cheek,depth),.031f,-1.f,3.42f);
            h.wall(p(t*1.086f,-4.76f),p(t*1.086f,4.76f),.019f,-1.f,.143f);
            for(float q:{-1.f,1.f})
                h.wall(p(t*cheek,q*depth),p(0,q*(depth+.663f)),.032f,-1.f,3.28f);
        }
        h.wall(a(k*8.045f,-depth),a(k*8.045f,depth),.026f,-1.f,2.74f);
        for(int j=0;j<7;++j){
            const float x=k*(half+step*j),t=y-drop*j;
            h.roof(a.move(x+k*.5f*step,0),step+.008f,width,t-.5f*drop-.756f);
            for(float q:{-1.f,1.f})
                h.wall(a(x,q*edge),a(x+k*step,q*edge),.114f,t-drop-.02f,t+.89f);
        }
    }
    // The eight uprights share the Blender deck. Keep the original head,
    // bearing centres and weather canopy without drawing duplicate timber.
    for(float x:{-3.732f,-1.872f,1.872f,3.732f}){
        for(float side:{-1.f,1.f}){
            const auto p=a(x,side*3.016f);
            h.wall(p,p,.162f,y,y+3.445f);
        }
    }
    h.roof(a,11.782f,9.258f,8.179f);
    h.finish(2010,517,176,33,"bridge.yudai");
}
