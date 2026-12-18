// Offline cache only. No cache path or local identifiers in the viewer package.
// Geometry is hashed after placement, before the BVH reorders it. Each page
// includes the full possible ray neighbourhood, even across empty bricks.
struct Stamp {
    uint64_t a=0xcbf29ce484222325ull,b=0x9e3779b97f4a7c15ull;
    void feed(const void* data,size_t bytes){
        auto p=static_cast<const unsigned char*>(data);
        while(bytes--){
            auto v=*p++;
            a=(a^v)*0x100000001b3ull;
            b^=uint64_t(v)+0x9e3779b97f4a7c15ull+(b<<6)+(b>>2);
        }
    }
    template<class V>void add(const V& v){feed(&v,sizeof v);}
    bool operator==(const Stamp& other)const{return a==other.a&&b==other.b;}
};
static_assert(sizeof(Stamp)==16);
struct Cache {
    std::filesystem::path folder;
    std::unordered_map<int,Stamp> stamps;
    std::vector<std::filesystem::path> files;
    void include(int page,const Triangle& t){
        if(folder.empty())return;
        auto& stamp=stamps[page];
        stamp.feed(&t.a.x,12);stamp.feed(&t.ab.x,12);stamp.feed(&t.ac.x,12);
    }
    template<class T>void index(const T& baker){
        if(folder.empty())return;
        std::filesystem::create_directories(folder);
        Stamp basis;
        // Include the code, format and exact quadrature points. Changing a
        // mesh or placement only invalidates pages it could have reached.
        static const char version[]=WL_SKY_ALGORITHM;
        basis.add(version);
        basis.add(SkyVolume::version);basis.add(N);basis.add(SkyVolume::brick);
        float farD=0;
        for(auto& r:baker.rays){
            basis.feed(&r.dir.x,12);basis.add(r.reach);
            farD=std::max(farD,r.reach);
        }
        // Add a cell for the partial edge intersection. The window() skirt
        // needs one neighbour even if the hemisphere radius were very small.
        int n=std::max(1,int(std::floor((farD+.002f)/SkyVolume::brick))+1);
        files.reserve(baker.bricks.size());
        for(const auto& brick:baker.bricks){
            auto code=basis;
            auto i=brick.index;
            for(int z=-n;z<=n;++z)for(int y=-n;y<=n;++y)for(int x=-n;x<=n;++x){
                const int k=baker.page(i+ivec3(x,y,z));
                if(k<0)continue;
                auto it=stamps.find(k);
                if(it==stamps.end())continue;
                code.add(k);code.add(it->second);
            }
            std::ostringstream id;
            id<<baker.page(i)<<"-"<<std::hex<<std::setfill('0')<<std::setw(16)<<code.a
              <<std::setw(16)<<code.b<<".page";
            files.push_back(folder/id.str());
        }
        stamps.clear();
    }
    bool load(size_t j,Brick& brick)const{
        if(folder.empty())return false;
        Stamp tag,h;
        std::ifstream f(files[j],std::ios::binary);
        if(!f.read(reinterpret_cast<char*>(&tag),sizeof tag)||
           !f.read(reinterpret_cast<char*>(brick.values.data()),SkyVolume::bytes)||
           f.peek()!=EOF)return false;
        h.add(brick.values);
        return h==tag;
    }
    bool save(size_t j,const Brick& brick)const{
        if(folder.empty())return true;
        Stamp h;h.add(brick.values);
        auto pending=files[j];pending+=".tmp";
        std::ofstream f(pending,std::ios::binary);
        f.write(reinterpret_cast<const char*>(&h),sizeof h);
        f.write(reinterpret_cast<const char*>(brick.values.data()),SkyVolume::bytes);
        f.close();
        if(!f)return false;
        std::error_code error;
        std::filesystem::rename(pending,files[j],error);
        return !error;
    }
};
