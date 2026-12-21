// World-space planting plan. The placement tests deliberately use the same
// clipped terrain and bridge decks as the traveller, including slopes and
// holes under the spans. No plant in these groups follows a camera.
struct Garden {
    Model& world;
    const size_t begin;
    std::array<Group,FormCount> groups;
    Seed dice{0x934ec451u};
    // Vary each ecological patch from its world coordinates. Altering a
    // stair, roof or bench should not recolour the opposite shore.
    static uint32_t salt(vec2 p,uint32_t stream) {
        uint32_t a=uint32_t(int(std::round(p.x*211.f)));
        uint32_t b=uint32_t(int(std::round(p.y*173.f)));
        uint32_t h=stream^a*0x758cf37u^b*0xb5297a4du;
        h=(h^(h>>16))*0x85ebca6bu;
        h=(h^(h>>13))*0xc2b2ae35u;
        return h^(h>>16);
    }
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
    static bool accessLane(vec2 p) {
        // The sloping approaches continue past the recorded bridge deck.
        // Keep both directions clear through the transition to the road.
        if(p.x>-1108&&p.x<-1020&&p.y>-1046&&p.y<-959) {
            vec2 delta=p-anchor("xiling"),axis(.6796f,.7336f);
            if(std::abs(dot(delta,axis))<43.45f&&std::abs(dot(delta,perp(axis)))<4.81f)return true;
        }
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
        int mat=woody(f)?shapeOf(f).material:f==Rosebush||f==Hedge||f==BankShrub?Shrub:Meadow;
        // Retain the grove's appearance when adding individual specimens.
        unsigned variety=f>=PoolMaple?f-2:f==Forecourt?61:f==TeaMaple?62:int(f);
        if(f==DamCamphor)variety=LakeCamphor-2;
        Seed traits(salt(p,61137u+variety*319u));
        if(f==Terrace)mat=56;
        if(f==TeaMaple)mat=57;
        if(f==WindowMaple)mat=58;
        if(f==ClippedBush||f==TemplePine)mat=Live;
        float t=hue>=0?hue:traits();
        float phase=traits();
        quat q=angleAxis(-angle,Y);
        if(up.y<.999999f)q=normalize(quat(1+up.y,up.z,0.f,-up.x))*q;
        groups[f].instances.push_back({{p.x,y,p.y,scale},{q.x,q.y,q.z,q.w},{t,phase,paint,mat}});
        if(woody(f)&&f!=TeaMaple) {
            trees[key(cell(p.x),cell(p.y))].push_back(p);
            float r=1.05f*shapeOf(f).trunk*scale;
            float h=shapeOf(f).height*scale;
            world.walls.push_back({p,p,r,y-.64f,y+h*.72f});
        }
    }
#include "PeakRows.inl"
#include "CausewayCrowns.inl"
    bool tree(Form f,vec2 p,float scale,float angle,float hue=-1,float paint=0,float spacing=3.28f) {
        // Reserve the eight-sided footprint of the relics hall including
        // allowance for branches at roof height. The octagonal distance
        // lets us keep the same wooded outline by using the nearest facet.
        if(std::abs(p.x)<52.f&&p.y>1180.f&&p.y<1283.f) {
            vec2 tower=anchor("leifeng"),out=p-tower,d=abs(out);
            float r=std::max({d.x,d.y,.70710678f*(d.x+d.y)});
            float clearance=28.176f+shapeOf(f).radius*scale*1.447f;
            if(r<27.f)return false;
            if(r<clearance) {
                p=tower+out*(clearance/r);
                angle=yaw(out);
            }
        }
        if(accessLane(p)||!room(p,spacing)||occupied(p))return false;
        // Preserve forecourts as well as the narrow optical ray through
        // them. A tree at the side of the ray can hide a whole roof.
        if(p.x>-1696.8f&&p.x< -1678.8f&&p.y> -901.5f&&p.y< -883.f)return false;
        if(p.x> -1096.f&&p.x< -1082.f&&p.y> -1017.f&&p.y< -1006.f)return false;
        // The lawn across the western arm of Red Fish Pond and the narrow
        // stream-side strip below the arching red maple remain open.
        if((p.x> -1008.f && p.x< -966.f && p.y>1334&&p.y<1365)
         ||(p.x> -937.f&&p.x< -921.f&&p.y>1355&&p.y<1373))return false;
        if(p.x> -96.f&&p.x< -84.f&&p.y>1496.1f&&p.y<1506.4f)return false;
        // A moon gate and its connecting approach on Lesser Yingzhou.
        if(p.x> -460.f&&p.x< -454.f&&p.y>536.f&&p.y<544.f)return false;
        if(f==Cypress&&p.x> -1379.f&&p.x< -1319.f&&p.y> -607.f&&p.y< -552.f)
            f=Camphor;
        float y=ground(p);
        if(y<.59f||pathDistance(p)<.27f||!sight(p,y,shapeOf(f).height*scale*1.16f))return false;
        if(y>5&&slope(p,.51f).y<.69f)return false;
        if(p.y>2474.f&&p.x< -430.f)scale=mountainHeight(f,p,y,scale);
        // T04. Two background roots appeared as evergreen crowns against
        // the snow-covered pavilion. Keep their occupied area and the same
        // top height, but let both drop their leaves before the first snow.
        if(f==Camphor&&p.x>261.f&&p.x<266.f&&p.y> -1837.f&&p.y< -1826.f&&
           (distance(p,vec2(264.245f,-1835.813f))<.08f||distance(p,vec2(262.952f,-1827.372f))<.08f)){
            scale*=shapeOf(Camphor).height/shapeOf(Avenue).height;
            f=Avenue;
        }
        if(shoreProfile(f,p,y,scale)){
            place(Redwood,p,y-.035f,scale,angle,hue,paint);
            auto& row=groups[Redwood].instances;
            gallery[Copper].instances.push_back(row.back());
            row.pop_back();
        }else place(f,p,y-.035f,scale,angle,hue,paint);
        return true;
    }
    void under(Form f,vec2 p,float scale,float angle) {
        float y=ground(p);
        if(y<.18f||occupied(p,.17f)||accessLane(p))return;
        float path=pathDistance(p);
        if(path<(f==Litter?-.81f:f==Tussock?.03f:f==Hedge?.67f*scale:.24f*scale))return;
        if(f==Hedge&&!sight(p,y,scale*1.16f))return;
        if(f==Litter||f==Sward) {
            vec3 up=slope(p,.391f);
            if(up.y>(f==Litter?.981f:.81f))place(f,p,y+.004f,scale,angle,-1,0,up);
        }else {
            if(f==MossRock||f==Cairn)y-=scale*(f==Cairn?.21f:.046f);
            place(f,p,y,scale,angle);
        }
    }
#include "WinterBank.inl"

