#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <kotoba_ui/kotoba_ui.h>

/** Kodama's editor geometry. Colours, fonts and every standard size come from the
    Kotoba Audio design system (module kotoba_ui: kotoba::paletteFor, kotoba::fontFor,
    kotoba::type, kotoba::space, kotoba::size); only the layout of this plug-in lives
    here. Coordinates are logical pixels of the design canvas; the editor scales
    everything with one transform. */
namespace kotoba::kodama::ui::theme
{
inline constexpr int kDesignWidth = 880;
inline constexpr int kDesignHeight = 288;
inline constexpr float kMinScale = 0.75f, kMaxScale = 2.0f;

/** Outer margin around the panels, and gap between two panels. */
inline constexpr int kMargin = kotoba::space::xl;
inline constexpr int kPanelGap = kotoba::space::lg;

/** One knob column (knob, name and value read-out). */
inline constexpr int kKnobColumnWidth = 104;
inline constexpr int kKnobDiameter = kotoba::size::knobLg;
} // namespace kotoba::kodama::ui::theme
