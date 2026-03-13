#include "ParameterPanel.h"
#include "PatchBaseLookAndFeel.h"

namespace
{
ControlCardSizePreset gControlCardSizePreset = ControlCardSizePreset::medium;
constexpr int kPageInset = 8;
constexpr int kControlTileGap = 2;

class ParameterTabbedComponent : public juce::TabbedComponent
{
public:
    using juce::TabbedComponent::TabbedComponent;

    std::function<void(int, const juce::String&)> onCurrentTabChanged;

    void currentTabChanged(int newCurrentTabIndex, const juce::String& newCurrentTabName) override
    {
        juce::TabbedComponent::currentTabChanged(newCurrentTabIndex, newCurrentTabName);
        if (onCurrentTabChanged)
            onCurrentTabChanged(newCurrentTabIndex, newCurrentTabName);
    }
};

ControlCardLayoutMetrics getMetricsForPreset(ControlCardSizePreset preset)
{
    switch (preset)
    {
        case ControlCardSizePreset::extraSmall: return { 92, 114, 30, 10, 2, 252, 132 };
        case ControlCardSizePreset::small:      return { 102, 124, 32, 12, 2, 294, 150 };
        case ControlCardSizePreset::medium:     return { 112, 136, 34, 14, 2, 336, 168 };
        case ControlCardSizePreset::large:      return { 124, 150, 36, 16, 4, 378, 188 };
        case ControlCardSizePreset::extraLarge: return { 138, 166, 38, 18, 4, 430, 212 };
    }

    return { 112, 136, 34, 14, 2, 336, 168 };
}
}

ControlCardLayoutMetrics getCurrentControlCardLayoutMetrics()
{
    return getMetricsForPreset(gControlCardSizePreset);
}

int getPageLeadingPad(const ControlCardLayoutMetrics& metrics)
{
    return metrics.pagePad + kPageInset;
}

int getPageTrailingPad(const ControlCardLayoutMetrics& metrics)
{
    return metrics.pagePad + kPageInset;
}

int getPageTopPad(const ControlCardLayoutMetrics& metrics)
{
    return metrics.pagePad + kPageInset;
}

int getPageBottomPad(const ControlCardLayoutMetrics& metrics)
{
    return metrics.pagePad + kPageInset;
}

// ============================================================================
// ParameterControl
// ============================================================================
bool ParameterControl::usesBinarySwitchStyle(const juce::StringArray& labels)
{
    if (labels.size() != 2)
        return false;

    return (labels[0].equalsIgnoreCase("off") && labels[1].equalsIgnoreCase("on"))
        || (labels[0].equalsIgnoreCase("on") && labels[1].equalsIgnoreCase("off"));
}

ParameterControl::ParameterControl(const ParameterDef& def)
    : paramId(def.id)
{
    displayTextFormatter = def.displayText;

    if (def.valueLabels.isEmpty())
    {
        slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                                juce::Slider::NoTextBox);
        slider->setScrollWheelEnabled(false);
        slider->setRange(def.minValue, def.maxValue, 1.0);
        slider->setValue(def.defaultValue, juce::dontSendNotification);
        slider->setDoubleClickReturnValue(true, def.defaultValue);
        slider->onValueChange = [this]()
        {
            const int v = static_cast<int>(slider->getValue());
            valueLabel.setText(formatContinuousValue(v), juce::dontSendNotification);
            if (onChanged) onChanged(paramId, v);
        };
        addAndMakeVisible(*slider);

        valueLabel.setText(formatContinuousValue(def.defaultValue), juce::dontSendNotification);
        valueLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(10.5f).withStyle("Bold")));
        valueLabel.setJustificationType(juce::Justification::centredLeft);
        valueLabel.setColour(juce::Label::textColourId,
                             juce::Colour(PatchBaseLookAndFeel::COL_TEXT));
        addAndMakeVisible(valueLabel);
    }
    else if (usesBinarySwitchStyle(def.valueLabels))
    {
        binarySwitchStyle = true;
        discreteLabels = def.valueLabels;
        discreteValue = juce::jlimit(def.minValue, def.maxValue, def.defaultValue);
    }
    else
    {
        comboBox = std::make_unique<juce::ComboBox>();
        comboBox->setScrollWheelEnabled(false);
        for (int i = 0; i < def.valueLabels.size(); ++i)
            comboBox->addItem(def.valueLabels[i], i + 1);
        comboBox->setSelectedId(def.defaultValue + 1, juce::dontSendNotification);
        comboBox->onChange = [this]()
        {
            if (onChanged) onChanged(paramId, comboBox->getSelectedId() - 1);
        };
        addAndMakeVisible(*comboBox);
    }

    nameLabel.setText(def.name, juce::dontSendNotification);
    nameLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(10.5f)));
    nameLabel.setJustificationType(juce::Justification::centred);
    nameLabel.setColour(juce::Label::textColourId,
                        juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    addAndMakeVisible(nameLabel);
}

juce::String ParameterControl::formatContinuousValue(int value) const
{
    if (displayTextFormatter)
        return displayTextFormatter(value);
    return juce::String(value);
}

void ParameterControl::setValue(int value, bool notify)
{
    const auto notif = notify ? juce::sendNotificationAsync : juce::dontSendNotification;
    if (slider)
    {
        slider->setValue(value, notif);
        valueLabel.setText(formatContinuousValue(value), juce::dontSendNotification);
    }
    else if (binarySwitchStyle)
    {
        discreteValue = juce::jlimit(0, discreteLabels.size() - 1, value);
        repaint();

        if (notify && onChanged)
            onChanged(paramId, discreteValue);
    }
    else if (comboBox)
    {
        comboBox->setSelectedId(value + 1, notif);
    }
}

int ParameterControl::getValue() const
{
    if (slider)   return static_cast<int>(slider->getValue());
    if (binarySwitchStyle) return discreteValue;
    if (comboBox) return comboBox->getSelectedId() - 1;
    return 0;
}

void ParameterControl::resized()
{
    auto b = getLocalBounds().reduced(4, 4);
    nameLabel.setBounds(b.removeFromBottom(20));

    if (slider)
    {
        auto valueArea = b.removeFromTop(16);
        valueLabel.setBounds(valueArea.removeFromLeft(52).translated(4, 0));
        slider->setBounds(b.reduced(8, 0).translated(0, -2));
    }
    else if (binarySwitchStyle)
    {
        binarySwitchBounds = b.withSizeKeepingCentre(26, 54).translated(0, -1);
    }
    else if (comboBox)
    {
        comboBox->setBounds(b.withSizeKeepingCentre(
            juce::jmin(b.getWidth() - 10, 94), 28));
    }
}

void ParameterControl::setLearnMode(bool active)
{
    if (learnModeActive == active)
        return;

    learnModeActive = active;
    if (slider)   slider->setInterceptsMouseClicks(!active, !active);
    if (comboBox) comboBox->setInterceptsMouseClicks(!active, !active);
    setMouseCursor(active ? juce::MouseCursor::CrosshairCursor
                          : juce::MouseCursor::NormalCursor);
    repaint();
}

void ParameterControl::setAssignedCC(int cc)
{
    assignedCC = cc;
    repaint();
}

void ParameterControl::mouseDown(const juce::MouseEvent& e)
{
    if (learnModeActive)
    {
        if (onLearnClicked) onLearnClicked(paramId);
        return;
    }

    // Right-click on a mapped control shows a remove option.
    if (e.mods.isRightButtonDown() && assignedCC >= 0)
    {
        juce::PopupMenu menu;
        menu.addItem(1, "delete midi learn (cc " + juce::String(assignedCC) + ")");
        menu.showMenuAsync(juce::PopupMenu::Options{},
                           [safeThis = juce::Component::SafePointer<ParameterControl>(this)](int result)
        {
            if (safeThis == nullptr) return;
            if (result == 1 && safeThis->onLearnClicked)
                safeThis->onLearnClicked(-safeThis->paramId - 1);  // negative sentinel → clear request
        });
        return;
    }

    if (binarySwitchStyle && e.mods.isLeftButtonDown() && isEnabled())
    {
        const int nextValue = discreteValue == 0 ? 1 : 0;
        setValue(nextValue, true);
    }
}

