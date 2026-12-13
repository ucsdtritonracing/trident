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
    /// Kind of transaction.
    Operation op = Operation::RAW_READ;
    /// Register address. Must be set for REGISTER_* operations, since leaving it out silently uses
    /// register 0. Ignored for RAW_* operations.
    uint16_t reg = 0;
    /// Size of the register address. Ignored for RAW_* operations.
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

    /**
     * Queue a transfer using the settings in transfer.request.
     *
     * If it is queued, transfer.status is set to QUEUED. Otherwise the transfer is left unchanged,
     * including its status, since it may still be queued from an earlier call.
     *
     * @param transfer The transfer to queue.
     * @return STARTED if queued, BUSY if the queue is full, INVALID if the transfer is already
     * queued or on the bus or its request is invalid, or ERROR for any other failure.
     */
    [[nodiscard]] StartStatus Start(Transfer& transfer) {
        const TransferStatus status = transfer.status;
        if (status == TransferStatus::QUEUED || status == TransferStatus::IN_PROGRESS) {
            return StartStatus::INVALID;
        }
        return Enqueue(transfer);
    }

    /// Get the current status of a transfer.
    virtual TransferStatus Poll(const Transfer& transfer) = 0;

    /**
     * Stop the transfer on the bus with TIMEOUT if it has run past its request.timeout. Call once
     * per control cycle.
     * @param now The current time.
     */
    virtual void Update(Core::Timestamp now) = 0;

protected:
    /**
     * Add a transfer to the queue. Called by Start() after checking that the transfer isn't already
     * queued or on the bus. Implementations must follow the status rules documented on Start().
     */
    virtual StartStatus Enqueue(Transfer& transfer) = 0;
};

} // namespace Platform::I2c
