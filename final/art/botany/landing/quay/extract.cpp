// Standalone authoring helper for the original catalogue Camphor.
// Include Flora.cpp to use its actual local RNG, branching and atlas rules.
// Compile this translation unit alone and dead-strip other planting code.
#include "flora/Flora.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace fs=std::filesystem;
template<class T> void writeArray(const fs::path& path,const std::vector<T>& values) {
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(values.data()),values.size()*sizeof(T));
    if(!file)throw std::runtime_error("Cannot write a temporary mesh array");
}
int main(int argc,char** argv) {
    if(argc!=2)throw std::runtime_error("Usage: extract NEW_OUTPUT_DIRECTORY");
    static_assert(sizeof(grove::Vertex)==52 && sizeof(std::uint32_t)==4);
    fs::path out(argv[1]);
    if(!fs::create_directories(out))throw std::runtime_error("Choose a fresh scratch directory");
    constexpr std::array<unsigned,5> triangles{16838,2552,800,140,10};
    for(int j=0;j<5;++j) {
        auto mesh=wl::Sapling(wl::Camphor,j).grow();
        if(mesh.indices.size()!=3*triangles[j])throw std::runtime_error("Unexpected Camphor topology");
        auto file="camphor-"+std::to_string(j);
        writeArray(out/(file+".vertices"),mesh.vertices);
        writeArray(out/(file+".indices"),mesh.indices);
        std::cout<<file<<" "<<mesh.vertices.size()<<" "<<mesh.indices.size()/3<<'\n';
    }
    writeArray(out/"leaf.rgba",wl::leafAtlas());
}
