#include "plugin/PluginEditor.h"

#ifndef KODAMA_VERSION_STRING
#define KODAMA_VERSION_STRING "dev"
#endif

namespace kotoba::kodama
{
using namespace ui;

namespace
{
constexpr int kW = theme::kDesignWidth, kH = theme::kDesignHeight;
constexpr int kCreditsButtonWidth = 96;
constexpr int kSwitchWidth = 36; ///< the square switch drawn by kotoba::LookAndFeel::drawToggleButton

constexpr std::pair<Param, const char*> kKnobs[] = {
    {Param::Time, "Time"}, {Param::Feedback, "Feedback"}, {Param::Tone, "Tone"},
    {Param::Mix, "Mix"},   {Param::Output, "Output"},
};

int textWidth(const juce::Component& c, const kotoba::TextStyle& style, const juce::String& text)
{
    return juce::GlyphArrangement::getStringWidthInt(kotoba::fontFor(c, style), kotoba::applyCase(text, style));
}

/** Width a panel header needs: number, title and an accessory on the right. */
int headerWidth(const kotoba::Panel& panel, const juce::String& number, const juce::String& title,
                int accessoryWidth)
{
    using namespace kotoba;
    return space::lg + size::border + textWidth(panel, type::valueSm, number) + space::sm + textWidth(panel, type::heading, title) +
           space::xl + accessoryWidth + space::lg + size::border;
}

/** Lays `items` out side by side in `row`, each centred in an equal share of it. */
void layoutRow(juce::Rectangle<int> row, std::initializer_list<std::pair<juce::Component*, int>> items)
{
    const int slot = row.getWidth() / static_cast<int>(items.size());
    for (const auto& [component, width] : items)
        component->setBounds(
            row.removeFromLeft(slot).withSizeKeepingCentre(std::min(width, slot), row.getHeight()));
}
} // namespace

void KodamaEditor::Canvas::paint(juce::Graphics& g)
{
    g.fillAll(kotoba::paletteFor(*this).bg);
}

KodamaEditor::KodamaEditor(KodamaProcessor& p)
    : AudioProcessorEditor(p), processor(p),
      header("Kodama", juce::String::fromUTF8("\xe3\x82\xb3\xe3\x83\x80\xe3\x83\x9e"), // KODAMA in katakana
             "v" KODAMA_VERSION_STRING)
{
    setLookAndFeel(&lookAndFeel);
    setTitle("Kodama");
    addAndMakeVisible(canvas);
    canvas.setSize(kW, kH);
    canvas.setOpaque(true);
    auto& state = processor.getState();

    canvas.addAndMakeVisible(header);
    for (auto* panel : getPanels())
        canvas.addAndMakeVisible(panel);

    for (const auto& [param, label] : kKnobs)
    {
        const auto& spec = paramSpec(param);
        const auto range = paramRange(param);
        BoundKnob b{param, std::make_unique<Knob>(label), nullptr};
        b.knob->setUnit(spec.unit);
        b.knob->setDefaultProportion(range.convertTo0to1(spec.def));
        if (spec.min < 0.0f && spec.max > 0.0f)
            b.knob->setOriginProportion(range.convertTo0to1(0.0f)); // gain: the arc starts at 0 dB
        b.knob->setDescription(spec.name);
        b.attachment =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, spec.id, *b.knob);
        auto& panel = param == Param::Time ? timePanel
                      : (param == Param::Feedback || param == Param::Tone) ? feedbackPanel
                                                                             : outputPanel;
        panel.addAndMakeVisible(*b.knob);
        knobs.push_back(std::move(b));
    }

    // Sync: FREE | SYNC, bound to the bool parameter.
    syncSelector.setTitle(paramSpec(Param::Sync).name);
    syncSelector.setDescription("Free time in ms, or synced to the host tempo");
    syncAttachment = std::make_unique<juce::ParameterAttachment>(
        *state.getParameter(paramSpec(Param::Sync).id),
        [this](float v) { syncSelector.setSelectedIndex(v >= 0.5f ? 1 : 0, juce::dontSendNotification); });
    syncSelector.onChange = [this](int i) { syncAttachment->setValueAsCompleteGesture(i == 1 ? 1.0f : 0.0f); };
    syncAttachment->sendInitialUpdate();
    timePanel.addAndMakeVisible(syncSelector);

    auto* divParam =
        dynamic_cast<juce::AudioParameterChoice*>(state.getParameter(paramSpec(Param::Division).id));
    jassert(divParam != nullptr);
    division = std::make_unique<ChoiceSelector>(*divParam, "Division");
    division->setBodyHeight(theme::kKnobDiameter);
    timePanel.addAndMakeVisible(*division);

    pingPong.setTooltip(paramSpec(Param::PingPong).name);
    pingPongAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        state, paramSpec(Param::PingPong).id, pingPong);
    feedbackPanel.addAndMakeVisible(pingPong);

    creditsButton.setTooltip("About Kodama / credits");
    creditsButton.setTitle("Credits");
    creditsButton.onClick = [this] { showCredits(!credits.isVisible()); };
    header.addAndMakeVisible(creditsButton);

    canvas.addChildComponent(credits);
    credits.onVisibilityChanged = [this](bool shown) { creditsButton.setButtonText(shown ? "Close" : "About"); };

    layout();
    refresh();

    // Size: stored scale, clamped to what fits on the main display.
    scale = fittingScale(processor.getUiScale());
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(kW * theme::kMinScale), juce::roundToInt(kH * theme::kMinScale),
                    juce::roundToInt(kW * theme::kMaxScale), juce::roundToInt(kH * theme::kMaxScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(static_cast<double>(kW) / kH);
    setSize(juce::roundToInt(kW * scale), juce::roundToInt(kH * scale));
    startTimerHz(30);
}

