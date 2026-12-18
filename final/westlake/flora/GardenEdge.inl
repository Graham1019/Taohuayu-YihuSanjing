    // Quyuan. Four eroded bed profiles and three riparian clumps have
    // independent cuts. Solid stones use the same wet material as the
    // buried shore, while the plants retain wind and seasonal responses.
    enum EdgeForm {Shelf,Slanted,Shingle,Bluff,Heel,Cleave,Tread,Bedding,Pebbles,
                   ShortGrass,SpikedGrass,BladeTuft,Plantain,Wireleaf,GoldRush,Basal,Shaded,
                   SwordFern,FanFern,DryLeaf,FoldedLeaf,EdgeCount};
    struct EdgeSite { vec2 root,land; float length; };
    std::array<Group,EdgeCount> margin;
    std::vector<EdgeSite> waterEdge;
    static bool inQuyuan(vec2 p) {
        bool court=p.x> -1735.f&&p.x< -1651.51f&&p.y> -924.f&&p.y< -884.f;
        bool point=p.x> -1661.5f&&p.x< -1627.f&&p.y> -861.f&&p.y< -839.f;
        bool rear=p.x> -1774.81f&&p.x< -1753.54f&&p.y> -900.24f&&p.y< -860.f;
        return court||point||rear;
    }
    void wetMargin(vec2 p,vec2 land,float len) {
        if(len<.018f||p.x< -1807.f||p.x> -1594.f||p.y< -953.f||p.y> -808.f)return;
        int n=std::max(1,int(std::ceil(len/.583f)));
        vec2 step=perp(land)*(len/n);
        for(int j=0;j<n;++j){
            vec2 q=p+step*(j-.5f*float(n-1));
            if(inQuyuan(q))waterEdge.push_back({q,land,len/n});
        }
    }
