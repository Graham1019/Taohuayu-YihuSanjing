#pragma once
#include <glm/glm.hpp>
#include <functional>
#include <vector>
#include <utility>

struct AuthoringEvent {
    enum class Type { ToggleDebug, LeftPress, EditKey, FocusLost, FocusGained };
    Type type;
    glm::dvec2 cursor{0};
    double time = 0;
    int key = 0;
    bool cancelled = false;
};
class AuthoringInput {
public:
    bool debugEnabled() const { return debug_; }
    void record(AuthoringEvent event)
    {
        if (event.type == AuthoringEvent::Type::FocusLost) {
            // 失焦取消尚未执行的点击/编辑，不重排事件，也不取消模式切换。
            for (auto& pending : events_)
                if (pending.type == AuthoringEvent::Type::LeftPress ||
                    pending.type == AuthoringEvent::Type::EditKey) pending.cancelled = true;
        }
        events_.push_back(event);
    }
    void consume(const std::function<void(glm::dvec2, bool)>& pick,
                 const std::function<void(int)>& edit,
                 const std::function<void(bool)>& toggle, bool canPick = true)
    {
        auto batch = std::move(events_);
        events_.clear();
        for (const auto& event : batch) {
            if (event.type == AuthoringEvent::Type::FocusLost) { focused_=false; firstClick_=false; continue; }
            if (event.type == AuthoringEvent::Type::FocusGained) { focused_=true; continue; }
            if (event.cancelled || !focused_) continue;
            if (event.type == AuthoringEvent::Type::ToggleDebug) {
                debug_=!debug_; firstClick_=false; toggle(debug_);
            } else if (event.type == AuthoringEvent::Type::EditKey) {
                if (debug_) edit(event.key);
            } else if (event.type == AuthoringEvent::Type::LeftPress) {
                if (!canPick) { firstClick_=false; continue; }
                if (debug_) pick(event.cursor, true);
                else if (firstClick_ && event.time-firstTime_ <= DOUBLE_CLICK_TIME &&
                         glm::distance(event.cursor, firstCursor_) <= DOUBLE_CLICK_DISTANCE) {
                    firstClick_=false; pick(event.cursor, false);
                } else { firstClick_=true; firstTime_=event.time; firstCursor_=event.cursor; }
            }
        }
    }
private:
    static constexpr double DOUBLE_CLICK_TIME = 0.30;
    static constexpr double DOUBLE_CLICK_DISTANCE = 8.0;
    std::vector<AuthoringEvent> events_;
    bool debug_=false, focused_=true, firstClick_=false;
    double firstTime_=0;
    glm::dvec2 firstCursor_{0};
};
