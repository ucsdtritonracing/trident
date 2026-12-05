#pragma once

#include "clock.h"
#include "stm32g4xx_hal.h"

namespace Platform::Clock {

class Stm32Peripheral : public Peripheral {
public:
    constexpr explicit Stm32Peripheral(TIM_HandleTypeDef& timer) : timer(timer) {}

    bool Start();

    Core::Timestamp Now() override;

private:
    TIM_HandleTypeDef& timer;
};

} // namespace Platform::Clock