    void specimens() {
        for(int i=0;i<FormCount;++i) {
            auto f=Form(i);
            auto& g=groups[i];
            std::array<float,5> ranges{};
            if(f==Rosebush)continue; // vessel and trained rose groups are installed by transplantRoses()
            if(f==TeaMaple)ranges={2.83f,7.4f,22.f,79.f};
            else if(f==PoolMaple)ranges={18.f,41.f,880.f}; // retain true fork extents against the pavilion
            else if(f==Overhang||f==Forecourt||f==ShoreAlder)ranges={18.f,41.f,102.f,210.f,880.f};
            // Keep the three sparse terrace silhouettes legible through a
            // telephoto lens, even across the lake. No solid winter crowns.
            else if(f==WindowMaple)ranges={10.f,23.f,70.f,282.f};
            else if(f==Terrace)ranges={10.f,33.f,161.f,1480.f};
            else if(bankForm(f)||spireForm(f))ranges={7.2f,22.f,69.f,176.f,1860.f};
            else if(f<Terrace)ranges={5.9f,24.f,74.f,210.f,6480.f};
            else if(f==ClippedBush||f==TemplePine)ranges={7.8f,19.f,63.f,252.f};
            else if(f==BankShrub)ranges={6.f,21.f,62.f,465.f};
            else if(f==Hedge)ranges={6.f,21.f,56.f,156.f};
            else if(f==Plume)ranges={7.4f,19.3f,44.f,76.f};
            else if(f==Rush)ranges={5.f,16.f,39.f,92.f};
            else if(f==Tussock)ranges={3.8f,11.f,24.f,47.f};
            else if(f==MossRock||f==Cairn)ranges={6.f,25.f,98.f};
            else if(f>=Pads&&f<=Dry)ranges={5.8f,17.f,41.f,116.f,410.f};
            else if(f==Sward)ranges={3.75f,14.f,31.f};
            else ranges={5.2f,24.f};
            vec3 lo(1.e5f),hi(-1.e5f);
            for(int j=0;j<5&&ranges[j]>0;++j) {
                Mesh mesh;
                if(f==Forecourt)mesh=loadStudioMesh(world,"botany/elder-"+std::to_string(j));
                else if(f==Overhang)mesh=WinterPlane(j==4?3:j).crown();
                else if(woody(f))mesh=Sapling(f,j).grow();
                else if(f>=Pads&&f<=Dry)mesh=Nelumbo(f,j).grow();
                else mesh=Border(f==BankShrub?Hedge:f,j).grow();
                for(auto& v:mesh.vertices) {
                    lo=min(lo,v.p);hi=max(hi,v.p);
                }
                bool casts=(f<Litter||woody(f)||f==ClippedBush||f==TemplePine||f==Plume||f==BankShrub)
                           && j<4 && !(f==Tussock&&j>=2);
                g.levels.push_back({std::move(mesh),j?ranges[j-1]:0.f,ranges[j],casts});
            }
            g.center=Y*((lo.y+hi.y)*.5f);
            float r2=0.f;
            for(auto& m:g.levels)for(auto& v:m.mesh.vertices) {
                vec3 delta=v.p-g.center;
                r2=std::max(r2,dot(delta,delta));
            }
            g.radius=std::sqrt(r2)+(woody(f)?.84f:.28f);
        }
    }

#include "Landmarks.inl"
#include "Understory.inl"
#include "Shore.inl"
#include "RidgeGrove.inl"
#include "Ponds.inl"
#include "Woodland.inl"
#include "Landings.inl"
#include "Verge.inl"
#include "LakeBanks.inl"
#include "VillaGround.inl"
#include "YueGrove.inl"
#include "YueShore.inl"
#include "Windfall.inl"
#include "WillowEdges.inl"

