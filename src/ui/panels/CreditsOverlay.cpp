#include "ui/panels/CreditsOverlay.h"

#ifndef KODAMA_VERSION_STRING
#define KODAMA_VERSION_STRING "dev"
#endif

namespace kotoba::kodama::ui
{
namespace
{
constexpr float kLineHeight = 15.0f;
constexpr float kPadX = 28.0f, kPadY = 22.0f;
} // namespace

std::vector<CreditsOverlay::Section> CreditsOverlay::sections()
{
    return {
        {"Design & development", {"Kotoba Audio"}, 0},
        {"Built with",
         {juce::SystemStats::getJUCEVersion() + " (AGPLv3 / JUCE licence)",
          "Catch2 (BSL-1.0) for the test suite"},
         0},
        {"Typefaces", {"Montserrat (SIL OFL 1.1)", "Noto Sans Mono (SIL OFL 1.1)"}, 1},
        {"DSP references",
         {"Delay algorithm from Nami (Kotoba Audio)", "V. Zavalishin, The Art of VA Filter Design",
          "Hermite (Catmull-Rom) fractional delay reads"},
         1},
    };
}

float CreditsOverlay::lineWidth(int column)
{
    const float inner = kCardWidth - 2.0f * kPadX;
    return (column == 0 ? kLeftColumnWidth : inner - kLeftColumnWidth - kColumnGap) - kLineIndent;
}

CreditsOverlay::CreditsOverlay()
{
    setWantsKeyboardFocus(true);
    setVisible(false);
    close.setTooltip("Close");
    close.setTitle("Close");
    close.onClick = [this] { hide(); };
    addAndMakeVisible(close);
    repoLink.setButtonText("github.com/kotoba-audio/Kodama");
    repoLink.setURL(juce::URL(kRepositoryUrl));
    repoLink.setFont(theme::font(theme::Face::Label, 11.0f), false, juce::Justification::centredLeft);
    repoLink.setColour(juce::HyperlinkButton::textColourId, theme::colour::accent);
    repoLink.setTooltip(kRepositoryUrl);
    addAndMakeVisible(repoLink);
    setTitle("About Kodama");
}

void CreditsOverlay::show()
{
    if (auto* parent = getParentComponent())
        setBounds(parent->getLocalBounds());
    setVisible(true);
    toFront(true);
    grabKeyboardFocus();
}

void CreditsOverlay::hide()
{
    setVisible(false);
}

juce::Rectangle<float> CreditsOverlay::cardBounds() const
{
    const auto b = getLocalBounds().toFloat();
    return juce::Rectangle<float>(std::min(kCardWidth, b.getWidth() - 32.0f),
                                  std::min(kCardHeight, b.getHeight() - 32.0f))
        .withCentre(b.getCentre());
}

void CreditsOverlay::resized()
{
    const auto card = cardBounds();
    close.setBounds(
        juce::Rectangle<float>(card.getRight() - 54.0f, card.getY() + 12.0f, 42.0f, 42.0f).toNearestInt());
    // "Source code" line sits just above the copyright footer (see paint()).
    repoLink.setBounds(card.reduced(kPadX, 16.0f)
                           .removeFromBottom(58.0f)
                           .removeFromTop(18.0f)
                           .withTrimmedLeft(kLineIndent)
                           .withWidth(240.0f)
                           .toNearestInt());
}

void CreditsOverlay::mouseDown(const juce::MouseEvent& e)
{
    if (!cardBounds().contains(e.position))
        hide();
}

bool CreditsOverlay::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        hide();
        return true;
    }
    return false;
}

void CreditsOverlay::paint(juce::Graphics& g)
{
    using namespace theme;
    // Frosted veil over the plug-in.
    g.fillAll(colour::surface.withAlpha(0.82f));

    const auto card = cardBounds();
    juce::Path cardPath;
    cardPath.addRoundedRectangle(card, kCardRadius);
    materials::raised(g, cardPath, kElevationCard);

    const auto inner = card.reduced(kPadX, kPadY);
    auto left = inner.withWidth(kLeftColumnWidth);
    auto right =
        inner.withTrimmedLeft(kLeftColumnWidth + kColumnGap).withTrimmedTop(44.0f); // below the close button

    materials::drawWordmark(g, left.removeFromTop(46.0f), "Kodama");
    materials::drawText(g, "Stereo / ping-pong delay", left.removeFromTop(18.0f),
                        juce::Justification::centredLeft, colour::text, Face::Label, 12.0f, false);
    materials::drawText(g, juce::String("Version ") + KODAMA_VERSION_STRING, left.removeFromTop(16.0f),
                        juce::Justification::centredLeft, colour::accent, Face::Mono, 11.0f, false);
    left.removeFromTop(8.0f);

    auto drawCaption = [&g](juce::Rectangle<float> caption, const juce::String& text)
    {
        g.setGradientFill(materials::accentGradient(caption));
        g.fillRoundedRectangle(caption.getX(), caption.getCentreY() - 1.5f, 6.0f, 3.0f, 1.5f);
        materials::drawText(g, text, caption.withTrimmedLeft(kLineIndent), juce::Justification::centredLeft,
                            colour::textDim);
    };

    for (const auto& section : sections())
    {
        auto& area = section.column == 0 ? left : right;
        drawCaption(area.removeFromTop(18.0f), section.title);
        for (const auto& line : section.lines)
            materials::drawText(g, line, area.removeFromTop(kLineHeight).withTrimmedLeft(kLineIndent),
                                juce::Justification::centredLeft, colour::textStrong, Face::Label,
                                kLineFontSize, false);
        area.removeFromTop(8.0f);
    }

    auto footer = card.reduced(kPadX, 16.0f).removeFromBottom(58.0f);
    drawCaption(footer.removeFromTop(18.0f).translated(0.0f, -18.0f), "Source code");
    materials::drawText(g, juce::CharPointer_UTF8("\xc2\xa9 2026 Kotoba Audio. All rights reserved."),
                        card.reduced(kPadX, 16.0f).removeFromBottom(16.0f), juce::Justification::centredLeft,
                        colour::textDim, Face::Label, 10.0f, false);
}
} // namespace kotoba::kodama::ui
