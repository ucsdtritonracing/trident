#include "platform/i2c/i2c_stm32.h"

#include "platform/i2c/i2c.h"

namespace Platform::I2c {

StartStatus Stm32Peripheral::Start(Transfer& transfer) { return StartStatus::ERROR; }

TransferStatus Stm32Peripheral::Poll(const Transfer& transfer) { return transfer.status; }

void Stm32Peripheral::Update() {}

} // namespace Platform::I2c
