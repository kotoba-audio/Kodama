#pragma once

#include "ui/Theme.h"

namespace kotoba::kodama::ui
{
/** Kodama's rotary control: drawn exactly like kotoba::Knob (design-system knob,
    name in Unageo capitals, value in JetBrains Mono, same metrics), but it is a
    juce::Slider itself so it keeps Kodama's interaction:
      - vertical drag (240 px for the full range), Shift = fine (x8 slower)
      - double-click resets to the default value
      - mouse wheel steps (Shift = fine)
      - keyboard: Up/Down/Left/Right step, Page Up/Down coarse, Home = default
    The value arc can start from any value (e.g. 0 dB on the output gain). */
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
    /** Height of knob + name + value (same as kotoba::Knob). */
    static int getIdealHeight() noexcept;

    juce::String getTooltip() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    void enablementChanged() override { repaint(); }
    void mouseEnter(const juce::MouseEvent& e) override
    {
        juce::Slider::mouseEnter(e);
        repaint(); // the track darkens on hover
    }
    void mouseExit(const juce::MouseEvent& e) override
    {
        juce::Slider::mouseExit(e);
        repaint();
    }

    static constexpr float kDragPixels = 240.0f;
    static constexpr float kFineFactor = 8.0f;

    /** Metrics shared with kotoba::Knob. */
    static constexpr int kLabelHeight = 16, kValueHeight = 15, kGap = kotoba::space::sm;

private:
    void nudge(float deltaProportion);
    void drawFromOrigin(juce::Graphics&, juce::Rectangle<float> bounds, float proportion);

    juce::String label, unit;
    float defaultProportion = 0.0f;
    float originProportion = 0.0f;
    float lastDragY = 0.0f;
    float dragProportion = 0.0f; ///< accumulated during a drag so stepped parameters move smoothly
};
} // namespace kotoba::kodama::ui
