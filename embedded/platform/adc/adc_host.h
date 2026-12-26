#pragma once

#include "platform/adc/adc.h"

namespace Platform::Adc {

class HostAnalogInput : public AnalogInput {
public:
    HostAnalogInput() = default;
    ReadStatus Read(Reading& out) const override;
    PeripheralStatus GetStatus() const override;
};

} // namespace Platform::Adc