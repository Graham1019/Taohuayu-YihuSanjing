// Mesh pen shared by the boats, tea service and promenade lamps.
struct Tool {
    Mesh m;
    Kind kind=Timber;
    float part=0;
    unsigned vertex(vec3 p,vec3 n,vec3 c,vec2 uv={}){
        m.vertices.push_back({p,n,uv,c,float(kind),part});
        return unsigned(m.vertices.size()-1);
    }
    void quad(unsigned a,unsigned b,unsigned c,unsigned d){
        m.indices.insert(m.indices.end(),{a,b,c,c,d,a});
    }
    void face(vec3 a,vec3 b,vec3 c,vec3 d,vec3 color){
        vec3 n=cross(b-a,d-a);
        n=dot(n,n)>.000000000001f?normalize(n):up;
        auto i=vertex(a,n,color,{0,0});
        vertex(b,n,color,{1,0});vertex(c,n,color,{1,1});vertex(d,n,color,{0,1});
        quad(i,i+1,i+2,i+3);
    }
    void box(vec3 p,vec3 x,vec3 y,vec3 z,vec3 c){
        for(float s:{-1.f,1.f}){
            vec3 a=p+x*s,b=p+y*s,d=p+z*s;
            face(a-y-z*s,a+y-z*s,a+y+z*s,a-y+z*s,c);
            face(b-z-x*s,b+z-x*s,b+z+x*s,b-z+x*s,c);
            face(d-x-y*s,d+x-y*s,d+x+y*s,d-x+y*s,c);
        }
    }
    void plank(vec3 a,vec3 b,float halfHeight,float halfWidth,vec3 c){
        vec3 x=normalize(b-a),z=normalize(cross(x,up));
        box((a+b)*.5f,(b-a)*.5f,halfHeight*cross(z,x),halfWidth*z,c);
    }
    void rod(vec3 a,vec3 b,float r,float s,vec3 c,int divisions=12){
        vec3 x=normalize(b-a),y=normalize(cross(x,abs(x.y)>.92f?vec3(1,0,0):up)),z=cross(x,y);
        unsigned root=vertex(a,-x,c),tip=vertex(b,x,c);
        for(int i=0;i<=divisions;++i){
            float u=float(i)/divisions;
            vec3 n=cos(u*tau)*y+sin(u*tau)*z;
            auto j=vertex(a+r*n,n,c,{u,0});vertex(b+s*n,n,c,{u,1});
            if(i){quad(j-2,j-1,j+1,j);m.indices.insert(m.indices.end(),{root,j,j-2,tip,j-1,j+1});}
        }
    }
    void egg(vec3 p,vec3 size,vec3 color,int N=12,int M=7){
        for(int i=0;i<=M;++i){
            float v=float(i)/M,a=tau*(.5f*v-.25f);
            for(int j=0;j<=N;++j){
                float u=float(j)/N;
                vec3 r(cos(a)*cos(u*tau),sin(a),cos(a)*sin(u*tau));
                auto k=vertex(p+size*r,normalize(r/size),color,{u,v});
                // Keep a single fan triangle at each pole. The fur sampler
                // needs the old sequence until it has placed its last hair.
                if(!i||!j)continue;
                if(kind==Tabby|| (i!=1 && i!=M))quad(k-N-2,k-1,k,k-N-1);
                else if(i==1)m.indices.insert(m.indices.end(),{k-N-2,k-1,k});
                else m.indices.insert(m.indices.end(),{k,k-N-1,k-N-2});
            }
        }
    }
};
