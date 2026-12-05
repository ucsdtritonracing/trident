#include "adc_host.h"

namespace Platform::Adc {

ReadStatus HostAnalogInput::Read(Reading& out) {
    return ReadStatus::NOT_READY;
}

PeripheralStatus HostAnalogInput::GetStatus() {
    return PeripheralStatus{
        .overrun_count = 0,
        .error_count = 0,
        .restart_count = 0,  
    };
}

} // namespace Platform::Adc