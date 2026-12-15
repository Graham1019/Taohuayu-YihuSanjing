#pragma once
#include "Grove.hpp"

namespace grove {
// Object-local, in metres. Upright (+Y), root or waterline at the origin.
// 0 ancient tree, 1 willow, 2 spreading maple, 3/4 shrubs, 5 fern,
// 6 floating pads, 7 lotus flower with stalk, 8 reed bed, 9 azalea mound.
Mesh makeArbor(int type);
}
