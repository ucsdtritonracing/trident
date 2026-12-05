#pragma once

#include <atomic>
#include <cstdint>
#include <span>

#include "core/time.h"

namespace Platform::I2c {

/// Result of a Start() call.
enum class StartStatus : uint8_t {
    STARTED, ///< The transfer was added to the queue.
    BUSY,    ///< The queue is full, so this transfer was rejected.
    INVALID, ///< The transfer is already queued or on the bus, or the request is invalid.
    ERROR,
};

/// State of a transfer, set to QUEUED by Start() and updated as the transfer runs.
enum class TransferStatus : uint8_t {
    IDLE,
    QUEUED,      ///< Waiting in the queue, not on the bus yet.
    IN_PROGRESS, ///< On the bus now.
    DONE,
    NACK,
    BUS_ERROR,
    ARBITRATION_LOST,
    OVERRUN,
    DMA_ERROR,
    TIMEOUT,
    ERROR,
};

/// Size of a device's register address.
enum class RegisterSize : uint8_t {
    ONE_BYTE,
    TWO_BYTES,
};

/// Kind of I2C transaction to run.
enum class Operation : uint8_t {
    RAW_WRITE,
    RAW_READ,
    REGISTER_WRITE,
    REGISTER_READ,
};

/// What to do: everything needed to configure and start a transfer. Set by the driver.
struct Request {
    /// 7-bit device address, unshifted.
    uint8_t address;
    /// Kind of transaction. Set by the Start*() helpers.
    Operation op = Operation::RAW_READ;
    /// Register address. Set by StartRegister*(), ignored for RAW_* operations.
    uint16_t reg = 0;
    /// Size of the register address. Set by StartRegister*(), ignored for RAW_* operations.
    RegisterSize reg_size = RegisterSize::ONE_BYTE;
    /**
     * Max time from when the transfer goes on the bus (time waiting in the queue doesn't count)
     * until it is stopped with TIMEOUT. Checked in Update(), so it is enforced to within one
     * Update() period. 0 means no limit.
     */
    Core::Duration timeout = 0us;
};

/**
 * One I2C transaction, owned by the driver that starts it. The transfer and its buffer must stay
 * alive and unchanged until Poll() returns something other than QUEUED or IN_PROGRESS.
 */
struct Transfer {
    Request request;
    /// Data to write, or space for data read.
    std::span<uint8_t> buffer;
    /// Updated from an interrupt. Atomic so a DONE read is ordered after the buffer was filled.
    std::atomic<TransferStatus> status{TransferStatus::IDLE};
};

/// Non-blocking I2C controller. Start() adds a transfer to a queue, and transfers run in order.
class Peripheral {
public:
    virtual ~Peripheral() = default;

    /// Queue a transfer using the operation set in transfer.request.op.
    virtual StartStatus Start(Transfer& transfer) = 0;

    /// Get the current status of a transfer.
    virtual TransferStatus Poll(const Transfer& transfer) = 0;

    /// Stop the transfer on the bus with TIMEOUT if it has run past its request.timeout. Call once
    /// per control cycle.
    virtual void Update() = 0;

    /// Queue a write of the buffer to the device.
    StartStatus StartRawWrite(Transfer& transfer) {
        return StartWith(transfer, Operation::RAW_WRITE);
    }

    /// Queue a read from the device into the buffer.
    StartStatus StartRawRead(Transfer& transfer) {
        return StartWith(transfer, Operation::RAW_READ);
    }

    /// Queue a write of the buffer to a register on the device.
    StartStatus StartRegisterWrite(Transfer& transfer, uint16_t reg, RegisterSize reg_size) {
        return StartWith(transfer, Operation::REGISTER_WRITE, reg, reg_size);
    }

    /// Queue a read from a register on the device into the buffer.
    StartStatus StartRegisterRead(Transfer& transfer, uint16_t reg, RegisterSize reg_size) {
        return StartWith(transfer, Operation::REGISTER_READ, reg, reg_size);
    }

private:
    /**
     * Fill in the request and queue the transfer. Refuses a transfer that is still queued or on
     * the bus, so its request isn't changed while the peripheral may be reading it.
     */
    StartStatus StartWith(Transfer& transfer, Operation op, uint16_t reg = 0,
                          RegisterSize reg_size = RegisterSize::ONE_BYTE) {
        TransferStatus status = transfer.status;
        if (status == TransferStatus::QUEUED || status == TransferStatus::IN_PROGRESS) {
            return StartStatus::INVALID;
        }
        transfer.request.op = op;
        transfer.request.reg = reg;
        transfer.request.reg_size = reg_size;
        return Start(transfer);
    }
};

} // namespace Platform::I2c
