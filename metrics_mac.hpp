// metrics_mac.h
#pragma once
#include <cstdint>
#include <optional>

struct Metrics {
    double cpu_percent = 0.0;        // 0..100 (average across all logical cores)
    std::uint64_t mem_used_bytes = 0;
    std::uint64_t mem_total_bytes = 0;
    std::uint64_t ts_ms = 0;
};

class MacMetricsSampler {
public:
    std::optional<Metrics> sample();

private:
    // Previous values for CPU delta calculation
    bool has_prev_cpu_ = false;
    std::uint64_t prev_total_ticks_ = 0;
    std::uint64_t prev_idle_ticks_  = 0;

    static std::uint64_t now_ms();

    bool read_cpu_percent(double& out_cpu_percent);
    bool read_memory_bytes(std::uint64_t& out_used, std::uint64_t& out_total);
};