void ParameterControl::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const bool comboStyle = (comboBox != nullptr);
    const float outerRadius = comboStyle ? 9.0f : 7.0f;
    const auto alpha = isEnabled() ? 1.0f : 0.4f;
    const auto& th = PatchBaseLookAndFeel::activeTheme;
    const auto tileSurface = PatchBaseLookAndFeel::debugLayerOverlayEnabled()
        ? PatchBaseLookAndFeel::getDebugLayerColour(PatchBaseLookAndFeel::DebugLayer::controlTile).withAlpha(alpha)
        : juce::Colour(th.knobFace).brighter(0.04f).withAlpha(alpha);
    const auto tileBorder = juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.55f * alpha);

    if (comboStyle)
    {
        juce::Path tilePath;
        tilePath.addRoundedRectangle(bounds, outerRadius);
        juce::DropShadow(juce::Colours::black.withAlpha(0.18f * alpha), 8, { 0, 2 }).drawForPath(g, tilePath);

        g.setColour(tileSurface);
        g.fillRoundedRectangle(bounds, outerRadius);
        g.setColour(juce::Colours::white.withAlpha(0.045f * alpha));
        g.drawLine(bounds.getX() + 8.0f, bounds.getY() + 0.9f,
                   bounds.getRight() - 8.0f, bounds.getY() + 0.9f, 1.0f);
        g.setColour(tileBorder);
        g.drawRoundedRectangle(bounds, outerRadius, 0.5f);

        if (learnModeActive)
        {
            juce::Path glowPath;
            glowPath.addRoundedRectangle(bounds.expanded(1.0f, 1.0f), outerRadius + 1.5f);
            juce::DropShadow(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.22f), 14, { 0, 0 })
                .drawForPath(g, glowPath);
        }
    }
    else if (learnModeActive)
    {
        juce::Path glowPath;
        glowPath.addRoundedRectangle(bounds.expanded(1.0f, 1.0f), outerRadius + 1.5f);
        juce::DropShadow(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.26f), 14, { 0, 0 })
            .drawForPath(g, glowPath);

        g.setColour(tileSurface.brighter(0.04f));
        g.fillRoundedRectangle(bounds, outerRadius);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.18f));
        g.fillRoundedRectangle(bounds.reduced(1.0f, 1.0f), juce::jmax(5.0f, outerRadius - 1.0f));
        g.setColour(juce::Colours::white.withAlpha(0.05f * alpha));
        g.drawLine(bounds.getX() + 8.0f, bounds.getY() + 0.9f,
                   bounds.getRight() - 8.0f, bounds.getY() + 0.9f, 1.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.85f));
        g.drawRoundedRectangle(bounds, outerRadius, 1.4f);
    }
    else if (!comboStyle)
    {
        juce::Path tilePath;
        tilePath.addRoundedRectangle(bounds, outerRadius);
        juce::DropShadow(juce::Colours::black.withAlpha(0.18f * alpha), 8, { 0, 2 }).drawForPath(g, tilePath);

        g.setColour(tileSurface);
        g.fillRoundedRectangle(bounds, outerRadius);
        g.setColour(juce::Colours::white.withAlpha(0.045f * alpha));
        g.drawLine(bounds.getX() + 8.0f, bounds.getY() + 0.9f,
                   bounds.getRight() - 8.0f, bounds.getY() + 0.9f, 1.0f);
        g.setColour(tileBorder);
        g.drawRoundedRectangle(bounds, outerRadius, 0.5f);
    }

    if (binarySwitchStyle)
    {
        const bool isOn = discreteLabels[juce::jlimit(0, discreteLabels.size() - 1, discreteValue)].equalsIgnoreCase("on");
        auto switchArea = binarySwitchBounds.toFloat();
        auto plate = switchArea.expanded(8.0f, 7.0f);
        auto ledBounds = juce::Rectangle<float>(10.0f, 10.0f)
            .withCentre({ plate.getCentreX(), plate.getBottom() + 14.0f });

        g.setColour(juce::Colour(0xFF0A0C0D).withAlpha(alpha));
        g.fillRoundedRectangle(plate, 10.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.9f * alpha));
        g.drawRoundedRectangle(plate, 10.0f, 1.0f);

        PatchBaseLookAndFeel::drawBefacoBinarySwitch(g, switchArea, isOn, alpha);

        const auto ledColour = juce::Colour(isOn ? PatchBaseLookAndFeel::activeTheme.arcAccent
                                                 : PatchBaseLookAndFeel::COL_TEXT_DIM);
        if (isOn)
        {
            g.setColour(ledColour.withAlpha(0.16f * alpha));
            g.fillEllipse(ledBounds.expanded(6.0f));
            g.setColour(ledColour.withAlpha(0.28f * alpha));
            g.fillEllipse(ledBounds.expanded(3.5f));
        }
        g.setColour(juce::Colour(0xFF070809).withAlpha(0.95f * alpha));
        g.fillEllipse(ledBounds.expanded(1.4f));
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.9f * alpha));
        g.drawEllipse(ledBounds.expanded(1.4f), 0.9f);
        g.setColour(ledColour.withAlpha((isOn ? 1.0f : 0.28f) * alpha));
        g.fillEllipse(ledBounds);
        if (isOn)
        {
            g.setColour(juce::Colours::white.withAlpha(0.65f * alpha));
            g.fillEllipse(ledBounds.reduced(2.5f));
        }
        g.setColour(juce::Colours::white.withAlpha((isOn ? 0.38f : 0.10f) * alpha));
        g.fillEllipse(ledBounds.removeFromTop(4).removeFromLeft(4));
    }

    // Yellow dot in top-right corner when a CC is assigned
    if (assignedCC >= 0)
    {
        constexpr float dotSize = 8.0f;
        const float x = bounds.getRight()  - dotSize - 6.0f;
        const float y = bounds.getY()      + 7.0f;
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
        g.fillEllipse(x, y, dotSize, dotSize);
    }

    PatchBaseLookAndFeel::drawDebugLayerLabel(g, bounds, PatchBaseLookAndFeel::DebugLayer::controlTile);
}

// ============================================================================
// LFOScopePreview
// ============================================================================
LFOScopePreview::LFOScopePreview(const std::vector<ParameterDef>& defs)
{
    for (const auto& def : defs)
    {
        const auto normalised = def.name.toLowerCase();
        auto bind = [&def](Binding& binding)
        {
            binding.paramId = def.id;
            binding.minValue = def.minValue;
            binding.maxValue = def.maxValue;
            binding.value = def.defaultValue;
            binding.labels = def.valueLabels;
        };

        if (waveform.paramId < 0 && matchesName(normalised, { "wave" }))
            bind(waveform);
        else if (rate.paramId < 0 && (normalised == "rate" || normalised == "speed"))
            bind(rate);
        else if (delay.paramId < 0 && normalised == "delay")
            bind(delay);
        else if (syncMode.paramId < 0 && matchesName(normalised, { "sync", "mode" }))
            bind(syncMode);
    }

    updateAnimationState();
}

bool LFOScopePreview::isConfigured() const
{
    return waveform.paramId >= 0 && rate.paramId >= 0;
}

bool LFOScopePreview::matchesName(const juce::String& name,
                                  std::initializer_list<const char*> patterns)
{
    for (const auto* pattern : patterns)
        if (name.containsIgnoreCase(pattern))
            return true;
    return false;
}

float LFOScopePreview::sampleWave(int waveformIndex, float phaseValue)
{
    const float wrapped = std::fmod(phaseValue, juce::MathConstants<float>::twoPi);
    const float s = std::sin(wrapped);

    switch (waveformIndex)
    {
        case 0:  return s;
        case 1:  return 2.0f * std::asin(s) / juce::MathConstants<float>::pi;
        case 2:  return s >= 0.0f ? 1.0f : -1.0f;
        case 3:  return 1.0f - 2.0f * (wrapped / juce::MathConstants<float>::twoPi);
        case 4:  return -1.0f + 2.0f * (wrapped / juce::MathConstants<float>::twoPi);
        case 5:  return std::sin(wrapped * 1.731f) * std::cos(wrapped * 0.417f);
        case 6:  return std::sin(wrapped * 6.0f) * 0.45f + std::sin(wrapped * 17.0f) * 0.25f;
        default: return s;
    }
}

juce::String LFOScopePreview::getBindingLabel(const Binding& binding) const
{
    if (binding.paramId < 0)
        return {};
    if (binding.labels.isEmpty())
        return juce::String(binding.value);
    const int idx = juce::jlimit(0, binding.labels.size() - 1, binding.value);
    return binding.labels[idx];
}

float LFOScopePreview::getNormalisedValue(const Binding& binding, float fallback) const
{
    if (binding.paramId < 0 || binding.maxValue <= binding.minValue)
        return fallback;
    return juce::jlimit(0.0f, 1.0f,
                        (float)(binding.value - binding.minValue) / (float)(binding.maxValue - binding.minValue));
}

