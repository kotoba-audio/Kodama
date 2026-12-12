// Editor tests: every control fits the canvas and its panel, nothing overlaps, credits text fits.
// Set KODAMA_SNAPSHOT_DIR to also write PNG snapshots of the editor (visual review).
#include "plugin/PluginEditor.h"
#include "ui/Theme.h"

#include <catch2/catch_test_macros.hpp>

using namespace kotoba::kodama;

namespace
{
void writeSnapshot(juce::Component& c, const juce::String& name, float scale)
{
    const auto dir = juce::SystemStats::getEnvironmentVariable("KODAMA_SNAPSHOT_DIR", {});
    if (dir.isEmpty())
        return;
    const auto image = c.createComponentSnapshot(c.getLocalBounds(), true, scale);
    const auto file = juce::File(dir).getChildFile(name + ".png");
    file.deleteFile();
    juce::FileOutputStream out(file);
    juce::PNGImageFormat().writeImageToStream(image, out);
}

/** Bounds of `c` in the coordinates of `canvas` (one of its ancestors). */
juce::Rectangle<int> boundsIn(const juce::Component& canvas, const juce::Component& c)
{
    return canvas.getLocalArea(&c, c.getLocalBounds());
}
} // namespace

TEST_CASE("Editor controls fit the canvas and do not overlap", "[ui]")
{
    KodamaProcessor proc;
    std::unique_ptr<juce::AudioProcessorEditor> base(proc.createEditor());
    auto* editor = dynamic_cast<KodamaEditor*>(base.get());
    REQUIRE(editor != nullptr);
    editor->setScale(1.0f);

    auto& canvas = editor->getCanvas();
    REQUIRE(canvas.getWidth() == ui::theme::kDesignWidth);
    REQUIRE(canvas.getHeight() == ui::theme::kDesignHeight);

    std::vector<juce::Component*> controls{&editor->getSyncSelector(), &editor->getDivisionSelector(),
                                           &editor->getPingPongButton(), &editor->getCreditsButton()};
    for (auto p : {Param::Time, Param::Feedback, Param::Tone, Param::Mix, Param::Output})
    {
        auto* knob = editor->getKnob(p);
        REQUIRE(knob != nullptr);
        controls.push_back(knob);
        // The knob body is drawn at its full design-system size.
        CHECK(knob->getKnobBounds().getWidth() == static_cast<float>(ui::theme::kKnobDiameter));
        CHECK(knob->getHeight() >= ui::Knob::getIdealHeight());
        CHECK(knob->getWidth() == ui::theme::kKnobColumnWidth); // every panel got the width it needs
    }
    REQUIRE(controls.size() == 9); // 5 knobs, sync, division, ping-pong, About

    const auto canvasBounds = canvas.getLocalBounds();
    for (size_t i = 0; i < controls.size(); ++i)
    {
        INFO(controls[i]->getTitle());
        CHECK(controls[i]->isVisible());
        CHECK(canvasBounds.contains(boundsIn(canvas, *controls[i])));
        // Every control sits fully inside its parent (panel, header).
        CHECK(controls[i]->getParentComponent()->getLocalBounds().contains(controls[i]->getBounds()));
        for (size_t j = i + 1; j < controls.size(); ++j)
        {
            INFO("vs " << controls[j]->getTitle());
            CHECK_FALSE(boundsIn(canvas, *controls[i]).intersects(boundsIn(canvas, *controls[j])));
        }
    }

    // Panels: in signal order, side by side below the header, knobs inside their content area.
    const auto panels = editor->getPanels();
    for (size_t i = 0; i < panels.size(); ++i)
    {
        CHECK(canvasBounds.contains(panels[i]->getBounds()));
        CHECK(panels[i]->getY() >= kotoba::size::pluginHeaderHeight);
        if (i > 0)
            CHECK(panels[i]->getX() > panels[i - 1]->getRight());
        for (auto* child : panels[i]->getChildren())
            if (dynamic_cast<ui::Knob*>(child) != nullptr || dynamic_cast<ui::ChoiceSelector*>(child) != nullptr)
                CHECK(panels[i]->getContentArea().contains(child->getBounds()));
    }

    // Sync on (default): Time disabled, Division enabled; off: the opposite.
    CHECK(editor->getSyncSelector().getSelectedIndex() == 1);
    CHECK_FALSE(editor->getKnob(Param::Time)->isEnabled());
    CHECK(editor->getDivisionSelector().isEnabled());
    auto* sync = proc.getState().getParameter(paramSpec(Param::Sync).id);
    sync->setValueNotifyingHost(0.0f);
    editor->refresh();
    CHECK(editor->getSyncSelector().getSelectedIndex() == 0);
    CHECK(editor->getKnob(Param::Time)->isEnabled());
    CHECK_FALSE(editor->getDivisionSelector().isEnabled());

    // The FREE | SYNC selector writes the parameter.
    editor->getSyncSelector().setSelectedIndex(1);
    CHECK(proc.paramValue(Param::Sync) >= 0.5f);

    // Ping-pong switch follows its parameter.
    CHECK(editor->getPingPongButton().getToggleState() == (proc.paramValue(Param::PingPong) >= 0.5f));

    // Knob read-outs show the unit.
    CHECK(editor->getKnob(Param::Tone)->getValueText() == "8000 Hz");
    CHECK(editor->getKnob(Param::Output)->getValueText() == "0.00 dB");
    CHECK(editor->getKnob(Param::Time)->getValueText() == "375 ms");

    editor->refresh();
    writeSnapshot(*editor, "editor_100", 1.0f);
    writeSnapshot(*editor, "editor_200", 2.0f);

    // About page: covers the panels, the header button becomes Close and toggles it back.
    editor->getCreditsButton().onClick();
    CHECK(editor->getCredits().isVisible());
    CHECK(editor->getCreditsButton().getButtonText() == "Close");
    CHECK(editor->getCredits().getBounds() ==
          canvasBounds.withTrimmedTop(kotoba::size::pluginHeaderHeight));
    writeSnapshot(*editor, "credits_100", 1.0f);
    writeSnapshot(*editor, "credits_200", 2.0f);
    editor->getCreditsButton().onClick();
    CHECK_FALSE(editor->getCredits().isVisible());
    CHECK(editor->getCreditsButton().getButtonText() == "About");

    // Dark theme of the design system.
    editor->setTheme(kotoba::Theme::dark);
    writeSnapshot(*editor, "editor_dark_200", 2.0f);
    editor->showCredits(true);
    writeSnapshot(*editor, "credits_dark_200", 2.0f);
    editor->showCredits(false);
    editor->setTheme(kotoba::Theme::light);

    // Resizing keeps the aspect ratio.
    editor->setScale(1.5f);
    CHECK(editor->getWidth() == juce::roundToInt(ui::theme::kDesignWidth * 1.5f));
    CHECK(editor->getHeight() == juce::roundToInt(ui::theme::kDesignHeight * 1.5f));
}

