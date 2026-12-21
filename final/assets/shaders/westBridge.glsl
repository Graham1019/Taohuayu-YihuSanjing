// Metre UV of the Duanqiao roadbed. The upper wearing course and its
// recessed joint floor share the same origin. Local +z faces south-east.
void duanSnow(vec2 p,float edge,float slush,inout float cap,inout float pattern){
    vec2 a=abs(p);
    float east=smoothstep(-3.7,3.7,p.y);
    float fleck=ink(p*vec2(.223,.632))-.5;
    float shelter=smoothstep(2.47,3.82,a.y+.48*fleck);
    float pinch=1.-smoothstep(.0,15.,a.x);
    // Two winding, partially compacted paths on the crown. The broad
    // footprints applied later remain visible in the softer shoulder.
    float drift=.21*sin(p.x*.74)+.98*(slush-.51)+.17*fleck;
    float path=abs(abs(p.y+drift)-(.67+.38*sin(.16*p.x)));
    float lane=1.-smoothstep(.061,.47,path);
    float gust=ink(p*vec2(.082,.453))-.5;
    cap+=.121+.096*shelter*(1.-east)-.139*east-.245*lane*(.45+.55*pinch);
    cap+=.475*fleck+.24*(edge-.5)+.497*gust;
    // Each of the sixteen actual grates receives a tapered melt fan from
    // uphill. Avoid a continuous painted groove along the kerb.
    float g=a.x<7.43?4.11:(a.x<13.97?10.75:(a.x<20.74?17.19:24.29));
    float d=g-a.x;
    float f=smoothstep(-.32,-.03,d)*(1.-smoothstep(.12,1.69,d));
    float offset=(3.941-a.y)-.249*max(d,0.)+.239*fleck;
    float fan=f*(1.-smoothstep(.085,.256+.134*max(d,0.),abs(offset)));
    cap-=.895*fan;
    pattern+=.287*fleck-.082*fan+.316*gust;
}

// Shape the existing vertex irradiance of the actual recessed luminaires.
// Use a finite line at the measured lens height above the paving (0.427 m).
// The paving catches a narrow pool along each rail rather than a constant
// wash across its entire 2.6 m width.
float sunsetCutoff(float across,float offset){
    vec2 d=(vec2(across)+vec2(offset,-offset))/.427;
    vec2 falloff=1./(1.+d*d);
    return .135+3.08*dot(falloff,falloff);
}
