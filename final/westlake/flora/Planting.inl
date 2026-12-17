// World-space planting plan. The placement tests deliberately use the same
// clipped terrain and bridge decks as the traveller, including slopes and
// holes under the spans. No plant in these groups follows a camera.
struct Garden {
    Model& world;
    const size_t begin;
    std::array<Group,FormCount> groups;
    Seed dice{0x934ec451u};
    static int cell(float t) { return int(std::floor(t/12.f)); }
    static int key(int i,int j) {return i+j*8192;}
    struct Block {
        vec2 origin,axis,extent;
        // A deck or eave has a larger setback than a post or wall.
        float buffer;
    };
    std::unordered_map<int,std::vector<Block>> buildings;
    std::unordered_map<int,std::vector<vec2>> trees;
    struct Line {vec2 from,dir;float len,start,slope,width;};
    std::vector<Line> lines;
    explicit Garden(Model& m):world(m),begin(m.groups.size()) {
        for(auto& d:m.decks)block(d.center,d.u,d.halfSize,2.55f);
        for(auto& r:m.roofs)block(r.center,r.u,r.halfSize,2.55f);
        for(auto& w:m.walls) {
            float len=distance(w.b,w.a);
            block(.5f*(w.b+w.a),unit(w.b-w.a),{.5f*len+w.radius,w.radius},.85f);
        }
        for(auto& v:m.views) {
            float len=distance(flat(v.target),flat(v.eye));
            float width=std::min(2.07f,.034f*len+.54f);
            lines.push_back({flat(v.eye),unit(flat(v.target-v.eye)),len,
                             v.eye.y,(v.target.y-v.eye.y)/std::max(.1f,len),width});
        }
    }
    void block(vec2 p,vec2 u,vec2 size,float pad) {
        vec2 radius=abs(u)*size.x+abs(perp(u))*size.y+pad+.12f;
        for(int j=cell(p.y-radius.y);j<=cell(p.y+radius.y);++j)
            for(int i=cell(p.x-radius.x);i<=cell(p.x+radius.x);++i)
                buildings[key(i,j)].push_back({p,u,size,pad});
    }
    bool occupied(vec2 p,float pad=-1) const {
        auto it=buildings.find(key(cell(p.x),cell(p.y)));
        if(it==buildings.end())return false;
        for(auto& b:it->second) {
            vec2 d=p-b.origin;
            vec2 local{dot(d,b.axis),dot(d,perp(b.axis))};
            vec2 out=abs(local)-b.extent;
            if(std::max(out.x,out.y)<(pad<0?b.buffer:pad))return true;
        }
        return false;
    }
    static bool mooring(vec2 p) {
        return distance(p,vec2(-502,543))<7.12f||distance(p,vec2(-884,644))<7.12f;
    }
    bool sight(vec2 p,float y,float h)const {
        for(auto& l:lines) {
            vec2 d=p-l.from;
            if(dot(d,d)<9.44f && l.start<y+h+1.f)return false;
            float s=dot(d,l.dir);
            if(s<0||s>l.len+2.f||l.start+l.slope*s>y+h)continue;
            float halfWidth=std::max(l.width,3.2f-.119f*s);
            if(std::abs(dot(d,perp(l.dir)))<halfWidth)return false;
        }
        return true;
    }
    bool room(vec2 p,float spacing)const {
        for(int j=cell(p.y-spacing);j<=cell(p.y+spacing);++j)
            for(int i=cell(p.x-spacing);i<=cell(p.x+spacing);++i) {
                auto it=trees.find(key(i,j));
                if(it==trees.end())continue;
                for(vec2 t:it->second)if(dot(t-p,t-p)<spacing*spacing)return false;
            }
        return true;
    }
    static bool detail(vec2 p) {
        // Dense shore gardens and framed paths. All are fixed patches of
        // land; a distant observer sees the same grove as the pedestrian.
        return (p.x>-1790&&p.x<-1340&&p.y>-998&&p.y<-682)
            || (p.x>-1180&&p.x<-930&&p.y>-1070&&p.y<-919)
            || (p.x>-483&&p.x<-231&&p.y>-1145&&p.y<-982)
            || (p.x>61&&p.x<267&&p.y>-1891&&p.y<-1648)
            || (p.x>392&&p.x<805&&p.y>165&&p.y<486)
            || (p.x>-1162&&p.x<-734&&p.y>1150&&p.y<1517)
            || (p.x>408&&p.x<612&&p.y>971&&p.y<1170)
            || (p.x>-201&&p.x<97&&p.y>1141&&p.y<1609)
            || (p.x>-537&&p.x<-289&&p.y>254&&p.y<551)
            || (p.x>-1225&&p.x<-1020&&p.y>-251&&p.y<35)
            || (p.x>-2696&&p.x<-2478&&p.y>-621&&p.y<-417);
    }
    static float variation(vec2 p) {
        float a=std::sin(dot(p,vec2(.031f,.052f)));
        float b=std::sin(dot(p,vec2(-.055f,.025f)));
        float c=std::sin(dot(p,vec2(.081f,.074f)));
        return .5f+.204f*a+.183f*b+.113f*c;
    }
    static vec3 slope(vec2 p,float step) {
        vec2 a(step,0),b(0,step);
        return unit(vec3(ground(p-a)-ground(p+a),2*step,ground(p-b)-ground(p+b)));
    }
    void place(Form f,vec2 p,float y,float scale,float angle,float hue=-1,float paint=0,vec3 up=Y) {
        int mat=f<=Overhang?treeShape[f].material:f==Rosebush||f==Hedge?Shrub:Meadow;
        float t=hue>=0?hue:dice();
        float phase=dice();
        quat q=angleAxis(-angle,Y);
        if(up.y<.999999f)q=normalize(quat(1+up.y,up.z,0.f,-up.x))*q;
        groups[f].instances.push_back({{p.x,y,p.y,scale},{q.x,q.y,q.z,q.w},{t,phase,paint,mat}});
        if(f<=Overhang) {
            trees[key(cell(p.x),cell(p.y))].push_back(p);
            float r=1.05f*treeShape[f].trunk*scale;
            float h=treeShape[f].height*scale;
            world.walls.push_back({p,p,r,y-.64f,y+h*.72f});
        }
    }
    bool tree(Form f,vec2 p,float scale,float angle,float hue=-1,float paint=0,float spacing=3.28f) {
        if(mooring(p)||!room(p,spacing)||occupied(p))return false;
        float y=ground(p);
        if(y<.59f||pathDistance(p)<.27f||!sight(p,y,treeShape[f].height*scale*1.16f))return false;
        if(y>5&&slope(p,.51f).y<.69f)return false;
        place(f,p,y-.035f,scale,angle,hue,paint);
        return true;
    }
    void under(Form f,vec2 p,float scale,float angle) {
        float y=ground(p);
        if(y<.18f||occupied(p,.17f)||mooring(p))return;
        float path=pathDistance(p);
        if(path<(f==Litter?-.81f:f==Tussock?.03f:f==Hedge?.67f*scale:.24f*scale))return;
        if(f==Hedge&&!sight(p,y,scale*1.16f))return;
        if(f==Litter) {
            vec3 up=slope(p,.391f);
            if(up.y>.981f)place(f,p,y+.004f,scale,angle,-1,0,up);
        }else {
            if(f==MossRock||f==Cairn)y-=scale*(f==Cairn?.21f:.046f);
            place(f,p,y,scale,angle);
        }
    }
    void specimens() {
        for(int i=0;i<FormCount;++i) {
            auto f=Form(i);
            auto& g=groups[i];
            std::array<float,5> ranges{};
            if(f==Overhang)ranges={18.f,41.f,102.f,210.f,880.f};
            else if(f<=Terrace)ranges={5.9f,24.f,74.f,210.f,3980.f};
            else if(f==Rosebush)ranges={7.f,23.f,115.f};
            else if(f==Hedge)ranges={6.f,21.f,56.f,156.f};
            else if(f==Rush)ranges={5.f,16.f,39.f,92.f};
            else if(f==Tussock)ranges={3.8f,11.f,24.f,47.f};
            else if(f==MossRock||f==Cairn)ranges={6.f,25.f,98.f};
            else if(f>=Pads&&f<=Dry)ranges={5.8f,17.f,41.f,116.f,410.f};
            else ranges={5.2f,24.f};
            vec3 lo(1.e5f),hi(-1.e5f);
            for(int j=0;j<5&&ranges[j]>0;++j) {
                Mesh mesh;
                if(f<=Overhang)mesh=Sapling(f,j).grow();
                else if(f>=Pads&&f<=Dry)mesh=Nelumbo(f,j).grow();
                else mesh=Border(f,j).grow();
                for(auto& v:mesh.vertices) {
                    lo=min(lo,v.p);hi=max(hi,v.p);
                }
                bool casts=(f<Litter && j<4 && !(f==Tussock&&j>=2));
                g.levels.push_back({std::move(mesh),j?ranges[j-1]:0.f,ranges[j],casts});
            }
            g.center=Y*((lo.y+hi.y)*.5f);
            float r2=0.f;
            for(auto& m:g.levels)for(auto& v:m.mesh.vertices) {
                vec3 delta=v.p-g.center;
                r2=std::max(r2,dot(delta,delta));
            }
            g.radius=std::sqrt(r2)+(f<=Overhang?.84f:.28f);
        }
    }

#include "Landmarks.inl"
#include "Shore.inl"
#include "Ponds.inl"

    void sow() {
        specimens();
        terraces();
        willows();
        causeways();
        groves();
        fringe();
        hinterland();
        ponds();
        world.groups.reserve(begin+groups.size());
        for(auto& g:groups)if(!g.instances.empty())world.groups.push_back(std::move(g));
    }
};
