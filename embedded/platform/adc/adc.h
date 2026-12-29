#pragma once

#include <cstdint>

namespace Platform::Adc {

enum class ReadStatus : std::uint8_t {
    OK,        ///< The read was successful. Value is not guaranteed to be fresh.
    NOT_READY, ///< No conversion is currently available. Peripheral may not have started.
    ERROR,     ///< The peripheral faulted.
};

struct Reading {
    /**
     * @brief The analog reading of the signal in volts.
     *
     * @warning This value represents the voltage before it enters the carrier board, NOT the
     * voltage at the ADC pin.
     */
    float volts{0};

    /**
     * @brief Incremented each time the converter produces a new value.
     *
     * @details Unchanged across reads if no new conversion completed in between, which lets the
     * caller detect a stalled converter.
     */
    std::uint32_t sequence_num{0};
};

/**
 * @brief Status information for an ADC peripheral.
 *
 * @details The counters only update after the peripheral is initialized. Counters only increase,
 * except when they wrap.
 */
struct PeripheralStatus {
    /// The number of ADC overruns, where a conversion completed before DMA transferred the
    /// previous one.
    std::uint32_t overrun_count{0};

    /// The number of times the peripheral faulted.
    std::uint32_t error_count{0};

    /// The number of times the peripheral was restarted.
    std::uint32_t restart_count{0};
};

/**
 * @brief A single analog input, such as one sensor signal.
 *
 * @details Reads are non-blocking and return the latest converted value.
 */
class AnalogInput {
public:
    virtual ~AnalogInput() = default;

    /**
     * Reads the analog input and returns the status.
     * @param out The buffer to store the reading to. Only written to if the return status is OK.
     * @return The status of the read operation.
     */
    virtual ReadStatus Read(Reading& out) const = 0;

    /**
     * Gets the status of the analog input peripheral.
     * @warning On STM32, the reported status is for the whole ADC, not just a single AnalogInput.
     * Multiple AnalogInputs on the same ADC share the status.
     * @return The status of the peripheral.
     */
    virtual PeripheralStatus GetStatus() const = 0;
};

} // namespace Platform::Adc