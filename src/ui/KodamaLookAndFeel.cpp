#include "ui/KodamaLookAndFeel.h"
#include "ui/Materials.h"
#include "ui/components/Knob.h"

namespace kotoba::kodama::ui
{
namespace
{
using namespace theme;

/** Point on a circle, JUCE angle convention (0 = 12 o'clock, clockwise). */
inline juce::Point<float> polar(juce::Point<float> c, float r, float a)
{
    return {c.x + r * std::sin(a), c.y - r * std::cos(a)};
}

inline float angleFor(float proportion)
{
    return -kKnobSweep + proportion * 2.0f * kKnobSweep;
}
} // namespace

KodamaLookAndFeel::KodamaLookAndFeel()
{
    setColour(juce::TooltipWindow::backgroundColourId, colour::surface);
    setColour(juce::TooltipWindow::textColourId, colour::textStrong);
    setColour(juce::PopupMenu::backgroundColourId, colour::surface);
    setColour(juce::PopupMenu::textColourId, colour::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colour::accent.withAlpha(0.14f));
    setColour(juce::PopupMenu::highlightedTextColourId, colour::accent);
    setColour(juce::ResizableWindow::backgroundColourId, colour::surface);
    setColour(juce::HyperlinkButton::textColourId, colour::accent);
    setDefaultSansSerifTypeface(theme::font(Face::Label, 12.0f).getTypefacePtr());
}

// ------------------------------------------------------------------------------------
void KodamaLookAndFeel::drawKnob(juce::Graphics& g, juce::Rectangle<float> b, float proportion, float origin,
                                 bool focused, bool hovered)
{
    const auto c = b.getCentre();
    const float R = b.getWidth() * 0.5f;

    // 1. Inset well (cached: its blurred shadows never change).
    materials::drawCached(g, b, "knobWell",
                          [R](juce::Graphics& ig, juce::Rectangle<float> local)
                          {
                              juce::Path well;
                              well.addEllipse(local);
                              materials::inset(ig, well, std::max(2.5f, R * 0.12f));
                          });

    // 2. Track + glowing value arc inside the well.
    const float arcR = R * 0.84f;
    const float arcW = std::max(2.0f, R * 0.11f);
    juce::Path track;
    track.addCentredArc(c.x, c.y, arcR, arcR, 0.0f, -kKnobSweep, kKnobSweep, true);
    g.setColour(colour::shadowDark.withAlpha(0.28f));
    g.strokePath(track,
                 juce::PathStrokeType(arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float from = angleFor(origin);
    const float to = angleFor(proportion);
    if (std::abs(to - from) > 0.01f)
    {
        juce::Path value;
        value.addCentredArc(c.x, c.y, arcR, arcR, 0.0f, std::min(from, to), std::max(from, to), true);
        materials::strokeWithGlow(g, value, colour::accent.interpolatedWith(colour::accent2, 0.4f), 0.0f,
                                  arcW * 2.2f, hovered ? 0.55f : 0.40f);
        g.setGradientFill(materials::accentGradient(b));
        g.strokePath(value,
                     juce::PathStrokeType(arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Raised dome.
    const float domeR = R * 0.62f;
    const float domeElev = std::max(2.5f, R * 0.13f);
    const float pad = domeElev * 3.0f;
    const auto domeArea = juce::Rectangle<float>(domeR * 2.0f, domeR * 2.0f).withCentre(c).expanded(pad);
    materials::drawCached(g, domeArea, "knobDome",
                          [domeElev, pad](juce::Graphics& ig, juce::Rectangle<float> local)
                          {
                              juce::Path dome;
                              dome.addEllipse(local.reduced(pad));
                              materials::raised(ig, dome, domeElev, true);
                          });

    // 4. Indicator: small glowing accent dot near the dome's rim.
    const auto dot = polar(c, domeR * 0.68f, to);
    const float dotD = std::max(3.0f, R * 0.14f);
    g.setColour(colour::accent.withAlpha(0.25f));
    g.fillEllipse(juce::Rectangle<float>(dotD * 2.2f, dotD * 2.2f).withCentre(dot));
    g.setGradientFill(materials::accentGradient(juce::Rectangle<float>(dotD, dotD).withCentre(dot)));
    g.fillEllipse(juce::Rectangle<float>(dotD, dotD).withCentre(dot));

    if (focused)
    {
        juce::Path ring;
        ring.addEllipse(b.expanded(2.0f));
        juce::Path dashed;
        const float dashes[] = {3.0f, 3.0f};
        juce::PathStrokeType(1.2f).createDashedStroke(dashed, ring, dashes, 2);
        g.setColour(colour::accent.withAlpha(0.8f));
        g.fillPath(dashed);
    }
}

void KodamaLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float,
                                         float, juce::Slider& slider)
{
    auto* knob = dynamic_cast<Knob*>(&slider);
    const auto bounds = knob != nullptr ? knob->getKnobBounds()
                                        : juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                                 static_cast<float>(w), static_cast<float>(h))
                                              .reduced(8.0f);

    juce::Graphics::ScopedSaveState state(g);
    if (!slider.isEnabled())
        g.setOpacity(0.4f);

    drawKnob(g, bounds, pos, knob != nullptr ? knob->getOriginProportion() : 0.0f,
             slider.hasKeyboardFocus(false), slider.isMouseOverOrDragging());

    if (knob != nullptr)
    {
        auto text = slider.getLocalBounds().toFloat().removeFromBottom(kKnobLabelHeight + kKnobValueHeight);
        materials::drawText(g, knob->getLabel(), text.removeFromTop(kKnobLabelHeight),
                            juce::Justification::centred, colour::text);
        materials::drawText(g, knob->getValueText(), text, juce::Justification::centred, colour::textStrong,
                            Face::Mono, 11.0f, false);
    }
}

// ------------------------------------------------------------------------------------
void KodamaLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced(5.0f);
    juce::Path pill;
    pill.addRoundedRectangle(r, std::min(r.getHeight() * 0.5f, 12.0f));
    if (down || b.getToggleState())
        materials::inset(g, pill, 2.5f, colour::surface);
    else
        materials::raised(g, pill, highlighted ? kElevationSmall + 1.0f : kElevationSmall, true);
}

void KodamaLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat();
    if (down)
        r = r.translated(0.3f, 0.5f);
    const auto col = !b.isEnabled() ? colour::textDim
                                    : (highlighted || b.getToggleState() ? colour::accent : colour::text);
    materials::drawText(g, b.getButtonText(), r, juce::Justification::centred, col, Face::Title, 12.0f,
                        false);
}

// ------------------------------------------------------------------------------------
juce::Rectangle<int> KodamaLookAndFeel::getTooltipBounds(const juce::String& tipText,
                                                         juce::Point<int> screenPos,
                                                         juce::Rectangle<int> parentArea)
{
    const auto f = theme::font(Face::Label, 13.0f);
    const int w = juce::roundToInt(juce::GlyphArrangement::getStringWidth(f, tipText)) + 28;
    const int h = 30;
    return juce::Rectangle<int>(
               screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
               screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
        .constrainedWithin(parentArea);
}

void KodamaLookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    g.setColour(colour::surface);
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(colour::shadowDark.withAlpha(0.6f));
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
    g.setColour(colour::accent);
    g.fillRoundedRectangle(r.withWidth(3.0f).reduced(0.0f, 7.0f).translated(6.0f, 0.0f), 1.5f);
    materials::drawText(g, text, r.withTrimmedLeft(16.0f), juce::Justification::centredLeft,
                        colour::textStrong, Face::Label, 13.0f, false);
}

void KodamaLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(colour::surface);
    g.setColour(colour::shadowDark.withAlpha(0.5f));
    g.drawRect(0, 0, width, height);
}

juce::Font KodamaLookAndFeel::getPopupMenuFont()
{
    return theme::font(Face::Label, 14.0f);
}
} // namespace kotoba::kodama::ui
