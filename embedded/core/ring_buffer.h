#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace Core {

/**
 * Single-producer and single-consumer FIFO.
 *
 * This FIFO is only safe to share between exactly one producer and one consumer. They are allowed
 * to preempt each other e.g. interrupt handler and main loop, or two host threads. Only the
 * producer can call Push() and only the consumer can call Pop(). Using more than one producer or
 * consumer creates a race condition.
 *
 * @tparam T The element type. Must be trivially copyable.
 * @tparam CAPACITY The number of elements the buffer can hold. Must be greater than 0.
 */
template <typename T, std::size_t CAPACITY> class RingBuffer {
    // Atomics that need a lock could deadlock when an interrupt preempts the lock holder.
    static_assert(std::atomic<std::size_t>::is_always_lock_free);
    // Copies happen in interrupt context, so they must not allocate.
    static_assert(std::is_trivially_copyable_v<T>);
    static_assert(CAPACITY > 0);

public:
    constexpr RingBuffer() = default;

    /**
     * Add an element to the back of the buffer. Producer only.
     *
     * @param item The element to copy in.
     * @return True if the element was added, false if the buffer was full.
     */
    bool Push(const T& item) {
        // Only written to by Push(), so it can be read with relaxed ordering.
        const std::size_t w_idx = write_index.load(std::memory_order_relaxed);
        // Acquire so Pop() finishes reading a slot before Push() overwrites it.
        const std::size_t r_idx = read_index.load(std::memory_order_acquire);
        const std::size_t next_w_idx = Next(w_idx);

        if (next_w_idx == r_idx) { // Buffer is full.
            return false;
        }

        buffer[w_idx] = item;
        // Release so that the write is visible to Pop() if it loads the updated index.
        write_index.store(next_w_idx, std::memory_order_release);
        return true;
    }

    /**
     * Remove the element at the front of the buffer. Consumer only.
     *
     * @param out Receives the element. Left unchanged if the buffer is empty.
     * @return True if an element was removed, false if the buffer was empty.
     */
    bool Pop(T& out) {
        // Written to by Push(), so it must be read with acquire ordering.
        const std::size_t w_idx = write_index.load(std::memory_order_acquire);
        // Only written to by Pop(), so it can be read with relaxed ordering.
        const std::size_t r_idx = read_index.load(std::memory_order_relaxed);

        if (w_idx == r_idx) { // Buffer is empty.
            return false;
        }

        out = buffer[r_idx];
        // Release so that the read is visible to Push() if it loads the updated index.
        read_index.store(Next(r_idx), std::memory_order_release);
        return true;
    }

    /**
     * Producer or consumer only. Other contexts may read an incorrect size.
     *
     * @return The number of elements in the buffer.
     *
     * @warning Only use when Push and Pop are not sufficient for the use case. The size may
     * be inaccurate if called from a context that is not the producer or consumer. Push and Pop
     * check for full and empty conditions, so they are usually sufficient.
     */
    [[nodiscard]] std::size_t Size() const {
        const std::size_t w_idx = write_index.load(std::memory_order_relaxed);
        const std::size_t r_idx = read_index.load(std::memory_order_relaxed);

        if (w_idx < r_idx) {
            return w_idx + BUFFER_SIZE - r_idx;
        }

        return w_idx - r_idx;
    }

    /**
     * @return True if the buffer has no elements. Producer or consumer only.
     *
     * @warning Only use when Push and Pop are not sufficient for the use case. The size may
     * be inaccurate if called from a context that is not the producer or consumer. Push and Pop
     * check for full and empty conditions, so they are usually sufficient.
     */
    [[nodiscard]] bool Empty() const { return Size() == 0; }

    /// @return The maximum number of elements the buffer can hold.
    static constexpr std::size_t Capacity() { return CAPACITY; }

private:
    // One slot always stays empty so that read_index == write_index always means an empty buffer.
    static constexpr std::size_t BUFFER_SIZE = CAPACITY + 1;

    /// @return The index after the provided one. Wraps back to zero when at the end of the buffer.
    static constexpr std::size_t Next(std::size_t index) {
        return index + 1 == BUFFER_SIZE ? 0 : index + 1;
    }

    std::array<T, BUFFER_SIZE> buffer{};
    /// Slot the producer writes next. Only Push() writes to it.
    std::atomic<std::size_t> write_index{0};
    /// Slot the consumer reads next. Only Pop() writes to it.
    std::atomic<std::size_t> read_index{0};
};

} // namespace Core