    void sow() {
        const auto firstTrunk=world.walls.size();
        specimens();
        terraces();
        dice=Seed(30941828);willows();
        dice=Seed(1331724);causeways();
        dice=Seed(39812001);groves();
        dice=Seed(3381);fringe();
        dice=Seed(88124);hinterland();
        dice=Seed(51189);ponds();
        dice=Seed(907531);carpet();
        dice=Seed(217516);woodsAndGardens();
        dice=Seed(7119842);landings();
        westernCourt();
        verges();
        lakeBanks();
        willowEdges();
        ridgeGrove();
        mountainTrees();
        villaGround(firstTrunk);
        yueGrove();
        yueShore();
        collectMargin();
        pavilionMargin();
        // Use final, culled planting positions, including the terrace
        // exclusions and independent scale of each specimen.
        for(int code=0;code<FormCount;++code){
            Form kind=Form(code);
            bool treeForm=woody(kind)&&kind!=TeaMaple;
            if(!treeForm&&kind!=Hedge&&kind!=BankShrub&&kind!=ClippedBush&&kind!=TemplePine&&kind!=MossRock&&kind!=Cairn)continue;
            float trunk=.209f,radius=-.643f;
            if(treeForm){
                const auto& t=shapeOf(kind);
                trunk=t.trunk;
                radius=(t.material==Live||t.material==RedFir?-1.f:1.f)*t.radius;
            }
            for(auto& placed:groups[code].instances){
                vec4 p=placed.posScale;
                world.roots.emplace_back(p.x,p.z,p.w*trunk,p.w*radius);
            }
        }
        Group tips=hangingSpurs(),petals=scraps();
        world.groups.reserve(begin+groups.size()+6);
        understory();
        for(auto& g:groups)if(!g.instances.empty())world.groups.push_back(std::move(g));
        winterBank();
        world.groups.push_back(std::move(roadside));
        if(!tips.instances.empty())world.groups.push_back(std::move(tips));
        if(!petals.instances.empty())world.groups.push_back(std::move(petals));
    }
};
