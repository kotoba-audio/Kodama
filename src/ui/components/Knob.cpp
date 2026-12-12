#include "ui/components/Knob.h"

namespace kotoba::kodama::ui
{
Knob::Knob(const juce::String& labelText) : label(labelText)
{
    setSliderStyle(juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    // Same sweep as kotoba::Knob (7:30 to 4:30).
    setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setWantsKeyboardFocus(true);
    setScrollWheelEnabled(true);
    setTitle(labelText);
}

int Knob::getIdealHeight() noexcept
{
    return theme::kKnobDiameter + kGap + kLabelHeight + kValueHeight;
}

juce::Rectangle<float> Knob::getKnobBounds() const
{
    auto b = getLocalBounds().toFloat();
    const auto d = std::min({static_cast<float>(theme::kKnobDiameter), b.getWidth(),
                             b.getHeight() - static_cast<float>(kGap + kLabelHeight + kValueHeight)});
    return b.removeFromTop(d).withSizeKeepingCentre(d, d);
}

juce::String Knob::getValueText()
{
    auto text = getTextFromValue(getValue());
    if (unit.isNotEmpty() && !text.endsWith(unit))
        text << " " << unit;
    return text;
}

juce::String Knob::getTooltip()
{
    return label + ": " + getValueText();
}

void Knob::paint(juce::Graphics& g)
{
    const auto& p = kotoba::paletteFor(*this);
    const auto knob = getKnobBounds();
    const auto proportion = static_cast<float>(valueToProportionOfLength(getValue()));

    if (originProportion > 0.0f && originProportion < 1.0f)
        drawFromOrigin(g, knob, proportion);
    else
    {
        const auto r = getRotaryParameters();
        const auto k = knob.getSmallestIntegerContainer();
        getLookAndFeel().drawRotarySlider(g, k.getX(), k.getY(), k.getWidth(), k.getHeight(), proportion,
                                          r.startAngleRadians, r.endAngleRadians, *this);
    }

    // Name and value, as in kotoba::Knob.
    auto area = getLocalBounds().withTrimmedTop(juce::roundToInt(knob.getBottom()) + kGap);
    g.setColour(isEnabled() ? p.text : p.textMuted);
    g.setFont(kotoba::fontFor(*this, kotoba::type::label));
    g.drawFittedText(kotoba::applyCase(label, kotoba::type::label), area.removeFromTop(kLabelHeight),
                     juce::Justification::centred, 1);

    g.setColour(p.textMuted);
    g.setFont(kotoba::fontFor(*this, kotoba::type::valueSm));
    g.drawFittedText(getValueText(), area.removeFromTop(kValueHeight), juce::Justification::centred, 1);
}

/** kotoba::LookAndFeel::drawRotarySlider with the value arc starting at
    `originProportion` instead of the minimum (or the centre, for setBipolar):
    same geometry, strokes and palette roles. */
void Knob::drawFromOrigin(juce::Graphics& g, juce::Rectangle<float> bounds, float proportion)
{
    const auto& p = kotoba::paletteFor(*this);
    const auto enabled = isEnabled();
    const auto hot = enabled && isMouseOverOrDragging();
    const auto r = getRotaryParameters();
    const auto angleFor = [&r](float t)
    { return r.startAngleRadians + t * (r.endAngleRadians - r.startAngleRadians); };

    const auto diameter = std::min(bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();
    const auto stroke = static_cast<float>(kotoba::size::knobValueStroke);
    const auto arcRadius = diameter * 0.5f - stroke * 0.5f - 1.0f;
    const auto strokeType = juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::butt);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, r.startAngleRadians, r.endAngleRadians,
                        true);
    g.setColour(hot ? p.line : p.lineSubtle);
    g.strokePath(track, strokeType);

    const auto from = angleFor(originProportion), angle = angleFor(proportion);
    if (std::abs(angle - from) > 0.001f)
    {
        juce::Path value;
        value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, std::min(from, angle),
                            std::max(from, angle), true);
        g.setColour(enabled ? p.value : p.textMuted);
        g.strokePath(value, strokeType);
    }

    const auto bodyRadius = arcRadius - stroke * 0.5f - std::max(3.0f, diameter * 0.07f);
    const auto body = juce::Rectangle<float>(bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre(centre);
    g.setColour(p.bg);
    g.fillEllipse(body);
    g.setColour(enabled ? p.frame : p.lineSubtle);
    g.drawEllipse(body, static_cast<float>(kotoba::size::border));

    g.setColour(enabled ? p.text : p.textMuted);
    g.drawLine({centre.getPointOnCircumference(bodyRadius * 0.3f, angle),
                centre.getPointOnCircumference(bodyRadius - 3.0f, angle)},
               2.0f);

    if (hasKeyboardFocus(true))
    {
        g.setColour(p.text);
        g.drawRect(bounds.withSizeKeepingCentre(diameter, diameter), 1.0f);
    }
}

void Knob::mouseDown(const juce::MouseEvent& e)
{
    lastDragY = e.position.y;
    dragProportion = static_cast<float>(valueToProportionOfLength(getValue()));
    juce::Slider::mouseDown(e); // starts the host gesture (attachment listens for drag start)
}

void Knob::mouseDrag(const juce::MouseEvent& e)
{
    if (!isEnabled())
        return;
    const float dy = lastDragY - e.position.y;
    lastDragY = e.position.y;
    const float pixels = kDragPixels * (e.mods.isShiftDown() ? kFineFactor : 1.0f);
    dragProportion = std::clamp(dragProportion + dy / pixels, 0.0f, 1.0f);
    setValue(proportionOfLengthToValue(dragProportion), juce::sendNotificationSync);
}

void Knob::mouseDoubleClick(const juce::MouseEvent&)
{
    if (!isEnabled())
        return;
    setValue(proportionOfLengthToValue(defaultProportion), juce::sendNotificationSync);
}

void Knob::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (!isEnabled())
        return;
    const float dir = w.isReversed ? -1.0f : 1.0f;
    const float delta = (std::abs(w.deltaY) > std::abs(w.deltaX) ? w.deltaY : -w.deltaX) * dir;
    nudge(delta * (e.mods.isShiftDown() ? 0.02f : 0.12f));
}

bool Knob::keyPressed(const juce::KeyPress& k)
{
    const bool fine = k.getModifiers().isShiftDown();
    const float step = fine ? 0.002f : 0.01f;
    const auto code = k.getKeyCode();
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::rightKey)
        nudge(step);
    else if (code == juce::KeyPress::downKey || code == juce::KeyPress::leftKey)
        nudge(-step);
    else if (code == juce::KeyPress::pageUpKey)
        nudge(0.1f);
    else if (code == juce::KeyPress::pageDownKey)
        nudge(-0.1f);
    else if (code == juce::KeyPress::homeKey)
        setValue(proportionOfLengthToValue(defaultProportion), juce::sendNotificationSync);
    else
        return false;
    return true;
}

void Knob::nudge(float delta)
{
    const auto p = std::clamp(static_cast<float>(valueToProportionOfLength(getValue())) + delta, 0.0f, 1.0f);
    // Integer / choice parameters: make sure a small move still reaches the next step.
    auto v = proportionOfLengthToValue(p);
    const auto interval = getInterval();
    if (interval > 0.0)
    {
        const auto current = getValue();
        v = current + std::round((v - current) / interval) * interval;
        if (v == current && std::abs(delta) > 0.004f)
            v = current + (delta > 0 ? interval : -interval);
    }
    setValue(v, juce::sendNotificationSync);
}
} // namespace kotoba::kodama::ui
