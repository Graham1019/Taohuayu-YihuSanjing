            auto& lake=*f.west;auto& sky=lake.weather;
            lakeUI::Panel panel(lake,ui.season,ui.paused,ui.eco,ui.muted);
            auto r=panel.card;
            float left=r.x,top=r.y;
            vec4 faded(.016f,.049f,.053f,.48f),brass(.928f,.789f,.543f,1);
            int district=lake.district(wl::xz(f.camera.eye));
            Text here=lake.cruise.aboard?U"三潭行舟":district>=0?lakeUI::titles[district]:U"西湖";
            auto nearStation=[&](const char* id){return lake.current==id&&distance(f.camera.eye,lake.views.at(id).eye)<48;};
            if(!lake.cruise.aboard){
                if(nearStation("xiling")||nearStation("skiff"))here=U"西泠桥";
                else if(nearStation("yudai"))here=U"玉带桥";
                else if(nearStation("landing-su"))here=U"苏堤埠";
                else if(nearStation("landing"))here=U"小瀛洲";
                else if(nearStation("map"))here=U"湖山全图";
            }
            bool changing=length(sky.cover-sky.coverTarget())>.011f||length(sky.light-sky.target())>.011f||
                          f.season[ui.season]<.992f;
            int activePlate=wl::plateIndex(lake.current);
            if(activePlate>=0&&distance(f.camera.eye,wl::plates[activePlate].view.eye)<48.f)
                here=lakeUI::plateName[activePlate];
