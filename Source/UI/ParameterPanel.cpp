#include "ParameterPanel.h"
#include "PatchBaseLookAndFeel.h"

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

        valueLabel.setText(discreteLabels[discreteValue], juce::dontSendNotification);
        valueLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(10.5f).withStyle("Bold")));
        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setColour(juce::Label::textColourId,
                             juce::Colour(PatchBaseLookAndFeel::COL_TEXT));
        addAndMakeVisible(valueLabel);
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
        valueLabel.setText(discreteLabels[discreteValue], juce::dontSendNotification);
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
        valueLabel.setBounds(b.removeFromBottom(16));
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
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    const bool comboStyle = (comboBox != nullptr);
    const float outerRadius = comboStyle ? 9.0f : 7.0f;
    const auto alpha = isEnabled() ? 1.0f : 0.4f;
    const auto tileSurface = juce::Colour(PatchBaseLookAndFeel::COL_PANEL).brighter(0.08f).withAlpha(alpha);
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
            .withCentre({ plate.getRight() + 12.0f, plate.getCentreY() });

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

        valueLabel.setColour(juce::Label::textColourId,
                             juce::Colour(isOn ? PatchBaseLookAndFeel::activeTheme.arcAccent
                                               : PatchBaseLookAndFeel::COL_TEXT_DIM));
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
            startTimerHz(36);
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
    const double nowSeconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float cyclesAcross = 0.35f + rateNorm * 2.4f;
    const float sweepPhase = std::fmod((float) (nowSeconds * (0.06 + rateNorm * 0.28)), 1.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        const float xNorm = (float)i / (float)(numSamples - 1);
        const float x = plot.getX() + xNorm * width;
        const float cyclePhase = xNorm * juce::MathConstants<float>::twoPi * cyclesAcross;
        const float sample = sampleWave(waveIndex, cyclePhase);

        // Delay preview: slower fade-in means the modulation ramps up later.
        const float rampSpan = 0.08f + delayNorm * 0.72f;
        const float envelope = juce::jlimit(0.0f, 1.0f, xNorm / rampSpan);
        const float y = plot.getCentreY() - sample * envelope * (height * 0.38f);

        if (i == 0) path.startNewSubPath(x, y);
        else        path.lineTo(x, y);
    }

    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT_DIM).withAlpha(0.35f));
    g.strokePath(path, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
    g.strokePath(path, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float sweepX = plot.getX() + sweepPhase * width;
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.10f));
    g.fillRoundedRectangle(juce::Rectangle<float>(sweepX - 6.0f, plot.getY(), 12.0f, plot.getHeight()), 4.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.42f));
    g.drawLine(sweepX, plot.getY(), sweepX, plot.getBottom(), 1.0f);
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
    if (!name.startsWithIgnoreCase("stage ") || !name.endsWithIgnoreCase(suffix))
        return -1;

    auto middle = name.fromFirstOccurrenceOf("stage ", false, false)
                     .upToLastOccurrenceOf(" " + suffix, false, false)
                     .trim();
    return middle.getIntValue() - 1;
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

        const float attackW = width * (0.10f + attackNorm * 0.22f);
        const float decayW = width * (0.10f + decayNorm * 0.18f);
        const float releaseW = width * (0.10f + releaseNorm * 0.22f);
        const float sustainW = juce::jmax(width * 0.12f, width - attackW - decayW - releaseW);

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
            totalWeight += 0.55f + (1.0f - getNormalisedValue(rate, 0.5f)) * 1.25f;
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
            const float rateWeight = 0.55f + (1.0f - getNormalisedValue(rate, 0.5f)) * 1.25f;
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
    juce::Path::Iterator it(path);
    juce::Array<juce::Point<float>> nodes;
    while (it.next())
    {
        if (it.elementType == juce::Path::Iterator::PathElementType::startNewSubPath
            || it.elementType == juce::Path::Iterator::PathElementType::lineTo)
            nodes.add({ it.x1, it.y1 });
    }

    for (const auto& node : nodes)
    {
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK));
        g.fillEllipse(node.x - 3.6f, node.y - 3.6f, 7.2f, 7.2f);
        g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT));
        g.drawEllipse(node.x - 3.6f, node.y - 3.6f, 7.2f, 7.2f, 1.2f);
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
    return numCols * ParameterControl::CTRL_W + 2 * PAD;
}

int SectionBlock::preferredHeight() const
{
    const int rows = (controls.size() + numCols - 1) / numCols;
    const int previewH = lfoScope ? LFOScopePreview::HEIGHT
                                  : envelopePreview ? EnvelopePreview::HEIGHT
                                                    : 0;
    const int scopeH = previewH > 0 ? (previewH + PAD) : 0;
    return HEADER_H + scopeH + rows * ParameterControl::CTRL_H + PAD;
}

