// Editor tests: every control fits the canvas, nothing overlaps, credits text fits.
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

    std::vector<juce::Component*> controls;
    for (auto* child : canvas.getChildren())
        if (child->isVisible())
            controls.push_back(child);
    REQUIRE(controls.size() == 9); // 5 knobs, 2 toggles, 1 selector, the "i" button

    const auto canvasBounds = canvas.getLocalBounds();
    const auto card = KodamaEditor::cardBounds().toNearestInt();
    for (size_t i = 0; i < controls.size(); ++i)
    {
        INFO(controls[i]->getTitle());
        CHECK(canvasBounds.contains(controls[i]->getBounds()));
        for (size_t j = i + 1; j < controls.size(); ++j)
        {
            INFO("vs " << controls[j]->getTitle());
            CHECK_FALSE(controls[i]->getBounds().intersects(controls[j]->getBounds()));
        }
    }
    for (auto p : {Param::Time, Param::Feedback, Param::Tone, Param::Mix, Param::Output})
    {
        auto* knob = editor->getKnob(p);
        REQUIRE(knob != nullptr);
        CHECK(card.contains(knob->getBounds()));
        // The knob body is drawn at its full size.
        CHECK(knob->getKnobBounds().getWidth() == ui::theme::kKnobDiameter);
    }
    CHECK(card.contains(editor->getDivisionSelector().getBounds()));

    // Sync on (default): Time disabled, Division enabled; off: the opposite.
    CHECK_FALSE(editor->getKnob(Param::Time)->isEnabled());
    CHECK(editor->getDivisionSelector().isEnabled());
    auto* sync = proc.getState().getParameter(paramSpec(Param::Sync).id);
    sync->setValueNotifyingHost(0.0f);
    editor->refresh();
    CHECK(editor->getKnob(Param::Time)->isEnabled());
    CHECK_FALSE(editor->getDivisionSelector().isEnabled());

    // Knob read-outs show the unit.
    CHECK(editor->getKnob(Param::Tone)->getValueText() == "8000 Hz");
    CHECK(editor->getKnob(Param::Output)->getValueText() == "0.00 dB");
    CHECK(editor->getKnob(Param::Time)->getValueText() == "375 ms");

    writeSnapshot(*editor, "editor_100", 1.0f);
    writeSnapshot(*editor, "editor_200", 2.0f);
    editor->showCredits(true);
    writeSnapshot(*editor, "credits_100", 1.0f);
    editor->showCredits(false);

    // Resizing keeps the aspect ratio.
    editor->setScale(1.5f);
    CHECK(editor->getWidth() == juce::roundToInt(ui::theme::kDesignWidth * 1.5f));
    CHECK(editor->getHeight() == juce::roundToInt(ui::theme::kDesignHeight * 1.5f));
}

TEST_CASE("Credits list the required entries and every line fits its column", "[ui][credits]")
{
    const auto sections = ui::CreditsOverlay::sections();
    juce::StringArray all;
    for (const auto& s : sections)
    {
        all.add(s.title);
        all.addArray(s.lines);
        for (const auto& line : s.lines)
        {
            INFO(line);
            const auto f = ui::theme::font(ui::theme::Face::Label, ui::CreditsOverlay::kLineFontSize);
            CHECK(juce::GlyphArrangement::getStringWidth(f, line) <= ui::CreditsOverlay::lineWidth(s.column));
        }
    }
    const auto text = all.joinIntoString("\n");
    CHECK(text.contains("Design & development"));
    CHECK(text.contains("Kotoba Audio"));
    CHECK(text.contains("JUCE"));
    CHECK(text.contains("Catch2"));
    CHECK(text.contains("Montserrat"));
    CHECK(text.contains("Noto Sans Mono"));
    CHECK(juce::String(ui::CreditsOverlay::kRepositoryUrl) == "https://github.com/kotoba-audio/Kodama");

    // The card fits in the editor with a margin.
    CHECK(ui::CreditsOverlay::kCardWidth <= ui::theme::kDesignWidth - 32);
    CHECK(ui::CreditsOverlay::kCardHeight <= ui::theme::kDesignHeight - 32);
}