void LFOScopePreview::updateParameter(int paramId, int value)
{
    bool changed = false;
    auto apply = [paramId, value](Binding& binding)
    {
        if (binding.paramId == paramId)
        {
            binding.value = juce::jlimit(binding.minValue, binding.maxValue, value);
            return true;
        }
        return false;
    };

    changed = apply(waveform) || changed;
    changed = apply(rate) || changed;
    changed = apply(delay) || changed;
    changed = apply(syncMode) || changed;

    if (changed)
        repaint();
}

void LFOScopePreview::timerCallback()
{
    if (!isShowing())
        return;

    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (lastTimestampMs >= 0.0)
    {
        const float deltaT = (float)((nowMs - lastTimestampMs) * 0.001);
        const float rateNorm = getNormalisedValue(rate, 0.4f);
        const float animSpeed = 0.3f + rateNorm * 1.5f; // rad/sec, scales with rate
        animPhase = std::fmod(animPhase + deltaT * animSpeed,
                              juce::MathConstants<float>::twoPi);
    }
    lastTimestampMs = nowMs;

    repaint();
}

void LFOScopePreview::visibilityChanged()
{
    updateAnimationState();
}

void LFOScopePreview::parentHierarchyChanged()
{
    updateAnimationState();
}

void LFOScopePreview::updateAnimationState()
{
    if (isConfigured() && isShowing())
    {
        if (!isTimerRunning())
        {
            lastTimestampMs = -1.0; // reset so the first tick doesn't produce a stale delta
            startTimerHz(36);
        }
    }
    else
    {
        stopTimer();
    }
}

