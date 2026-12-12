#pragma once

#include "ui/Theme.h"

namespace kotoba::kodama::ui
{
/** The Kotoba Audio look-and-feel, with one Kodama-specific change: the only
    pop-up menu of the plug-in lists sync divisions (1/8 D, 1/4 T…), which are
    values, so its items use the mono face like every other read-out. */
class KodamaLookAndFeel final : public kotoba::LookAndFeel
{
public:
    using kotoba::LookAndFeel::LookAndFeel;

    juce::Font getPopupMenuFont() override { return font(kotoba::type::value); }
};
} // namespace kotoba::kodama::ui