#include "LakeFinder.inl"
            vec2 originalScreen=screen;
            float cardScale=lakeUI::panelScale(lake,screen);
            screen/=cardScale;
            rect(r.x+3,r.y+4,r.z,r.w,faded);
            rect(r.x,r.y,r.z,r.w,vec4(.027f,.076f,.085f,.946f));
            rect(r.x,r.y,3,r.w,vec4(.899f,.738f,.482f,.89f));
            if(lake.panel){
                rect(left+20,top+14,35,35,seal);
                text(left+27,top+40,21,seasons[ui.season]);
                if(panel.studio){
                    text(left+66,top+41,24,U"湖山取景",white);
#include "LakeStudio.inl"
                }else{
                    text(left+65,top+40,22,U"湖山   /   "+here,white);
                    for(float rule:{57.f,368.f,558.f,756.f})
                        rect(left+20,top+rule,396,1,vec4(.68f,.82f,.765f,.36f));
                    // The four ordinary choices stay available when the
                    // current target is clearing snow or a sunset mixture.
                    text(left+25,top+405,20,sky.clearing?U"雪霁":U"天候",brass);
                    text(left+25,top+448,20,sky.twilight>=0?lakeUI::timeLabel(sky.hour,sky.twilight):U"时辰",brass);
                    text(left+25,top+491,20,U"物候",brass);
                    Text fog=Text(U"× ")+number(sky.visibility,2);
                    text(left+237,top+537,18,fog,changing?brass:dim);
                }
            }else{
                rect(left+17,top+13,29,29,seal);
                text(left+23,top+35,18,seasons[ui.season]);
            }
            for(const auto& a:panel.items){
                auto b=a.box;bool hover=ui.panelHover==a.id;
                bool primary=a.id==lakeUI::Return||a.id==lakeUI::Reprint;
                bool extraAction=a.id==lakeUI::Studio||a.id==lakeUI::PlateMood||a.id==lakeUI::Viewbook;
                if(lake.panel){
                    vec4 skin=primary?vec4(.591f,.178f,.125f,.93f):a.selected?
                        vec4(.166f,.404f,.389f,.96f):vec4(.363f,.535f,.496f,.135f);
                    if(hover)skin=mix(skin,vec4(.624f,.763f,.647f,.92f),.35f);
                    rect(b.x,b.y,b.z,b.w,skin);
                    if(a.selected)rect(b.x,b.y,3,b.w,brass);
                    if(a.id==lakeUI::Poem||a.id==lakeUI::Teapot||extraAction)
                        rect(b.x,b.y+b.w-1,b.z,1,vec4(.838f,.706f,.44f,.55f));
                }else if(hover)rect(b.x,b.y,b.z,b.w,vec4(.59f,.83f,.76f,.14f));
                if(a.id>=lakeUI::FirstPlate&&a.id<lakeUI::FirstPlate+int(wl::plates.size())){
                    const auto& lens=wl::plates[a.id-lakeUI::FirstPlate];
                    auto tag=lens.view.id.substr(7);
                    if(tag.size()>4)tag=tag.substr(tag.size()-4);
                    text(b.x+11,b.y+23,15,Text(tag.begin(),tag.end()),a.selected?brass:jade);
                    float ratio=float(lens.width)/lens.height;
                    float pw=std::min(21.f,16.f*ratio),ph=pw/ratio;
                    float gx=b.x+b.z-22-pw*.5f,gy=b.y+b.w*.5f-ph*.5f;
                    vec4 line=a.selected?brass:vec4(.71f,.883f,.809f,.76f);
                    rect(gx,gy,pw,1.5f,line);rect(gx,gy+ph-1.5f,pw,1.5f,line);
                    rect(gx,gy,1.5f,ph,line);rect(gx+pw-1.5f,gy,1.5f,ph,line);
                }
                if(a.id==lakeUI::PlateMood){
                    auto& lens=wl::plates[activePlate];
                    text(b.x+14,b.y+26,18,a.label,brass);
                    Text extinction=U"雾量 × "+number(lens.visibility,2);
                    text(b.x+b.z-14-width(17,extinction),b.y+26,17,extinction,dim);
                    continue;
                }
                float size=a.id==lakeUI::Toggle?18:19;
                float tx=lake.panel?b.x+.5f*(b.z-width(size,a.label)):b.x+60;
                text(tx,b.y+b.w*.5f+.36f*size,size,a.label,hover||a.id==lakeUI::Poem||extraAction?brass:a.selected||primary?white:dim);
            }
            screen=originalScreen;
            float edge=lake.panel?(left+r.z)*cardScale+19:x;
            if(lake.guided){
                if(lake.wing>=0)chip(edge,y,U"随鹭    ·    拖动接管");
                else if(lake.oneShot)chip(edge,y,here+U"    ·    拖动接管");
                else chip(edge,y,Text(lakeUI::titles[lake.site])+U"    ·    "+lakeUI::intent[lake.site]+
                    (changing?U"    /    渐变中":U""));
            }else if(!ui.notice.empty())chip(edge,y,ui.notice);
            else if(lake.cruise.aboard){
                Text state=lake.cruise.automatic?U"行舟":U"掌舵";
                if(lake.cruise.docked())chip(edge,y,Text(lake.cruise.distance<1?U"小瀛洲南埠":U"苏堤")+U"    ·    F 返航    G 上岸");
                else chip(edge,y,state+U"    "+number(lake.cruise.distance,0)+U" m    ·    F 停续   W S 接管   G 上岸");
            }else if(!lake.panel){
                Text info=here+U"    /    "+lakeUI::plant[ui.season]+U"    "+lakeUI::weatherLabel(sky.sky,sky.clearing)+U"    "+lakeUI::timeLabel(sky.hour,sky.twilight);
                if(changing)info+=ui.paused?U"    ·    继续后渐变":U"    ·    渐变中";
                if(activePlate>=0)info+=U"      P 取景    Enter 原幅留影";
                if(length(f.camera.eye-lake.tea)<2.8f)info+=U"      点书游湖    ·    点壶归屿";
                else if(length(f.camera.eye-lake.cat)<4.2f)info+=U"      F 唤猫";
                else if(length(f.camera.eye-lake.bell)<34.f)info+=U"      F 听晚钟";
                else if(length(f.camera.eye-lake.cruise.dock[0])<10||length(f.camera.eye-lake.cruise.dock[1])<10)info+=U"      F 登舟";
                else if(distance(wl::xz(f.camera.eye),lake.shoal)<12.f)info+=U"      轻点水面";
                chip(edge,y,info);
            }
