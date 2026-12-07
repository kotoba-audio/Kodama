#include "plugin/PluginEditor.h"
#include "ui/Materials.h"

namespace kotoba::kodama
{
using namespace ui;

namespace
{
constexpr int kW = theme::kDesignWidth, kH = theme::kDesignHeight;
constexpr float kCardPad = 14.0f;
constexpr float kCardHeader = 56.0f;
const juce::Rectangle<float> kWordmarkArea{28.0f, 12.0f, 300.0f, 48.0f};

constexpr std::pair<Param, const char*> kKnobs[] = {
    {Param::Time, "Time"}, {Param::Feedback, "Feedback"}, {Param::Tone, "Tone"},
    {Param::Mix, "Mix"},   {Param::Output, "Output"},
};
} // namespace

juce::Rectangle<float> KodamaEditor::cardBounds()
{
    return {16.0f, 84.0f, static_cast<float>(kW) - 32.0f, static_cast<float>(kH) - 100.0f};
}

void KodamaEditor::Canvas::paint(juce::Graphics& g)
{
    using namespace theme;
    materials::drawBackdrop(g, getLocalBounds().toFloat());

    materials::drawWordmark(g, kWordmarkArea, "Kodama");
    materials::drawText(g, "Kotoba Audio", kWordmarkArea.withY(kWordmarkArea.getBottom()).withHeight(14.0f),
                        juce::Justification::centredLeft, colour::textDim);

    // The card's blurred shadows never change: cached.
    const auto card = cardBounds();
    const float margin = 24.0f;
    materials::drawCached(g, card.expanded(margin), "card",
                          [margin](juce::Graphics& ig, juce::Rectangle<float> local)
                          {
                              juce::Path p;
                              p.addRoundedRectangle(local.reduced(margin), kCardRadius);
                              materials::raised(ig, p, kElevationCard);
                          });
    const auto header = card.reduced(kCardPad + 8.0f, 0.0f).withHeight(kCardHeader);
    materials::drawText(g, "Delay", header, juce::Justification::centredLeft, colour::textStrong, Face::Title,
                        kTitleSize, false);
}

KodamaEditor::KodamaEditor(KodamaProcessor& p) : AudioProcessorEditor(p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setTitle("Kodama");
    addAndMakeVisible(canvas);
    canvas.setSize(kW, kH);
    canvas.setOpaque(true);
    auto& state = processor.getState();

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
        canvas.addAndMakeVisible(*b.knob);
        knobs.push_back(std::move(b));
    }

    auto makeToggle = [&state, this](BoundToggle& t, Param param, const juce::String& text)
    {
        t.button = std::make_unique<juce::TextButton>(text);
        t.button->setClickingTogglesState(true);
        t.button->setTooltip(paramSpec(param).name);
        t.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            state, paramSpec(param).id, *t.button);
        canvas.addAndMakeVisible(*t.button);
    };
    makeToggle(sync, Param::Sync, "Sync");
    makeToggle(pingPong, Param::PingPong, "Ping-pong");

    auto* divParam =
        dynamic_cast<juce::AudioParameterChoice*>(state.getParameter(paramSpec(Param::Division).id));
    jassert(divParam != nullptr);
    division = std::make_unique<ChoiceSelector>(*divParam, "Div");
    canvas.addAndMakeVisible(*division);

    creditsButton.setTooltip("About Kodama / credits");
    creditsButton.setTitle("Credits");
    creditsButton.onClick = [this] { showCredits(true); };
    canvas.addAndMakeVisible(creditsButton);

    // Layout (design canvas coordinates).
    creditsButton.setBounds(kW - 28 - 46, 15, 46, 42);
    const auto card = cardBounds();
    auto header = card.reduced(kCardPad, 0.0f)
                      .withHeight(kCardHeader)
                      .withSizeKeepingCentre(card.getWidth() - 2.0f * kCardPad, 40.0f);
    division->setBounds(header.removeFromRight(170.0f).withSizeKeepingCentre(170.0f, 34.0f).toNearestInt());
    header.removeFromRight(6.0f);
    pingPong.button->setBounds(
        header.removeFromRight(104.0f).withSizeKeepingCentre(104.0f, 40.0f).toNearestInt());
    sync.button->setBounds(header.removeFromRight(76.0f).withSizeKeepingCentre(76.0f, 40.0f).toNearestInt());

    auto row = card.reduced(kCardPad).withTrimmedTop(kCardHeader - kCardPad);
    const float w = row.getWidth() / static_cast<float>(knobs.size());
    for (auto& k : knobs)
        k.knob->setBounds(row.removeFromLeft(w).toNearestInt());

    canvas.addChildComponent(credits);
    credits.setBounds(canvas.getLocalBounds());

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
    g.fillAll(theme::colour::surface);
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