KodamaEditor::~KodamaEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KodamaEditor::layout()
{
    using namespace kotoba;
    auto area = canvas.getLocalBounds();

    header.setBounds(area.removeFromTop(PluginHeader::preferredHeight));
    creditsButton.setBounds(header.getContentArea()
                                .removeFromRight(kCreditsButtonWidth)
                                .withSizeKeepingCentre(kCreditsButtonWidth, size::controlHeightCompact));
    credits.setBounds(area);

    // Widths: what each panel needs (header or content, whichever is wider),
    // then the remaining space shared equally.
    const int knobColumn = theme::kKnobColumnWidth;
    int divisionWidth = knobColumn;
    for (const auto& choice : paramChoices(Param::Division))
        divisionWidth = std::max(divisionWidth, textWidth(*division, type::value, choice) + 2 * space::md + 18);
    const int syncWidth = syncSelector.getIdealWidth();
    const int pingPongWidth = kSwitchWidth + space::sm + textWidth(pingPong, type::label, pingPong.getButtonText()) + 4;

    const int contentPad = 2 * (space::lg + size::border);
    int need[3] = {
        std::max(headerWidth(timePanel, "01", "Time", syncWidth), contentPad + knobColumn + divisionWidth + space::lg),
        std::max(headerWidth(feedbackPanel, "02", "Feedback", pingPongWidth), contentPad + 2 * knobColumn),
        std::max(headerWidth(outputPanel, "03", "Output", 0), contentPad + 2 * knobColumn),
    };

    area.reduce(theme::kMargin, theme::kMargin);
    const int spare = area.getWidth() - (need[0] + need[1] + need[2]) - 2 * theme::kPanelGap;
    jassert(spare >= 0); // the design canvas is wide enough for every panel
    const auto panels = getPanels();
    for (size_t i = 0; i < panels.size(); ++i)
    {
        const int w = i + 1 == panels.size() ? area.getWidth() : need[i] + spare / 3;
        panels[i]->setBounds(area.removeFromLeft(w));
        area.removeFromLeft(theme::kPanelGap);
    }

    auto knobRow = [](const Panel& panel)
    {
        const auto c = panel.getContentArea().reduced(space::lg, 0);
        return c.withSizeKeepingCentre(c.getWidth(), Knob::getIdealHeight());
    };

    // 01 TIME: FREE | SYNC in the header; the Time knob and the division list.
    syncSelector.setBounds(timePanel.getHeaderAccessoryArea(syncWidth).withSizeKeepingCentre(
        syncWidth, size::controlHeightCompact));
    layoutRow(knobRow(timePanel), {{getKnob(Param::Time), knobColumn}, {division.get(), divisionWidth}});

    // 02 FEEDBACK: ping-pong switch in the header; amount and tone.
    pingPong.setBounds(feedbackPanel.getHeaderAccessoryArea(pingPongWidth).withSizeKeepingCentre(pingPongWidth, 24));
    layoutRow(knobRow(feedbackPanel),
              {{getKnob(Param::Feedback), knobColumn}, {getKnob(Param::Tone), knobColumn}});

    // 03 OUTPUT: dry / wet mix and output gain.
    layoutRow(knobRow(outputPanel), {{getKnob(Param::Mix), knobColumn}, {getKnob(Param::Output), knobColumn}});
}

ui::Knob* KodamaEditor::getKnob(Param p) noexcept
{
    for (auto& k : knobs)
        if (k.param == p)
            return k.knob.get();
    return nullptr;
}

float KodamaEditor::fittingScale(float wanted)
{
    float maxScale = theme::kMaxScale;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;
        maxScale = std::min({maxScale, static_cast<float>(area.getWidth()) * 0.95f / kW,
                             static_cast<float>(area.getHeight()) * 0.9f / kH});
    }
    return std::clamp(std::min(wanted, maxScale), theme::kMinScale, theme::kMaxScale);
}

void KodamaEditor::paint(juce::Graphics& g)
{
    g.fillAll(lookAndFeel.palette().bg);
}

void KodamaEditor::resized()
{
    scale = static_cast<float>(getWidth()) / static_cast<float>(kW);
    canvas.setTransform(juce::AffineTransform::scale(scale));
    processor.setUiScale(scale);
}

void KodamaEditor::setScale(float s)
{
    s = std::clamp(s, theme::kMinScale, theme::kMaxScale);
    setSize(juce::roundToInt(kW * s), juce::roundToInt(kH * s));
}

void KodamaEditor::setTheme(kotoba::Theme theme)
{
    lookAndFeel.setTheme(theme);
    sendLookAndFeelChange();
    repaint();
}

void KodamaEditor::showCredits(bool shouldShow)
{
    shouldShow ? credits.show() : credits.hide();
}

void KodamaEditor::refresh()
{
    const bool synced = processor.paramValue(Param::Sync) >= 0.5f;
    if (synced == lastSynced && !firstRefresh)
        return;
    firstRefresh = false;
    lastSynced = synced;
    if (auto* time = getKnob(Param::Time))
        time->setEnabled(!synced);
    division->setEnabled(synced);
}
} // namespace kotoba::kodama
