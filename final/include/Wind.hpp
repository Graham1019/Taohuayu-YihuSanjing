#pragma once
#include "Grove.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class HeightField;

namespace grove {
struct Scene;
// Flow and transformations also implemented in assets/shaders/wind.glsl.
// sway returns a displacement, evaluated at each branch vertex or the flower / leaf pivot.
glm::vec3 worldWind(glm::vec3 p, float time, glm::vec3 userWind);
glm::vec3 sway(glm::vec3 p, float groundY, float phase, float time, glm::vec3 userWind);
float bloomProgress(float bloomTime, glm::vec4 bloom);
glm::quat petalRotation(float part, float progress, float seed);
// Rigid part of the attachment transform. Particle release is restricted
// to fully open petals, where there is no remaining bud deformation.
Inst attachedPetal(const Inst& flower, unsigned part, float time, float bloomTime, glm::vec3 userWind);

struct WindInput {
    bool active=false;
    double dx=0, dy=0;          // accumulated logical pixel delta (positive Y downward)
    int width=1, height=1;      // logical window dimensions
    glm::vec3 forward{0,0,-1}, right{1,0,0};
};
struct Release {
    std::uint64_t id=0;         // nonzero until next reset
    std::size_t flower=0;
    unsigned part=0;
    float time=0;
    Inst pose{};                // exact transform at release
};
struct Splash {
    std::uint64_t id=0; // petal ID, zero on a deliberate touch
    float time=0;
    glm::vec3 position{};
    std::uint64_t serial=0; // monotonic per Wind, including across resets
};
struct WindStats {
    std::size_t flying=0, grounded=0;
    std::uint64_t released=0, recycled=0, blocked=0;
    std::size_t floating=0, ripples=0;
    std::uint64_t splashes=0, beached=0; // cumulative initial water contacts and strandings
};
class Wind {
public:
    explicit Wind(std::size_t capacity=4096);
    ~Wind();
    Wind(Wind&&) noexcept;
    Wind& operator=(Wind&&) noexcept;
    // Call at planting, reset and replay. Rebuilds spatial index, restores all masks.
    void reset(std::vector<Inst>& flowers);
    void clearGesture(bool freeze=false); // release input, optionally hold the rendered field during pause
    // Once per frame. time / bloomTime are END-of-frame seconds; use negative bloomTime before B.
    void update(double dt, float time, float bloomTime, glm::vec3 eye,
                const WindInput& input, const HeightField& ground, std::vector<Inst>& flowers,
                const Scene* scene=nullptr);
    // Only call touch after a successful unobstructed lake pick. Cooldown in simulation time.
    bool touch(glm::vec2 xz);
    void highlight(std::uint64_t id); // reserve visual impulse priority, no change to physics
    const std::vector<glm::vec4>& ripples() const; // x,z,age,amplitude
    const std::vector<Splash>& frameSplashes() const;
    float floatingAge(std::uint64_t id) const;
    glm::vec3 userWind() const;
    void restoreGust(glm::vec3 velocity);
    const std::vector<Inst>& particles() const; // petal mesh, no further folding or sway
    const WindStats& stats() const;
    std::size_t capacity() const;
    std::uint64_t generation() const; // changes on replant or replay
    const Release& lastRelease() const;
    const std::vector<Release>& frameReleases() const; // all events in the last update
    float groundedAge(std::uint64_t id) const; // seconds in contact, -1 if flying or unavailable
    const Inst* track(std::uint64_t id) const; // current particle pose or nullptr
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace grove
