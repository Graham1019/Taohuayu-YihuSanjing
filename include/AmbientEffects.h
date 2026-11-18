#pragma once
#include "HeightField.h"
#include <glm/glm.hpp>
#include <array>
#include <vector>
float windAngle(double time,glm::vec3 position,unsigned seed=59);
struct PetalSource {unsigned treeId,flowerId;glm::vec3 position;float progress;};
struct FallingPetal {
    bool alive=false;unsigned treeId=0,flowerId=0;
    glm::vec3 position{0},velocity{0};float age=0,angle=0,spin=0,size=.07f,tone=1;
};
class FallingPetalSystem {
public:
    static constexpr unsigned capacity=160;
    void advance(double dt,double time,const HeightField& field,const std::vector<PetalSource>& sources);
    void reset(){particles_={};emission_=0;serial_=0;}
    const std::array<FallingPetal,capacity>& particles()const{return particles_;}
private:
    std::array<FallingPetal,capacity> particles_{};
    double emission_=0;unsigned serial_=0;
};
