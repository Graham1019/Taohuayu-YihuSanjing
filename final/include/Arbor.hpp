#pragma once
#include "Grove.hpp"

namespace grove {
// Object-local, in metres. Upright (+Y), root or waterline at the origin.
// 0 ancient tree, 1 willow, 2 spreading maple, 3/4 shrubs, 5 fern,
// 6 floating pads, 7 lotus with stalk, 8 reed bed, 9 azalea, 10 meadow flowers.
Mesh makeArbor(int type);
// All eleven forms have a distant mesh with fewer surface segments.
// The two versions share the branching pattern, attachments and seasonal timing.
Mesh makeArbor(int type, bool distant);

// Three peach leaves borne at the original flower site, opening towards +Y.
// Use the flower's unmodified instance pose. Each leaf has one fixed phase.
Mesh makeFlush(unsigned lod);
}
