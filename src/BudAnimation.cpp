#include "BudAnimation.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>

namespace {
float fraction(unsigned id) {
    std::uint32_t x=id^0xabc123u;
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
    return static_cast<float>(x&65535u)/65535.f;
}
}
BudAnimation::BudAnimation() {
    // 固定排列跨不同枝条错峰；不是 ID 递增，也不依赖帧数。
    constexpr std::array<unsigned,15> order{5,11,2,14,7,1,12,9,4,15,6,13,3,10,8};
    for (unsigned rank=0;rank<order.size();++rank) {
        const unsigned id=order[rank];
        const double delay=rank==0?0:rank*(4.6/14.0)+0.08*fraction(id);
        const double duration=2.4+1.0*fraction(id);
        schedules_[id-1]={id,delay,duration};
        duration_=std::max(duration_,delay+duration);
    }
    std::cout<<"Bud animation initialized: count=15, duration="<<duration_<<", state=Playing\n";
    for (const auto& s:schedules_) std::cout<<"Bud schedule: ID="<<s.id<<", startDelay="<<s.startDelay<<", growthDuration="<<s.growthDuration<<'\n';
}
BudGrowth BudAnimation::evaluate(const BudSchedule& s,double time) {
    if (s.id<1||s.id>15||!std::isfinite(s.startDelay)||s.startDelay<0||
        !std::isfinite(s.growthDuration)||s.growthDuration<=0||!std::isfinite(time)||time<0)
        throw std::runtime_error("Invalid bud animation schedule/time");
    const float t=static_cast<float>(std::clamp((time-s.startDelay)/s.growthDuration,0.0,1.0));
    const float e=t*t*(3.f-2.f*t);
    return {t,std::pow(e,0.85f),std::pow(e,1.15f),t>0.001f};
}
BudGrowth BudAnimation::growth(unsigned id) const {
    if(id<1||id>15) throw std::runtime_error("Invalid animation bud ID");
    return evaluate(schedules_[id-1],time_);
}
void BudAnimation::advance(double dt,bool active) {
    // 无效/负时间不推进；后台与最小化不推进。长暂停最多消耗 0.1 秒。
    if(state_!=State::Playing||!active||!std::isfinite(dt)||dt<=0) return;
    time_=std::min(duration_,time_+std::min(dt,0.1));
    if(time_>=duration_) {state_=State::Finished;std::cout<<"Animation completed\n";}
}
void BudAnimation::togglePause() {
    if(state_==State::Finished) return; // 完成后保留成熟状态，用 R 重播。
    state_=state_==State::Playing?State::Paused:State::Playing;
    std::cout<<(state_==State::Paused?"Animation paused at ":"Animation resumed at ")<<time_<<'\n';
}
void BudAnimation::restart() {
    time_=0;state_=State::Playing;std::cout<<"Animation restarted\n";
}
glm::mat4 BudAnimation::scaledPose(const glm::mat4& mature,const BudGrowth& g) {
    if(!g.visible||!std::isfinite(g.lengthFactor)||!std::isfinite(g.widthFactor)||
        g.lengthFactor<=0||g.widthFactor<=0||g.lengthFactor>1||g.widthFactor>1)
        throw std::runtime_error("Cannot construct invisible/invalid bud pose");
    if(g.progress==1) return mature;
    return glm::scale(mature,glm::vec3(g.widthFactor,g.lengthFactor,g.widthFactor));
}


glm::mat4 BudAnimation::orientedPose(const glm::mat4& mature,const glm::quat& initial,
                                    const glm::quat& final,const BudGrowth& g) {
    auto valid=[](const glm::quat& q) {
        return std::isfinite(q.w)&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&
               std::abs(glm::length(q)-1.f)<1e-4f;
    };
    if(!valid(initial)||!valid(final)||!std::isfinite(g.progress)||g.progress<0||g.progress>1)
        throw std::runtime_error("Invalid bud orientation/progress");
    auto pose=scaledPose(mature,g); // 同时检查可见性和缩放。
    if(g.progress==1) return mature; // 成熟姿态逐元素保持 Stage 4A 原矩阵。
    const float t=g.progress;
    const float opening=t*t*(3.f-2.f*t);
    const auto target=glm::dot(initial,final)<0?-final:final; // 选择最短旋转路径。
    const auto rotation=glm::normalize(glm::slerp(initial,target,opening));
    const auto delta=rotation*glm::conjugate(final);
    // 绕根部旋转三个线性列；不旋转平移列，因此不会绕世界原点摆动。
    for(int c=0;c<3;++c) pose[c]=glm::vec4(delta*glm::vec3(pose[c]),0);
    pose[3]=mature[3];
    return pose;
}