void LFOScopePreview::paint(juce::Graphics& g)
{
    const auto panel = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK).brighter(0.08f));
    g.fillRoundedRectangle(panel, 3.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    g.drawRoundedRectangle(panel, 3.0f, 1.0f);

    auto content = getLocalBounds().reduced(10, 8);
    auto textArea = content.removeFromTop(18);
    auto statusArea = content.removeFromBottom(16);
    const auto plot = content.toFloat();

    const auto waveLabel = getBindingLabel(waveform);
    const auto syncLabel = getBindingLabel(syncMode);
    const juce::String status = "rate " + juce::String(rate.value)
                              + "   delay " + juce::String(delay.value)
                              + (syncLabel.isNotEmpty() ? "   " + syncLabel.toLowerCase() : "");

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText((waveLabel.isNotEmpty() ? waveLabel : "lfo preview").toLowerCase(),
               textArea, juce::Justification::centredLeft, true);

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(9.5f)));
    g.drawText(status, statusArea, juce::Justification::centredLeft, true);

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.75f));
    g.drawLine(plot.getX(), plot.getCentreY(), plot.getRight(), plot.getCentreY(), 1.0f);

    juce::Path path;
    const float width = juce::jmax(1.0f, plot.getWidth());
    const float height = juce::jmax(1.0f, plot.getHeight());
    const float rateNorm = getNormalisedValue(rate, 0.4f);
    const float delayNorm = getNormalisedValue(delay, 0.0f);
    const int waveIndex = juce::jmax(0, waveform.value);
    const int numSamples = juce::jmax(128, (int) std::ceil(width * 4.0f));
    const float cyclesAcross = 1.0f + rateNorm * 4.0f; // [1, 5] cycles across the view
    const float phaseOffset = animPhase;
    const float delayStartNorm = juce::jlimit(0.0f, 0.88f, delayNorm * 0.7f);
    const float delayStartX = plot.getX() + delayStartNorm * width;

    if (delayNorm > 0.001f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.16f));
        g.fillRoundedRectangle(juce::Rectangle<float>(plot.getX(), plot.getY(),
                                                      delayStartX - plot.getX(), plot.getHeight()), 3.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM).withAlpha(0.35f));
        g.drawLine(delayStartX, plot.getY(), delayStartX, plot.getBottom(), 1.0f);
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const float xNorm = (float)i / (float)(numSamples - 1);
        const float x = plot.getX() + xNorm * width;
        const float cyclePhase = xNorm * juce::MathConstants<float>::twoPi * cyclesAcross + phaseOffset;
        const float sample = sampleWave(waveIndex, cyclePhase);
        const float y = plot.getCentreY() - sample * (height * 0.38f);

        if (i == 0) path.startNewSubPath(x, y);
        else        path.lineTo(x, y);
    }

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT_DIM).withAlpha(0.35f));
    g.strokePath(path, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    g.strokePath(path, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ============================================================================
// EnvelopePreview
// ============================================================================
EnvelopePreview::EnvelopePreview(const std::vector<ParameterDef>& defs)
{
    for (const auto& def : defs)
    {
        const auto normalised = def.name.trim().toLowerCase();
        auto bind = [&def](Binding& binding)
        {
            binding.paramId = def.id;
            binding.minValue = def.minValue;
            binding.maxValue = def.maxValue;
            binding.value = def.defaultValue;
            binding.labels = def.valueLabels;
        };

        if (attack.paramId < 0 && normalised == "attack")
            bind(attack);
        else if (decay.paramId < 0 && normalised == "decay")
            bind(decay);
        else if (sustain.paramId < 0 && normalised == "sustain")
            bind(sustain);
        else if (release.paramId < 0 && normalised == "release")
            bind(release);
        else if (loopMode.paramId < 0 && matchesName(normalised, { "loop" }))
            bind(loopMode);

        const int stageRateIndex = getStageIndex(normalised, "rate");
        if (stageRateIndex >= 0 && stageRateIndex < (int) stageRates.size())
        {
            bind(stageRates[(size_t) stageRateIndex]);
            stageCount = juce::jmax(stageCount, stageRateIndex + 1);
        }

        const int stageLevelIndex = getStageIndex(normalised, "level");
        if (stageLevelIndex >= 0 && stageLevelIndex < (int) stageLevels.size())
        {
            bind(stageLevels[(size_t) stageLevelIndex]);
            stageCount = juce::jmax(stageCount, stageLevelIndex + 1);
        }
    }

    if (attack.paramId >= 0 && decay.paramId >= 0 && sustain.paramId >= 0 && release.paramId >= 0)
        mode = Mode::adsr;
    else if (stageCount >= 2)
        mode = Mode::staged;
}

bool EnvelopePreview::isConfigured() const
{
    return mode != Mode::none;
}

bool EnvelopePreview::matchesName(const juce::String& name,
                                  std::initializer_list<const char*> patterns)
{
    for (const auto* pattern : patterns)
        if (name.containsIgnoreCase(pattern))
            return true;
    return false;
}

int EnvelopePreview::getStageIndex(const juce::String& name, const juce::String& suffix)
{
    const auto tokens = juce::StringArray::fromTokens(name, " ", {});
    for (int i = 0; i < tokens.size(); ++i)
    {
        if (!tokens[i].equalsIgnoreCase(suffix))
            continue;

        if (i + 1 < tokens.size())
        {
            const int nextIndex = tokens[i + 1].getIntValue();
            if (nextIndex > 0)
                return nextIndex - 1;
        }

        if (i - 1 >= 0)
        {
            const int previousIndex = tokens[i - 1].getIntValue();
            if (previousIndex > 0)
                return previousIndex - 1;
        }
    }

    return -1;
}

juce::String EnvelopePreview::getBindingLabel(const Binding& binding)
{
    if (binding.paramId < 0)
        return {};
    if (binding.labels.isEmpty())
        return juce::String(binding.value);
    const int idx = juce::jlimit(0, binding.labels.size() - 1, binding.value);
    return binding.labels[idx];
}

float EnvelopePreview::getNormalisedValue(const Binding& binding, float fallback)
{
    if (binding.paramId < 0 || binding.maxValue <= binding.minValue)
        return fallback;
    return juce::jlimit(0.0f, 1.0f,
                        (float) (binding.value - binding.minValue) / (float) (binding.maxValue - binding.minValue));
}

int EnvelopePreview::valueFromNormalised(const Binding& binding, float normalised)
{
    if (binding.paramId < 0 || binding.maxValue <= binding.minValue)
        return binding.value;

    const float clamped = juce::jlimit(0.0f, 1.0f, normalised);
    return juce::roundToInt(juce::jmap(clamped,
                                       (float) binding.minValue,
                                       (float) binding.maxValue));
}

juce::Rectangle<float> EnvelopePreview::getPlotBounds() const
{
    auto content = getLocalBounds().reduced(10, 6);
    content.removeFromTop(16);
    content.removeFromBottom(14);
    return content.toFloat();
}

juce::Array<juce::Point<float>> EnvelopePreview::buildNodePoints() const
{
    juce::Array<juce::Point<float>> points;

    const auto plot = getPlotBounds();
    const float left = plot.getX();
    const float right = plot.getRight();
    const float top = plot.getY() + 2.0f;
    const float bottom = plot.getBottom() - 3.0f;
    const float width = juce::jmax(1.0f, plot.getWidth());
    const float height = juce::jmax(1.0f, bottom - top);

    if (mode == Mode::adsr)
    {
        const float attackNorm = getNormalisedValue(attack, 0.2f);
        const float decayNorm = getNormalisedValue(decay, 0.4f);
        const float sustainNorm = getNormalisedValue(sustain, 0.7f);
        const float releaseNorm = getNormalisedValue(release, 0.3f);

        const float attackW = width * (0.015f + std::pow(attackNorm, 1.85f) * 0.285f);
        const float decayW = width * (0.015f + std::pow(decayNorm, 1.7f) * 0.225f);
        const float releaseW = width * (0.015f + std::pow(releaseNorm, 1.8f) * 0.285f);
        const float sustainW = juce::jmax(width * 0.08f, width - attackW - decayW - releaseW);

        const float peakY = top;
        const float sustainY = bottom - sustainNorm * height;
        const float attackX = left + attackW;
        const float decayX = attackX + decayW;
        const float sustainX = decayX + sustainW;

        points.add({ left, bottom });
        points.add({ attackX, peakY });
        points.add({ decayX, sustainY });
        points.add({ sustainX, sustainY });
        points.add({ right, bottom });
    }
    else if (mode == Mode::staged)
    {
        float totalWeight = 0.0f;
        for (int i = 0; i < stageCount; ++i)
        {
            const auto& rate = stageRates[(size_t) i];
            const float rateNorm = getNormalisedValue(rate, 0.5f);
            totalWeight += 0.04f + std::pow(1.0f - rateNorm, 2.15f) * 1.85f;
        }
        totalWeight = juce::jmax(0.001f, totalWeight);

        float x = left;
        points.add({ x, bottom });

        for (int i = 0; i < stageCount; ++i)
        {
            const auto& rate = stageRates[(size_t) i];
            const auto& level = stageLevels[(size_t) i];
            const float rateNorm = getNormalisedValue(rate, 0.5f);
            const float rateWeight = 0.04f + std::pow(1.0f - rateNorm, 2.15f) * 1.85f;
            const float stageW = width * (rateWeight / totalWeight);
            const float targetY = bottom - getNormalisedValue(level, 0.0f) * height;

            x = juce::jmin(right, x + stageW);
            points.add({ x, targetY });
        }

        if (points.getLast().x < right)
            points.add({ right, points.getLast().y });
    }

    return points;
}

void EnvelopePreview::updateParameter(int paramId, int value)
{
    bool changed = false;
    auto apply = [paramId, value](Binding& binding)
    {
        if (binding.paramId == paramId)
        {
            binding.value = juce::jlimit(binding.minValue, binding.maxValue, value);
            return true;
        }
        return false;
    };

    changed = apply(attack) || changed;
    changed = apply(decay) || changed;
    changed = apply(sustain) || changed;
    changed = apply(release) || changed;
    changed = apply(loopMode) || changed;

    for (auto& binding : stageRates)
        changed = apply(binding) || changed;
    for (auto& binding : stageLevels)
        changed = apply(binding) || changed;

    if (changed)
        repaint();
}

void EnvelopePreview::mouseDown(const juce::MouseEvent& event)
{
    activeHandleIndex = -1;

    const auto nodes = buildNodePoints();
    if (nodes.isEmpty())
        return;

    float bestDistance = 14.0f;
    for (int i = 0; i < nodes.size(); ++i)
    {
        const float distance = nodes.getReference(i).getDistanceFrom(event.position);
        if (distance <= bestDistance)
        {
            bestDistance = distance;
            activeHandleIndex = i;
        }
    }
}

void EnvelopePreview::mouseDrag(const juce::MouseEvent& event)
{
    if (activeHandleIndex < 0)
        return;

    if (mode == Mode::adsr)
        applyAdsrDrag(event.position);
    else if (mode == Mode::staged)
        applyStagedDrag(event.position);
}

void EnvelopePreview::mouseUp(const juce::MouseEvent&)
{
    activeHandleIndex = -1;
}

void EnvelopePreview::applyAdsrDrag(const juce::Point<float>& position)
{
    if (activeHandleIndex <= 0 || activeHandleIndex >= 4)
        return;

    const auto plot = getPlotBounds();
    const float left = plot.getX();
    const float right = plot.getRight();
    const float top = plot.getY() + 2.0f;
    const float bottom = plot.getBottom() - 3.0f;
    const float width = juce::jmax(1.0f, plot.getWidth());
    const float height = juce::jmax(1.0f, bottom - top);

    const auto nodes = buildNodePoints();
    if (nodes.size() < 5)
        return;

    const float attackX = nodes[1].x;
    const float decayX = nodes[2].x;
    const float sustainX = nodes[3].x;
    auto pushValue = [this](Binding& binding, int value)
    {
        const int clamped = juce::jlimit(binding.minValue, binding.maxValue, value);
        if (binding.paramId >= 0 && binding.value != clamped)
        {
            binding.value = clamped;
            if (onParameterChanged)
                onParameterChanged(binding.paramId, clamped);
        }
    };

    if (activeHandleIndex == 1)
    {
        const float clampedX = juce::jlimit(left + width * 0.003f, decayX - width * 0.03f, position.x);
        const float attackNorm = std::pow(juce::jlimit(0.0f, 1.0f, (clampedX - left) / (width * 0.285f)), 1.0f / 1.85f);
        pushValue(attack, valueFromNormalised(attack, attackNorm));
    }
    else if (activeHandleIndex == 2)
    {
        const float clampedX = juce::jlimit(attackX + width * 0.02f, sustainX - width * 0.06f, position.x);
        const float decaySpan = juce::jmax(1.0f, width * 0.225f);
        const float decayNorm = std::pow(juce::jlimit(0.0f, 1.0f, (clampedX - attackX) / decaySpan), 1.0f / 1.7f);
        const float sustainNorm = juce::jlimit(0.0f, 1.0f, (bottom - position.y) / height);
        pushValue(decay, valueFromNormalised(decay, decayNorm));
        pushValue(sustain, valueFromNormalised(sustain, sustainNorm));
    }
    else if (activeHandleIndex == 3)
    {
        const float clampedX = juce::jlimit(decayX + width * 0.08f, right - width * 0.003f, position.x);
        const float releaseSpan = juce::jmax(1.0f, width * 0.285f);
        const float releaseWidth = juce::jlimit(0.0f, releaseSpan, right - clampedX);
        const float releaseNorm = std::pow(juce::jlimit(0.0f, 1.0f, releaseWidth / releaseSpan), 1.0f / 1.8f);
        const float sustainNorm = juce::jlimit(0.0f, 1.0f, (bottom - position.y) / height);
        pushValue(release, valueFromNormalised(release, releaseNorm));
        pushValue(sustain, valueFromNormalised(sustain, sustainNorm));
    }
}

void EnvelopePreview::applyStagedDrag(const juce::Point<float>& position)
{
    if (activeHandleIndex <= 0 || activeHandleIndex > stageCount)
        return;

    const auto plot = getPlotBounds();
    const float right = plot.getRight();
    const float top = plot.getY() + 2.0f;
    const float bottom = plot.getBottom() - 3.0f;
    const float width = juce::jmax(1.0f, plot.getWidth());
    const float height = juce::jmax(1.0f, bottom - top);

    const int stageIndex = activeHandleIndex - 1;
    auto points = buildNodePoints();
    if (points.size() <= stageIndex + 1)
        return;

    const float prevX = points[stageIndex].x;
    const float nextX = (stageIndex + 2 < points.size()) ? points[stageIndex + 2].x : right;
    const float clampedX = juce::jlimit(prevX + width * 0.01f, nextX - width * 0.01f, position.x);
    const float clampedY = juce::jlimit(top, bottom, position.y);

    auto pushValue = [this](Binding& binding, int value)
    {
        const int clamped = juce::jlimit(binding.minValue, binding.maxValue, value);
        if (binding.paramId >= 0 && binding.value != clamped)
        {
            binding.value = clamped;
            if (onParameterChanged)
                onParameterChanged(binding.paramId, clamped);
        }
    };

    if (stageIndex < stageCount && stageIndex < (int) stageRates.size())
    {
        const float availableStageWidth = juce::jmax(width * 0.04f, nextX - prevX - width * 0.02f);
        const float stageWidthNorm = juce::jlimit(0.0f, 1.0f,
                                                  (clampedX - prevX - width * 0.01f) / availableStageWidth);
        const float rateNorm = 1.0f - std::pow(stageWidthNorm, 1.0f / 2.15f);
        pushValue(stageRates[(size_t) stageIndex], valueFromNormalised(stageRates[(size_t) stageIndex], rateNorm));
        const float levelNorm = juce::jlimit(0.0f, 1.0f, (bottom - clampedY) / height);
        pushValue(stageLevels[(size_t) stageIndex], valueFromNormalised(stageLevels[(size_t) stageIndex], levelNorm));
    }
}

void EnvelopePreview::paint(juce::Graphics& g)
{
    const auto panel = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK).brighter(0.08f));
    g.fillRoundedRectangle(panel, 3.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    g.drawRoundedRectangle(panel, 3.0f, 1.0f);

    auto content = getLocalBounds().reduced(10, 6);
    auto textArea = content.removeFromTop(16);
    auto statusArea = content.removeFromBottom(14);
    const auto plot = content.toFloat();

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText("envelope", textArea, juce::Justification::centredLeft, true);

    juce::String status;
    juce::Path path;
    const float left = plot.getX();
    const float right = plot.getRight();
    const float top = plot.getY() + 2.0f;
    const float bottom = plot.getBottom() - 3.0f;
    const float width = juce::jmax(1.0f, plot.getWidth());
    const float height = juce::jmax(1.0f, bottom - top);

    // Plot grid and baseline to make the envelope read like a measured graph.
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.22f));
    for (int i = 1; i < 4; ++i)
    {
        const float y = juce::jmap((float) i, 0.0f, 4.0f, top, bottom);
        g.drawLine(left, y, right, y, 1.0f);
    }
    for (int i = 1; i < 8; ++i)
    {
        const float x = juce::jmap((float) i, 0.0f, 8.0f, left, right);
        g.drawLine(x, top, x, bottom, 0.7f);
    }

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER).withAlpha(0.78f));
    g.drawLine(left, bottom, right, bottom, 1.0f);
    g.drawLine(left, top, left, bottom, 1.0f);

    if (mode == Mode::adsr)
    {
        const float attackNorm = getNormalisedValue(attack, 0.2f);
        const float decayNorm = getNormalisedValue(decay, 0.4f);
        const float sustainNorm = getNormalisedValue(sustain, 0.7f);
        const float releaseNorm = getNormalisedValue(release, 0.3f);

        const float attackW = width * (0.015f + std::pow(attackNorm, 1.85f) * 0.285f);
        const float decayW = width * (0.015f + std::pow(decayNorm, 1.7f) * 0.225f);
        const float releaseW = width * (0.015f + std::pow(releaseNorm, 1.8f) * 0.285f);
        const float sustainW = juce::jmax(width * 0.08f, width - attackW - decayW - releaseW);

        const float peakY = top;
        const float sustainY = bottom - sustainNorm * height;
        const float attackX = left + attackW;
        const float decayX = attackX + decayW;
        const float sustainX = decayX + sustainW;

        path.startNewSubPath(left, bottom);
        path.lineTo(attackX, peakY);
        path.lineTo(decayX, sustainY);
        path.lineTo(sustainX, sustainY);
        path.lineTo(right, bottom);

        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM).withAlpha(0.28f));
        g.drawLine(attackX, top, attackX, bottom, 0.9f);
        g.drawLine(decayX, top, decayX, bottom, 0.9f);
        g.drawLine(sustainX, top, sustainX, bottom, 0.9f);

        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
        g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(8.5f).withStyle("Bold")));
        g.drawText("A", juce::Rectangle<int>((int) attackX - 10, (int) top - 1, 20, 10), juce::Justification::centred, false);
        g.drawText("D", juce::Rectangle<int>((int) decayX - 10, (int) top - 1, 20, 10), juce::Justification::centred, false);
        g.drawText("S", juce::Rectangle<int>((int) sustainX - 10, (int) top - 1, 20, 10), juce::Justification::centred, false);
        g.drawText("R", juce::Rectangle<int>((int) right - 18, (int) top - 1, 20, 10), juce::Justification::centred, false);

        status = "a " + juce::String(attack.value)
               + "   d " + juce::String(decay.value)
               + "   s " + juce::String(sustain.value)
               + "   r " + juce::String(release.value);
    }
    else if (mode == Mode::staged)
    {
        float totalWeight = 0.0f;
        for (int i = 0; i < stageCount; ++i)
        {
            const auto& rate = stageRates[(size_t) i];
            const float rateNorm = getNormalisedValue(rate, 0.5f);
            totalWeight += 0.04f + std::pow(1.0f - rateNorm, 2.15f) * 1.85f;
        }
        totalWeight = juce::jmax(0.001f, totalWeight);

        float x = left;
        float previousY = bottom;
        path.startNewSubPath(x, previousY);

        juce::Array<juce::Point<float>> stagePoints;
        stagePoints.add({ x, previousY });

        for (int i = 0; i < stageCount; ++i)
        {
            const auto& rate = stageRates[(size_t) i];
            const auto& level = stageLevels[(size_t) i];
            const float rateNorm = getNormalisedValue(rate, 0.5f);
            const float rateWeight = 0.04f + std::pow(1.0f - rateNorm, 2.15f) * 1.85f;
            const float stageW = width * (rateWeight / totalWeight);
            const float targetY = bottom - getNormalisedValue(level, 0.0f) * height;

            x = juce::jmin(right, x + stageW);
            path.lineTo(x, targetY);
            previousY = targetY;
            stagePoints.add({ x, targetY });
        }

        if (x < right)
        {
            path.lineTo(right, previousY);
            stagePoints.add({ right, previousY });
        }

        g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(8.0f).withStyle("Bold")));
        for (int i = 1; i < stagePoints.size(); ++i)
        {
            const auto& point = stagePoints.getReference(i);
            g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM).withAlpha(0.26f));
            g.drawLine(point.x, top, point.x, bottom, 0.9f);
            g.drawLine(left, point.y, right, point.y, 0.6f);

            g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM).withAlpha(0.85f));
            g.drawText("S" + juce::String(i),
                       juce::Rectangle<int>((int) point.x - 11, (int) top - 1, 22, 10),
                       juce::Justification::centred, false);
        }

        const auto loopLabel = getBindingLabel(loopMode);
        status = juce::String(stageCount) + " stages";
        if (loopLabel.isNotEmpty())
            status += "   loop " + loopLabel.toLowerCase();
    }

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(9.5f)));
    g.drawText(status, statusArea, juce::Justification::centredLeft, true);

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT_DIM).withAlpha(0.35f));
    g.strokePath(path, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    g.strokePath(path, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Node markers make the envelope feel more like a plotted response graph.
    const auto nodes = buildNodePoints();

    for (int i = 0; i < nodes.size(); ++i)
    {
        const auto& node = nodes.getReference(i);
        const bool active = (i == activeHandleIndex);
        const bool stagedNode = (mode == Mode::staged && i > 0);
        const float nodeRadius = 3.6f;

        if (active)
        {
            g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(stagedNode ? 0.18f : 0.14f));
            g.fillEllipse(node.x - nodeRadius - (stagedNode ? 4.0f : 5.0f),
                          node.y - nodeRadius - (stagedNode ? 4.0f : 5.0f),
                          (nodeRadius + (stagedNode ? 4.0f : 5.0f)) * 2.0f,
                          (nodeRadius + (stagedNode ? 4.0f : 5.0f)) * 2.0f);
        }

        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK));
        g.fillEllipse(node.x - nodeRadius, node.y - nodeRadius,
                      nodeRadius * 2.0f, nodeRadius * 2.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
        g.drawEllipse(node.x - nodeRadius, node.y - nodeRadius,
                      nodeRadius * 2.0f, nodeRadius * 2.0f, active ? 1.6f : 1.2f);
        if (active)
        {
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.drawEllipse(node.x - nodeRadius - 1.8f, node.y - nodeRadius - 1.8f,
                          nodeRadius * 2.0f + 3.6f, nodeRadius * 2.0f + 3.6f, 1.0f);
        }
    }
}

