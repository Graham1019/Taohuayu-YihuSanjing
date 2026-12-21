#pragma once
#include <cstdint>
#include <optional>
#include <vector>

struct TerrainConfig {
    float size = 256, amplitude = 9, frequency = 0.018f, persistence = 0.48f;
    float innerRadius = 18, outerRadius = 35, uvWorldSize = 2;
    unsigned subdivisions = 256, octaves = 5;
    std::uint32_t seed = 20261109;
    float (*heightFunction)(float,float) = nullptr;
    bool valley = false;  // Opt-in final project ridges; historical HW2 grid stays identical.
};
class HeightField {
public:
    explicit HeightField(TerrainConfig config = {});
    const TerrainConfig& config() const { return config_; }
    float sample(unsigned x, unsigned z) const;
    // Closed XZ domain; invalid/nonfinite/outside coordinates return nullopt.
    std::optional<float> heightAt(float x, float z) const;
private:
    TerrainConfig config_;
    std::vector<float> heights_;
};
