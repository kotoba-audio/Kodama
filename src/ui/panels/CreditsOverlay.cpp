#include "ui/panels/CreditsOverlay.h"

namespace kotoba::kodama::ui
{
std::vector<CreditsOverlay::Section> CreditsOverlay::sections()
{
    return {
        {"Design & development", {"Kotoba Audio"}, 0},
        {"Built with",
         {juce::SystemStats::getJUCEVersion() + " (AGPLv3 / JUCE licence)",
          "Catch2 (BSL-1.0) for the test suite"},
         0},
        {"Typefaces",
         {"Unageo (SIL OFL 1.1)", "JetBrains Mono (SIL OFL 1.1)",
          "Kotoba Kana, from Noto Sans CJK JP (SIL OFL 1.1)"},
         1},
        {"DSP references",
         {"Delay algorithm from Nami (Kotoba Audio)", "V. Zavalishin, The Art of VA Filter Design",
          "Hermite (Catmull-Rom) fractional delay reads"},
         1},
    };
}

CreditsOverlay::CreditsOverlay()
{
    setOpaque(true);
    setWantsKeyboardFocus(true);
    setVisible(false);
    repoLink.setButtonText("github.com/kotoba-audio/Kodama");
    repoLink.setURL(juce::URL(kRepositoryUrl));
    repoLink.setTooltip(kRepositoryUrl);
    addAndMakeVisible(repoLink);
    setTitle("About Kodama");
    lookAndFeelChanged();
}

void CreditsOverlay::lookAndFeelChanged()
{
    // A path: JetBrains Mono, underlined so it reads as a link; ink like all text.
    repoLink.setFont(kotoba::fontFor(*this, kotoba::type::valueSm).withStyle(juce::Font::underlined), false,
                     juce::Justification::centredLeft);
    repoLink.setColour(juce::HyperlinkButton::textColourId, kotoba::paletteFor(*this).text);
    repaint();
}

void CreditsOverlay::show()
{
    setVisible(true);
    toFront(true);
    grabKeyboardFocus();
    if (onVisibilityChanged)
        onVisibilityChanged(true);
}

void CreditsOverlay::hide()
{
    setVisible(false);
    if (onVisibilityChanged)
        onVisibilityChanged(false);
}

juce::Rectangle<int> CreditsOverlay::column(int index) const
{
    const auto inner = getLocalBounds().reduced(kPadX, kPadY);
    return index == 0 ? inner.withWidth(kColumnWidth) : inner.withTrimmedLeft(inner.getWidth() - kColumnWidth);
}

void CreditsOverlay::resized()
{
    // "Source code" closes the left column.
    auto left = column(0);
    repoLink.setBounds(left.removeFromBottom(kLineHeight).withWidth(kColumnWidth));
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
    using namespace kotoba;
    const auto& p = paletteFor(*this);
    g.fillAll(p.bg);

    auto left = column(0), right = column(1);

    // Hairline between the two columns.
    g.setColour(p.line);
    g.fillRect(getWidth() / 2, left.getY(), 1, left.getHeight());

    g.setColour(p.text);
    g.setFont(fontFor(*this, type::title));
    g.drawText("Stereo / ping-pong delay", left.removeFromTop(26), juce::Justification::centredLeft);
    left.removeFromTop(kSectionGap);

    auto drawCaption = [&](juce::Rectangle<int>& area, const juce::String& text)
    {
        g.setColour(p.textMuted);
        g.setFont(fontFor(*this, type::caption));
        g.drawText(applyCase(text, type::caption), area.removeFromTop(kCaptionHeight),
                   juce::Justification::centredLeft);
    };

    for (const auto& section : sections())
    {
        auto& area = section.column == 0 ? left : right;
        drawCaption(area, section.title);
        g.setColour(p.text);
        g.setFont(fontFor(*this, type::body));
        for (const auto& line : section.lines)
            g.drawText(line, area.removeFromTop(kLineHeight), juce::Justification::centredLeft);
        area.removeFromTop(kSectionGap);
    }

    auto source = column(0).removeFromBottom(kLineHeight + kCaptionHeight);
    drawCaption(source, "Source code");

    g.setColour(p.textMuted);
    g.setFont(fontFor(*this, type::body));
    g.drawText(juce::CharPointer_UTF8("\xc2\xa9 2026 Kotoba Audio. All rights reserved."),
               right.withTrimmedTop(right.getHeight() - kLineHeight), juce::Justification::centredLeft);
}
} // namespace kotoba::kodama::ui
