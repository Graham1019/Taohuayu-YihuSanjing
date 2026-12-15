#pragma once
#include <array>
struct FlowerSchedule {
    unsigned id;
    double startDelay, bloomDuration;
    std::array<double,5> petalOffsets;
};
class FlowerAnimation {
public:
    enum class State { Idle, Blooming, Paused, Finished };
    FlowerAnimation();
    bool start();
    void restart(); // Reset to Idle; B starts the next round.
    void togglePause();
    void advance(double dt, bool active=true);
    State state() const { return state_; }
    double time() const { return time_; }
    double duration() const { return duration_; }
    const std::array<FlowerSchedule,15>& schedules() const { return schedules_; }
    float flowerProgress(unsigned id) const;
    float petalProgress(unsigned id,unsigned petal) const;
    bool flowerVisible(unsigned id) const;
    std::array<bool,15> budMask() const;
    float angle(unsigned id,unsigned petal,float mature) const;
    static float ease(float t);
    static float curvature(float progress);
private:
    std::array<FlowerSchedule,15> schedules_{};
    double time_=0,duration_=0;
    State state_=State::Idle;
};
