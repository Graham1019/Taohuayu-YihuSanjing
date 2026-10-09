#pragma once
#include <array>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct BudSchedule { unsigned id; double startDelay, growthDuration; };
struct BudGrowth { float progress, lengthFactor, widthFactor; bool visible; };
class BudAnimation {
public:
    enum class State { Playing, Paused, Finished };
    BudAnimation();
    void advance(double deltaTime, bool active = true);
    void togglePause();
    void restart();
    double time() const { return time_; }
    double duration() const { return duration_; }
    State state() const { return state_; }
    const std::array<BudSchedule,15>& schedules() const { return schedules_; }
    BudGrowth growth(unsigned id) const;
    static BudGrowth evaluate(const BudSchedule& schedule, double time);
    // 在成熟矩阵右侧缩放局部轴：基部平移不变；成熟时直接返回原矩阵。
    static glm::mat4 orientedPose(const glm::mat4& mature, const glm::quat& initial,
                                  const glm::quat& final, const BudGrowth& growth);
    static glm::mat4 scaledPose(const glm::mat4& mature, const BudGrowth& growth);
private:
    std::array<BudSchedule,15> schedules_{};
    double time_=0, duration_=0;
    State state_=State::Playing;
};
