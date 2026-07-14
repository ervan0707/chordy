#include "MidiMapping.h"
#include <sstream>

namespace chordy
{

void MidiMapping::assign (const Trigger& trigger, int slot)
{
    removeTrigger (trigger);
    removeSlot (slot);
    entries.push_back ({ trigger, slot });
}

void MidiMapping::removeTrigger (const Trigger& trigger)
{
    for (auto it = entries.begin(); it != entries.end(); ++it)
    {
        if (it->trigger == trigger)
        {
            entries.erase (it);
            return;
        }
    }
}

void MidiMapping::removeSlot (int slot)
{
    for (auto it = entries.begin(); it != entries.end(); ++it)
    {
        if (it->slot == slot)
        {
            entries.erase (it);
            return;
        }
    }
}

void MidiMapping::clear()
{
    entries.clear();
}

std::optional<int> MidiMapping::slotFor (const Trigger& incoming) const
{
    // Exact channel match wins.
    for (const auto& e : entries)
        if (e.trigger.type == incoming.type
            && e.trigger.number == incoming.number
            && e.trigger.channel == incoming.channel)
            return e.slot;

    // Fall back to an "any channel" mapping.
    for (const auto& e : entries)
        if (e.trigger.type == incoming.type
            && e.trigger.number == incoming.number
            && e.trigger.channel == 0)
            return e.slot;

    return std::nullopt;
}

std::optional<Trigger> MidiMapping::triggerFor (int slot) const
{
    for (const auto& e : entries)
        if (e.slot == slot)
            return e.trigger;
    return std::nullopt;
}

std::string MidiMapping::serialise() const
{
    std::ostringstream os;
    for (size_t i = 0; i < entries.size(); ++i)
    {
        const auto& e = entries[i];
        if (i > 0)
            os << ';';
        os << (e.trigger.type == Trigger::Type::note ? "n" : "cc")
           << ':' << e.trigger.number
           << ':' << e.trigger.channel
           << '=' << e.slot;
    }
    return os.str();
}

MidiMapping MidiMapping::deserialise (const std::string& text)
{
    MidiMapping m;
    std::istringstream ss (text);
    std::string token;
    while (std::getline (ss, token, ';'))
    {
        if (token.empty())
            continue;

        // Format: <type>:<number>:<channel>=<slot>
        const auto eq = token.find ('=');
        if (eq == std::string::npos)
            continue;

        const std::string left = token.substr (0, eq);
        const int slot = std::stoi (token.substr (eq + 1));

        const auto c1 = left.find (':');
        const auto c2 = left.find (':', c1 + 1);
        if (c1 == std::string::npos || c2 == std::string::npos)
            continue;

        Trigger t;
        t.type = (left.substr (0, c1) == "cc") ? Trigger::Type::cc : Trigger::Type::note;
        t.number = std::stoi (left.substr (c1 + 1, c2 - c1 - 1));
        t.channel = std::stoi (left.substr (c2 + 1));
        m.entries.push_back ({ t, slot });
    }
    return m;
}

} // namespace chordy
