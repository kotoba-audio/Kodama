#pragma once

#include "ui/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::kodama::ui
{
/** Drop-down showing the current choice of a Choice parameter, drawn like the
    design system's combo box (ink frame, chevron) with the value in JetBrains
    Mono, and the parameter name under it (same row as the knob names).
    Click (or Enter / Space) opens the list; the mouse wheel and the arrow keys
    step through it. */
class ChoiceSelector final : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceSelector(juce::AudioParameterChoice& parameter, const juce::String& label = {});
    ~ChoiceSelector() override;

    int getIndex() const noexcept { return index; }
    juce::String getText() const { return choices[index]; }
    void setIndex(int newIndex);
    void step(int delta);

    /** The box is centred vertically in the top `height` pixels and the label sits
        below them: pass the knob diameter to line up with the knobs of the row. */
    void setBodyHeight(int height);
    juce::Rectangle<int> getBoxBounds() const;

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    void enablementChanged() override { repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    void showMenu();

    juce::AudioParameterChoice& parameter;
    juce::ParameterAttachment attachment;
    juce::StringArray choices;
    juce::String label;
    int index = 0, count = 1;
    int bodyHeight = kotoba::size::controlHeight;
    float wheelAccumulator = 0.0f;
};
} // namespace kotoba::kodama::ui
