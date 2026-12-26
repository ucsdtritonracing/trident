#pragma once

#include "platform/can/can.h"
#include "platform/i2c/i2c.h"
#include "platform/clock/clock.h"

// The peripherals of the Compute Module. The STM32 build wires them to the CubeMX handles
// (target_stm32.cpp), and the host build simulates them (target_host.cpp).
namespace Target {

struct Peripherals {
    Platform::Can::Peripheral& can1;
    Platform::Can::Peripheral& can2;
    Platform::I2c::Peripheral& i2c;
    Platform::Clock::Peripheral& clock;
};

extern constinit Peripherals peripherals;

/**
 * @brief Initialize the target. Parameters only used on host.
 *
 * @param argc Argument count.
 * @param argv Array of argument strings.
 */
void Init(int argc, char* argv[]);

} // namespace Target
