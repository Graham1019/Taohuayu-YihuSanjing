#pragma once
#include <glm/glm.hpp>

namespace grove {
// Built on both sides of the GL boundary from the same functions in lake.glsl.
// p is the horizontal world position (X,Z), t is simulation time in seconds.
float lakeHeight(glm::vec2 p, float t, glm::vec3 hand);
glm::vec3 lakeNormal(glm::vec2 p, float t, glm::vec3 hand);
// (elevation, d elevation/dx, d elevation/dz) avoids duplicate trig in physics.
glm::vec3 lakeWave(glm::vec2 p, float t, glm::vec3 hand);
// Small impact field, normal offset only. (centre.x, centre.z, age, amplitude).
glm::vec2 lakeRing(glm::vec2 p, glm::vec4 ring);
inline constexpr unsigned maxRipples = 8;
inline constexpr float ringSeconds = 1.85f;
}
