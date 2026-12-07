#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/KodamaLookAndFeel.h"
#include "ui/components/ChoiceSelector.h"
#include "ui/components/Knob.h"
#include "ui/panels/CreditsOverlay.h"

namespace kotoba::kodama
{
/** The editor. Everything is laid out on a fixed design canvas
    (theme::kDesignWidth x kDesignHeight) and scaled with one transform, so the
    window resizes from 75 % to 200 % with a fixed aspect ratio.
    Header: wordmark + "i" (credits). Card: sync / ping-pong / division, then
    one knob per continuous parameter. */
class KodamaEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KodamaEditor(KodamaProcessor&);
    ~KodamaEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    void showCredits(bool shouldShow);
    void setScale(float scale);
    /** Enables Time or Division depending on Sync (the timer does it ~30 times a second). */
    void refresh();

    /** Read-only access for tests (layout checks, snapshots). */
    juce::Component& getCanvas() noexcept { return canvas; }
    const ui::CreditsOverlay& getCredits() const noexcept { return credits; }
    ui::Knob* getKnob(Param p) noexcept;
    ui::ChoiceSelector& getDivisionSelector() noexcept { return *division; }

    /** Card rectangle on the design canvas. */
    static juce::Rectangle<float> cardBounds();

private:
    void timerCallback() override { refresh(); }
    static float fittingScale(float wanted);

    struct Canvas final : juce::Component
    {
        void paint(juce::Graphics& g) override;
    };

    struct BoundKnob
    {
        Param param;
        std::unique_ptr<ui::Knob> knob;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    struct BoundToggle
    {
        std::unique_ptr<juce::TextButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    KodamaProcessor& processor;
    ui::KodamaLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips{this, 600};

    Canvas canvas;
    std::vector<BoundKnob> knobs;
    BoundToggle sync, pingPong;
    std::unique_ptr<ui::ChoiceSelector> division;
    juce::TextButton creditsButton{"i"};
    ui::CreditsOverlay credits;
    float scale = 1.0f;
    bool lastSynced = false;
    bool firstRefresh = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KodamaEditor)
};
} // namespace kotoba::kodama
