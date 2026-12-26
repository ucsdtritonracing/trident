#include "platform/i2c/i2c_stm32.h"

#include "platform/i2c/i2c.h"

namespace Platform::I2c {

TransferStatus Stm32Peripheral::Poll(const Transfer& transfer) { return transfer.status; }

void Stm32Peripheral::Update(Core::Timestamp now) {}

StartStatus Stm32Peripheral::Enqueue(Transfer& transfer) { return StartStatus::ERROR; }

} // namespace Platform::I2c
