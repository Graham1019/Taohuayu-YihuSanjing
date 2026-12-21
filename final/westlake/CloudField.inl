// A toroidal volume, seeded once by the scenery worker. The red channel
// holds cloud-scale noise. Green holds the smaller cellular edge erosion.
// Cell centres are confined to the middle 2/3 of their cell. All distances
// use the shortest image in the adjacent repeats, including across seams.
class CloudNoise {
    struct Cell { vec3 point,gradient; };
    int size,extent;
    std::vector<Cell> lattice;
    const Cell& at(int x,int y,int z)const{return lattice[x+extent*(y+extent*z)];}
public:
    CloudNoise(int n,unsigned seed):size(n),extent(n+2),lattice(extent*extent*extent){
        for(int k=0;k<extent;k++)for(int j=0;j<extent;j++)for(int i=0;i<extent;i++){
            unsigned state=seed+unsigned((i%n)+n*((j%n)+n*(k%n)))*1737359u;
            auto step=[&]{
                state+=0x9e3779b9u;
                unsigned x=state;
                x^=x>>16;x*=0x21f0aaadu;
                x^=x>>15;x*=0x735a2d97u;
                return float((x^(x>>15))&65535u)/65535.f;
            };
            Cell& c=lattice[i+extent*(j+extent*k)];
            c.point=vec3(i-1,j-1,k-1)+.1666667f+.6666666f*vec3{step(),step(),step()};
            float y=2.f*step()-1.f,phi=6.28318530718f*step(),r=std::sqrt(std::max(0.f,1.f-y*y));
            c.gradient=vec3(r*std::cos(phi),r*std::sin(phi),y);
        }
    }
    vec2 sample(vec3 p)const{
        p*=float(size);
        glm::ivec3 cell(p);
        vec3 q=p-vec3(cell);
        vec3 weight=q*q*q*(10.f-15.f*q+6.f*q*q);
        float r2=3.f;
        for(int z=cell.z;z<cell.z+3;++z)for(int y=cell.y;y<cell.y+3;++y){
            const Cell* row=&at(cell.x,y,z);
            for(int x=0;x<3;++x){
                vec3 offset=p-row[x].point;
                r2=std::min(r2,dot(offset,offset));
            }
        }
        float value[2]{};
        for(int z=0;z<2;z++){
            float middle[2]{};
            for(int y=0;y<2;y++){
                const Cell* row=&at(cell.x+1,cell.y+1+y,cell.z+1+z);
                vec3 d=q-vec3(0,y,z);
                middle[y]=mix(dot(d,row->gradient),dot(d-vec3(1,0,0),row[1].gradient),weight.x);
            }
            value[z]=mix(middle[0],middle[1],weight.y);
        }
        return {mix(value[0],value[1],weight.z),.492f-std::sqrt(r2)};
    }
};
std::vector<unsigned char> cloudVolume(){
    CloudNoise heads(5,4619),tufts(10,182497),fleece(20,317983);
    constexpr int n=cloudSide;
    std::vector<unsigned char> field(n*n*n*2);
    auto fixed=[](float x){return static_cast<unsigned char>(clamp(x*255.f+.5f,0.f,255.f));};
    for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x){
        auto p=(vec3(x,y,z)+.5f)/float(n);
        vec2 a=heads.sample(p),b=tufts.sample(p),c=fleece.sample(p);
        int i=(x+n*(y+z*n))*2;
        field[i]=fixed(.5f+.462f*a.x+.219f*b.x+.111f*c.x+.338f*a.y+.165f*b.y+.091f*c.y);
        field[i+1]=fixed(.5f+.533f*b.y+.481f*c.y+.422f*c.x);
    }
    return field;
}
