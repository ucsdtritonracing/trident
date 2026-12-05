#pragma once

#include "adc.h"

namespace Platform::Adc {

class Stm32AnalogInput : public AnalogInput {
public:
    Stm32AnalogInput();
    ReadStatus Read(Reading& out) override;
    PeripheralStatus GetStatus() override;
};

} // namespace Platform::Adc