// Layered distant massing. These bodies are only a backdrop beyond the
// protected gardens. No shadow-map submissions or downtown navigation mesh.
struct Building {
    vec2 p,u;
    float width,depth,height;
    int landmark;
    Index osm;
};
#include "City.inl"

struct Elevation {
    Mesh& mesh;
    const Building& item;
    const vec2 v;
    const float base;
    Index seed;
    static constexpr float tau=6.28318530718f;
    Elevation(Mesh& m,const Building& b,float terrain):
        mesh(m),item(b),v(-b.u.y,b.u.x),base(terrain),seed(b.osm){}
    float random(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(seed>>8)*(1.f/16777216.f);
    }
    static vec3 at(vec2 p,float h){return {p.x,h,p.y};}
    void face(vec3 a,vec3 b,vec3 c,vec3 d,vec3 color,Kind k=Wall){
        vec3 n=glm::normalize(glm::cross(b-a,c-a));
        auto first=Index(mesh.vertices.size());
        // Window grid coordinates are metres along the elevation, not
        // an axis projection. Recessed strips share the same grid origin.
        const float variant=float((item.osm*2654435761u)>>8)*(1.f/16777216.f);
        const float part=k==Wall && std::abs(n.y)<.05f?-2.f-variant:-1.f;
        for(auto p:{a,b,c,d}){
            auto horizontal=glm::dot(vec2(p.x,p.z)-item.p,vec2(n.z,-n.x));
            mesh.vertices.push_back({p,n,{horizontal,p.y-base},color,float(k),part});
        }
        for(auto j:{0u,1u,2u,0u,2u,3u})mesh.indices.push_back(first+j);
    }
    void wall(vec2 a,vec2 b,float y0,float y1,vec3 tint,bool detail) {
        auto pane=[&](vec2 l,vec2 r,float floor,float top,vec3 c,Kind k=Wall){
            face(at(l,floor),at(l,top),at(r,top),at(r,floor),c,k);
        };
        auto delta=b-a;
        // One or two façades can be seen from the lake. Set window rows
        // directly into the wall mesh, avoiding Z-fighting at 3–8 kilometres.
        bool visible=delta.y<-.25f*glm::length(delta)||
                     (a.y<0?delta.x<-.86f*glm::length(delta):delta.x>.86f*glm::length(delta));
        if(!detail||!visible||y1-y0<8.f){
            pane(a,b,y0,y1,tint);return;
        }
        float select=random();
        auto glass=glm::mix(tint,vec3(.25f,.333f,.378f),.59f);
        if(select<.48f){
            float h=glm::mix(y0,y1,.50f+.31f*random());
            pane(a,b,y0,h,tint);
            pane(a,b,h,h+1.83f,glass,Glass);
            pane(a,b,h+1.83f,y1,tint*.97f);
        }else if(select<.73f){
            auto p=glm::mix(a,b,.12f+.22f*random()),q=glm::mix(a,b,.65f+.29f*random());
            pane(a,p,y0,y1,tint);pane(p,q,y0,y1,glass,Glass);pane(q,b,y0,y1,tint);
        }else{
            float h=glm::mix(y0,y1,.44f+.33f*random());
            float w=glm::length(delta);
            float rise=std::min((y1-h)*.73f,w>34?2.07f:1.66f);
            float t=.13f+.57f*random();
            auto p=glm::mix(a,b,t),q=glm::mix(a,b,t+std::min(.22f,4.7f/w));
            pane(a,b,y0,h,tint);
            pane(a,p,h,h+rise,glass,Glass);
            pane(p,q,h,h+rise,vec3(.475f,.422f,.326f),Window);
            pane(q,b,h,h+rise,glass,Glass);
            pane(a,b,h+rise,y1,tint*(.93f+.10f*random()));
        }
    }
    void block(vec2 c,float low,float high,float w,float d,vec3 tint,bool light=false){
        vec2 u=.5f*w*item.u,z=.5f*d*v;
        vec2 p[]={c-u-z,c+u-z,c+u+z,c-u+z};
        for(int j=0;j<4;j++)wall(p[j],p[(j+1)%4],low,high,tint,light);
        face(at(p[0],high),at(p[3],high),at(p[2],high),at(p[1],high),tint*.83f);
    }
    // Simple faceted frusta, used for the Global Centre's pleated crown,
    // the revolving restaurant and the twisting pair at Qianjiang.
    void ring(vec2 c,float low,float high,float lower,float upper,
              float turn0,float turn1,int count,vec3 tint,bool pleat=false,vec2 shift=vec2(0)){
        auto point=[&](float angle,float r,float y,int i){
            float a=angle+tau*i/count;
            if(pleat && (i&1))r*=.835f;
            return at(c+(y==high?shift:vec2(0))+(item.u*std::cos(a)+v*std::sin(a))*r,y);
        };
        for(int i=0;i<count;i++){
            auto a=point(turn0,lower,low,i),b=point(turn1,upper,high,i);
            auto d=point(turn0,lower,low,i+1),e=point(turn1,upper,high,i+1);
            face(a,b,e,d,tint*((i&1)?.957f:1.054f),Glass);
            int first=int(mesh.vertices.size());
            for(auto p:{at(c+shift,high),e,b})
                mesh.vertices.push_back({p,{0,1,0},{0,0},tint*.91f,float(Wall),-1});
            for(int j=0;j<3;j++)mesh.indices.push_back(Index(first+j));
        }
    }
    void build() {
        auto p=item.p;
        float h=item.height,w=item.width,d=item.depth;
        // The DSM contains rooftop returns. Seat the visible massing within
        // it, and quote nominal building heights above the district grade.
        float grade=glm::clamp(base,1.45f,5.25f);
        float roof=std::max(base+4,grade+h);
        constexpr vec3 slate(.377f,.466f,.517f),chalk(.724f,.705f,.66f);
        if(item.landmark==1){
            ring(p,.15f,grade+94,31,20,.78f,.78f,8,slate);
            ring(p,grade+94,roof-12,20,26,.78f,.79f,16,slate,true);
            ring(p,roof-12,roof-4,22,11,.79f,.79f,16,chalk*.77f,true);
            block(p,roof-4,roof,6,6,slate);
            block(p,roof,roof+6.2f,1.05f,1.05f,slate*.75f);
            return;
        }
        if(item.landmark==2){
            ring(p,.15f,roof-8,13.7f,13.7f,0,0,12,chalk*.87f);
            ring(p,roof-8,roof-6,16,17,0,0,12,chalk);
            ring(p,roof-6,roof-2,16.85f,16.85f,0,0,12,slate*.61f);
            ring(p,roof-2,roof,17,16,0,0,12,chalk);
            return;
        }
        if(item.landmark==3){
            block(p,.15f,grade+31.5f,w,d,slate*1.12f);
            for(float s:{-1.f,1.f}){
                auto center=p+s*(item.u*48.f+v*23.f);
                vec2 last=center;
                float r=42;
                for(int j=1;j<=5;j++){
                    float t=j*.2f;
                    auto to=center+v*(s*12*t*t);
                    float radius=24+18*(1-t)*(1-t);
                    ring(last,glm::mix(grade+28,roof,t-.2f),glm::mix(grade+28,roof,t),
                         r,radius,.92f*s*(t-.2f),.92f*s*t,8,slate*1.18f,false,to-last);
                    r=radius;last=to;
                }
            }
            return;
        }
        auto warm=glm::mix(vec3(.56f,.508f,.449f),vec3(.81f,.794f,.734f),random());
        auto cool=glm::mix(slate,vec3(.64f,.686f,.71f),random());
        auto paint=h>90?cool:glm::mix(warm,cool,random());
        if(item.landmark==4||item.landmark==5||item.landmark==6){
            float floor=grade+h*(item.landmark==6?.36f:.22f);
            block(p,.16f,floor,w,d,paint);
            block(p,floor,roof-2.4f,w*.79f,d*.72f,item.landmark==4?chalk:paint,true);
            block(p,roof-2.4f,roof,w*.82f,d*.76f,slate);
            return;
        }
        bool step=(h>70.f || (random()<.23f && w>30 && h>17));
        float recess=step?std::min(h*.13f,3.f+8.f*random()):0.f;
        block(p,.16f,roof-recess,w,d,paint,true);
        if(step){
            vec2 c=p+.08f*w*item.u;
            block(c,roof-recess,roof,w*(.38f+random()*.42f),d*.682f,paint*.84f);
        }
    }
};
// Seen as a small group of vertical lines in T08. The peak point belongs to
// the terrain. The roofs use independent OSM footprints; aerial offsets and
// widths are artistic massing for a viewing distance of 3 to 5 kilometres.
void northSummit(const Terrain& terrain,Model& model) {
    Mesh mesh;
    constexpr Building temples[]={
        {{-4992.75f,-311.11f},{.3066f,-.9518f},25.99f,25.35f,7.1f,0,138576174},
        {{-5065.11f,-346.03f},{-.9303f,-.3669f},17.41f,9.46f,5.3f,0,138576180},
        {{-5050.83f,-329.65f},{-.3091f,.951f},21.65f,16.94f,6.2f,0,676045759},
        {{-5018.08f,-308.87f},{.9414f,.3373f},21.18f,10.29f,5.6f,0,676045760},
        {{-5011.89f,-323.6f},{-.2943f,.9557f},22.11f,18.47f,8.4f,0,676045761}};
    for(const auto& b:temples) {
        float y=terrain.sample(b.p).x;
        Elevation e(mesh,b,y);
        vec2 u=b.u*(b.width*.5f+1.2f),v=e.v*(b.depth*.5f+1.2f);
        vec2 rim[]={b.p-u-v,b.p+u-v,b.p+u+v,b.p-u+v};
        y+=b.height;
        float fall=std::min(5.f,.23f*b.depth);
        e.block(b.p,y-18,y,b.width,b.depth,{.83f,.637f,.352f});
        for(int j=0;j<4;j++) {
            auto a=rim[j],p=rim[(j+1)%4];
            auto top=[&](vec2 q){
                return e.at(b.p+.66f*glm::dot(q-b.p,b.u)*b.u+.07f*glm::dot(q-b.p,e.v)*e.v,y+fall);
            };
            e.face(e.at(a,y),top(a),top(p),e.at(p,y),{.263f,.224f,.186f},Tile);
        }
    }
    // The published 75 m is the historic height of the broadcast mast.
    // Do not put either of the conjectural historical pagodas on the ridge.
    Building mast{anchor("north")+vec2(-12,4),{.94f,.34117f},10,10,75,0,2763362675u};
    float base=terrain.sample(mast.p).x;
    Elevation e(mesh,mast,base);
    constexpr vec3 zinc{.61f,.62f,.598f},oxide{.545f,.246f,.18f};
    auto lattice=[&](vec2 p,float bottom,float height,float scale) {
        auto diagonal=[&](vec3 a,vec3 b,float r,vec3 tint){
            vec3 d=glm::normalize(b-a),right=glm::normalize(glm::cross(d,vec3(1,0,0)));
            vec3 v=glm::cross(d,right);
            vec3 q[]={r*right,r*v,-r*right,-r*v};
            for(int j=0;j<4;++j) {
                auto s=q[j],t=q[(j+1)%4];
                e.face(a+s,a+t,b+t,b+s,tint,Bronze);
            }
        };
        auto node=[&](int i,int j){
            float t=float(i)/6.f,angle=j*Elevation::tau*.25f+.33f;
            float radius=(1.45f+7.72f*(1-t)*(1-t))*scale;
            return e.at(p+radius*vec2(std::cos(angle),std::sin(angle)),bottom-2+t*(height*.76f+2));
        };
        for(int i=0;i<6;++i) {
            auto color=i%2==0?zinc:oxide;
            for(int j=0;j<4;++j){
                auto a=node(i,j),b=node(i+1,j);
                diagonal(a,b,.632f*scale,color);
                diagonal(b,node(i+1,j+1),.483f*scale,color);
                diagonal(a,node(i+1,j+1),.374f*scale,color);
            }
        }
        for(int i=0;i<3;++i){
            float h=bottom+height*(.76f+i*.08f);
            e.ring(p,h,h+height*.08f,(1.37f-i*.204f)*scale,(1.166f-i*.204f)*scale,
                   .3f,.3f,6,i==1?zinc:oxide);
        }
    };
    lattice(mast.p,base,mast.height,1.f);
    for(float side:{-1.f,1.f}) {
        auto p=mast.p+vec2(-6,side*17.f);
        lattice(p,terrain.sample(p).x,side<0?43.f:31.f,.51f);
    }
    model.add(std::move(mesh),0,12000,false);
}
void skyline(const Terrain& terrain,Model& model) {
    northSummit(terrain,model);
    std::map<int,Mesh> blocks;
    for(const auto& b:city) {
        auto base=terrain.sample(b.p);
        // Spare all waterfront gardens and the northern/western ridge.
        if(base.x>28.f||base.y<43.f)continue;
        int district=(b.p.x<1760?0:b.p.x<3450?1:b.p.x<4620?2:3);
        int row=(b.p.y<-2490?0:b.p.y<-1070?1:b.p.y<0?2:3);
        Elevation(blocks[4*district+row],b,base.x).build();
    }
    for(auto& b:blocks)model.add(std::move(b.second),0,12000,false);
}
