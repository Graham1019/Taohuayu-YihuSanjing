#include "PerformanceStats.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

PerformanceStats::PerformanceStats(bool enabled, std::string label):label_(std::move(label)),enabled_(enabled)
{
    if(enabled_) {
        frames_.reserve(8192);
        std::cout<<"Performance sampling enabled: 30 active seconds, VSYNC=1; keep the window focused.\n";
    }
}
void PerformanceStats::record(double seconds,bool active)
{
    if(!enabled_||reported_||!active||!std::isfinite(seconds)||seconds<=0) return;
    // 使用未截断的实际间隔，保留活动窗口中的卡顿；失焦/零 framebuffer 间隔排除。
    frames_.push_back(seconds);elapsed_+=seconds;
    if(elapsed_>=30.0||frames_.size()>=200000) finish();
}
void PerformanceStats::finish()
{
    if(!enabled_||reported_) return;
    reported_=true;
    if(frames_.empty()) {std::cout<<"Performance: no active frames sampled.\n";return;}
    std::sort(frames_.begin(),frames_.end());
    const auto n=frames_.size();
    const double median=n%2?frames_[n/2]:(frames_[n/2-1]+frames_[n/2])*0.5;
    const auto p95=static_cast<std::size_t>(std::ceil(0.95*static_cast<double>(n)))-1;
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(3)<<label_<<" Performance: frames="<<n<<", active seconds="<<elapsed_
       <<", average ms="<<1000*elapsed_/n<<", median ms="<<1000*median
       <<", p95 ms="<<1000*frames_[p95]<<", average FPS="<<n/elapsed_
       <<", complete="<<(elapsed_>=30.0?"yes":"no")<<'\n';
    out<<"Performance limits: CPU frame intervals include swap/event/VSYNC waits; not GPU-only time or maximum throughput.\n"
       <<"HW1 bud-only reference (not M4 flower draw count): approximately 18 draw calls, 184288 submitted triangles (128 sky degenerates); debug markers excluded.\n";
    std::cout<<out.str();
}
