            const auto& lake=*f.west;
            lakeUI::Chart sheet(screen);
            const vec4 pine(.032f,.146f,.154f,.95f),rice(.998f,.948f,.811f,1);
            const vec4 vermilion(.819f,.268f,.192f,1),gold(.989f,.779f,.426f,1);
            auto line=[&](vec2 a,vec2 b,float stroke,vec4 c){
                if(distance(a,b)<.01f)return;
                vec2 u=normalize(b-a);
                vec2 v=vec2(-u.y,u.x)*(.5f*stroke);
                for(auto p:{a-v,a+v,b-v,b-v,a+v,b+v})point(p,vec2(-1),c);
            };
            auto circle=[&](vec2 p,float radius,vec4 c){
                for(int i=0;i<20;i++){
                    float a=i*6.2831853f/20,b=(i+1)*6.2831853f/20;
                    for(vec2 q:{p,p+radius*vec2(cos(a),sin(a)),p+radius*vec2(cos(b),sin(b))})point(q,vec2(-1),c);
                }
            };
            auto named=[&](vec2 a,const Text& label){
                float w=width(17,label);
                inkText(a.x-w*.5f,a.y,17,label,rice);
            };
            auto& boat=lake.cruise;
            for(size_t j=1;j<boat.samples.size();j+=15){
                auto last=std::min(j+15,boat.samples.size()-1);
                line(sheet.position(boat.samples[j-1]),sheet.position(boat.samples[last]),3.3f,gold);
            }
            for(auto name:{"west","east","third"})circle(sheet.position(wl::anchor(name)),2.32f,rice);
            for(auto name:{"north","south"}){
                auto p=sheet.position(wl::anchor(name));
                auto title=name[0]=='n'?U"北高峰":U"南高峰";
                line(p+vec2(-7,5),p+vec2(0,-7),2,rice);line(p+vec2(0,-7),p+vec2(7,5),2,rice);
                named(p+vec2(0,-14),title);
            }
            const char32_t* six[]={U"映波",U"锁澜",U"望山",U"压堤",U"东浦",U"跨虹"};
            for(int i=0;i<6;i++){
                auto p=sheet.pixel(wl::at(wl::spans[i].center,2));
                circle(p,4.9f,pine);circle(p,3.15f,rice);
                named(p+vec2(31,5),six[i]);
            }
            for(int i=0;i<10;i++){
                auto& pin=sheet.pins[i];auto a=pin.tip;auto r=pin.label;
                bool left=r.x<a.x,hot=ui.panelHover==lakeUI::FirstSite+i;
                auto tone=hot?gold:rice;
                vec2 b(r.x+(left?r.z:0),r.y+.5f*r.w);
                vec2 c=mix(b,a,.28f);c.y=b.y;
                for(int pass=0;pass<2;++pass){
                    float t=pass?(hot?2.7f:1.4f):3.3f;
                    vec4 paint=pass?tone:vec4(.04f,.14f,.15f,.52f);
                    line(a,c,t,paint);line(c,b,t,paint);
                }
                circle(a,hot?9:7,pine);circle(a,hot?6:4.8f,tone);
                circle(a,hot?4:2.6f,vermilion);
                bool active=i==lake.site;
                rect(r.x+2,r.y+3,r.z,r.w,vec4(.013f,.056f,.064f,.31f));
                rect(r.x,r.y,r.z,r.w,hot?rice:pine);
                rect(r.x+6,r.y+6,30,30,active?vermilion:hot?pine:vec4(.198f,.342f,.336f,1));
                text(r.x+15,r.y+28,19,Text(1,char32_t(U'0'+(i+1)%10)),active?white:gold);
                text(r.x+48,r.y+29,22,lakeUI::titles[i],hot?pine:rice);
            }
            auto reader=sheet.pixel(lake.visitor);
            circle(reader,9.4f,pine);circle(reader,8.1f,rice);circle(reader,5.8f,vermilion);circle(reader,2.55f,rice);
            rect(35,31,329,88,pine);
            rect(35,31,4,88,vermilion);
            text(56,69,27,U"西湖十景   ·   游湖图",rice);
            text(56,100,17,U"轻点十景前往    /    上北下南",dim);
            auto r=sheet.back;
            if(ui.paused)inkText(r.x+34,r.y+81,18,U"环境已暂停",rice);
            rect(r.x,r.y,r.z,r.w,ui.panelHover==lakeUI::Map?vermilion:pine);
            text(r.x+23,r.y+32,21,U"U    返回游览",rice);
            float edge=screen.y-34;
            float metre=distance(sheet.pixel({0,0,0}),sheet.pixel({1000,0,0}));
            rect(35,edge-52,361,54,pine);
            line({55,edge-22},{55+metre,edge-22},2.6f,rice);
            for(int i=0;i<3;++i)rect(54+metre*i*.5f,edge-31,2,10,rice);
            text(66+metre,edge-19,16,U"1 km",rice);
            line({284,edge-26},{312,edge-26},3.5f,gold);
            text(326,edge-19,17,U"舟路",rice);
            inkText(screen.x-384,edge-8,15,U"© OpenStreetMap contributors   ·   Copernicus DEM",dim);
