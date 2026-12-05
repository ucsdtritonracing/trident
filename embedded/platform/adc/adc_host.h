#pragma once

#include "adc.h"

namespace Platform::Adc {

class HostAnalogInput : public AnalogInput {
public:
    HostAnalogInput();
    ReadStatus Read(Reading& out) override;
    PeripheralStatus GetStatus() override;
};

} // namespace Platform::Adc