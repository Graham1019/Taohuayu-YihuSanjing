#pragma once
#include "Grove.hpp"
#include <array>

namespace grove {
// Metres. +X nose, +Y up. Each wing stroke has an elevation and an
// independent wrist extension, allowing a folded recovery and a broad glide.
Mesh makeEgret(float beat,float span);
// pose.misc.xy supplies beat in [-1,1] and span in [0,1]. Both birds share
// scene time and sample the same air field as the canopy and detached petals.
std::array<Inst,2> egrets(float seconds,glm::vec3 hand,glm::vec4 season);
} // namespace grove