// ============================================================================
// SectionBlock
// ============================================================================
int SectionBlock::bestCols(int n)
{
    if (n <= 5)  return n;           // 1–5: single row
    if (n <= 9)  return (n + 1) / 2; // 6–9: two even rows
    if (n <= 16) return (n + 2) / 3; // 10–16: three rows
    return (n + 3) / 4;              // 17+: four rows
}

SectionBlock::SectionBlock(const juce::String& sectionTitle,
                           const std::vector<ParameterDef>& defs)
    : title(sectionTitle)
    , numCols(bestCols(static_cast<int>(defs.size())))
{
    if (sectionTitle.startsWithIgnoreCase("LFO"))
    {
        auto preview = std::make_unique<LFOScopePreview>(defs);
        if (preview->isConfigured())
        {
            lfoScope = std::move(preview);
            addAndMakeVisible(*lfoScope);
        }
    }
    else
    {
        auto preview = std::make_unique<EnvelopePreview>(defs);
        if (preview->isConfigured())
        {
            preview->onParameterChanged = [this](int pid, int val)
            {
                updateParameter(pid, val);
                if (onChanged)
                    onChanged(pid, val);
            };
            envelopePreview = std::move(preview);
            addAndMakeVisible(*envelopePreview);
        }
    }

    for (const auto& def : defs)
    {
        auto* ctrl = controls.add(new ParameterControl(def));
        ctrl->onChanged = [this](int pid, int val)
        {
            if (lfoScope)
                lfoScope->updateParameter(pid, val);
            if (envelopePreview)
                envelopePreview->updateParameter(pid, val);
            if (onChanged) onChanged(pid, val);
        };
        ctrl->onLearnClicked = [this](int pid)
        {
            if (onLearnClicked) onLearnClicked(pid);
        };
        controlMap[def.id] = ctrl;
        addAndMakeVisible(ctrl);
    }

    // Position controls now (size is fixed)
    resized();
}

