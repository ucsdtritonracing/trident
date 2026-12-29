#pragma once

#include "platform/adc/adc.h"

namespace Platform::Adc {

class Stm32AnalogInput : public AnalogInput {
public:
    Stm32AnalogInput() = default;
    ReadStatus Read(Reading& out) const override;
    PeripheralStatus GetStatus() const override;
};

} // namespace Platform::Adc