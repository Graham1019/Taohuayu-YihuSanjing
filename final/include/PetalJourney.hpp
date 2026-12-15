#pragma once
#include "Controls.hpp"

namespace grove {
// A continuous shot from the macro flower to the water's edge. The camera
// observes the simulation. Input always goes through the ordinary Controls.
struct PetalJourney {
    static constexpr double duration=15.;
    Release source{};
    float focus=0;
    void start(Controls&, Clock&, Garden&, Wind&);
    void drive(double dt, Controls&, Clock&, Garden&, Wind&);
    const Inst* follow(Controls&, Clock&, Garden&, Wind&);
private:
    CameraPose origin{};
    bool started=false;
    float landed=-1;
    glm::vec3 last{};
};
}
