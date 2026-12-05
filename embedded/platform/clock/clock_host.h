#pragma once

#include <chrono>

#include "clock.h"

namespace Platform::Clock {

class HostPeripheral : public Peripheral {
public:
    HostPeripheral();

    Core::Timestamp Now() override;

private:
    std::chrono::steady_clock::time_point start_time;
};

} // namespace Platform::Clock