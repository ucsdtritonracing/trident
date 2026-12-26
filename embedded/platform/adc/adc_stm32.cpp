#include "platform/adc/adc_stm32.h"

#include <stm32g4xx_hal.h>

namespace Platform::Adc {

ReadStatus Stm32AnalogInput::Read(Reading& out) const { return ReadStatus::NOT_READY; }

PeripheralStatus Stm32AnalogInput::GetStatus() const {
    return PeripheralStatus{
        .overrun_count = 0,
        .error_count = 0,
        .restart_count = 0,
    };
}

} // namespace Platform::Adc