#include "ChordGridComponent.h"
#include "../plugin/PluginProcessor.h"

namespace chordy
{

namespace { constexpr int kHeaderHeight = 24; }

ChordGridComponent::ChordGridComponent (ChordyAudioProcessor& p) : processor (p)
{
    for (int slot = 0; slot < kNumSlots; ++slot)
    {
        auto cell = std::make_unique<ChordCell> (slot);
        cell->onTrigger = [this] (int s, bool on) { processor.triggerSlotFromUI (s, on); };
        cell->onSelectForLearn = [this] (int s)
        {
            processor.setLearnSlot (s);
            setArmedSlot (s);
        };
        addAndMakeVisible (*cell);
        cells[(size_t) slot] = std::move (cell);
    }

    refreshLabels();
    refreshBadges();
}

void ChordGridComponent::paint (juce::Graphics& g)
{
    static const char* colTitles[kNumColumns] = { "Triad", "7th" };
    auto header = getLocalBounds().removeFromTop (kHeaderHeight);

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));

    const int colWidth = getWidth() / kNumColumns;
    for (int c = 0; c < kNumColumns; ++c)
        g.drawFittedText (colTitles[c],
                          header.withX (c * colWidth).withWidth (colWidth),
                          juce::Justification::centred, 1);
}

void ChordGridComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (kHeaderHeight);

    juce::Grid grid;
    using Track = juce::Grid::TrackInfo;
    using Fr = juce::Grid::Fr;

    for (int r = 0; r < kNumDegrees; ++r)
        grid.templateRows.add (Track (Fr (1)));
    for (int c = 0; c < kNumColumns; ++c)
        grid.templateColumns.add (Track (Fr (1)));

    // Row-major: degree 0 col 0, degree 0 col 1, degree 1 col 0, ...
    for (int degree = 0; degree < kNumDegrees; ++degree)
        for (int col = 0; col < kNumColumns; ++col)
            grid.items.add (juce::GridItem (*cells[(size_t) slotIndex (degree, (Column) col)]));

    grid.setGap (juce::Grid::Px (2));
    grid.performLayout (area);
}

void ChordGridComponent::refreshLabels()
{
    const GridConfig cfg = processor.buildConfig();
    for (int slot = 0; slot < kNumSlots; ++slot)
    {
        const Chord c = chordForSlot (cfg, slot);
        cells[(size_t) slot]->setChord (c.roman, c.name);
    }
}

void ChordGridComponent::refreshBadges()
{
    for (int slot = 0; slot < kNumSlots; ++slot)
    {
        juce::String badge;
        if (auto t = processor.editableMapping().triggerFor (slot))
        {
            badge = (t->type == Trigger::Type::note ? "N" : "CC")
                  + juce::String (t->number);
        }
        cells[(size_t) slot]->setBadge (badge);
    }
}

void ChordGridComponent::setLearnMode (bool on)
{
    if (! on)
        setArmedSlot (-1);
    for (auto& cell : cells)
        cell->setLearnMode (on);
}

void ChordGridComponent::setArmedSlot (int slot)
{
    armedSlot = slot;
    for (int s = 0; s < kNumSlots; ++s)
        cells[(size_t) s]->setArmed (s == slot);
}

} // namespace chordy
