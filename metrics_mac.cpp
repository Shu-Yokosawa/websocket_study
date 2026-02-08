#include "metrics_mac.hpp"

#include <chrono>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <mach/host_info.h>

std::uint64_t MacMetricsSampler::now_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

std::optional<Metrics> MacMetricsSampler::sample() {
    Metrics m;
    m.ts_ms = now_ms();

    if (!read_memory_bytes(m.mem_used_bytes, m.mem_total_bytes)) {
        return std::nullopt;
    }

    double cpu = 0.0;
    if (!read_cpu_percent(cpu)) {
        return std::nullopt;
    }
    m.cpu_percent = cpu;

    return m;
}

bool MacMetricsSampler::read_memory_bytes(std::uint64_t& out_used, std::uint64_t& out_total) {
    std::uint64_t memsize = 0;
    size_t len = sizeof(memsize);
    if (sysctlbyname("hw.memsize", &memsize, &len, nullptr, 0) != 0) {
        return false;
    }

    vm_size_t page_size = 0;
    if (host_page_size(mach_host_self(), &page_size) != KERN_SUCCESS) {
        return false;
    }

    // Get VM statistics
    vm_statistics64_data_t vmstat;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(mach_host_self(), HOST_VM_INFO64,
                          reinterpret_cast<host_info64_t>(&vmstat), &count) != KERN_SUCCESS) {
        return false;
    }

    std::uint64_t used_pages =
        static_cast<std::uint64_t>(vmstat.active_count) +
        static_cast<std::uint64_t>(vmstat.inactive_count) +
        static_cast<std::uint64_t>(vmstat.wire_count);

    out_used  = used_pages * static_cast<std::uint64_t>(page_size);
    out_total = memsize;
    return true;
}

bool MacMetricsSampler::read_cpu_percent(double& out_cpu_percent) {
    // Strategy: get cpu load ticks via host_processor_info, calculate usage from delta

    natural_t cpu_count = 0;
    processor_cpu_load_info_t cpu_load = nullptr;
    mach_msg_type_number_t msg_count = 0;

    kern_return_t kr = host_processor_info(
        mach_host_self(),
        PROCESSOR_CPU_LOAD_INFO,
        &cpu_count,
        reinterpret_cast<processor_info_array_t*>(&cpu_load),
        &msg_count
    );
    if (kr != KERN_SUCCESS || cpu_load == nullptr) return false;

    // cpu_load[i].cpu_ticks[CPU_STATE_*] contains cumulative values
    // Calculate total and idle across all CPUs
    std::uint64_t total = 0;
    std::uint64_t idle  = 0;
    for (natural_t i = 0; i < cpu_count; ++i) {
        std::uint64_t user = cpu_load[i].cpu_ticks[CPU_STATE_USER];
        std::uint64_t sys  = cpu_load[i].cpu_ticks[CPU_STATE_SYSTEM];
        std::uint64_t nice = cpu_load[i].cpu_ticks[CPU_STATE_NICE];
        std::uint64_t idl  = cpu_load[i].cpu_ticks[CPU_STATE_IDLE];
        total += (user + sys + nice + idl);
        idle  += idl;
    }

    // Free memory allocated by host_processor_info using vm_deallocate
    vm_deallocate(mach_task_self(),
                  reinterpret_cast<vm_address_t>(cpu_load),
                  static_cast<vm_size_t>(msg_count * sizeof(integer_t)));

    if (!has_prev_cpu_) {
        has_prev_cpu_ = true;
        prev_total_ticks_ = total;
        prev_idle_ticks_  = idle;
        return false; // Cannot calculate delta on first call
    }

    std::uint64_t d_total = total - prev_total_ticks_;
    std::uint64_t d_idle  = idle  - prev_idle_ticks_;
    prev_total_ticks_ = total;
    prev_idle_ticks_  = idle;

    if (d_total == 0) return false;

    double usage = (double)(d_total - d_idle) / (double)d_total;
    out_cpu_percent = usage * 100.0;
    return true;
}