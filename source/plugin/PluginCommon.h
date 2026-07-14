#pragma once

#include "../core/MidiMapping.h"
#include <array>
#include <atomic>

namespace chordy
{

// A chord trigger raised by the editor (mouse) for the audio thread to sound.
struct UiChordEvent
{
    int slot = 0;
    bool on = true;
};

// A captured MIDI-learn assignment sent from the audio thread back to the editor.
struct LearnResult
{
    Trigger trigger;
    int slot = 0;
};

// Minimal single-producer / single-consumer lock-free ring buffer. Used to pass
// events between the message thread and the audio thread without locking.
template <typename T, int Capacity>
class SpscQueue
{
public:
    bool push (const T& value)
    {
        const int w = writePos.load (std::memory_order_relaxed);
        const int next = (w + 1) % Capacity;
        if (next == readPos.load (std::memory_order_acquire))
            return false; // full
        buffer[(size_t) w] = value;
        writePos.store (next, std::memory_order_release);
        return true;
    }

    bool pop (T& out)
    {
        const int r = readPos.load (std::memory_order_relaxed);
        if (r == writePos.load (std::memory_order_acquire))
            return false; // empty
        out = buffer[(size_t) r];
        readPos.store ((r + 1) % Capacity, std::memory_order_release);
        return true;
    }

private:
    std::array<T, Capacity> buffer {};
    std::atomic<int> writePos { 0 };
    std::atomic<int> readPos { 0 };
};

} // namespace chordy
