#include "ChordCell.h"

namespace chordy
{

void ChordCell::setChord (juce::String romanText, juce::String nameText)
{
    roman = std::move (romanText);
    name = std::move (nameText);
    repaint();
}

void ChordCell::setBadge (juce::String badgeText)
{
    if (badge != badgeText)
    {
        badge = std::move (badgeText);
        repaint();
    }
}

void ChordCell::setLearnMode (bool shouldLearn)
{
    learnMode = shouldLearn;
    if (! learnMode)
        armed = false;
    repaint();
}

void ChordCell::setArmed (bool shouldArm)
{
    if (armed != shouldArm)
    {
        armed = shouldArm;
        repaint();
    }
}

void ChordCell::setActive (bool shouldBeActive)
{
    if (active != shouldBeActive)
    {
        active = shouldBeActive;
        repaint();
    }
}

void ChordCell::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (3.0f);

    juce::Colour base = juce::Colour (0xff2b2f3a);
    if (active || pressed) base = juce::Colour (0xff4c7dff);
    else if (armed)        base = juce::Colour (0xffff9500);
    else if (learnMode)    base = juce::Colour (0xff33384a);

    g.setColour (base);
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    // Roman numeral (large) + chord name (below).
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.34f, juce::Font::bold)));
    auto top = bounds.removeFromTop (bounds.getHeight() * 0.58f);
    g.drawFittedText (roman, top.toNearestInt(), juce::Justification::centred, 1);

    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.42f)));
    g.drawFittedText (name, bounds.toNearestInt(), juce::Justification::centred, 1);

    if (badge.isNotEmpty())
    {
        auto b = getLocalBounds().reduced (5).removeFromTop (16).removeFromRight (46);
        g.setColour (juce::Colour (0xff1db954));
        g.fillRoundedRectangle (b.toFloat(), 4.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawFittedText (badge, b, juce::Justification::centred, 1);
    }
}

void ChordCell::mouseDown (const juce::MouseEvent&)
{
    if (learnMode)
    {
        if (onSelectForLearn)
            onSelectForLearn (slotIndex);
        return;
    }

    pressed = true;
    repaint();
    if (onTrigger)
        onTrigger (slotIndex, true);
}

void ChordCell::mouseUp (const juce::MouseEvent&)
{
    if (learnMode)
        return;

    pressed = false;
    repaint();
    if (onTrigger)
        onTrigger (slotIndex, false);
}

} // namespace chordy
