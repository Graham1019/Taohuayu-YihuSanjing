#pragma once
#include "Grove.hpp"

namespace grove {
// The local entrance axis is (.6,0,.8), floor centre is (0,4.65,-4.3).
// Hexagonal deck apothem 2.15. Nominal treads, lateral [-1.02,1.02], axial
// [2.15,9.15], 20 spans of .35, descending .17 m towards the bank.
Mesh makePavilion(Mesh* pot=nullptr);
glm::vec3 teaCenter();
glm::vec3 potCenter();
Mesh makeTeaTray(Mesh& pot);
std::vector<glm::vec3> pavilionBlocks(); // world X, Z, radius in metres
glm::vec3 pavilionBell();
} // namespace grove
