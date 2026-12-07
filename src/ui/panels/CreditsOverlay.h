#pragma once

#include "ui/Materials.h"

namespace kotoba::kodama::ui
{
/** "About / credits" page (modelled on Nami's): a raised card over a frosted
    veil, in two columns. Closes with the × button, Escape, or a click outside
    the card. */
class CreditsOverlay final : public juce::Component
{
public:
    CreditsOverlay();

    /** Shows the overlay over its parent and takes keyboard focus. */
    void show();
    void hide();

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;

    struct Section
    {
        juce::String title;
        juce::StringArray lines;
        int column = 0; ///< 0 = left, 1 = right
    };
    /** The credits content (also used by the tests). */
    static std::vector<Section> sections();

    static constexpr float kCardWidth = 664.0f;
    static constexpr float kCardHeight = 304.0f;
    static constexpr float kLeftColumnWidth = 260.0f;
    static constexpr float kColumnGap = 24.0f;
    static constexpr float kLineIndent = 12.0f;
    static constexpr float kLineFontSize = 11.0f;
    /** Width available to a credits line in `column` (indent excluded). */
    static float lineWidth(int column);

    static constexpr const char* kRepositoryUrl = "https://github.com/kotoba-audio/Kodama";

private:
    juce::Rectangle<float> cardBounds() const;
    juce::TextButton close{juce::CharPointer_UTF8("\xc3\x97")};
    juce::HyperlinkButton repoLink;
};
} // namespace kotoba::kodama::ui
