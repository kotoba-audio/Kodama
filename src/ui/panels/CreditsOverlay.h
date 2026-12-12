#pragma once

#include "ui/Theme.h"

namespace kotoba::kodama::ui
{
/** "About / credits" page. It covers the editor below the plug-in header (the
    header's About button becomes Close while it is shown): two columns of
    credits separated by a hairline. Closes with Escape or the header button. */
class CreditsOverlay final : public juce::Component
{
public:
    CreditsOverlay();

    /** Shows the page and takes keyboard focus. */
    void show();
    void hide();

    /** Called after the page is shown or hidden (the editor updates its button). */
    std::function<void(bool shown)> onVisibilityChanged;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override {} // swallow clicks: the page is opaque
    bool keyPressed(const juce::KeyPress&) override;
    void lookAndFeelChanged() override;

    struct Section
    {
        juce::String title;
        juce::StringArray lines;
        int column = 0; ///< 0 = left, 1 = right
    };
    /** The credits content (also used by the tests). */
    static std::vector<Section> sections();

    /** Page size: the canvas below the plug-in header. */
    static constexpr int kWidth = theme::kDesignWidth;
    static constexpr int kHeight = theme::kDesignHeight - kotoba::size::pluginHeaderHeight;
    static constexpr int kPadX = kotoba::space::xxl, kPadY = kotoba::space::xl;
    static constexpr int kColumnGap = 2 * kotoba::space::xxl;
    static constexpr int kColumnWidth = (kWidth - 2 * kPadX - kColumnGap) / 2;
    static constexpr int kCaptionHeight = 16, kLineHeight = 17, kSectionGap = 10;
    /** Width available to a credits line (type::body). */
    static constexpr int lineWidth(int /*column*/) { return kColumnWidth; }

    static constexpr const char* kRepositoryUrl = "https://github.com/kotoba-audio/Kodama";

private:
    juce::Rectangle<int> column(int index) const;
    juce::HyperlinkButton repoLink;
};
} // namespace kotoba::kodama::ui
