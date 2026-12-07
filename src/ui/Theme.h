#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Design tokens: every colour, size and font used by the UI lives here.
    Same visual identity as Nami (Kotoba Audio).

    Style: neumorphic / futuristic. One soft lavender-grey surface; elements are
    either raised (light shadow top-left, dark shadow bottom-right) or inset
    (the same shadows inside the shape). Colour is reserved for state and data:
    indigo -> cyan accent gradient for values. Coordinates are logical pixels of
    the design canvas; the editor scales everything with one transform. */
namespace kotoba::kodama::ui::theme
{
// ---- Colours ------------------------------------------------------------------------
namespace colour
{
inline const juce::Colour surface{0xffe4e6ee};     ///< the one material everything is moulded from
inline const juce::Colour surfaceDeep{0xffdadde8}; ///< floor of inset wells
inline const juce::Colour shadowDark{0xffa3abc8};  ///< bottom-right shadow (bluish, never grey-black)
inline const juce::Colour shadowLight{0xffffffff}; ///< top-left highlight

inline const juce::Colour text{0xff555a7c};       ///< labels: 5.6:1 on surface
inline const juce::Colour textStrong{0xff393d5e}; ///< titles, values: 9.1:1
inline const juce::Colour textDim{0xff7f84a3};    ///< captions only: 3.4:1 (large / non-essential text)

inline const juce::Colour accent{0xff6c63ff};  ///< indigo
inline const juce::Colour accent2{0xff2ec5f2}; ///< cyan (gradient end, glows)
} // namespace colour

// ---- Depth (neumorphic elevation) ----------------------------------------------------
inline constexpr float kElevationCard = 9.0f;    ///< cards
inline constexpr float kElevationControl = 5.0f; ///< knobs, buttons
inline constexpr float kElevationSmall = 3.0f;

// ---- Geometry ------------------------------------------------------------------------
inline constexpr int kDesignWidth = 720;
inline constexpr int kDesignHeight = 340;
inline constexpr float kMinScale = 0.75f, kMaxScale = 2.0f;

inline constexpr float kCardRadius = 22.0f;

inline constexpr float kKnobDiameter = 100.0f;
inline constexpr float kKnobLabelHeight = 15.0f;
inline constexpr float kKnobValueHeight = 16.0f;
inline constexpr float kKnobSweep = 0.75f * juce::MathConstants<float>::pi; ///< +-135 deg

// ---- Type ----------------------------------------------------------------------------
enum class Face
{
    Label, ///< Montserrat SemiBold
    Title, ///< Montserrat Bold
    Mono   ///< Noto Sans Mono: numeric read-outs
};

/** Fonts are embedded (SIL OFL) so the UI looks identical on every OS. */
juce::Font font(Face face, float height);

inline constexpr float kLabelSize = 10.0f;
inline constexpr float kTitleSize = 15.0f;
inline constexpr float kLabelTracking = 0.06f;
} // namespace kotoba::kodama::ui::theme
