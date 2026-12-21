// Real cast geometry. The artwork for the 28 short headings is the same
// OFL typesetting as plaques.py. Preserve their reading order and counters.
// Do not stretch the blank portion of the atlas into a saw-tooth pattern.
float bellScript(vec2 row,inout vec3 n){
    const float lines[28]=float[28](
        16.,16.,13.,17.,14.,16.,12.,14.,14.,13.,13.,13.,13.,13.,
        12.,11.,13.,12.,10.,14.,14.,11.,10.,11.,10.,10.,10.,9.);
    float v=(row.y-tex.y)/(row.y-row.x);
    float u=tex.x*12.+floor(row.y*6.)/28.;
    int col=int(min(floor(fract(u)*28.),27.));
    float end=lines[col];
    float stretch=.542+.458*end/17.;
    float y=v*(end/18.)/stretch;
    vec2 extent=vec2(textureSize(epigraphy,0));
    vec2 sampleAt=(vec2(8,2304)+vec2(1008.,648.)*vec2(fract(u),clamp(y,0.,1.)))/extent;
    vec2 per=vec2(1008.*12.,-648.*end/(18.*stretch*(row.y-row.x)))/extent;
    vec2 dx=dFdx(tex)*per, dy=dFdy(tex)*per;
    float shape=textureGrad(epigraphy,sampleAt,dx,dy).r;
    float edge=smoothstep(.015,.04,v)*(1.-smoothstep(stretch-.021,stretch,v));
    float plaque=smoothstep(.181,.208,abs(tex.y-2.062));
    edge*=max(plaque,smoothstep(.187,.212,abs(sin(tex.x*12.566371))*.5));
    // Fine tooling only when its footprint survives the lens. No finite
    // difference of depth or post-colour, and no duplicate emboss mesh.
    float scale=max(length(dx*extent),length(dy*extent));
    if(scale<3.4&&edge>.01){
        float du=textureGrad(epigraphy,sampleAt+vec2(1.,0.)/extent,dx,dy).r-shape;
        float dv=textureGrad(epigraphy,sampleAt-vec2(0.,1.)/extent,dx,dy).r-shape;
        vec3 x=tangentW.xyz-dot(tangentW.xyz,n)*n;
        x*=inversesqrt(max(.00001,dot(x,x)));
        vec3 z=cross(n,x)*sign(tangentW.w);
        n=normalize(n-(x*du+z*dv)*(.275*edge*(1.-smoothstep(.92,3.4,scale))));
    }
    return edge*shape;
}

void castBell(vec3 v, inout vec3 n,inout vec3 c,inout float gloss,
              inout float reflection,inout vec3 metalLight){
    vec3 p=world-bellCentre;
    float h=p.y+1.5;
    vec2 q=vec2(p.x+.67*p.z,h-.245*p.z);
    float band=0.;
    if(id.y==2.){
        vec2 row=h<.78?vec2(.337,.766):h<1.31?vec2(.80,1.30):
           h<1.85?vec2(1.332,1.831):h<2.293?vec2(1.87,2.271):vec2(2.325,2.763);
        band=bellScript(row,n);
        q=vec2(tex.x*6.,tex.y);
    }
    // Patina clusters in cast grooves and on the underside. Rubbed lip
    // and strike boss instead show flecks of exposed, warm alloy.
    float pit=ink(q*.677+.26*ink(q*.17));
    float speck=texture(dust,q*2.618).g;
    float oxide=smoothstep(.298,.768,ink(q*vec2(1.013,.372))*.48+.32*pit+.2*speck);
    float rim=1.-smoothstep(.080,.402,h);
    float gild=float(id.y==355.);
    float bright=float(id.y==353.||id.y==352.);
    float castField=float(id.y==2.);
    float dark=float(id.y==351.||id.y==354.||id.y==357.);
    float bronze=float(id.y==356.);
    float impact=0.;
    if(bronze>0.){
        vec2 contact=vec2(dot(p.xz,vec2(.126,.992)),h-.44);
        float r=length(contact);
        float peel=smoothstep(.38,.62,.65*speck+.37*ink(contact*12.13));
        impact=(1.-smoothstep(.024,.088,r+.023*(pit-.5)))*(.38+.62*peel);
        c*=.69+.61*impact;
        c+=vec3(.091,.05,.021)*peel;
        gloss=.218+.41*impact;
    }
    float burnish=smoothstep(.48,.713,.34*pit+.66*speck)*rim;
    c*=.803+.227*speck+.136*pit;
    c*=1.-.218*rim*(1.-.87*gild);
    c=mix(c,c*vec3(.661,1.09,1.068),oxide*(.54+.25*dark)*(1.-.74*gild));
    c=mix(c,vec3(.777,.66,.426),burnish*(.257+.316*bright));
    c+=vec3(.224,.193,.117)*band*(.591+.511*pit);
    if(id.y==354.)c*=.67;
    vec3 view=reflect(-v,n);
    vec2 orient=abs(vec2(dot(view.xz,vec2(.992,-.126)),dot(view.xz,vec2(.126,.992))));
    float forward=max(.24,max(orient.x,orient.y));
    float windowY=h+view.y*3.61/forward;
    float slot=smoothstep(.22,.93,windowY)*(1.-smoothstep(3.16,4.33,windowY));
    float grill=.72+.28*smoothstep(-.44,.73,cos(26.*min(orient.x,orient.y)/forward));
    float broad=smoothstep(.215,2.188,h);
    float grazing=pow(1.-sat(dot(v,n)),3.);
    float highLight=smoothstep(1.181,2.266,h)*(.31+.69*max(0.,n.y+.34));
    float facing=.48+.52*abs(dot(n.xz,vec2(.818,-.574)));
    float cave=mix(1.,.055,float(id.y==354.));
    float highWindow=smoothstep(.11,.95,h)*(1.-smoothstep(2.57,3.03,h));
    float shelter=.4+.6*max(contactLight.r,.36);
    vec3 sky=diffuseSky*vec3(.952,.941,1.023)*(1.-.86*night);
    vec3 lacquer=vec3(.162,.061,.018)*(.22+.4*hours.y+.94*night);
    vec3 reflected=sky*(.156+.46*broad+.576*highLight)*facing+
        mix(lacquer,sky,.46*(1.-night))*(.031+.25*slot*grill+.185*grazing);
    reflected+=sky*highWindow*(.104+.236*max(0.,dot(n,vec3(.433,.27,-.682))));
    reflected+=lacquer*(.165+.718*slot*grill+.343*grazing);
    float polish=.201+.208*band+.206*bright+.42*gild+.42*impact+.093*burnish;
    metalLight=reflected*cave*polish*shelter*(1.-.61*oxide)*(1.-.49*dark);
    metalLight+=vec3(.078,.045,.011)*rim*(.034+.47*burnish+gild)*(.57+.43*facing);
    reflection=.11+polish*.213;
    gloss+=.083*castField+.074*gild;
    if(bellTime>=0.&&bellTime<8.){
        float ring=exp(-1.77*bellTime)*(.41+.18*cos(h*5.71-11.*bellTime));
        metalLight+=vec3(.142,.069,.014)*ring*(.41+.27*pit+band*.306+.96*impact)*cave;
    }
}