int SectionBlock::preferredWidth() const
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    const int gaps = juce::jmax(0, numCols - 1) * kControlTileGap;
    return numCols * metrics.controlW + gaps + 2 * metrics.sectionPad;
}

int SectionBlock::preferredHeight() const
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    const int rows = (controls.size() + numCols - 1) / numCols;
    const int previewH = lfoScope ? metrics.lfoPreviewH
                                  : envelopePreview ? metrics.envelopePreviewH
                                                    : 0;
    const int scopeH = previewH > 0 ? (previewH + metrics.sectionPad) : 0;
    const int gaps = juce::jmax(0, rows - 1) * kControlTileGap;
    return metrics.sectionHeaderH + scopeH + rows * metrics.controlH + gaps
         + metrics.sectionPad + CARD_SHADOW_BOTTOM_BLEED;
}

void SectionBlock::resized()
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    const int previewH = lfoScope ? metrics.lfoPreviewH
                                  : envelopePreview ? metrics.envelopePreviewH
                                                    : 0;
    if (lfoScope)
        lfoScope->setBounds(metrics.sectionPad, metrics.sectionHeaderH + 6,
                            getWidth() - metrics.sectionPad * 2, metrics.lfoPreviewH);
    else if (envelopePreview)
        envelopePreview->setBounds(metrics.sectionPad, metrics.sectionHeaderH + 6,
                                   getWidth() - metrics.sectionPad * 2, metrics.envelopePreviewH);

    const int controlsY = metrics.sectionHeaderH + (previewH > 0 ? previewH + metrics.sectionPad : 0);
    for (int i = 0; i < controls.size(); ++i)
    {
        const int col = i % numCols;
        const int row = i / numCols;
        controls[i]->setBounds(metrics.sectionPad + col * (metrics.controlW + kControlTileGap),
                               controlsY + row * (metrics.controlH + kControlTileGap),
                               metrics.controlW,
                               metrics.controlH);
    }
}

void SectionBlock::updateParameter(int paramId, int value)
{
    auto it = controlMap.find(paramId);
    if (it != controlMap.end())
        it->second->setValue(value, false);
    if (lfoScope)
        lfoScope->updateParameter(paramId, value);
    if (envelopePreview)
        envelopePreview->updateParameter(paramId, value);
}

void SectionBlock::setControlsEnabled(bool enabled)
{
    for (auto* ctrl : controls)
        ctrl->setEnabled(enabled);
}

void SectionBlock::setLearnMode(bool active)
{
    if (learnModeActive == active)
        return;

    learnModeActive = active;
    for (auto* ctrl : controls)
        ctrl->setLearnMode(active);
    repaint();
}

void SectionBlock::setMidiMappings(const std::map<int,int>& paramToCC)
{
    for (auto* ctrl : controls)
    {
        auto it = paramToCC.find(ctrl->getParamId());
        ctrl->setAssignedCC(it != paramToCC.end() ? it->second : -1);
    }
}

void SectionBlock::paint(juce::Graphics& g)
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    constexpr float cardInsetTop = 3.0f;
    constexpr float cardInsetSide = 3.0f;
    constexpr float cardInsetBottom = 3.0f;

    // Asymmetric inset: sides are kept tight so adjacent cards sit closer together,
    // while the extra bottom bleed still leaves room for the elevated shadow.
    // the drop shadows have room to render without being clipped by the component edge.
    // Asymmetric inset: top/sides use a small trim, bottom uses trim + CARD_SHADOW_BOTTOM_BLEED so
    // the drop shadows have room to render without being clipped by the component edge.
    const auto lb = getLocalBounds().toFloat();
    const auto cardBounds = lb.withTrimmedTop(cardInsetTop)
                              .withTrimmedLeft(cardInsetSide)
                              .withTrimmedRight(cardInsetSide)
                              .withTrimmedBottom(cardInsetBottom + CARD_SHADOW_BOTTOM_BLEED);

    // Material elevation — ambient shadow (wide, soft) + key shadow (tight, offset)
    juce::Path cardShape;
    cardShape.addRoundedRectangle(cardBounds, 12.0f);
    if (learnModeActive)
        juce::DropShadow(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.18f), 28, { 0, 0 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(learnModeActive ? 0.28f : 0.22f), 24, { 0, 2 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(learnModeActive ? 0.5f : 0.42f), 10, { 0, 8 }).drawForPath(g, cardShape);

    // Card surface — slightly elevated from background, no border
    const auto& th = PatchBaseLookAndFeel::activeTheme;
    g.setColour(PatchBaseLookAndFeel::debugLayerOverlayEnabled()
                    ? PatchBaseLookAndFeel::getDebugLayerColour(PatchBaseLookAndFeel::DebugLayer::controlGroupCard)
                    : juce::Colour(th.cardSurface).brighter(learnModeActive ? 0.10f : 0.0f));
    g.fillRoundedRectangle(cardBounds, 12.0f);

    // Top-edge specular highlight (simulates light hitting the raised surface)
    g.setColour(juce::Colour(0xFFFFFFFF).withAlpha(learnModeActive ? 0.09f : 0.05f));
    g.drawLine(cardBounds.getX() + 14.0f, cardBounds.getY() + 0.75f,
               cardBounds.getRight() - 14.0f, cardBounds.getY() + 0.75f, 1.0f);

    // Title — accent coloured, clean, no divider line
    const auto titleBounds = juce::Rectangle<int>((int)cardBounds.getX() + metrics.sectionPad,
                                                  (int)cardBounds.getY(),
                                                  (int)cardBounds.getWidth() - metrics.sectionPad * 2,
                                                  metrics.sectionHeaderH);
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(13.5f).withStyle("Bold")));
    g.setColour(juce::Colours::black.withAlpha(0.38f));
    g.drawText(title.toUpperCase(), titleBounds.translated(0, 1),
               juce::Justification::centredLeft, true);
    g.setColour(learnModeActive
                    ? juce::Colour(PatchBaseLookAndFeel::COL_TEXT)
                    : juce::Colour(th.cardTitle));
    g.drawText(title.toUpperCase(), titleBounds,
               juce::Justification::centredLeft, true);

    if (learnModeActive)
    {
        const float badgeW = 42.0f;
        const auto badge = juce::Rectangle<float>(cardBounds.getRight() - badgeW - 12.0f,
                                                  cardBounds.getY() + 8.0f,
                                                  badgeW, 16.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.18f));
        g.fillRoundedRectangle(badge, 8.0f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
        g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("learn", badge.toNearestInt(), juce::Justification::centred, true);
    }

    PatchBaseLookAndFeel::drawDebugLayerLabel(g, cardBounds, PatchBaseLookAndFeel::DebugLayer::controlGroupCard, true);
}

// ============================================================================
// SynthPageComponent
// ============================================================================
void SynthPageComponent::setSections(
    const std::vector<std::pair<juce::String, std::vector<ParameterDef>>>& sections)
{
    blocks.clear();
    paramToBlock.clear();

    for (const auto& [sectionName, defs] : sections)
    {
        if (defs.empty()) continue;

        auto* block = blocks.add(new SectionBlock(sectionName, defs));
        block->onChanged = [this](int pid, int val)
        {
            if (onChanged) onChanged(pid, val);
        };
        block->onLearnClicked = [this](int pid)
        {
            if (onLearnClicked) onLearnClicked(pid);
        };
        for (const auto& def : defs)
            paramToBlock[def.id] = block;
        addAndMakeVisible(block);
    }

    // Blocks are created; actual layout happens in resized() once we have a width.
    // Give ourselves a provisional size so the Viewport has something to work with.
    setSize(900, 200);
}

