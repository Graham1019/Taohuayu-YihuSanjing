// A cobalt wash follows the curved porcelain, never the screen. The two
// distant ridges, red seal, sun and fine outlines use millimetre coordinates.
float rule(float distanceMM,float width,float aa){
    return 1.-smoothstep(max(0.,width-aa),width+aa,abs(distanceMM));
}
// The room at the lake faces southeast. Work in the same X/Z basis
// as the tray builder. The origin is the centre of the pot, 78 mm up.
vec2 teaPlane(vec3 local){
    return vec2(local.z-local.x,local.x+local.z)*.70710678;
}
vec2 cupLocal(vec2 mm){
    vec2 a=mm+vec2(138.,45.);
    vec2 b=mm+vec2(216.,-45.);
    return dot(a,a)<dot(b,b)?a:b;
}
// A tiny ink pagoda sits on the second wash. Widths are millimetres
// along the circumference. Five lifted eaves, a finial and broken water.
float inkPagoda(vec2 page,float aa){
    vec2 p=page-vec2(14.6,68.6);
    float band=clamp(floor((p.y+1.5)/3.34),0.,4.);
    float dy=p.y-band*3.34;
    float w=6.52-.609*band;
    float x=abs(p.x+.214*sin(p.y));
    float t=min(1.,x/w);
    float edge=.642-1.11*t+1.163*pow(t,4.);
    float roof=rule(dy-edge,.539-.196*t,aa)*(1.-smoothstep(w-aa,w+aa,x));
    float body=1.-smoothstep(-aa,aa,max(x-w*.51,max(p.y-13.52,-3.45-p.y)));
    float line=rule(x,.466,aa)*smoothstep(12.,13.,p.y)*(1.-smoothstep(17.,18.,p.y));
    float pane=rule(x-w*.226,.48,aa)*rule(dy-1.67,.46,aa);
    return max(max(roof,line),body*(.88-.529*pane));
}
float leafBrew(vec2 p,vec2 o,float a,float size,float aa){
    vec2 u=vec2(cos(a),sin(a));
    vec2 d=p-o;
    float x=dot(d,u)/size;
    float y=dot(d,vec2(-u.y,u.x))-.77*sin(x*3.);
    float edge=max(abs(y)-1.19*max(0.,1.-x*x),size*(abs(x)-1.));
    float blade=1.-smoothstep(-aa,aa,edge);
    return blade*(.48+.328*smoothstep(-.42,.27,y));
}
vec3 glaze(vec3 c,vec3 local,int k){
    float h=local.y*1000.+78.;
    float aa=max(.12,.63*fwidth(h));
    float detail=1.-smoothstep(1.51,5.32,aa);
    if(k==16&&detail>.001){
        vec2 p=vec2((local.z-local.x)*.707107,-(local.x+local.z)*.707107);
        float r=length(p)*1000.;
        float u=atan(p.x,p.y);
        vec2 page=vec2(u*66.,h);
        float hand=ink(page*vec2(.0016,.0031));
        float farLine=76.+6.3*sin(u*3.+1.)+5.6*sin(u*6.-2.)+3.2*cos(u*11.)+3.2*hand;
        float nearLine=70.+6.2*cos(u*4.+2.4)+3.9*cos(u*8.-.25)+2.*sin(u*17.)+4.1*hand;
        float azur=1.-smoothstep(-aa,aa,h-farLine);
        float hill=1.-smoothstep(-aa,aa,h-nearLine);
        vec3 a=mix(c,vec3(.192,.396,.437),azur*(.22+.47*hand)*smoothstep(51.,farLine+3.,h));
        a=mix(a,vec3(.048,.176,.233),hill*(.383+.51*hand)*smoothstep(44.,nearLine+4.,h));
        float trace=rule(h-nearLine+.91,.28,aa)*(1.-smoothstep(.439,.759,hand));
        a=mix(a,vec3(.082,.226,.235),.759*trace);
        float pagoda=inkPagoda(page,aa);
        float islet=1.-smoothstep(-aa,aa,abs(h-65.37)-1.84+.118*abs(page.x-14.6));
        a=mix(a,vec3(.048,.189,.214),(.744+.176*hand)*max(pagoda,islet*.76));
        float river=rule(h-54.3-sin(u*8.)*.54,.48,aa)*smoothstep(.31,.69,hand);
        river+=rule(h-58.-.84*sin(9.*u),.34,aa)*smoothstep(.51,.679,hand);
        river+=rule(h-61.3+.26*sin(u*21.),.246,aa)*smoothstep(.42,.67,hand);
        a=mix(a,vec3(.87,.891,.767),min(1.,.77*river));
        // Two quick brush strokes in flight.
        vec2 bird=page-vec2(4.1,88.3);
        float birds=rule(bird.y-.426*abs(bird.x),.38,aa)*(1.-smoothstep(1.5,3.,abs(bird.x)));
        bird+=vec2(-5.1,2.31);
        birds+=rule(bird.y-.534*abs(bird.x),.349,aa)*(1.-smoothstep(1.,2.1,abs(bird.x)));
        a=mix(a,vec3(.079,.247,.283),.847*birds);
        float sunSpot=length(page-vec2(-16.,92.6));
        a=mix(a,vec3(.882,.269,.093),1.-smoothstep(4.9-aa,4.9+aa,sunSpot));
        vec2 box=abs(page-vec2(37.,64.6))-vec2(2.7,3.9);
        float chop=rule(max(box.x,box.y),.68,aa);
        chop=max(chop,rule(page.x-37.,.47,aa)*rule(h-64.6,3.,aa));
        chop=max(chop,rule(h-65.,.47,aa)*rule(page.x-37.,2.,aa));
        a=mix(a,vec3(.624,.126,.064),chop);
        float inside=step(47.,h)*step(h,102.)*(1.-smoothstep(72.8,74.,r));
        c=mix(c,a,inside*detail);
        float golden=max(rule(h-115.,.92,aa),rule(h-31.3,.8,aa));
        golden=max(golden,rule(h-135.7,1.2,aa));
        c=mix(c,vec3(.879,.672,.339),golden*detail*(1.-smoothstep(43.,51.,r)));
        c=mix(c,vec3(.14,.312,.335),rule(h-109.6,.66,aa)*detail*(1.-smoothstep(44.,48.,r)));
    }
    if(k==13&&id.y==1.){
        float line=max(rule(h-67.,.63,aa),rule(h-63.7,.31,aa));
        c=mix(c,vec3(.105,.28,.33),detail*line);
        c=mix(c,vec3(.915,.753,.41),detail*rule(h-75.4,1.16,aa));
    }
    if(k==13&&id.y==3.){
        vec2 m=cupLocal(teaPlane(local)*1000.);
        float fill=length(m)/36.2;
        float liquid=smoothstep(59.,64.,h);
        float footprint=max(.057,.58*max(fwidth(m.x),fwidth(m.y)));
        float resolved=1.-smoothstep(.8,2.14,footprint);
        float edge=smoothstep(.79,.981,fill);
        vec3 leaf=mix(vec3(.238,.118,.04),vec3(.879,.489,.073),.62+.38*ink(m*.008));
        vec3 steeped=mix(vec3(.522,.287,.069),leaf,.413+.205*fill);
        float other=step(-176.,teaPlane(local).x*1000.);
        float swirl=.14+.165*smoothstep(1.4,8.,length(wind));
        float angle=(other*2.962)+swirl*sin(.661*seconds+other);
        vec2 s=mat2(cos(angle),sin(angle),-sin(angle),cos(angle))*m;
        float longjing=leafBrew(s,vec2(-12.,14.),.92,7.1,footprint);
        longjing+=leafBrew(s,vec2(-4.72,12.1),.393,6.47,footprint);
        longjing+=other*leafBrew(s,vec2(18.,-4.),-1.16,5.19,footprint);
        steeped=mix(steeped,vec3(.232,.283,.073),min(1.,longjing)*resolved);
        float beads=0.;
        for(int j=0;j<8;j++){
            float phi=float(j)*.068+(j>=5?4.53:.71)+other*1.46;
            vec2 at=vec2(cos(phi),sin(phi))*(34.39+.56*sin(phi*91.));
            beads+=rule(length(m-at)-(.51+.31*cos(phi*71.)),.24,footprint);
        }
        steeped+=resolved*beads*vec3(.368,.317,.138);
        steeped*=1.+.437*edge;
        return mix(c,steeped,liquid);
    }
    return c*(.944+.112*ink(local.xy*4.9));
}

