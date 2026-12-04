#include "clock_stm32.h"
#include "core/time.h"
#include <cstdint>

namespace Platform::Clock {

Core::Timestamp Stm32Peripheral::Now() {
    const std::uint32_t counter = __HAL_TIM_GET_COUNTER(&timer);
    return Core::FromMicros(counter);
}
} // namespace Platform::Clock