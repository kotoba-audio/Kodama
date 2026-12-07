#pragma once

#include "ui/Theme.h"

namespace kotoba::kodama::ui
{
/** A machined rotary control (Nami's knob, without its modulation features).

    Interaction:
      - vertical drag (240 px for the full range), Shift = fine (x8 slower)
      - double-click resets to the default value
      - mouse wheel steps (Shift = fine)
      - keyboard: Up/Down/Left/Right step, Page Up/Down coarse, Home = default
    The label is drawn under the knob, the current value (with its unit) under
    the label. */
class Knob : public juce::Slider
{
public:
    explicit Knob(const juce::String& label);

    void setDefaultProportion(float p) noexcept { defaultProportion = p; }
    /** Proportion the value arc starts from (0 = minimum; e.g. 0 dB on a gain knob). */
    void setOriginProportion(float p) noexcept { originProportion = p; }
    float getOriginProportion() const noexcept { return originProportion; }
    void setUnit(const juce::String& u) { unit = u; }

    const juce::String& getLabel() const noexcept { return label; }
    /** Value as displayed: the parameter's text plus its unit. */
    juce::String getValueText();

    /** Bounds of the knob body inside the component (label and value excluded). */
    juce::Rectangle<float> getKnobBounds() const;

    juce::String getTooltip() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

    static constexpr float kDragPixels = 240.0f;
    static constexpr float kFineFactor = 8.0f;

private:
    void nudge(float deltaProportion);

    juce::String label, unit;
    float defaultProportion = 0.0f;
    float originProportion = 0.0f;
    float lastDragY = 0.0f;
    float dragProportion = 0.0f; ///< accumulated during a drag so stepped parameters move smoothly
};
} // namespace kotoba::kodama::ui
