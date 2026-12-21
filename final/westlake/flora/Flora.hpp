#pragma once
#include "Model.hpp"

namespace wl {
// Authored at run time; 4 by 4 atlas of branch sprays. GL_RGBA8, linear,
// premultiplied, trilinear filtering, cap the mip chain at level 5.
std::vector<unsigned char> leafAtlas();
}
