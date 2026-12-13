#pragma once

#include "platform/i2c/i2c.h"

namespace Platform::I2c {

/// STM32 I2C peripheral - stub
class Stm32Peripheral : public Peripheral {
public:
    /// Returns the transfer's current status.
    TransferStatus Poll(const Transfer& transfer) override;
    /// Stub: does nothing.
    void Update(Core::Timestamp now) override;

protected:
    /// Stub: always returns ERROR.
    StartStatus Enqueue(Transfer& transfer) override;
};

} // namespace Platform::I2c
