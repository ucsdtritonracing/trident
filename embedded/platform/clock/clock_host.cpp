#include "clock_host.h"

namespace Platform::Clock {

HostPeripheral::HostPeripheral()
    : start_time(std::chrono::steady_clock::now()) {}


    Core::Timestamp HostPeripheral::Now() {
        const auto elapsed = std::chrono::steady_clock::now() - start_time;
        const auto elapsed_us = std::chrono::duration_cast<Core::Duration>(elapsed);
        return Core::Timestamp{elapsed_us};
    }
} // namespace Platform::Clock