TEST_CASE("Credits list the required entries and every line fits its column", "[ui][credits]")
{
    juce::SharedResourcePointer<kotoba::FontLibrary> fonts;
    REQUIRE(fonts->hasEmbeddedFonts());
    const auto body = fonts->font(kotoba::type::body);

    const auto sections = ui::CreditsOverlay::sections();
    juce::StringArray all;
    for (const auto& s : sections)
    {
        all.add(s.title);
        all.addArray(s.lines);
        for (const auto& line : s.lines)
        {
            INFO(line);
            CHECK(juce::GlyphArrangement::getStringWidth(body, line) <=
                  static_cast<float>(ui::CreditsOverlay::lineWidth(s.column)));
        }
    }
    const auto text = all.joinIntoString("\n");
    CHECK(text.contains("Design & development"));
    CHECK(text.contains("Kotoba Audio"));
    CHECK(text.contains("JUCE"));
    CHECK(text.contains("Catch2"));
    CHECK(text.contains("Unageo"));
    CHECK(text.contains("JetBrains Mono"));
    CHECK(text.contains("Noto Sans CJK JP"));
    CHECK(juce::String(ui::CreditsOverlay::kRepositoryUrl) == "https://github.com/kotoba-audio/Kodama");

    // Each column fits the page height: sections, then the source link / copyright line.
    using C = ui::CreditsOverlay;
    for (int column = 0; column < 2; ++column)
    {
        int height = column == 0 ? 26 + C::kSectionGap : 0; // left column opens with the description
        for (const auto& s : sections)
            if (s.column == column)
                height += C::kCaptionHeight + s.lines.size() * C::kLineHeight + C::kSectionGap;
        height += column == 0 ? C::kCaptionHeight + C::kLineHeight : C::kLineHeight;
        INFO("column " << column);
        CHECK(height <= C::kHeight - 2 * C::kPadY);
    }
}
