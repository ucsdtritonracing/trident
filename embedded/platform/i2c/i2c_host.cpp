#include "platform/i2c/i2c_host.h"

#include "platform/i2c/i2c.h"

namespace Platform::I2c {

TransferStatus HostPeripheral::Poll(const Transfer& transfer) { return transfer.status; }

void HostPeripheral::Update(Core::Timestamp now) {}

StartStatus HostPeripheral::Enqueue(Transfer& transfer) { return StartStatus::ERROR; }

} // namespace Platform::I2c
