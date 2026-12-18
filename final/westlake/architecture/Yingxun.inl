// Yingxun Ge, Qūyuàn. The gilt line is a frame with a real opening.
// A full gold plate directly under the lettering was less than one depth
// buffer increment away in the 150 mm sightline, even at normal incidence.
void gardenBoard(Site& h,Frame a,float y,Paint wood,int id,float w,float H){
    const Paint lacquer(0x241e18,Lacquer),gilt(0xa7844c,Gold);
    box(h.m,a,y,w+.099f,H+.099f,.098f,lacquer,62);
    inscription(h,a,y,w,H,id,Paint(0x201d19),false,.049f);
    for(float k:{-1.f,1.f}){
        box(h.m,a.move(0,.051f),y+k*(H*.5f+.009f),w+.035f,.018f,.013f,gilt);
        box(h.m,a.move(k*(w*.5f+.009f),.051f),y,.018f,H,.013f,gilt);
        box(h.m,a.move(0,.058f),y+k*(H*.5f+.0335f),w+.099f,.031f,.033f,lacquer);
        box(h.m,a.move(k*(w*.5f+.0335f),.058f),y,.031f,H+.035f,.033f,lacquer);
        float hanger=.329f*w*k;
        auto support=a.move(hanger,-.079f);
        box(h.m,support,y+.199f,.087f,.461f,.103f,wood);
        box(h.m,support.move(0,-.06f),y+.384f,.139f,.122f,.224f,wood);
        box(h.f,a.move(hanger,.068f),y+H*.5f+.031f,.069f,.032f,.031f,brass);
    }
}