// Wrapping flow layout — called whenever our width changes.
void SynthPageComponent::resized()
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    const int leadingPad = getPageLeadingPad(metrics);
    const int trailingPad = getPageTrailingPad(metrics);
    const int topPad = getPageTopPad(metrics);
    const int bottomPad = getPageBottomPad(metrics);
    const int availW = getWidth() - leadingPad - trailingPad;
    if (availW <= 0 || blocks.isEmpty()) return;

    int x = leadingPad;
    int y = topPad;
    int rowH = 0;

    for (auto* block : blocks)
    {
        const int bw = block->preferredWidth();
        const int bh = block->preferredHeight();

        // Wrap to next row when the block won't fit — but always place at
        // least one block per row to prevent infinite loops on narrow windows.
        if (x > leadingPad && x + bw > getWidth() - trailingPad)
        {
            x = leadingPad;
            y += rowH + BLOCK_GAP_Y;
            rowH = 0;
        }

        block->setBounds(x, y, bw, bh);
        x += bw + BLOCK_GAP_X;
        rowH = juce::jmax(rowH, bh);
    }

    const int neededH = y + rowH + bottomPad;
    if (neededH != getHeight())
        setSize(getWidth(), neededH);   // viewport will pick up the new height
}

void SynthPageComponent::updateParameter(int paramId, int value)
{
    auto it = paramToBlock.find(paramId);
    if (it != paramToBlock.end())
        it->second->updateParameter(paramId, value);
}

void SynthPageComponent::setControlsEnabled(bool enabled)
{
    for (auto* block : blocks)
        block->setControlsEnabled(enabled);
}

void SynthPageComponent::setLearnMode(bool active)
{
    for (auto* block : blocks)
        block->setLearnMode(active);
}

void SynthPageComponent::setMidiMappings(const std::map<int,int>& paramToCC)
{
    for (auto* block : blocks)
        block->setMidiMappings(paramToCC);
}

juce::Rectangle<int> SynthPageComponent::getPreferredUnwrappedBounds() const
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    int width = getPageLeadingPad(metrics) + getPageTrailingPad(metrics);
    int height = getPageTopPad(metrics) + getPageBottomPad(metrics);

    for (auto* block : blocks)
    {
        width += block->preferredWidth();
        height = juce::jmax(height, block->preferredHeight() + getPageTopPad(metrics) + getPageBottomPad(metrics));
    }

    if (blocks.size() > 1)
        width += (blocks.size() - 1) * BLOCK_GAP_X;

    return { width, height };
}

juce::Rectangle<int> SynthPageComponent::getLayoutBoundsForWidth(int pageWidth) const
{
    const auto metrics = getCurrentControlCardLayoutMetrics();
    const int leadingPad = getPageLeadingPad(metrics);
    const int trailingPad = getPageTrailingPad(metrics);
    const int topPad = getPageTopPad(metrics);
    const int bottomPad = getPageBottomPad(metrics);
    const int availW = juce::jmax(1, pageWidth - leadingPad - trailingPad);

    int x = leadingPad;
    int y = topPad;
    int rowH = 0;
    juce::Rectangle<int> unionBounds;

    for (auto* block : blocks)
    {
        const int bw = block->preferredWidth();
        const int bh = block->preferredHeight();

        if (x > leadingPad && x + bw > pageWidth - trailingPad)
        {
            x = leadingPad;
            y += rowH + BLOCK_GAP_Y;
            rowH = 0;
        }

        const juce::Rectangle<int> blockBounds(x, y, bw, bh);
        unionBounds = unionBounds.getUnion(blockBounds);
        x += bw + BLOCK_GAP_X;
        rowH = juce::jmax(rowH, bh);
    }

    if (unionBounds.isEmpty())
        return { 0, 0, leadingPad + trailingPad, topPad + bottomPad };

    return { 0, 0,
             unionBounds.getWidth() + leadingPad + trailingPad,
             unionBounds.getHeight() + topPad + bottomPad };
}

juce::Rectangle<int> SynthPageComponent::getCurrentLayoutBounds() const
{
    return getLayoutBoundsForWidth(getWidth());
}

void SynthPageComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(PatchBaseLookAndFeel::debugLayerOverlayEnabled()
                    ? PatchBaseLookAndFeel::getDebugLayerColour(PatchBaseLookAndFeel::DebugLayer::pageBackground)
                    : juce::Colour(PatchBaseLookAndFeel::activeTheme.pageBg));
    g.fillRoundedRectangle(bounds, 10.0f);
    PatchBaseLookAndFeel::drawDebugLayerLabel(g, bounds, PatchBaseLookAndFeel::DebugLayer::pageBackground);
}

// ============================================================================
// ParameterPanel
// ============================================================================
ParameterPanel::ParameterPanel()
{
    emptyLabel.setText("select a synth and connect to begin.",
                       juce::dontSendNotification);
    emptyLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(14.0f)));
    emptyLabel.setJustificationType(juce::Justification::centred);
    emptyLabel.setColour(juce::Label::textColourId,
                         juce::Colour(PatchBaseLookAndFeel::COL_TEXT_DIM));
    addAndMakeVisible(emptyLabel);

    cardSizeCombo.addItem("XS", comboIdForPreset(ControlCardSizePreset::extraSmall));
    cardSizeCombo.addItem("S",  comboIdForPreset(ControlCardSizePreset::small));
    cardSizeCombo.addItem("M",  comboIdForPreset(ControlCardSizePreset::medium));
    cardSizeCombo.addItem("L",  comboIdForPreset(ControlCardSizePreset::large));
    cardSizeCombo.addItem("XL", comboIdForPreset(ControlCardSizePreset::extraLarge));
    cardSizeCombo.setTooltip("control group card size");
    cardSizeCombo.setSelectedId(comboIdForPreset(ControlCardSizePreset::medium), juce::dontSendNotification);
    cardSizeCombo.onChange = [this]()
    {
        applyCardSizePreset(presetFromComboId(cardSizeCombo.getSelectedId()));
    };
    addAndMakeVisible(cardSizeCombo);

    fitButton.setButtonText("fit");
    fitButton.setTooltip("resize window to fit all controls");
    fitButton.onClick = [this]()
    {
        if (onRequestFitWindow)
            onRequestFitWindow();
    };
    addAndMakeVisible(fitButton);
}

void ParameterPanel::rebuildForProfile(SynthProfile* profile)
{
    tabs.reset();
    viewports.clear();
    pages.clear();
    paramToPage.clear();
    activeLearnPageIndex = -1;

    if (profile == nullptr)
    {
        emptyLabel.setVisible(true);
        resized();
        return;
    }

    emptyLabel.setVisible(false);

    auto parameterTabs = std::make_unique<ParameterTabbedComponent>(juce::TabbedButtonBar::TabsAtTop);
    parameterTabs->onCurrentTabChanged = [this](int newCurrentTabIndex, const juce::String&)
    {
        syncVisiblePageLearnMode(newCurrentTabIndex);
    };
    tabs = std::move(parameterTabs);
    tabs->setTabBarDepth(32);
    tabs->setOutline(0);
    tabs->setIndent(8);
    tabs->setColour(juce::TabbedComponent::backgroundColourId,
                    juce::Colours::transparentBlack);
    addAndMakeVisible(*tabs);

    // Build a lookup of section name -> ParameterDef list
    std::map<juce::String, std::vector<ParameterDef>> sectionMap;
    for (const auto& p : profile->getParameters())
        sectionMap[p.section].push_back(p);

    for (const auto& pageDef : profile->getPages())
    {
        auto* page = pages.add(new SynthPageComponent());
        auto* vp   = viewports.add(new juce::Viewport());

        page->onChanged = [this](int pid, int val)
        {
            if (onParameterChanged) onParameterChanged(pid, val);
        };
        page->onLearnClicked = [this](int pid)
        {
            if (onLearnClicked) onLearnClicked(pid);
        };

        // Collect the sections that belong on this page
        std::vector<std::pair<juce::String, std::vector<ParameterDef>>> pageSections;
        for (const auto& sectionName : pageDef.sections)
        {
            auto it = sectionMap.find(sectionName);
            if (it != sectionMap.end())
            {
                pageSections.push_back({ sectionName, it->second });
                for (const auto& def : it->second)
                    paramToPage[def.id] = page;
            }
        }

        page->setSections(pageSections);
        // Apply enabled state AFTER setSections() so the controls actually exist.
        page->setControlsEnabled(controlsEnabled);

        page->setOpaque(false);
        vp->setViewedComponent(page, false);
        vp->setScrollBarsShown(true, false);  // vertical only; we wrap horizontally
        vp->setOpaque(false);

        tabs->addTab(pageDef.name,
                     juce::Colours::transparentBlack,
                     vp, false);
    }

    cardSizeCombo.toFront(false);
    fitButton.toFront(false);
    resized();
    syncVisiblePageLearnMode();
}

