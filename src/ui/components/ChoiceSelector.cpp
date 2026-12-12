#include "ui/components/ChoiceSelector.h"

namespace kotoba::kodama::ui
{
ChoiceSelector::ChoiceSelector(juce::AudioParameterChoice& param, const juce::String& labelText)
    : parameter(param), attachment(parameter,
                                   [this](float v)
                                   {
                                       index = std::clamp(juce::roundToInt(v), 0, count - 1);
                                       repaint();
                                   }),
      choices(param.choices), label(labelText), count(std::max(1, param.choices.size()))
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

void ChoiceSelector::setBodyHeight(int height)
{
    bodyHeight = std::max(kotoba::size::controlHeight, height);
    repaint();
}

juce::Rectangle<int> ChoiceSelector::getBoxBounds() const
{
    return getLocalBounds()
        .withHeight(std::min(bodyHeight, getHeight()))
        .withSizeKeepingCentre(getWidth(), kotoba::size::controlHeight);
}

void ChoiceSelector::paint(juce::Graphics& g)
{
    const auto& p = kotoba::paletteFor(*this);
    const bool enabled = isEnabled();
    const bool focused = hasKeyboardFocus(false);
    const auto box = getBoxBounds().toFloat();

    g.setColour(enabled && isMouseOver(true) ? p.bgHover : p.bg);
    g.fillRect(box);
    g.setColour(focused ? p.ink : (enabled ? p.frame : p.lineSubtle));
    g.drawRect(box, focused ? 2.0f : static_cast<float>(kotoba::size::border));

    auto inner = box.reduced(static_cast<float>(kotoba::space::md), 0.0f);
    const auto textColour = enabled ? p.text : p.textMuted;

    // Chevron on the right, as on the design system's combo box: "this opens a list".
    const auto c = inner.removeFromRight(10.0f).getCentre();
    juce::Path chevron;
    chevron.startNewSubPath(c.x - 4.0f, c.y - 2.0f);
    chevron.lineTo(c.x, c.y + 2.0f);
    chevron.lineTo(c.x + 4.0f, c.y - 2.0f);
    g.setColour(textColour);
    g.strokePath(chevron,
                 juce::PathStrokeType(1.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::square));

    g.setFont(kotoba::fontFor(*this, kotoba::type::value));
    g.drawFittedText(choices[index], inner.withTrimmedRight(4.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1);

    if (label.isNotEmpty())
    {
        const auto row = getLocalBounds().withTrimmedTop(bodyHeight + kotoba::space::sm).withHeight(16);
        g.setColour(textColour);
        g.setFont(kotoba::fontFor(*this, kotoba::type::label));
        g.drawFittedText(kotoba::applyCase(label, kotoba::type::label), row, juce::Justification::centred, 1);
    }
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
    const auto box = getBoxBounds();
    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetComponent(this)
                           .withTargetScreenArea(localAreaToGlobal(box))
                           .withMinimumWidth(box.getWidth()),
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
