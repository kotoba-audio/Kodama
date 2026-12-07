#pragma once

#include "ui/Theme.h"

namespace kotoba::kodama::ui
{
/** Central drawing code for every standard widget (knobs, pill buttons,
    tooltips, menus), adapted from Nami's look-and-feel. Custom components use
    the same `materials` primitives so depth and palette stay consistent. */
class KodamaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    KodamaLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle,
                          float endAngle, juce::Slider&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted,
                              bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText, juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override;
    void drawTooltip(juce::Graphics&, const juce::String& text, int width, int height) override;

    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    juce::Font getPopupMenuFont() override;

    /** The knob body: inset well, glowing value arc (from `origin`), raised dome with an accent dot. */
    static void drawKnob(juce::Graphics& g, juce::Rectangle<float> bounds, float proportion, float origin,
                         bool focused, bool hovered);
};
} // namespace kotoba::kodama::ui