#include "BridgeReeds.inl"
#include "Footing.inl"
#include "GardenFloor.inl"
#include "RidgeFloor.inl"
#include "YudaiReeds.inl"
    void collectMargin() {
        // Migrate the actual first-round placement, including local scale,
        // tilt and hue. Leave all trees, walkways and deck colliders intact.
        for(Form f:{MossRock,Cairn,Rush,Tussock}){
            auto& old=groups[f].instances;
            old.erase(std::remove_if(old.begin(),old.end(),[&](const Instance& inst){
                vec2 p=flat(vec3(inst.posScale));
                if(!inQuyuan(p)||std::abs(bankDistance(p))>1.824f)return false;
                EdgeForm kind=f==MossRock?Shelf:f==Cairn?(inst.info.y<.436f?Bluff:Slanted):
                              f==Tussock?BladeTuft:SpikedGrass;
                margin[kind].instances.push_back(inst);
                return true;
            }),old.end());
        }
        // Four separate reaches have different degrees of exposure. The
        // old shoreline survey sampled only the top lip. Follow the very
        // same lower triangle edge as fringe(), adding stones beneath it
        // and patches of fine grass above. Keep a clear path through the
        // arched openings and under all landing decks.
        auto plant=[&](EdgeForm kind,vec2 p,float y,float s,float angle){
            Form source=kind<ShortGrass?MossRock:Rush;
            place(source,p,y,s,angle);
            auto& g=groups[source].instances;
            margin[kind].instances.push_back(g.back());
            g.pop_back();
        };
        auto vacancy=[&](vec2 p,float gap,bool stone){
            int start=stone?Shelf:ShortGrass,stop=stone?ShortGrass:EdgeCount;
            for(int i=start;i<stop;++i){
                for(auto& v:margin[i].instances){
                    vec2 d=p-flat(vec3(v.posScale));
                    if(dot(d,d)<gap*gap)return false;
                }
            }
            return true;
        };
        for(const auto& site:waterEdge) {
            vec2 p=site.root,land=site.land,along=perp(land);
            if(accessLane(p)||bridgeEnd(p)||occupied(p,.394f)||pathDistance(p)<.51f)continue;
            Seed patch(salt(p,10950231));
            float wave=.493f+.28f*std::sin(.521f*p.x+.742f*p.y)+.21f*std::sin(.913f*p.x+1.492f*p.y);
            float scatter=clamp(site.length/.568f,.013f,1.f);
            float turn=yaw(along);
            // A higher buttress on the north landing, where the roots of
            // the row of copper trees emerge from the eroded undercut.
            bool lip=p.x> -1672.f&&p.y< -888.f&&p.y> -922.f;
            if(patch()<scatter*(.483f+.564f*wave)) {
                vec2 q=p+land*patch(-.057f,.114f)+along*patch(-.126f,.133f);
                float y=ground(q);
                bool high=lip&&wave>.38f&&patch()<.373f;
                float scale=patch(.599f,.891f)+(lip?.208f:.0f);
                if(y>-.143f&&y<.249f&&vacancy(q,.486f,true)&&!occupied(q,high?.746f:.536f))
                    plant(high?(patch()<.411f?Bluff:Slanted):Shelf,q,y-scale*(high?.103f:.067f),scale,
                          turn+patch(-.379f,.416f));
            }
            if(patch()<scatter*(.46f+.474f*wave)) {
                vec2 q=p-land*patch(.181f,.415f)+along*patch(-.211f,.194f);
                float y=ground(q);
                float size=patch(.583f,1.317f);
                if(y>-.321f*size&&y<.012f&&vacancy(q,.293f,true)&&!occupied(q,.37f))
                    plant(Shingle,q,std::min(-.037f,y+.119f*size),size,turn+patch(-.587f,.51f));
            }
            if(patch()>scatter*(.349f+.695f*wave))continue;
            int clump=1+patch.index(4);
            for(int j=0;j<clump;++j) {
                vec2 q=p+land*patch(.153f,.849f)+along*patch(-.417f,.436f);
                float y=ground(q),s=patch(.691f,1.314f);
                if(y<.015f||y>.812f||pathDistance(q)<.193f||occupied(q,.377f)||
                   !room(q,.313f)||!vacancy(q,.182f,false))continue;
                bool rush=wave>.741f&&j==0&&y<.313f;
                plant(rush?SpikedGrass:patch()<.573f?ShortGrass:BladeTuft,q,y-.028f,
                      rush?s*.694f:s,turn+patch(-2.f,2.f));
            }
        }
        causewayEdges(plant,vacancy);
        hongchun(plant);
        behindYudai(plant);
        gardenFloor();
        ridgeFloor();
    }
    void edgeLibrary() {
        constexpr const char* keys[]={"schist","tilt","toe","crag","heel","cleave","tread","rootwash",
                                      "pebbles","sedge","rush","tuft","plantain","wireleaf","goldrush",
                                      "plantain","wireleaf","sword","pinna","lance","cupped"};
        static_assert(sizeof(keys)/sizeof(*keys)==EdgeCount);
        constexpr float sizes[][5]={{5.46f,13.f,29.f,61.f,98.f},
                                    {4.31f,11.f,23.f,47.f,92.f},
                                    {2.85f,6.39f,14.f,24.f,41.f},
                                    {4.78f,13.46f,41.f,102.f,274.f},
                                    {1.071f,2.121f,4.31f,9.147f,26.42f},
                                    {1.798f,4.31f,8.713f,17.286f,39.317f},
                                    {1.13f,2.941f,5.266f,9.11f,15.926f}};
        for(int e=0;e<EdgeCount;++e){
            Group& g=margin[e];
            if(g.instances.empty())continue;
            bool stone=e<ShortGrass;
            bool small=e==Pebbles||e==Plantain||e==Wireleaf;
            bool floor=e==Basal||e==Shaded;
            bool leaf=e==DryLeaf||e==FoldedLeaf;
            bool fern=e==SwordFern||e==FanFern;
            auto& cuts=sizes[leaf?6:fern?5:floor?4:e==GoldRush?3:small?2:stone?0:1];
            g.center=Y*(leaf?.003f:stone?0.f:e==SpikedGrass?.539f:e==GoldRush?.69f:.217f);
            g.lensReach=leaf?23.f:fern?69.f:floor?53.f:e==GoldRush?630.f:small?96.f:stone?286.f:218.f;
            g.shelter=stone;
            float radius=0.f;
            for(int i=0;i<5;++i){
                Mesh mesh=loadStudioMesh(world,std::string("botany/")+keys[e]+"-"+std::to_string(i));
                for(auto& v:mesh.vertices)radius=std::max(radius,length(v.p-g.center));
                g.levels.push_back({std::move(mesh),i?cuts[i-1]:0.f,cuts[i],stone||i<(leaf?1:3)});
            }
            g.radius=radius+(leaf?.004f:stone?.031f:.263f);
            if(stone&&e<Bedding)for(const auto& item:g.instances){
                auto p=item.posScale;
                world.roots.emplace_back(p.x,p.z,.209f*p.w,-.643f*p.w);
            }
            world.groups.push_back(std::move(g));
        }
    }
