#include "platform/i2c/i2c_host.h"

#include "platform/i2c/i2c.h"

namespace Platform::I2c {

StartStatus HostPeripheral::Start(Transfer& transfer) { return StartStatus::ERROR; }

TransferStatus HostPeripheral::Poll(const Transfer& transfer) { return transfer.status; }

void HostPeripheral::Update() {}

} // namespace Platform::I2c
