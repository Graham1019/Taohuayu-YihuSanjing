// Sample only the four registered planting locations. Writes a CSV snapshot.
// The result is in Blender local coordinates, in metres before instance scale.
#include "West.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace wl;
int main(int argc,char** argv) {
    if(argc != 3) throw std::runtime_error("footprint path/to/assets output.csv");
    auto w=wl::create(argv[1]);
    std::ofstream table(argv[2]);
    if(!table) throw std::runtime_error("Cannot create the survey table");
    const vec2 marks[]={{-1655.48f,-892.718f},{-1657.32f,-898.72f},{-1657.643f,-907.021f},{-1661.23f,-911.77f}};
    table<<"plant,sector,g0,g1,g2,g3,g4,g5,g6,g7,g8,g9,g10,g11,g12,g13,g14,g15,g16,g17\n"
             <<std::fixed<<std::setprecision(5);
    int plant=0;
    for(auto& m:marks) {
        int found=0;
        Instance first;
        for(auto& g:w->model.groups)for(auto& i:g.instances) {
            vec2 p(i.posScale.x,i.posScale.z);
            if(i.info.w!=38 || distance(p,m)>.01f)continue;
            // The lower, lake-facing bough uses the same planting instance
            // as the bole. An exact copy carries the same ground sample.
            if(found && i.posScale==first.posScale && i.rotation==first.rotation &&
               i.info==first.info)continue;
            first=i;
            ++found;
            float t=-2*std::atan2(i.rotation.y,i.rotation.w);
            for(int j=0;j<48;++j) {
                table<<plant<<','<<j;
                float a=t-6.283185307f*j/48;
                vec2 axis(std::cos(a),std::sin(a));
                for(int k=0;k<=17;k++){
                    vec2 q=p+axis*(i.posScale.w*k*.05f);
                    table<<','<<(ground(q)-i.posScale.y)/i.posScale.w;
                }
                table<<'\n';
            }
        }
        if(found!=1)throw std::runtime_error("Ambiguous tree position");
        ++plant;
    }
}
