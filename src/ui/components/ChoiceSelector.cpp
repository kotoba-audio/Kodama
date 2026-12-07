#include "ui/components/ChoiceSelector.h"

namespace kotoba::kodama::ui
{
ChoiceSelector::ChoiceSelector(juce::AudioParameterChoice& param, const juce::String& captionText)
    : parameter(param), attachment(parameter,
                                   [this](float v)
                                   {
                                       index = std::clamp(juce::roundToInt(v), 0, count - 1);
                                       repaint();
                                   }),
      choices(param.choices), caption(captionText), count(std::max(1, param.choices.size()))
{
    setWantsKeyboardFocus(true);
    setTitle(param.getName(64));
    setTooltip(param.getName(64));
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

ChoiceSelector::~ChoiceSelector() = default;

void ChoiceSelector::setIndex(int newIndex)
{
    newIndex = std::clamp(newIndex, 0, count - 1);
    attachment.setValueAsCompleteGesture(static_cast<float>(newIndex));
}

void ChoiceSelector::step(int delta)
{
    setIndex(((index + delta) % count + count) % count);
}

void ChoiceSelector::paint(juce::Graphics& g)
{
    using namespace theme;
    const auto r = getLocalBounds().toFloat().reduced(3.0f);
    juce::Path pill;
    pill.addRoundedRectangle(r, std::min(r.getHeight() * 0.5f, 12.0f));
    materials::insetRounded(g, r, 12.0f, 2.5f);
    if (hasKeyboardFocus(false))
    {
        g.setColour(colour::accent.withAlpha(0.6f));
        g.strokePath(pill, juce::PathStrokeType(1.2f));
    }

    auto text = r.reduced(r.getHeight() * 0.45f, 0.0f);
    // Small chevron on the right: "this opens a list".
    const auto chev = text.removeFromRight(8.0f).withSizeKeepingCentre(7.0f, 4.0f);
    juce::Path v;
    v.startNewSubPath(chev.getX(), chev.getY());
    v.lineTo(chev.getCentreX(), chev.getBottom());
    v.lineTo(chev.getRight(), chev.getY());
    g.setColour(colour::textDim);
    g.strokePath(v, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    text.removeFromRight(4.0f);

    if (caption.isNotEmpty())
    {
        const auto capW =
            juce::GlyphArrangement::getStringWidth(font(Face::Label, kLabelSize), caption.toUpperCase()) +
            static_cast<float>(caption.length()) * kLabelTracking * kLabelSize + 8.0f;
        materials::drawText(g, caption, text.removeFromLeft(capW), juce::Justification::centredLeft,
                            colour::textDim);
    }
    const float size = std::min(12.5f, r.getHeight() * 0.48f);
    materials::drawText(g, choices[index], text,
                        caption.isNotEmpty() ? juce::Justification::centredRight
                                             : juce::Justification::centredLeft,
                        isEnabled() ? colour::textStrong : colour::textDim, Face::Title, size, false);
}

void ChoiceSelector::mouseDown(const juce::MouseEvent&)
{
    if (isEnabled())
        showMenu();
}

void ChoiceSelector::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (!isEnabled())
        return;
    wheelAccumulator +=
        (std::abs(w.deltaY) > std::abs(w.deltaX) ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    if (std::abs(wheelAccumulator) >= 0.12f)
    {
        step(wheelAccumulator > 0.0f ? -1 : 1);
        wheelAccumulator = 0.0f;
    }
}

bool ChoiceSelector::keyPressed(const juce::KeyPress& k)
{
    if (!isEnabled())
        return false;
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::returnKey || code == juce::KeyPress::spaceKey)
        showMenu();
    else if (code == juce::KeyPress::upKey || code == juce::KeyPress::leftKey)
        step(-1);
    else if (code == juce::KeyPress::downKey || code == juce::KeyPress::rightKey)
        step(1);
    else
        return false;
    return true;
}

void ChoiceSelector::showMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < count; ++i)
        menu.addItem(i + 1, choices[i], true, i == index);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMinimumWidth(getWidth()),
                       [safe = juce::Component::SafePointer<ChoiceSelector>(this)](int result)
                       {
                           if (safe != nullptr && result > 0)
                               safe->setIndex(result - 1);
                       });
}

std::unique_ptr<juce::AccessibilityHandler> ChoiceSelector::createAccessibilityHandler()
{
    struct Value final : juce::AccessibilityTextValueInterface
    {
        explicit Value(ChoiceSelector& o) : owner(o) {}
        bool isReadOnly() const override { return true; }
        juce::String getCurrentValueAsString() const override { return owner.getText(); }
        void setValueAsString(const juce::String&) override {}
        ChoiceSelector& owner;
    };
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::comboBox,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this] { showMenu(); }),
        juce::AccessibilityHandler::Interfaces{std::make_unique<Value>(*this)});
}
} // namespace kotoba::kodama::ui
