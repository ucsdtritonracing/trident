#include "clock_stm32.h"
#include "core/time.h"

namespace Platform::Clock {

Core::Timestamp Stm32Peripheral::Now() {
    const auto counter = __HAL_TIM_GET_COUNTER(&timer);
    return Core::FromMicros(counter);
}
} // namespace Platform::Clock