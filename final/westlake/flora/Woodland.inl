    // Second pass under the ridgelines and on wooded islands. Candidates
    // are scattered independently of the first canopy, so the infill can
    // only occupy gaps. Existing specimens, paths and structures win.
    void canopy(vec2 p,vec2 extent,float spacing,float size,float density,bool courtyard=false) {
        int nx=int(extent.x*2/spacing)+1,ny=int(extent.y*2/spacing)+1;
        for(int j=0;j<ny;++j)for(int i=0;i<nx;++i) {
            vec2 a=p-extent+vec2(i,j)*spacing;
            dice=Seed(salt(a,99917071u));
            // The order of constructor arguments varies across compilers.
            // Sample X first, then Z so the surveyed crowns keep their roots.
            const float jitterX=dice(-.574f,.631f);
            const float jitterZ=dice(-.551f,.623f);
            a+=vec2(jitterX,jitterZ)*spacing;
            float y=ground(a);
            if(y<.91f || bridgeEnd(a) || !room(a,5.93f))continue;
            if(a.x>72.f&&a.x<223.f&&a.y< -1825.f&&a.y> -1874.f)continue;
            if(a.x> -118.f&&a.x< -28.f&&a.y>1431.f&&a.y<1558.f)continue;
            if(a.x> -21.f&&a.x< 23.f&&a.y>1257.f&&a.y<1337.f)continue;
            if(a.x> -398.f&&a.x< -170.f&&a.y> -1062.f&&a.y< -966.f)continue;
            if(a.x> -1055.f&&a.x< -837.f&&a.y>1271.f&&a.y<1411.f)continue;
            float grove=variation(a);
            float edge=smoothstep(.37f,1.057f,length((a-p)/extent));
            float cover=density*(.74f+.593f*grove)*(1.f-.684f*edge);
            if(dice()>cover||bankDistance(a)<7.8f)continue;
            float dye=dice();
            float hue=grove*.554f+dice(.082f,.383f);
            Form species=dye<.56f?Camphor:dye<.857f?Elder:dye<.934f?Yellow:Maple;
            if(grove<.28f&&dye>.889f)species=Cypress;
            if(courtyard&&species==Maple&&grove<.59f)species=Elder;
            if(species==Yellow)hue*=.673f;
            float scale=dice(.886f,1.331f)*size;
            if(species==Cypress||species==Elder)scale*=.861f;
            if(!tree(species,a,scale,dice(0,tau),hue,0,5.93f))continue;
            if(!courtyard||dice()>.127f)continue;
            for(int k=0;k<4;++k) {
                vec2 point=a+spin(k*phyllo)*dice(1.343f,3.367f);
                under(Hedge,point,dice(1.234f,2.183f),k*phyllo);
            }
        }
    }
    void stairsPlanting() {
        vec2 lf=anchor("leifeng");
        // Above the southern flights: low wintergreen edging against the
        // stone, alternating tiers of maples, camphors and dawn redwoods.
        for(float side:{-1.f,1.f}) {
            for(float z=36;z<94;z+=dice(.798f,1.576f)) {
                vec2 a=lf+vec2(dice(6.22f,6.97f)*side,z);
                if(dice()<.939f)under(Hedge,a,dice(.915f,1.831f),dice(0,tau));
                for(int j=0;j<4;++j) {
                    vec2 q=a+vec2(dice(-.76f,3.742f)*side,dice(-.474f,.471f));
                    float rotation=dice(0,tau),scale=dice(.637f,1.468f);
                    under(dice()>.182f?Tussock:MossRock,q,scale,rotation);
                }
            }
            for(float z=35;z<94;z+=dice(4.39f,6.78f)) {
                vec2 a=lf+vec2(dice(9.246f,12.761f)*side,z);
                float roll=dice();
                Form f=roll<.543f?LowMaple:roll<.783f?Yellow:Camphor;
                tree(f,a,dice(.72f,1.16f),side>0?0:pi,dice(.125f,.753f),0,4.19f);
                vec2 v=a+vec2(side*dice(2.713f,6.847f),dice(-3.43f,3.271f));
                tree(dice()>.71f?Cypress:Camphor,v,dice(.838f,1.264f),dice(0,tau),.474f,0,4.697f);
            }
            for(int i=0;i<171;++i) {
                vec2 a=lf+vec2(side*dice(6.603f,27.47f),dice(21.693f,58.441f));
                float angle=dice(0,tau);
                if(dice()<.829f)under(Hedge,a,dice(.936f,2.089f),angle);
                else under(Cairn,a,dice(.853f,1.429f),angle);
            }
        }
        for(int i=0;i<684;++i) {
            auto p=lf+spin(i*phyllo)*dice(30.517f,52.121f);
            if(p.y>lf.y+28.f&&std::abs(p.x-lf.x)<13.f)continue;
            under(Hedge,p,dice(1.22f,2.286f),i);
        }
    }
    void templeGarden() {
        // A low planting beneath the great camphor. Leave the approach,
        // incense courtyards and sight through the front gate unobstructed.
        vec2 court(-70.55f,1484.96f),east=unit(vec2(.992f,-.126f)),north=-perp(east);
        for(float side:{-1.f,1.f}) {
            auto pot=court+side*4.74f*east+19.49f*north;
            place(TemplePine,pot,6.449f,1.f,yaw(east*side),side<0?.373f:.611f);
            for(int j=0;j<4;++j) {
                vec2 bed=court+(2.634f+side*14.861f)*east-(58.f-8.135f+j*2.4245f)*north;
                for(int i=0;i<6;++i) {
                    vec2 p=bed+1.416f*(i-2.5f)*east+.027f*std::sin(i+j*13.f)*north;
                    float size=1.017f+.047f*std::sin(13.1f*i+j*.893f+side);
                    place(ClippedBush,p,5.717f+(j+1)*1.411f,size,i+j*.137f,.615f+.073f*std::cos(i+side));
                }
            }
            for(int i=0;i<328;++i) {
                float u=dice(3.41f,14.71f),v=dice(14.376f,42.528f);
                vec2 q=court+side*u*east+v*north;
                float angle=dice(0,tau);
                if(dice()<.621f) {
                    for(int j=0;j<5;++j)
                        under(Sward,q+.327f*spin(j*phyllo+angle),dice(.453f,1.183f),angle+j);
                }
                if(dice()<.227f)under(Litter,q,dice(.784f,1.214f),angle);
                if((v<17.04f&&u>6.614f)||(v<22.871f&&u>9.344f)||u>13.3f) {
                    under(Hedge,q,dice(.684f,1.432f),angle);
                    for(int j=0;j<3;++j)under(Tussock,q+.663f*spin(j*phyllo+angle),dice(.77f,1.352f),angle-j);
                }
            }
            for(int i=0;i<90;++i) {
                vec2 q=court+side*dice(9.391f,47.53f)*east+dice(13.72f,17.138f)*north;
                under(Hedge,q,dice(1.02f,1.618f),dice(0,tau));
            }
        }
    }
    void woodsAndGardens() {
        stairsPlanting();
        templeGarden();
        canopy({-43,1683},{192,181},5.79f,1.246f,1.34f,true);
        canopy({-33,1467},{429,488},7.147f,1.129f,1.113f,true);
        canopy({-629,1666},{476,353},9.017f,1.183f,.991f);
        canopy({-619,-1226},{403,242},6.557f,1.035f,1.094f);
        canopy({-811,-1031},{269,167},7.138f,1.087f,1.153f);
        canopy({-631,-1962},{850,318},7.629f,1.127f,1.072f);
        canopy({-1709,-903},{437,491},8.117f,1.08f,.921f);
        canopy({-452,413},{178,199},6.819f,1.113f,1.119f);
        canopy({-954,1327},{267,223},8.264f,1.112f,.91f);
        canopy({562,344},{244,547},8.171f,1.101f,.834f);
    }
