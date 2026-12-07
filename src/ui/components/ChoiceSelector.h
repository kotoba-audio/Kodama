#pragma once

#include "ui/Materials.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::kodama::ui
{
/** Inset read-out pill showing the current choice of a Choice parameter (from
    Nami). Click (or Enter / Space) opens the list; the mouse wheel and the
    arrow keys step through it. */
class ChoiceSelector final : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceSelector(juce::AudioParameterChoice& parameter, const juce::String& caption = {});
    ~ChoiceSelector() override;

    int getIndex() const noexcept { return index; }
    juce::String getText() const { return choices[index]; }
    void setIndex(int newIndex);
    void step(int delta);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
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
    juce::String caption;
    int index = 0, count = 1;
    float wheelAccumulator = 0.0f;
};
} // namespace kotoba::kodama::ui
