#pragma once

#include <BinaryData.h>
#include <JuceHeader.h>

// ----------------------------------------------------------------------------
// PatchBaseLookAndFeel
// Restrained dark aesthetic with lower-case UI chrome and compact geometry.
// ----------------------------------------------------------------------------
class PatchBaseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum class WaveIconKind
    {
        none,
        sine,
        triangle,
        sawDown,
        sawUp,
        square
    };

    // ── Per-synth theme (affects parameter area only) ─────────────────────────
    struct SynthTheme
    {
        uint32_t pageBg;
        uint32_t cardSurface;
        uint32_t cardTitle;
        uint32_t cardDivider;
        uint32_t arcAccent;
        uint32_t arcTrack;
        uint32_t knobSkirt;
        uint32_t knobSkirtBevel;
        uint32_t knobFace;
        uint32_t knobFaceBevel;
        uint32_t knobIndicator;
    };

    static inline SynthTheme activeTheme {
        0xFF0E1012, 0xFF171A1E, 0xFFD1B385, 0xFF2D333A,
        0xFFD1B385, 0xFF39424A, 0xFF30373E, 0xFF505A63,
        0xFF1E2328, 0xFF4A5259, 0xFFEDE4D2
    };
    static inline juce::String activeSynthName;

    static void setThemeForSynth(const juce::String& synthName)
    {
        activeSynthName = synthName;

        if (synthName.containsIgnoreCase("Prophet"))
            activeTheme = { 0xFF0C0804, 0xFF16100A, 0xFFBFA558, 0xFF3D2A18,
                            0xFFB89040, 0xFF4A3820, 0xFF2E2010, 0xFF6A5838,
                            0xFF131008, 0xFF4A3A28, 0xFFEEE0A8 };
        else if (synthName.containsIgnoreCase("CZ"))
            activeTheme = { 0xFF090A0D, 0xFF14171C, 0xFF5FB8CC, 0xFF252C35,
                            0xFF44A8BC, 0xFF1E3040, 0xFF333A44, 0xFF5E6878,
                            0xFF181C22, 0xFF3A4250, 0xFFCCDDE8 };
        else if (synthName.containsIgnoreCase("JX") || synthName.containsIgnoreCase("kiwi"))
            // Darker near-black panel with brighter JX-3P-style blue and red
            // accents, plus a neutral divider tone instead of green.
            activeTheme = { 0xFF010203, 0xFF1A1C20, 0xFF58A8F4, 0xFF2B323A,
                            0xFFE33B30, 0xFF3A130D, 0xFF040506, 0xFF101A24,
                            0xFF020304, 0xFF0B121B, 0xFFF4F7FB };
        else if (synthName.containsIgnoreCase("DX"))
            activeTheme = { 0xFF110C09, 0xFF1A1410, 0xFF58B8A2, 0xFF3A2D21,
                            0xFF49B39C, 0xFF31463D, 0xFF2C2119, 0xFF594431,
                            0xFF17110D, 0xFF3D2F24, 0xFFDCEBDD };
        else
            activeTheme = { 0xFF0E1012, 0xFF171A1E, 0xFFD1B385, 0xFF2D333A,
                            0xFFD1B385, 0xFF39424A, 0xFF30373E, 0xFF505A63,
                            0xFF1E2328, 0xFF4A5259, 0xFFEDE4D2 };
    }

    static juce::Colour getComboSelectorBayColour(const juce::ComboBox& box, juce::Colour border)
    {
        if (box.isColourSpecified(juce::ComboBox::outlineColourId))
            return border;

        if (activeSynthName.containsIgnoreCase("JX") || activeSynthName.containsIgnoreCase("kiwi"))
            return juce::Colour(0xFF2FA64A);

        return juce::Colour(activeTheme.cardDivider).darker(0.08f);
    }

    static constexpr uint32_t COL_BG           = 0xFF0E1012;
    static constexpr uint32_t COL_PANEL        = 0xFF171A1E;
    static constexpr uint32_t COL_PANEL_DARK   = 0xFF111317;
    static constexpr uint32_t COL_ACCENT       = 0xFFD1B385;
    static constexpr uint32_t COL_ACCENT_DIM   = 0xFF242A31;
    static constexpr uint32_t COL_CONNECTED    = 0xFF72B88B;
    static constexpr uint32_t COL_DISCONNECTED = 0xFFB56F6D;
    static constexpr uint32_t COL_TEXT         = 0xFFF1ECE3;
    static constexpr uint32_t COL_TEXT_DIM     = 0xFFB5AEA4;
    static constexpr uint32_t COL_BORDER       = 0xFF2D333A;
    static constexpr uint32_t COL_KNOB_BODY    = 0xFF1D2126;
    static constexpr uint32_t COL_KNOB_RING    = 0xFF39424A;

    enum class DebugLayer
    {
        appShell,
        parameterPanelFrame,
        pageBackground,
        controlGroupCard,
        controlTile
    };

    static constexpr bool debugLayerOverlayEnabled() noexcept { return false; }

    static juce::Colour getDebugLayerColour(DebugLayer layer)
    {
        switch (layer)
        {
            case DebugLayer::appShell:            return juce::Colour(0xFFE53935);
            case DebugLayer::parameterPanelFrame: return juce::Colour(0xFFFF8F00);
            case DebugLayer::pageBackground:      return juce::Colour(0xFFFDD835);
            case DebugLayer::controlGroupCard:    return juce::Colour(0xFF43A047);
            case DebugLayer::controlTile:         return juce::Colour(0xFF1E88E5);
        }

        return juce::Colours::magenta;
    }

    static juce::String getDebugLayerName(DebugLayer layer)
    {
        switch (layer)
        {
            case DebugLayer::appShell:            return "L0 App Shell";
            case DebugLayer::parameterPanelFrame: return "L1 Parameter Panel Frame";
            case DebugLayer::pageBackground:      return "L2 Page Background";
            case DebugLayer::controlGroupCard:    return "L3 Control Group Card";
            case DebugLayer::controlTile:         return "L4 Control Tile";
        }

        return "Layer";
    }

    static void drawDebugLayerLabel(juce::Graphics& g,
                                    juce::Rectangle<float> area,
                                    DebugLayer layer,
                                    bool alignRight = false)
    {
        if (!debugLayerOverlayEnabled())
            return;

        constexpr float tagHeight = 18.0f;
        constexpr float sideInset = 8.0f;
        constexpr float maxTagWidth = 176.0f;
        const float tagWidth = juce::jmin(maxTagWidth, area.getWidth() - sideInset * 2.0f);
        if (tagWidth < 48.0f || area.getHeight() < tagHeight + 8.0f)
            return;

        auto tagBounds = juce::Rectangle<float>(tagWidth, tagHeight);
        tagBounds.setY(area.getY() + 8.0f);
        tagBounds.setX(alignRight
                           ? area.getRight() - tagWidth - sideInset
                           : area.getX() + sideInset);

        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRoundedRectangle(tagBounds, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.96f));
        g.setFont(makeTrackedFont(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText(getDebugLayerName(layer), tagBounds.toNearestInt(), juce::Justification::centred, true);
    }

    static juce::Font makeTrackedFont(juce::FontOptions options)
    {
        auto font = juce::Font(options);
        font.setExtraKerningFactor(0.045f);
        return font;
    }

    static WaveIconKind getWaveIconKind(const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();

        if (t == "sine" || t == "sin")
            return WaveIconKind::sine;
        if (t == "tri" || t == "triangle")
            return WaveIconKind::triangle;
        if (t == "square")
            return WaveIconKind::square;
        if (t == "saw" || t == "saw down")
            return WaveIconKind::sawDown;
        if (t == "rev saw" || t == "saw up")
            return WaveIconKind::sawUp;

        return WaveIconKind::none;
    }

    static juce::String getTabDisplayText(const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();

        if (t == "oscillators")
            return "OSC";
        if (t == "modulation")
            return "MOD";
        if (t == "filter" || t == "filter & amp")
            return "FILT";
        if (t == "envelopes")
            return "ENV";
        if (t == "performance")
            return "PERF";
        if (t == "global")
            return "GLOB";
        if (t == "matrix")
            return "MTX";
        if (t == "line 1")
            return "L1";
        if (t == "line 2")
            return "L2";
        if (t == "op 1 & 2")
            return "OP 1/2";
        if (t == "op 3 & 4")
            return "OP 3/4";
        if (t == "op 5 & 6")
            return "OP 5/6";

        return text.toUpperCase();
    }

    static void drawWaveIcon(juce::Graphics& g, juce::Rectangle<float> area, WaveIconKind kind,
                             juce::Colour colour, float strokeWidth = 1.5f)
    {
        if (kind == WaveIconKind::none)
            return;

        auto r = area.reduced(3.0f, 4.0f);
        juce::Path path;
        const float left = r.getX();
        const float right = r.getRight();
        const float top = r.getY();
        const float bottom = r.getBottom();
        const float midX = r.getCentreX();
        const float midY = r.getCentreY();

        switch (kind)
        {
            case WaveIconKind::sine:
            {
                path.startNewSubPath(left, midY);
                for (int i = 1; i <= 16; ++i)
                {
                    const float x = juce::jmap((float) i, 0.0f, 16.0f, left, right);
                    const float phase = juce::jmap((float) i, 0.0f, 16.0f, 0.0f,
                                                   juce::MathConstants<float>::twoPi);
                    const float y = midY - std::sin(phase) * (r.getHeight() * 0.34f);
                    path.lineTo(x, y);
                }
                break;
            }
            case WaveIconKind::triangle:
                path.startNewSubPath(left, bottom);
                path.lineTo(midX, top);
                path.lineTo(right, bottom);
                break;
            case WaveIconKind::sawDown:
                path.startNewSubPath(left, top);
                path.lineTo(right, bottom);
                path.lineTo(right, top);
                break;
            case WaveIconKind::sawUp:
                path.startNewSubPath(left, top);
                path.lineTo(left, bottom);
                path.lineTo(right, top);
                break;
            case WaveIconKind::square:
                path.startNewSubPath(left, bottom);
                path.lineTo(left, top);
                path.lineTo(midX, top);
                path.lineTo(midX, bottom);
                path.lineTo(right, bottom);
                path.lineTo(right, top);
                break;
            case WaveIconKind::none:
                break;
        }

        g.setColour(colour);
        g.strokePath(path, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    static juce::Drawable* getDaviesKnobFace()
    {
        static std::unique_ptr<juce::Drawable> face =
            juce::Drawable::createFromImageData(BinaryData::Davies1900hBlack_svg,
                                                BinaryData::Davies1900hBlack_svgSize);
        return face.get();
    }

    static juce::Drawable* getDaviesKnobBackground()
    {
        static std::unique_ptr<juce::Drawable> background =
            juce::Drawable::createFromImageData(BinaryData::Davies1900hBlack_bg_svg,
                                                BinaryData::Davies1900hBlack_bg_svgSize);
        return background.get();
    }

    static juce::Drawable* getBefacoSwitchOff()
    {
        static std::unique_ptr<juce::Drawable> off =
            juce::Drawable::createFromImageData(BinaryData::SwitchNarrow_0_svg,
                                                BinaryData::SwitchNarrow_0_svgSize);
        return off.get();
    }

    static juce::Drawable* getBefacoSwitchOn()
    {
        static std::unique_ptr<juce::Drawable> on =
            juce::Drawable::createFromImageData(BinaryData::SwitchNarrow_2_svg,
                                                BinaryData::SwitchNarrow_2_svgSize);
        return on.get();
    }

    static void drawBefacoBinarySwitch(juce::Graphics& g, juce::Rectangle<float> bounds, bool isOn, float alpha)
    {
        auto plate = bounds.expanded(7.0f, 6.0f);
        auto shadowBounds = plate.translated(0.0f, 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.24f * alpha));
        g.fillRoundedRectangle(shadowBounds, 7.0f);

        g.setColour(juce::Colour(0xFF070809).withAlpha(0.95f * alpha));
        g.fillRoundedRectangle(plate, 7.0f);
        g.setColour(juce::Colour(COL_BORDER).withAlpha(0.9f * alpha));
        g.drawRoundedRectangle(plate, 7.0f, 1.0f);

        if (auto* drawable = isOn ? getBefacoSwitchOn() : getBefacoSwitchOff())
            drawable->drawWithin(g, bounds, juce::RectanglePlacement::stretchToFit, alpha);
    }

    PatchBaseLookAndFeel()
    {
        setDefaultSansSerifTypefaceName("Helvetica Neue");

        setColour(juce::ResizableWindow::backgroundColourId,      juce::Colour(COL_BG));
        setColour(juce::DocumentWindow::textColourId,             juce::Colour(COL_TEXT));

        setColour(juce::Slider::rotarySliderFillColourId,         juce::Colour(COL_ACCENT));
        setColour(juce::Slider::rotarySliderOutlineColourId,      juce::Colour(COL_KNOB_RING));
        setColour(juce::Slider::thumbColourId,                    juce::Colour(COL_ACCENT));
        setColour(juce::Slider::trackColourId,                    juce::Colour(COL_ACCENT_DIM));
        setColour(juce::Slider::backgroundColourId,               juce::Colour(COL_KNOB_RING));
        setColour(juce::Slider::textBoxTextColourId,              juce::Colour(COL_TEXT));
        setColour(juce::Slider::textBoxBackgroundColourId,        juce::Colour(COL_PANEL));
        setColour(juce::Slider::textBoxOutlineColourId,           juce::Colour(COL_BORDER));

        setColour(juce::Label::textColourId,                      juce::Colour(COL_TEXT));
        setColour(juce::Label::backgroundColourId,                juce::Colours::transparentBlack);
        setColour(juce::Label::outlineColourId,                   juce::Colours::transparentBlack);

        setColour(juce::ComboBox::backgroundColourId,             juce::Colour(COL_PANEL));
        setColour(juce::ComboBox::textColourId,                   juce::Colour(COL_TEXT));
        setColour(juce::ComboBox::outlineColourId,                juce::Colour(COL_BORDER));
        setColour(juce::ComboBox::focusedOutlineColourId,         juce::Colours::transparentBlack);
        setColour(juce::ComboBox::arrowColourId,                  juce::Colour(COL_TEXT_DIM));
        setColour(juce::ComboBox::buttonColourId,                 juce::Colour(COL_PANEL));

        setColour(juce::PopupMenu::backgroundColourId,            juce::Colour(COL_PANEL));
        setColour(juce::PopupMenu::textColourId,                  juce::Colour(COL_TEXT));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(COL_ACCENT_DIM));
        setColour(juce::PopupMenu::highlightedTextColourId,       juce::Colour(COL_TEXT));

        setColour(juce::TextButton::buttonColourId,               juce::Colour(COL_PANEL));
        setColour(juce::TextButton::buttonOnColourId,             juce::Colour(COL_ACCENT_DIM));
        setColour(juce::TextButton::textColourOffId,              juce::Colour(COL_TEXT));
        setColour(juce::TextButton::textColourOnId,               juce::Colour(COL_TEXT));

        setColour(juce::TextEditor::backgroundColourId,           juce::Colour(COL_PANEL));
        setColour(juce::TextEditor::textColourId,                 juce::Colour(COL_TEXT));
        setColour(juce::TextEditor::outlineColourId,              juce::Colour(COL_BORDER));
        setColour(juce::TextEditor::focusedOutlineColourId,       juce::Colour(COL_ACCENT));
        setColour(juce::TextEditor::highlightColourId,            juce::Colour(COL_ACCENT_DIM));
        setColour(juce::TextEditor::highlightedTextColourId,      juce::Colour(COL_TEXT));

        setColour(juce::ListBox::backgroundColourId,              juce::Colour(COL_PANEL));
        setColour(juce::ListBox::textColourId,                    juce::Colour(COL_TEXT));
        setColour(juce::ListBox::outlineColourId,                 juce::Colours::transparentBlack);

        setColour(juce::TabbedComponent::backgroundColourId,      juce::Colours::transparentBlack);
        setColour(juce::TabbedComponent::outlineColourId,         juce::Colours::transparentBlack);
        setColour(juce::TabbedButtonBar::tabOutlineColourId,      juce::Colours::transparentBlack);
        setColour(juce::TabbedButtonBar::frontOutlineColourId,    juce::Colours::transparentBlack);

        setColour(juce::ScrollBar::thumbColourId,                 juce::Colour(COL_ACCENT_DIM));
        setColour(juce::ScrollBar::backgroundColourId,            juce::Colour(COL_PANEL_DARK));

        setColour(juce::TooltipWindow::backgroundColourId,        juce::Colour(COL_PANEL));
        setColour(juce::TooltipWindow::textColourId,              juce::Colour(COL_TEXT));
        setColour(juce::TooltipWindow::outlineColourId,           juce::Colour(COL_BORDER));
    }

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
    {
        return makeTrackedFont(juce::FontOptions(juce::jmin(16.0f, buttonHeight * 0.48f)));
    }

    juce::Font getComboBoxFont(juce::ComboBox& box) override
    {
        return makeTrackedFont(juce::FontOptions(juce::jmin(15.0f, box.getHeight() * 0.42f)));
    }

    juce::Font getLabelFont(juce::Label& label) override
    {
        return makeTrackedFont(juce::FontOptions(juce::jmax(10.0f, label.getFont().getHeight())));
    }

    juce::Font getPopupMenuFont() override
    {
        return makeTrackedFont(juce::FontOptions(13.5f));
    }

    juce::Button* createSliderButton(juce::Slider&, bool isIncrement) override
    {
        auto* button = new juce::TextButton(isIncrement ? "+" : "-");
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(COL_PANEL).brighter(0.04f));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(COL_ACCENT_DIM));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(COL_TEXT));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(COL_TEXT));
        return button;
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool, bool) override
    {
        const auto buttonText = button.getButtonText();
        const bool isStepperButton = (buttonText == "+" || buttonText == "-");
        g.setFont(isStepperButton
                      ? makeTrackedFont(juce::FontOptions(juce::jmin(18.0f, button.getHeight() * 0.72f)).withStyle("Bold"))
                      : getTextButtonFont(button, button.getHeight()));
        g.setColour(button.findColour(button.getToggleState()
                                          ? juce::TextButton::textColourOnId
                                          : juce::TextButton::textColourOffId)
                        .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.45f));
        g.drawFittedText(isStepperButton ? buttonText : buttonText.toLowerCase(),
                         button.getLocalBounds().reduced(isStepperButton ? 2 : 12, 0),
                         juce::Justification::centred, 1);
    }

    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        g.setColour(label.findColour(juce::Label::backgroundColourId));
        g.fillAll();

        if (!label.isBeingEdited())
        {
            const bool preserveCase = static_cast<bool>(label.getProperties()["preserveCase"]);
            g.setColour(label.findColour(juce::Label::textColourId)
                            .withMultipliedAlpha(label.isEnabled() ? 1.0f : 0.45f));
            g.setFont(getLabelFont(label));
            g.drawFittedText(preserveCase ? label.getText() : label.getText().toLowerCase(),
                             label.getBorderSize().subtractedFrom(label.getLocalBounds()),
                             label.getJustificationType(), 2, label.getMinimumHorizontalScale());
        }

        const auto outline = label.findColour(juce::Label::outlineColourId);
        if (!outline.isTransparent())
        {
            g.setColour(outline.withMultipliedAlpha(label.isEnabled() ? 1.0f : 0.45f));
            g.drawRect(label.getLocalBounds());
        }
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const float corner = 8.0f;

        juce::Colour fill = button.getToggleState()
            ? juce::Colour(COL_ACCENT_DIM)
            : juce::Colour(COL_PANEL);

        if (shouldDrawButtonAsDown)
            fill = fill.darker(0.04f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.015f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(juce::Colour(COL_BORDER));
        g.drawRoundedRectangle(bounds, corner, 1.0f);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool,
                      int, int, int, int,
                      juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        const float corner = 9.0f;
        const auto defaultComboSurface = juce::Colour(activeTheme.knobSkirt).brighter(0.04f);
        const auto housing = box.isColourSpecified(juce::ComboBox::backgroundColourId)
            ? box.findColour(juce::ComboBox::backgroundColourId)
            : defaultComboSurface;
        const auto face = box.isColourSpecified(juce::ComboBox::buttonColourId)
            ? box.findColour(juce::ComboBox::buttonColourId)
            : defaultComboSurface;
        const auto border = box.findColour(juce::ComboBox::outlineColourId);
        const auto selectorBayColour = getComboSelectorBayColour(box, border);
        const auto accent = juce::Colour(activeTheme.cardTitle);
        const float bayW = 20.0f;
        auto selectorBay = juce::Rectangle<float>(bounds.getRight() - bayW - 5.0f, 3.5f,
                                                  bayW, bounds.getHeight() - 6.0f);

        g.setColour(face);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(border.withAlpha(0.95f));
        g.drawRoundedRectangle(bounds, corner, 1.0f);

        auto innerBounds = bounds.reduced(1.0f);

        g.setColour(selectorBayColour.withAlpha(0.98f));
        g.fillRoundedRectangle(selectorBay, 7.0f);

        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.drawLine(innerBounds.getX() + 10.0f, innerBounds.getY() + 0.8f,
                   innerBounds.getRight() - 10.0f, innerBounds.getY() + 0.8f, 1.0f);

        auto accentSlot = juce::Rectangle<float>(bounds.getX() + 7.0f, bounds.getY() + 6.5f, 2.5f, bounds.getHeight() - 13.0f);
        g.setColour(accent.withAlpha(0.75f));
        g.fillRoundedRectangle(accentSlot, 1.5f);

        const auto outline = box.hasKeyboardFocus(false)
            ? juce::Colour(activeTheme.arcAccent).withAlpha(0.8f)
            : juce::Colours::transparentBlack;
        g.setColour(outline);
        if (!outline.isTransparent())
            g.drawRoundedRectangle(bounds, corner, 1.3f);

        juce::Path arrow;
        const auto midX = selectorBay.getCentreX();
        const auto midY = selectorBay.getCentreY() + 0.5f;
        arrow.startNewSubPath(midX - 3.0f, midY - 1.6f);
        arrow.lineTo(midX, midY + 2.0f);
        arrow.lineTo(midX + 3.0f, midY - 1.6f);

        g.setColour(juce::Colour(0xFFFFFFFF).withAlpha(box.isEnabled() ? 0.96f : 0.35f));
        g.strokePath(arrow, juce::PathStrokeType(1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(16, 2, box.getWidth() - 38, box.getHeight() - 4);
        label.setFont(getComboBoxFont(box));
        label.setJustificationType(juce::Justification::centredLeft);
        label.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        label.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
        label.setColour(juce::Label::textColourId, box.findColour(juce::ComboBox::textColourId));
    }

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override
    {
        auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        g.setColour(juce::Colours::black.withAlpha(0.32f));
        g.fillRect(bounds.translated(0.0f, 3.0f));

        g.setColour(juce::Colour(activeTheme.cardSurface).brighter(0.02f));
        g.fillRect(bounds);
        g.setColour(juce::Colour(COL_BORDER).withAlpha(0.95f));
        g.drawRect(bounds, 1.0f);

        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.drawLine(bounds.getX() + 12.0f, bounds.getY() + 1.0f,
                   bounds.getRight() - 12.0f, bounds.getY() + 1.0f, 1.0f);
    }

    void fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& textEditor) override
    {
        auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        g.setColour(textEditor.findColour(juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle(bounds, 8.0f);
    }

    void drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& textEditor) override
    {
        auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        const auto colour = textEditor.hasKeyboardFocus(true)
            ? textEditor.findColour(juce::TextEditor::focusedOutlineColourId)
            : textEditor.findColour(juce::TextEditor::outlineColourId);
        g.setColour(colour);
        g.drawRoundedRectangle(bounds, 8.0f, textEditor.hasKeyboardFocus(true) ? 1.3f : 1.0f);
    }

    int getDefaultScrollbarWidth() override
    {
        return 10;
    }

    void drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                       bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                       bool, bool isMouseDown) override
    {
        auto track = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height).reduced(2.0f);
        g.setColour(juce::Colour(COL_PANEL_DARK));
        g.fillRoundedRectangle(track, 4.0f);

        if (thumbSize <= 0)
            return;

        juce::Rectangle<float> thumb;
        if (isScrollbarVertical)
            thumb = { (float) x + 2.0f, (float) thumbStartPosition, (float) width - 4.0f, (float) thumbSize };
        else
            thumb = { (float) thumbStartPosition, (float) y + 2.0f, (float) thumbSize, (float) height - 4.0f };

        g.setColour(juce::Colour(COL_ACCENT_DIM).darker(isMouseDown ? 0.05f : 0.0f));
        g.fillRoundedRectangle(thumb.reduced(1.0f), 4.0f);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const float cx      = (float)x + width  * 0.5f;
        const float cy      = (float)y + height * 0.5f + 1.0f;
        const float knobSize = juce::jmin((float) width, (float) height) - 8.0f;
        const float radius   = knobSize * 0.5f;
        const float trackR   = radius + 2.6f;
        const float faceRadius = radius * 0.78f;
        const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool  enabled = slider.isEnabled();
        const float alpha   = enabled ? 1.0f : 0.42f;

        const auto& th = activeTheme;
        auto knobBounds = juce::Rectangle<float>(knobSize, knobSize).withCentre({ cx, cy });

        // ── Arc track ────────────────────────────────────────────────────────
        {
            juce::Path bg;
            bg.addArc(cx - trackR, cy - trackR, trackR * 2.f, trackR * 2.f,
                      rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(juce::Colour(th.arcTrack).withAlpha(enabled ? 0.70f : 0.22f));
            g.strokePath(bg, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }
        {
            juce::Path val;
            val.addArc(cx - trackR, cy - trackR, trackR * 2.f, trackR * 2.f,
                       rotaryStartAngle, angle, true);
            g.setColour(juce::Colour(th.arcAccent).withAlpha(enabled ? 1.0f : 0.32f));
            g.strokePath(val, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
        }

        // Material-style elevation: a soft ambient pool plus a tighter key shadow.
        g.setColour(juce::Colours::black.withAlpha(0.13f * alpha));
        g.fillEllipse(cx - radius - 1.6f, cy - radius + 2.2f, radius * 2.0f + 3.2f, radius * 2.0f + 3.2f);
        g.setColour(juce::Colours::black.withAlpha(0.24f * alpha));
        g.fillEllipse(cx - radius + 0.4f, cy - radius + 3.4f, radius * 2.0f - 0.2f, radius * 2.0f - 0.2f);

        // Slight lifted ring so the control reads as sitting above the card surface.
        {
            juce::ColourGradient liftRing(
                juce::Colours::white.withAlpha(0.06f * alpha),
                cx - radius * 0.40f, cy - radius * 0.58f,
                juce::Colours::transparentBlack,
                cx + radius * 0.30f, cy + radius * 0.22f,
                true);
            g.setGradientFill(liftRing);
            g.fillEllipse(cx - radius - 0.8f, cy - radius - 0.8f, radius * 2.0f + 1.6f, radius * 2.0f + 1.6f);
        }

        // Neutral black substrate under the SVG so the knob keeps a dark base
        // without looking spray-painted over.
        g.setColour(juce::Colour(0xFF060708).withAlpha(0.92f * alpha));
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        if (auto* background = getDaviesKnobBackground())
            background->drawWithin(g, knobBounds, juce::RectanglePlacement::stretchToFit, alpha);

        if (auto* face = getDaviesKnobFace())
        {
            juce::Graphics::ScopedSaveState saved(g);
            g.addTransform(juce::AffineTransform::rotation(angle, cx, cy));
            face->drawWithin(g, knobBounds, juce::RectanglePlacement::stretchToFit, alpha);
        }

        // Single cohesive glaze that takes the SVG from grey toward satin black
        // without breaking the source shape into separate pieces.
        {
            juce::ColourGradient glaze(
                juce::Colours::transparentBlack,
                cx - radius * 0.44f, cy - radius * 0.52f,
                juce::Colour(0xFF020304).withAlpha(0.62f * alpha),
                cx + radius * 0.40f, cy + radius * 0.44f,
                true);
            g.setGradientFill(glaze);
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        }

        // Broad upper-left reflection with a slightly stronger material sheen.
        {
            juce::ColourGradient spec(
                juce::Colours::white.withAlpha(0.15f * alpha),
                cx - faceRadius * 0.52f, cy - faceRadius * 0.68f,
                juce::Colours::transparentBlack,
                cx + faceRadius * 0.18f, cy + faceRadius * 0.06f,
                true);
            g.setGradientFill(spec);
            g.fillEllipse(cx - faceRadius * 0.98f, cy - faceRadius * 0.96f,
                          faceRadius * 1.48f, faceRadius * 1.08f);
        }

        // Lower-right falloff to keep the form grounded and volumetric.
        {
            juce::ColourGradient lowerShadow(
                juce::Colours::transparentBlack,
                cx - faceRadius * 0.05f, cy - faceRadius * 0.08f,
                juce::Colours::black.withAlpha(0.30f * alpha),
                cx + faceRadius * 0.64f, cy + faceRadius * 0.66f,
                true);
            g.setGradientFill(lowerShadow);
            g.fillEllipse(cx - faceRadius, cy - faceRadius, faceRadius * 2.0f, faceRadius * 2.0f);
        }

        // Small face hotspot so the center reads as a slightly domed surface.
        {
            juce::ColourGradient centerLift(
                juce::Colours::white.withAlpha(0.06f * alpha),
                cx - faceRadius * 0.18f, cy - faceRadius * 0.28f,
                juce::Colours::transparentBlack,
                cx + faceRadius * 0.22f, cy + faceRadius * 0.20f,
                true);
            g.setGradientFill(centerLift);
            g.fillEllipse(cx - faceRadius * 0.48f, cy - faceRadius * 0.52f,
                          faceRadius * 0.96f, faceRadius * 0.90f);
        }

        // Subtle inner rim to give the knob face a cleaner product-style edge.
        g.setColour(juce::Colours::white.withAlpha(0.035f * alpha));
        g.drawEllipse(cx - radius + 1.8f, cy - radius + 1.5f,
                      radius * 2.0f - 3.6f, radius * 2.0f - 3.0f, 0.9f);

        // Redraw the indicator above the darkening passes.
        {
            const float sinA = std::sin(angle);
            const float cosA = std::cos(angle);
            const float inner = faceRadius * 0.16f;
            const float outer = faceRadius * 0.90f;
            const auto indicator = juce::Colour(0xFFFFFFFF).withAlpha(alpha);

            g.setColour(indicator);
            g.drawLine(cx + sinA * inner, cy - cosA * inner,
                       cx + sinA * outer, cy - cosA * outer,
                       1.9f);
        }

        // Rim treatment to keep the silhouette readable against the panel.
        g.setColour(juce::Colours::black.withAlpha(0.72f * alpha));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.045f * alpha));
        g.drawEllipse(cx - radius + 0.9f, cy - radius + 0.9f, radius * 2.0f - 1.8f, radius * 2.0f - 1.8f, 0.7f);
    }

    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar& bar, juce::Graphics& g, int w, int h) override
    {
        juce::ignoreUnused(bar, g, w, h);
    }

    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool) override
    {
        auto area = button.getLocalBounds().toFloat().reduced(4.0f, 3.0f);
        const bool isActive = button.isFrontTab();
        const auto tabText = getTabDisplayText(button.getButtonText());
        const auto activeFill = juce::Colour(activeTheme.cardDivider).withAlpha(0.34f);
        const auto activeBorder = juce::Colour(activeTheme.cardDivider).withAlpha(0.82f);

        g.setColour(isActive ? activeFill : juce::Colours::transparentBlack);
        if (isActive || isMouseOver)
            g.fillRoundedRectangle(area, 8.0f);

        if (isActive)
        {
            g.setColour(activeBorder);
            g.drawRoundedRectangle(area, 8.0f, 1.0f);
        }

        g.setColour(isActive ? juce::Colour(COL_TEXT)
                             : isMouseOver ? juce::Colour(COL_ACCENT)
                                           : juce::Colour(COL_TEXT_DIM));
        g.setFont(makeTrackedFont(juce::FontOptions(11.5f)));
        g.drawText(tabText, area.toNearestInt(), juce::Justification::centred, true);
    }

    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text,
                           const juce::String& shortcutKeyText, const juce::Drawable* icon,
                           const juce::Colour* textColour) override
    {
        juce::ignoreUnused(isTicked, hasSubMenu, icon);

        if (isSeparator)
        {
            auto r = area.reduced(12, 0);
            r.removeFromTop(juce::roundToInt((float) r.getHeight() * 0.5f - 0.5f));
            g.setColour(findColour(juce::PopupMenu::textColourId).withAlpha(0.22f));
            g.fillRoundedRectangle(r.removeFromTop(1).toFloat(), 1.0f);
            return;
        }

        const auto baseTextColour = (textColour == nullptr ? findColour(juce::PopupMenu::textColourId)
                                                           : *textColour);

        auto r = area.reduced(3, 1);

        if (isHighlighted && isActive)
        {
            auto highlight = r.toFloat().reduced(3.0f, 1.0f);
            g.setColour(juce::Colour(activeTheme.cardDivider).withAlpha(0.28f));
            g.fillRect(highlight);
            g.setColour(juce::Colour(activeTheme.cardDivider).withAlpha(0.72f));
            g.drawRect(highlight, 1.0f);
            g.setColour(juce::Colour(activeTheme.cardTitle).withAlpha(0.88f));
            g.fillRoundedRectangle(juce::Rectangle<float>(highlight.getX() + 6.0f, highlight.getY() + 5.0f,
                                                          3.0f, highlight.getHeight() - 10.0f), 1.5f);
            g.setColour(findColour(juce::PopupMenu::highlightedTextColourId));
        }
        else
        {
            g.setColour(baseTextColour.withMultipliedAlpha(isActive ? 1.0f : 0.5f));
        }

        r.reduce(10, 0);

        auto font = getPopupMenuFont();
        const auto maxFontHeight = (float) r.getHeight() / 1.35f;
        if (font.getHeight() > maxFontHeight)
            font.setHeight(maxFontHeight);
        g.setFont(font);

        r.removeFromRight(4);
        g.drawFittedText(text.toLowerCase(), r, juce::Justification::centredLeft, 1);

        if (shortcutKeyText.isNotEmpty())
        {
            auto shortcutFont = font;
            shortcutFont.setHeight(shortcutFont.getHeight() * 0.74f);
            shortcutFont.setHorizontalScale(0.95f);
            g.setFont(shortcutFont);
            g.drawText(shortcutKeyText.toLowerCase(), r, juce::Justification::centredRight, true);
        }
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        g.setColour(juce::Colour(COL_PANEL));
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(juce::Colour(COL_BORDER));
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

        g.setColour(juce::Colour(COL_TEXT));
        g.setFont(makeTrackedFont(juce::FontOptions(12.5f)));
        g.drawFittedText(text.toLowerCase(), juce::Rectangle<int>(width, height).reduced(10, 6),
                         juce::Justification::centredLeft, 4);
    }
};
