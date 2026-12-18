#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "core/ring_buffer.h"

// New buffer starts out empty and Pop() fails without modifying the output.
TEST(RingBufferTest, StartsEmpty) {
    Core::RingBuffer<int, 4> buffer;
    int out = -1;

    EXPECT_TRUE(buffer.Empty());
    EXPECT_EQ(buffer.Size(), 0U);
    EXPECT_FALSE(buffer.Pop(out));
    EXPECT_EQ(out, -1);
}

// Pushing to an empty buffer stores one element.
TEST(RingBufferTest, PushToEmpty) {
    Core::RingBuffer<int, 4> buffer;
    int out = 0;

    ASSERT_TRUE(buffer.Push(5));
    EXPECT_FALSE(buffer.Empty());
    EXPECT_EQ(buffer.Size(), 1U);
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 5);
    EXPECT_TRUE(buffer.Empty());
}

// Elements come out in the order they went in.
TEST(RingBufferTest, PopsInPushOrder) {
    Core::RingBuffer<int, 4> buffer;
    int out = 0;

    ASSERT_TRUE(buffer.Push(1));
    ASSERT_TRUE(buffer.Push(2));
    ASSERT_TRUE(buffer.Push(3));
    EXPECT_EQ(buffer.Size(), 3U);

    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 1);
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 2);
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 3);
    EXPECT_TRUE(buffer.Empty());
}

// Every slot is usable, and Push() fails once all of them are full.
TEST(RingBufferTest, HoldsFullCapacityThenRejects) {
    Core::RingBuffer<int, 4> buffer;

    for (int i = 0; i < 4; i++) {
        ASSERT_TRUE(buffer.Push(i));
    }
    EXPECT_EQ(buffer.Size(), buffer.Capacity());
    EXPECT_FALSE(buffer.Push(99));

    // The rejected element must not overwrite anything already in the buffer.
    int out = 0;
    for (int i = 0; i < 4; i++) {
        ASSERT_TRUE(buffer.Pop(out));
        EXPECT_EQ(out, i);
    }
    EXPECT_TRUE(buffer.Empty());
}

// Popping one element from a full buffer frees exactly one slot.
TEST(RingBufferTest, PopFromFullFreesOneSlot) {
    Core::RingBuffer<int, 2> buffer;
    int out = 0;

    ASSERT_TRUE(buffer.Push(1));
    ASSERT_TRUE(buffer.Push(2));
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 1);

    EXPECT_TRUE(buffer.Push(3));
    EXPECT_FALSE(buffer.Push(4));

    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 2);
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 3);
    EXPECT_TRUE(buffer.Empty());
}

// Order, size, and the full check stay correct from every starting position in the storage.
TEST(RingBufferTest, FillAndDrainAtEveryOffset) {
    constexpr std::size_t capacity = 4;
    Core::RingBuffer<int, capacity> buffer;
    int next_push = 0;
    int next_pop = 0;
    int out = 0;

    // The storage has capacity + 1 slots. A full fill and drain moves both indices forward by
    // capacity, which is one slot backward, so capacity + 1 cycles start once at every offset.
    for (std::size_t cycle = 0; cycle < capacity + 1; cycle++) {
        SCOPED_TRACE(cycle);

        for (std::size_t size = 1; size <= capacity; size++) {
            ASSERT_TRUE(buffer.Push(next_push++));
            EXPECT_EQ(buffer.Size(), size);
        }
        EXPECT_FALSE(buffer.Push(-1));

        for (std::size_t size = capacity; size > 0; size--) {
            ASSERT_TRUE(buffer.Pop(out));
            EXPECT_EQ(out, next_pop++);
            EXPECT_EQ(buffer.Size(), size - 1);
        }
        EXPECT_FALSE(buffer.Pop(out));
    }
}

// The smallest allowed capacity holds a single element.
TEST(RingBufferTest, CapacityOfOne) {
    Core::RingBuffer<int, 1> buffer;
    int out = 0;

    ASSERT_TRUE(buffer.Push(7));
    EXPECT_FALSE(buffer.Push(8));
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out, 7);
    EXPECT_FALSE(buffer.Pop(out));
}

// Struct elements are copied in and out whole.
TEST(RingBufferTest, CopiesStructElements) {
    struct Frame {
        uint32_t id;
        uint8_t data[8];
    };
    Core::RingBuffer<Frame, 2> buffer;

    ASSERT_TRUE(buffer.Push(Frame{.id = 0x123, .data = {1, 2, 3, 4, 5, 6, 7, 8}}));

    Frame out{};
    ASSERT_TRUE(buffer.Pop(out));
    EXPECT_EQ(out.id, 0x123U);
    for (int i = 0; i < 8; i++) {
        EXPECT_EQ(out.data[i], i + 1);
    }
}
