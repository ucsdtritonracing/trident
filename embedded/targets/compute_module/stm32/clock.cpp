#include "targets/compute_module/stm32/peripherals.h"

#include "tim.h"

namespace Target::Stm32 {

constinit Platform::Clock::Stm32Peripheral clock{htim2};

} // namespace Target::Stm32