void ParameterPanel::updateParameter(int paramId, int value)
{
    auto it = paramToPage.find(paramId);
    if (it != paramToPage.end())
        it->second->updateParameter(paramId, value);
}

void ParameterPanel::updateParameters(const std::map<int, int>& values)
{
    for (const auto& [id, val] : values)
        updateParameter(id, val);
}

void ParameterPanel::setControlsEnabled(bool enabled)
{
    controlsEnabled = enabled;
    for (auto* page : pages)
        page->setControlsEnabled(enabled);
    repaint();
}

void ParameterPanel::setLearnMode(bool active)
{
    if (learnModeActive == active)
        return;

    learnModeActive = active;
    syncVisiblePageLearnMode();
}

void ParameterPanel::setMidiMappings(const std::map<int,int>& paramToCC)
{
    for (auto* page : pages)
        page->setMidiMappings(paramToCC);
}

juce::Rectangle<int> ParameterPanel::getPreferredContentBounds(int maxPanelWidth,
                                                               int maxPanelHeight) const
{
    if (pages.isEmpty())
        return getLocalBounds();

    constexpr int panelSideChrome = 44;
    constexpr int panelVerticalChrome = 48;
    constexpr int visualShadowBleedX = 18;
    constexpr int visualShadowBleedY = 18;
    const int selectedIndex = tabs != nullptr ? tabs->getCurrentTabIndex() : 0;
    auto* page = pages[juce::jlimit(0, juce::jmax(0, pages.size() - 1), selectedIndex)];
    if (page == nullptr)
        return getLocalBounds();

    auto bestBounds = page->getCurrentLayoutBounds();

    if (maxPanelWidth > 0)
    {
        const int maxPageWidth = juce::jmax(1, maxPanelWidth - panelSideChrome);
        const int minPageWidth = juce::jmax(1, page->getLayoutBoundsForWidth(1).getWidth());
        const int maxContentHeight = maxPanelHeight > 0
            ? juce::jmax(1, maxPanelHeight - panelVerticalChrome)
            : 0;

        juce::Rectangle<int> bestFitCandidate;
        int bestFitPageWidth = 0;
        bool haveFitCandidate = false;

        juce::Rectangle<int> bestFallbackCandidate;
        int bestFallbackPageWidth = 0;
        bool haveFallbackCandidate = false;

        for (int candidatePageWidth = minPageWidth; candidatePageWidth <= maxPageWidth; ++candidatePageWidth)
        {
            const auto layoutBounds = page->getLayoutBoundsForWidth(candidatePageWidth);
            const bool fitsHeight = (maxContentHeight <= 0 || layoutBounds.getHeight() <= maxContentHeight);

            if (fitsHeight)
            {
                if (!haveFitCandidate
                    || candidatePageWidth < bestFitPageWidth
                    || (candidatePageWidth == bestFitPageWidth
                        && layoutBounds.getHeight() < bestFitCandidate.getHeight()))
                {
                    bestFitCandidate = layoutBounds;
                    bestFitPageWidth = candidatePageWidth;
                    haveFitCandidate = true;
                }
            }
            else if (!haveFallbackCandidate
                     || layoutBounds.getHeight() < bestFallbackCandidate.getHeight()
                     || (layoutBounds.getHeight() == bestFallbackCandidate.getHeight()
                         && candidatePageWidth < bestFallbackPageWidth))
            {
                bestFallbackCandidate = layoutBounds;
                bestFallbackPageWidth = candidatePageWidth;
                haveFallbackCandidate = true;
            }
        }

        if (haveFitCandidate)
        {
            bestBounds = bestFitCandidate;
        }
        else if (haveFallbackCandidate)
        {
            bestBounds = bestFallbackCandidate;
        }
    }

    const auto visualBounds = bestBounds.expanded(visualShadowBleedX, visualShadowBleedY);
    return { visualBounds.getWidth() + panelSideChrome,
             visualBounds.getHeight() + panelVerticalChrome };
}

void ParameterPanel::syncVisiblePageLearnMode(int newTabIndex)
{
    if (pages.isEmpty())
    {
        activeLearnPageIndex = -1;
        return;
    }

    const int selectedIndex = juce::jlimit(0, juce::jmax(0, pages.size() - 1),
                                           newTabIndex >= 0
                                               ? newTabIndex
                                               : (tabs != nullptr ? tabs->getCurrentTabIndex() : 0));

    if (!learnModeActive)
    {
        if (activeLearnPageIndex >= 0 && activeLearnPageIndex < pages.size())
            pages[activeLearnPageIndex]->setLearnMode(false);
        activeLearnPageIndex = -1;
        return;
    }

    if (activeLearnPageIndex >= 0 && activeLearnPageIndex < pages.size()
        && activeLearnPageIndex != selectedIndex)
    {
        pages[activeLearnPageIndex]->setLearnMode(false);
    }

    activeLearnPageIndex = selectedIndex;
    pages[selectedIndex]->setLearnMode(true);
}

void ParameterPanel::applyCardSizePreset(ControlCardSizePreset preset)
{
    gControlCardSizePreset = preset;

    for (auto* page : pages)
        page->resized();

    resized();
    repaint();
}

int ParameterPanel::comboIdForPreset(ControlCardSizePreset preset)
{
    switch (preset)
    {
        case ControlCardSizePreset::extraSmall: return 1;
        case ControlCardSizePreset::small:      return 2;
        case ControlCardSizePreset::medium:     return 3;
        case ControlCardSizePreset::large:      return 4;
        case ControlCardSizePreset::extraLarge: return 5;
    }

    return 3;
}

ControlCardSizePreset ParameterPanel::presetFromComboId(int comboId)
{
    switch (comboId)
    {
        case 1:  return ControlCardSizePreset::extraSmall;
        case 2:  return ControlCardSizePreset::small;
        case 4:  return ControlCardSizePreset::large;
        case 5:  return ControlCardSizePreset::extraLarge;
        case 3:
        default: return ControlCardSizePreset::medium;
    }
}

void ParameterPanel::resized()
{
    if (tabs)
    {
        auto bounds = getLocalBounds().reduced(8, 8);
        auto toolsRow = bounds.removeFromTop(32);
        auto fitBounds = toolsRow.removeFromRight(54).reduced(4, 3);
        auto comboBounds = toolsRow.removeFromRight(80).reduced(4, 3);
        cardSizeCombo.setBounds(comboBounds);
        fitButton.setBounds(fitBounds);
        cardSizeCombo.setVisible(true);
        fitButton.setVisible(true);
        tabs->setBounds(getLocalBounds().reduced(8, 8));
        cardSizeCombo.toFront(false);
        fitButton.toFront(false);

        // Push the actual visible width to each page instead of reserving a
        // fixed fake scrollbar gutter. This lets the cards use real space when
        // the viewport has room and makes fit calculations more accurate.
        for (int i = 0; i < pages.size(); ++i)
        {
            auto* page = pages[i];
            auto* viewport = viewports[i];
            const int fallbackWidth = juce::jmax(1, tabs->getWidth() - 28);
            const int pageW = juce::jmax(1, viewport != nullptr
                                            ? juce::jmax(viewport->getMaximumVisibleWidth(),
                                                         viewport->getViewArea().getWidth())
                                            : fallbackWidth);

            if (page->getWidth() != pageW)
                page->setSize(pageW, page->getHeight()); // triggers page->resized()
            else
                page->resized();
        }
    }
    else
    {
        cardSizeCombo.setVisible(true);
        fitButton.setVisible(true);
        auto toolsRow = getLocalBounds().reduced(12, 12).removeFromTop(26);
        fitButton.setBounds(toolsRow.removeFromRight(50));
        cardSizeCombo.setBounds(toolsRow.removeFromRight(72));
        emptyLabel.setBounds(getLocalBounds().reduced(8, 8));
    }
}

void ParameterPanel::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
    g.setColour(PatchBaseLookAndFeel::debugLayerOverlayEnabled()
                    ? PatchBaseLookAndFeel::getDebugLayerColour(PatchBaseLookAndFeel::DebugLayer::parameterPanelFrame)
                    : juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK));
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);
    PatchBaseLookAndFeel::drawDebugLayerLabel(g, bounds, PatchBaseLookAndFeel::DebugLayer::parameterPanelFrame);
}
