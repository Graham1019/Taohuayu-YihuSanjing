#pragma once
#include <vector>
#include <string>

// 可选 CPU 帧间隔统计；不读取 GPU timer，不修改 VSYNC 或动画时钟。
class PerformanceStats {
public:
    explicit PerformanceStats(bool enabled, std::string label="Overall");
    void record(double frameSeconds, bool active);
    void finish();
private:
    std::string label_;
    bool enabled_, reported_=false;
    double elapsed_=0;
    std::vector<double> frames_;
};
