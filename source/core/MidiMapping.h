#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace chordy
{

// A hardware control that can trigger a chord slot: a note (pad/key) or a CC.
// channel 0 means "any channel".
struct Trigger
{
    enum class Type { note, cc };

    Type type = Type::note;
    int number = 0;   // note number or CC number
    int channel = 0;  // 1..16, or 0 for any

    bool operator== (const Trigger& o) const
    {
        return type == o.type && number == o.number && channel == o.channel;
    }
};

// Maps hardware triggers to chord-slot indices. This is the persisted MIDI-learn
// state; the grid owns what chord each slot represents. Framework-agnostic so it
// can be unit-tested and serialised into any host state container.
class MidiMapping
{
public:
    // Assign a trigger to a slot. A trigger maps to exactly one slot; re-assigning
    // moves it. Any previous trigger pointing at `slot` is cleared first so a slot
    // has at most one trigger.
    void assign (const Trigger& trigger, int slot);

    // Remove the mapping for a trigger, if any.
    void removeTrigger (const Trigger& trigger);

    // Remove whatever trigger points at a slot, if any.
    void removeSlot (int slot);

    void clear();

    // Look up the slot for an incoming trigger. Matches channel exactly, then
    // falls back to an "any channel" (channel 0) mapping.
    std::optional<int> slotFor (const Trigger& incoming) const;

    // The trigger currently mapped to a slot, if any.
    std::optional<Trigger> triggerFor (int slot) const;

    size_t size() const { return entries.size(); }

    // Serialise to / from a compact string (e.g. "n:36:0=0;cc:20:1=3") for storage
    // in the host's plugin state.
    std::string serialise() const;
    static MidiMapping deserialise (const std::string& text);

private:
    struct Entry { Trigger trigger; int slot; };
    std::vector<Entry> entries;
};

} // namespace chordy
