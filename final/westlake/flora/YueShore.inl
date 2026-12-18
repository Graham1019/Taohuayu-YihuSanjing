    // The exposed north face of Jinsha causeway is faced with natural
    // split stone. Fit the lowest band to the submerged terrain triangles,
    // with a sloping discontinuous course of smaller coping above it.
    // The short return at the villa is independent of its dressed quay.
    void yueShore(){
        const vec2 origin=anchor("yudai"),axis=unit(vec2(.955f,-.298f));
        const vec2 house(-1346.018f,-906.991f),rim=unit(vec2(.22f,.9755f));
        Pen piles[3];
        bool rebed=false;
        auto block=[&](Pen& p,Seed& r,vec2 c,vec2 u,float a,float b,float y0,float y1){
            constexpr int n=10;
            vec2 v=perp(u);
            float tilt=r(-.176f,.171f),grade=r(-.15f,.147f);
            float age=r(.012f,.997f),bevel=r(.423f,.836f),seam=r(.076f,.192f);
            float high=r(.714f,.961f);
            vec3 surface=mix(vec3(.337f,.352f,.381f),vec3(.543f,.51f,.455f),age);
            vec3 point[4][n];
            vec3 centre=lift(c,.5f*(y0+y1));
            for(int j=0;j<n;++j){
                auto d=spin((j+r(-.226f,.18f))*tau/n);
                vec2 shape=sign(d)*pow(abs(d),vec2(bevel));
                shape*=r(.908f,1.082f);
                float level=y1+(shape.x*tilt+shape.y*grade+r(-.12f,.09f))*(y1-y0);
                float lip=r(.024f,.079f);
                for(int k=0;k<4;++k){
                    float width=k==0?.864f:k==3?high:1.f;
                    float y=k==0?y0:k==1?mix(y0,level,seam):k==2?level-lip:level;
                    vec2 q=shape*width+vec2(r(-.047f,.058f),r(-.062f,.066f));
                    point[k][j]=lift(c+u*(a*q.x)+v*(b*q.y+(k-2)*.028f),y);
                }
            }
            // Preserve the separate local sequence for shrubs and grasses.
            // Near Dongpu this same bank is now dressed by causewayEdges.
            if(rebed)return;
            auto facet=[&](vec3 e,vec3 f,vec3 g){
                vec3 middle=(e+f+g)/3.f;
                auto normal=unit(cross(f-e,g-e));
                if(dot(normal,middle-centre)<0.f)normal=-normal;
                vec3 color=surface*(.897f+.112f*normal.y);
                auto corner=[&](vec3 at){
                    auto n=unit(normal+.386f*unit(at-centre));
                    float lamp=.663f+.337f*smoothstep(y0,y1,at.y);
                    return p.v(at,n,color*lamp,Moss,flat(at)-c,241.f);
                };
                auto i=corner(e),j=corner(f),k=corner(g);
                p.tri(i,j,k);
            };
            for(int j=0;j<n;++j){
                int w=(j+1)%n;
                for(int k=0;k<3;++k){
                    facet(point[k][j],point[k+1][j],point[k+1][w]);
                    facet(point[k][j],point[k+1][w],point[k][w]);
                }
                facet(point[0][j],point[0][w],lift(c,y0));
                facet(point[3][j],point[3][w],lift(c,y1));
            }
        };
        auto run=[&](vec2 a,vec2 finish,vec2 land){
            vec2 edge=finish-a;
            float len=length(edge);
            if(len<.08f||a.x< -1570.f||a.x> -1170.f||a.y< -990.f||a.y> -455.f)return;
            int count=std::max(1,int(len*.928f+.5f));
            for(int i=0;i<count;++i){
                vec2 p=a+edge*((i+.5f)/count);
                float s=dot(p-origin,axis),q=dot(p-origin,perp(axis));
                float j=dot(p-house,rim),z=dot(p-house,perp(rim));
                bool sub=s> -109.f&&s<113.f&&std::abs(s)>15.75f&&q< -3.f&&q> -24.1f;
                // Continue around the returns at Kuahong. Stop the
                // facing outside both the dressed wall and the clear
                // span, including the overhang of the lower course.
                vec2 d=p-spans[5].center;
                float along=std::abs(dot(d,spans[5].axis));
                float across=-dot(d,perp(spans[5].axis));
                bool returnWall=along>7.22f&&along<17.f&&across>2.524f&&across<9.8f;
                bool bank=returnWall||(z> -8.f&&z<13.f&&
                    ((j>15.1f&&j<41.f)||(j>56.54f&&j<105.f)));
                if(!bank&&!sub)continue;
                if(!returnWall&&(pathDistance(p)<.562f||accessLane(p)||occupied(p,.386f)))continue;
                vec2 fromDongpu=p-spans[4].center;
                float toe=dot(fromDongpu,spans[4].axis);
                float run=dot(fromDongpu,perp(spans[4].axis));
                rebed=sub&&toe<-.5f*spans[4].clear&&toe> -11.f&&run> -37.11f&&run<10.1f;
                Seed r(salt(p,953931u));
                auto& rocks=piles[bank?2:s<0?0:1];
                float turn=yaw(perp(land));
                float unitWidth=len/count;
                float depth=r(.384f,.636f);
                float rise=clamp(ground(p+land*.84f),.291f,.919f);
                float tide=r(-.127f,.182f);
                bool shelf=r()<.76f||returnWall;
                float crest=clamp(.6f*rise+tide,.168f,.697f);
                if(returnWall)crest=std::max(crest,.584f+.573f*tide);
                vec2 u=spin(turn+r(-.164f,.093f));
                block(rocks,r,p-land*r(-.129f,.172f),u,unitWidth*.573f+.041f,depth,
                      -.431f,crest);
                if(shelf)
                    block(rocks,r,p+u*unitWidth*.17f+land*.261f,u,unitWidth*.528f+.026f,
                        depth*.88f,crest*.351f,crest+r(.232f,.362f));
                if(r()<.517f)
                    block(rocks,r,p-u*(.437f*unitWidth)-land*depth*.74f,spin(turn+.512f),
                          unitWidth*.382f,depth*.831f,-.393f,r(.038f,.286f));
                vec2 at=p+land*r(.732f,1.63f);
                float y=ground(at);
                if(y<.24f||pathDistance(at)<.5f||occupied(at,.762f))continue;
                float bankLight=.52f+.384f*std::sin(s*.386f+.143f*q);
                if(r()<bankLight&&room(at,.418f))
                    place(BankShrub,at,y-.058f,r(.714f,2.04f),turn+r(-1.f,1.f),r(.073f,.437f));
                else under(r()<.381f?Rush:Tussock,at,r(.74f,1.66f),turn);
            }
        };
        for(auto& batch:world.batches){
            auto& m=batch.mesh;
            if(m.vertices.empty()||m.vertices.front().kind>Paving)continue;
            for(size_t j=0;j<m.indices.size();j+=3){
                auto& a=m.vertices[m.indices[j]];
                if(a.kind!=Earth||a.part!=3.f)continue;
                vec3 p[]={a.p,m.vertices[m.indices[j+1]].p,m.vertices[m.indices[j+2]].p};
                for(int k=0;k<3;++k){
                    vec3 x=p[k],y=p[(k+1)%3],low=p[(k+2)%3];
                    if(std::abs(x.y)>.012f||std::abs(y.y)>.012f||low.y>-.012f)continue;
                    vec2 shore=perp(unit(flat(y-x)));
                    if(dot(shore,flat(low-x))>0.f)shore=-shore;
                    run(flat(x),flat(y),shore);
                }
            }
        }
        for(auto& p:piles)world.add(std::move(p.mesh),0.f,862.f);
    }
