#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/KodamaLookAndFeel.h"
#include "ui/components/ChoiceSelector.h"
#include "ui/components/Knob.h"
#include "ui/panels/CreditsOverlay.h"

namespace kotoba::kodama
{
/** The editor, in the Kotoba Audio design system. Everything is laid out on a
    fixed design canvas (theme::kDesignWidth x kDesignHeight) and scaled with one
    transform, so the window resizes from 75 % to 200 % with a fixed aspect ratio.

        [K] KODAMA (katakana) v0.1.0                                    [ABOUT]
        +- 01 TIME  [FREE|SYNC] -+ +- 02 FEEDBACK  [=] PING-PONG -+ +- 03 OUTPUT -+
        |  (TIME)   [1/8 D   v]  | |  (FEEDBACK)    (TONE)        | | (MIX) (OUT) |
        +------------------------+ +------------------------------+ +-------------+

    The panels follow the signal: delay time, feedback loop (amount, tone
    filter, ping-pong routing), then the output stage. */
class KodamaEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KodamaEditor(KodamaProcessor&);
    ~KodamaEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    void showCredits(bool shouldShow);
    void setScale(float scale);
    /** Light (default) or dark theme of the design system. */
    void setTheme(kotoba::Theme theme);
    /** Enables Time or Division depending on Sync (the timer does it ~30 times a second). */
    void refresh();

    /** Read-only access for tests (layout checks, snapshots). */
    juce::Component& getCanvas() noexcept { return canvas; }
    const ui::CreditsOverlay& getCredits() const noexcept { return credits; }
    ui::Knob* getKnob(Param p) noexcept;
    ui::ChoiceSelector& getDivisionSelector() noexcept { return *division; }
    kotoba::Segmented& getSyncSelector() noexcept { return syncSelector; }
    juce::ToggleButton& getPingPongButton() noexcept { return pingPong; }
    juce::TextButton& getCreditsButton() noexcept { return creditsButton; }
    /** The three panels, in signal order. */
    std::array<kotoba::Panel*, 3> getPanels() noexcept { return {&timePanel, &feedbackPanel, &outputPanel}; }

private:
    void timerCallback() override { refresh(); }
    static float fittingScale(float wanted);
    void layout();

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

    KodamaProcessor& processor;
    ui::KodamaLookAndFeel lookAndFeel; // before every component
    juce::TooltipWindow tooltips{this, 600};

    Canvas canvas;
    kotoba::PluginHeader header;
    juce::TextButton creditsButton{"About"};
    kotoba::Panel timePanel{"Time", "01"}, feedbackPanel{"Feedback", "02"}, outputPanel{"Output", "03"};

    std::vector<BoundKnob> knobs;
    kotoba::Segmented syncSelector{{"Free", "Sync"}};
    std::unique_ptr<juce::ParameterAttachment> syncAttachment;
    juce::ToggleButton pingPong{"Ping-pong"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pingPongAttachment;
    std::unique_ptr<ui::ChoiceSelector> division;
    ui::CreditsOverlay credits;

    float scale = 1.0f;
    bool lastSynced = false;
    bool firstRefresh = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KodamaEditor)
};
} // namespace kotoba::kodama