void SectionBlock::resized()
{
    const int previewH = lfoScope ? LFOScopePreview::HEIGHT
                                  : envelopePreview ? EnvelopePreview::HEIGHT
                                                    : 0;
    if (lfoScope)
        lfoScope->setBounds(PAD, HEADER_H + 6,
                            getWidth() - PAD * 2, LFOScopePreview::HEIGHT);
    else if (envelopePreview)
        envelopePreview->setBounds(PAD, HEADER_H + 6,
                                   getWidth() - PAD * 2, EnvelopePreview::HEIGHT);

    const int controlsY = HEADER_H + (previewH > 0 ? previewH + PAD : 0);
    for (int i = 0; i < controls.size(); ++i)
    {
        const int col = i % numCols;
        const int row = i / numCols;
        controls[i]->setBounds(PAD + col * ParameterControl::CTRL_W,
                               controlsY + row * ParameterControl::CTRL_H,
                               ParameterControl::CTRL_W,
                               ParameterControl::CTRL_H);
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
    const auto cardBounds = getLocalBounds().toFloat().reduced(6.0f, 6.0f);

    // Material elevation — ambient shadow (wide, soft) + key shadow (tight, offset)
    juce::Path cardShape;
    cardShape.addRoundedRectangle(cardBounds, 12.0f);
    if (learnModeActive)
        juce::DropShadow(juce::Colour(PatchBaseLookAndFeel::COL_ACCENT).withAlpha(0.18f), 28, { 0, 0 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(learnModeActive ? 0.28f : 0.22f), 24, { 0, 2 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(learnModeActive ? 0.5f : 0.42f), 10, { 0, 8 }).drawForPath(g, cardShape);

    // Card surface — slightly elevated from background, no border
    const auto& th = PatchBaseLookAndFeel::activeTheme;
    g.setColour(juce::Colour(th.cardSurface).brighter(learnModeActive ? 0.10f : 0.0f));
    g.fillRoundedRectangle(cardBounds, 12.0f);

    // Top-edge specular highlight (simulates light hitting the raised surface)
    g.setColour(juce::Colour(0xFFFFFFFF).withAlpha(learnModeActive ? 0.09f : 0.05f));
    g.drawLine(cardBounds.getX() + 14.0f, cardBounds.getY() + 0.75f,
               cardBounds.getRight() - 14.0f, cardBounds.getY() + 0.75f, 1.0f);

    // Title — accent coloured, clean, no divider line
    g.setColour(learnModeActive
                    ? juce::Colour(PatchBaseLookAndFeel::COL_TEXT)
                    : juce::Colour(th.cardTitle));
    g.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(13.5f).withStyle("Bold")));
    g.drawText(title.toUpperCase(),
               (int)cardBounds.getX() + PAD, (int)cardBounds.getY(),
               (int)cardBounds.getWidth() - PAD * 2, HEADER_H,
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
    const int availW = getWidth() - 2 * PAGE_PAD;
    if (availW <= 0 || blocks.isEmpty()) return;

    int x = PAGE_PAD;
    int y = PAGE_PAD;
    int rowH = 0;

    for (auto* block : blocks)
    {
        const int bw = block->preferredWidth();
        const int bh = block->preferredHeight();

        // Wrap to next row when the block won't fit — but always place at
        // least one block per row to prevent infinite loops on narrow windows.
        if (x > PAGE_PAD && x + bw > PAGE_PAD + availW)
        {
            x = PAGE_PAD;
            y += rowH + BLOCK_GAP;
            rowH = 0;
        }

        block->setBounds(x, y, bw, bh);
        x += bw + BLOCK_GAP;
        rowH = juce::jmax(rowH, bh);
    }

    const int neededH = y + rowH + PAGE_PAD;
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

void SynthPageComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(PatchBaseLookAndFeel::activeTheme.pageBg));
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
}

void ParameterPanel::rebuildForProfile(SynthProfile* profile)
{
    tabs.reset();
    viewports.clear();
    pages.clear();
    paramToPage.clear();

    if (profile == nullptr)
    {
        emptyLabel.setVisible(true);
        resized();
        return;
    }

    emptyLabel.setVisible(false);

    tabs = std::make_unique<juce::TabbedComponent>(juce::TabbedButtonBar::TabsAtTop);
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

    resized();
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
    for (auto* page : pages)
        page->setLearnMode(active);
}

void ParameterPanel::setMidiMappings(const std::map<int,int>& paramToCC)
{
    for (auto* page : pages)
        page->setMidiMappings(paramToCC);
}

void ParameterPanel::resized()
{
    if (tabs)
    {
        auto bounds = getLocalBounds().reduced(8, 8);
        tabs->setBounds(bounds);

        // Push the correct width to every page — not just the active tab —
        // so that all tabs reflow before the user switches to them.
        // Subtract a small margin for the vertical scrollbar.
        const int pageW = juce::jmax(1, tabs->getWidth() - 28);
        for (auto* page : pages)
            if (page->getWidth() != pageW)
                page->setSize(pageW, page->getHeight()); // triggers page->resized()
    }
    else
    {
        emptyLabel.setBounds(getLocalBounds());
    }
}

void ParameterPanel::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK));
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);
}
