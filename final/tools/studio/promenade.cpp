// Sample the same 5 m stations used by the C++ bank. Only the exported
// source recipe consumes this CSV. Runtime uses its local map directly.
#include "architecture/Beishan.hpp"
#include <fstream>
#include <iomanip>
int main(int argc,char** argv){
    if(argc!=3)return 2;
    wl::Model world;
    wl::geography(world,argv[1]);
    std::ofstream out(argv[2]);
    out<<"east,south\n"<<std::setprecision(10);
    for(int i=0;i<=28;i++){
        auto p=wl::promenadeEdge(69+5.f*i);
        out<<p.x<<','<<p.y<<'\n';
    }
    return out?0:1;
}
