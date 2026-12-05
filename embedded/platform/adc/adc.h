#pragma once

#include <cstdint>

namespace Platform::Adc {

enum class ReadStatus : std::uint8_t {
    OK,
    NOT_READY,
    ERROR,
};

struct Reading {
    float mean_volts;
    float min_volts;
    float max_volts;
    std::uint16_t sequence_num;
};

struct PeripheralStatus {
    std::uint32_t overrun_count;
    std::uint32_t error_count;
    std::uint32_t restart_count;
};

class AnalogInput {
public:
    virtual ~AnalogInput() = default;

    /**
     * Reads the analog input and returns the status.
     * @param out The reading to be filled.
     * @return The status of the read operation.
     */
    virtual ReadStatus Read(Reading& out) = 0;

    /**
     * Gets the status of the analog input peripheral.
     * @return The status of the peripheral.
     */
    virtual PeripheralStatus GetStatus() = 0;
};

} // namespace Platform::Adc