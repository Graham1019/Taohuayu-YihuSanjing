#pragma once
#include "Grove.hpp"

namespace grove {
// Object-local, in metres. Upright (+Y), root or waterline at the origin.
// 0 ancient tree, 1 willow, 2 spreading maple, 3/4 shrubs, 5 fern,
// 6 floating pads, 7 lotus with stalk, 8 reed bed, 9 azalea, 10 meadow flowers.
Mesh makeArbor(int type);
// Simplify only the leaves on saplings and shrubs (1, 2, 3, 4, 9).
// Both versions share every branch, leaf attachment, tip and seasonal phase.
Mesh makeArbor(int type, bool distant);

// Three peach leaves borne at the original flower site, opening towards +Y.
// Use the flower's unmodified instance pose. Each leaf has one fixed phase.
Mesh makeFlush(unsigned lod);
}
