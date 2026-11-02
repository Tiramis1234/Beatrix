#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace beatrix
{
// Hands values from one writer thread to one reader thread (a triple buffer). The writer fills a slot of its own and
// swaps it with the shared middle slot; the reader swaps its slot with the middle one only when a newer value is
// there. So read() is wait-free and never copies, allocates or frees, and every value is assigned and destroyed on
// the writer thread. Before the first publish() the reader sees T{}.
template <typename T>
class RealtimeSnapshot
{
public:
    // Writer thread; may allocate. Also frees the value it gets back from the middle slot (one the reader has left or
    // never took), so an old value does not outlive the next publish().
    void publish(const T& value)
    {
        slots.at(back) = value;
        back = middle.exchange(static_cast<std::uint8_t>(back | freshBit), std::memory_order_acq_rel) & indexMask;
        slots.at(back) = T{};
    }

    // Reader thread; wait-free. The reference stays valid and unchanged until the next read().
    const T& read()
    {
        if ((middle.load(std::memory_order_relaxed) & freshBit) != 0)
        {
            front = middle.exchange(front, std::memory_order_acq_rel) & indexMask;
        }
        return slots.at(front);
    }

private:
    static constexpr std::uint8_t indexMask = 0x3;
    static constexpr std::uint8_t freshBit = 0x4; // set in middle while the reader has not taken its value
    static_assert(std::atomic<std::uint8_t>::is_always_lock_free);

    std::array<T, 3> slots{};
    std::uint8_t front = 0;              // reader thread only
    std::atomic<std::uint8_t> middle{1}; // slot index, plus freshBit
    std::uint8_t back = 2;               // writer thread only
};
} // namespace beatrix
