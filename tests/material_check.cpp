#include "TerrainWeights.generated.h"
#include "TerrainMesh.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool value) { if (!value) throw std::runtime_error("Material weight regression"); }
void check(float h, float n) {
    const auto w = terrainWeights(h, n);
    require(std::isfinite(w.x) && std::isfinite(w.y) && std::isfinite(w.z));
    require(w.x >= 0 && w.y >= 0 && w.z >= 0);
    require(std::abs(w.x + w.y + w.z - 1) < 2e-6f);
    require(w == terrainWeights(h, n));
    require(glm::length(w - terrainWeights(h + 1e-4f, n)) < 1e-3f);
    require(glm::length(w - terrainWeights(h, n + 1e-5f)) < 1e-3f);
}
int main() {
    try {
        for (int h = -100; h <= 400; ++h)
            for (int n = -10; n <= 110; ++n) check(h * 0.1f, n * 0.01f);
        for (float h : {-std::numeric_limits<float>::max(), 0.0f, std::numeric_limits<float>::max()})
            for (float n : {-1.0f, 0.0f, 1.0f}) check(h, n);
        // Explicitly straddle every smoothstep boundary.
        for (float h : {3.0f, 15.0f, 18.0f, 29.0f}) check(h - 5e-5f, 1.0f);
        for (float s : {0.025f, 0.18f, 0.16f, 0.36f}) check(0, 1 - s - 5e-6f);
        require(terrainWeights(0, 1) == glm::vec3(1, 0, 0));
        require(terrainWeights(30, 1).z == 1);
        require(terrainWeights(0, 0).z == 1);
        const TerrainMesh mesh{HeightField{}};
        for (const auto& v : mesh.vertices) {
            check(v.position.y, v.normal.y);
            if (glm::length(glm::vec2(v.position.x, v.position.z)) <= 16)
                require(terrainWeights(v.position.y, v.normal.y).x > 0.999f);
        }
        std::cout << "MaterialCheck PASS: exact shader weights, transitions, extremes, determinism, M1 planting zone\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