// Handled surfaces around the pot. The contact terms are signed distances
// to the actual feet, board and book, projected onto their support planes.
float teaWork(inout vec3 c,inout float gloss,vec3 local,vec3 n,int k){
    vec2 p=teaPlane(local);
    vec2 bench=p+vec2(.084,.025);
    float y=local.y+.080;
    float ao=1.;
    if(k==14||k==5){
        float resolved=1.-smoothstep(.002,.014,max(fwidth(p.x),fwidth(p.y)));
        if(id.y==201.){
            // Woven cover, raised perimeter and cloth reinforcement.
            vec2 cloth=bench*1511.;
            float weave=sin(cloth.x)*sin(cloth.y);
            c*=.931+.153*resolved*weave+.138*ink(bench*6.);
            vec2 edge=.5*vec2(.225,.305)-abs(bench-vec2(.411,.027));
            float rim=rule(min(edge.x,edge.y)-.006,.00053,.00058);
            if(y>.045)c=mix(c,vec3(.664,.538,.256),.724*rim*resolved);
        }else if(k==5){
            float grid=sin(p.x*1931.)*sin(p.y*2139.);
            c*=.941+resolved*(.099*grid+.211*ink(bench*vec2(.99,6.76)));
        }else{
            vec2 strand=vec2(p.x,p.y+.00114*sin(64.*p.x)+.004*sin(15.*p.x));
            float bar=ink(strand*vec2(.69,13.7));
            float grain=texture(dust,strand*vec2(2.13,34.72)).g;
            c*=1.+resolved*(-.298+.389*bar+.225*grain);
            gloss+=.051+.064*bar*resolved;
        }
        if(y>.021&&y<.025&&k==14&&n.y>.86){
            float hull=length(p)-.034;
            float feet=length(cupLocal(p*1000.))*.001-.014;
            float contact=min(hull,feet);
            ao*=.226+.774*smoothstep(-.005,.021,contact);
            float gap=min(length(p)-.054,length(cupLocal(p*1000.))*.001-.022);
            ao*=.66+.34*smoothstep(-.026,.033,gap);
        }
        if(y<.0039&&y>-.001){
            vec2 tray=abs(bench-vec2(0.,.025))-vec2(.217,.123);
            vec2 book=abs(bench-vec2(.411,.027))-vec2(.112,.153);
            float edge=min(max(tray.x,tray.y),max(book.x,book.y));
            edge=min(edge,length(bench-vec2(-.542,.216))-.094);
            ao*=.331+.669*smoothstep(-.003,.021,edge);
        }
    }else if(k==8&&id.y==201.){
        float amount=1.-smoothstep(.00042,.00171,fwidth(y));
        float layers=.075*cos(y*2901.)+.196*sin(y*4991.);
        c*=.854+amount*layers+.096*ink(vec2(bench.x+bench.y,y*27.));
    }
    return ao;
}
// Warm rectangular reflection of the nearby band of lantern paper,
// and scattered blue skylight on the high shoulders of the pot.
vec3 kilnLight(vec3 r,vec3 toLamp,float flame,float ndv){
    float travel=dot(toLamp,r);
    vec3 hit=toLamp-r*travel;
    vec3 image=vec3(0.);
    if(travel>0.){
        float full=1.-smoothstep(.034,.099,length(hit.xz));
        float paperEdge=1.-smoothstep(.062,.115,abs(hit.y));
        image+=vec3(1.157,.546,.141)*full*paperEdge*flame;
    }
    float shoulder=smoothstep(.03,.62,r.y);
    float facing=smoothstep(-.61,.817,dot(r,vec3(-.707,0.,-.707)));
    float ridge=1.-smoothstep(.04,.28,abs(r.y-.226));
    image+=diffuseSky*(.053*shoulder+.09*ridge*facing)*(1.+ndv);
    return image;
}
