#pragma once

#include <JuceHeader.h>
#include "../SynthProfile.h"
#include <map>
#include <functional>

enum class ControlCardSizePreset
{
    extraSmall,
    small,
    medium,
    large,
    extraLarge
};

struct ControlCardLayoutMetrics
{
    int controlW;
    int controlH;
    int sectionHeaderH;
    int sectionPad;
    int pagePad;
    int lfoPreviewH;
    int envelopePreviewH;
};

ControlCardLayoutMetrics getCurrentControlCardLayoutMetrics();

// ----------------------------------------------------------------------------
// ParameterControl
// One knob (rotary slider) or selector (combo box) for a single parameter.
// ----------------------------------------------------------------------------
class ParameterControl : public juce::Component
{
public:
    std::function<void(int paramId, int value)> onChanged;

    // Fired when the control is clicked while learn mode is active.
    std::function<void(int paramId)> onLearnClicked;

    explicit ParameterControl(const ParameterDef& def);

    void setValue(int value, bool notify = false);
    int  getValue() const;
    int  getParamId() const { return paramId; }

    // Enable / disable MIDI-learn click interception.
    void setLearnMode(bool active);

    // Set (or clear with -1) the CC indicator dot.
    void setAssignedCC(int cc);

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    static bool usesBinarySwitchStyle(const juce::StringArray& labels);
    juce::String formatContinuousValue(int value) const;

    int  paramId;
    bool learnModeActive = false;
    int  assignedCC      = -1;
    bool binarySwitchStyle = false;
    int  discreteValue = 0;

    juce::StringArray discreteLabels;
    juce::Rectangle<int> binarySwitchBounds;
    std::function<juce::String(int)> displayTextFormatter;

    std::unique_ptr<juce::Slider>   slider;
    std::unique_ptr<juce::ComboBox> comboBox;

    juce::Label nameLabel;
    juce::Label valueLabel;   // sliders only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterControl)
};

// ----------------------------------------------------------------------------
// LFOScopePreview
// Lightweight animated preview for an LFO section. This is a UI-side preview
// of the currently selected waveform/rate/delay settings, not measured synth
// output.
// ----------------------------------------------------------------------------
class LFOScopePreview : public juce::Component,
                        private juce::Timer
{
public:
    explicit LFOScopePreview(const std::vector<ParameterDef>& defs);

    bool isConfigured() const;
    void updateParameter(int paramId, int value);

    static constexpr int HEIGHT = 336;

    void paint(juce::Graphics&) override;
    void visibilityChanged() override;
    void parentHierarchyChanged() override;

private:
    struct Binding
    {
        int paramId = -1;
        int minValue = 0;
        int maxValue = 127;
        int value = 0;
        juce::StringArray labels;
    };

    Binding waveform;
    Binding rate;
    Binding delay;
    Binding syncMode;

    static bool matchesName(const juce::String& name, std::initializer_list<const char*> patterns);
    static float sampleWave(int waveformIndex, float phase);
    void updateAnimationState();

    juce::String getBindingLabel(const Binding& binding) const;
    float getNormalisedValue(const Binding& binding, float fallback = 0.0f) const;
    void timerCallback() override;

    // Accumulated animation phase — advanced by timerCallback() so it never
    // jumps when the rate parameter changes mid-animation.
    float animPhase = 0.0f;
    double lastTimestampMs = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LFOScopePreview)
};

// ----------------------------------------------------------------------------
// EnvelopePreview
// Lightweight visual preview for ADSR and staged envelopes.
// ----------------------------------------------------------------------------
class EnvelopePreview : public juce::Component
{
public:
    explicit EnvelopePreview(const std::vector<ParameterDef>& defs);

    std::function<void(int paramId, int value)> onParameterChanged;

    bool isConfigured() const;
    void updateParameter(int paramId, int value);

    static constexpr int HEIGHT = 168;

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    struct Binding
    {
        int paramId = -1;
        int minValue = 0;
        int maxValue = 127;
        int value = 0;
        juce::StringArray labels;
    };

    enum class Mode
    {
        none,
        adsr,
        staged
    };

    static bool matchesName(const juce::String& name, std::initializer_list<const char*> patterns);
    static int getStageIndex(const juce::String& name, const juce::String& suffix);
    static juce::String getBindingLabel(const Binding& binding);
    static float getNormalisedValue(const Binding& binding, float fallback = 0.0f);
    static int valueFromNormalised(const Binding& binding, float normalised);

    juce::Rectangle<float> getPlotBounds() const;
    juce::Array<juce::Point<float>> buildNodePoints() const;
    void applyAdsrDrag(const juce::Point<float>& position);
    void applyStagedDrag(const juce::Point<float>& position);

    Mode mode = Mode::none;
    Binding attack;
    Binding decay;
    Binding sustain;
    Binding release;
    Binding loopMode;
    std::array<Binding, 8> stageRates;
    std::array<Binding, 8> stageLevels;
    int stageCount = 0;
    int activeHandleIndex = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopePreview)
};

// ----------------------------------------------------------------------------
// SectionBlock
// Shows all controls for one named section in a tidy grid with a header.
// Width and height are fixed at construction based on the parameter count.
// ----------------------------------------------------------------------------
class SectionBlock : public juce::Component
{
public:
    std::function<void(int, int)> onChanged;
    std::function<void(int)>      onLearnClicked;

    SectionBlock() = default;
    SectionBlock(const juce::String& title, const std::vector<ParameterDef>& defs);

    void updateParameter(int paramId, int value);
    void setControlsEnabled(bool enabled);
    void setLearnMode(bool active);
    void setMidiMappings(const std::map<int,int>& paramToCC);

    // Call these to find out how much space this block wants.
    int preferredWidth()  const;
    int preferredHeight() const;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    juce::String title;
    int numCols = 1;
    bool learnModeActive = false;

    juce::OwnedArray<ParameterControl> controls;
    std::map<int, ParameterControl*>   controlMap;
    std::unique_ptr<LFOScopePreview>   lfoScope;
    std::unique_ptr<EnvelopePreview>   envelopePreview;

    // Choose a sensible column count based on number of params.
    static int bestCols(int n);

    // Extra pixels added below the card shape so the drop shadow has room to
    // render without being clipped by the component boundary.
    static constexpr int CARD_SHADOW_BOTTOM_BLEED = 4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SectionBlock)
};

// ----------------------------------------------------------------------------
// SynthPageComponent
// Shows several SectionBlocks laid out side-by-side (like a synth front panel).
// Intended as the content of a juce::Viewport — sets its own size.
// ----------------------------------------------------------------------------
class SynthPageComponent : public juce::Component
{
public:
    SynthPageComponent() = default;

    std::function<void(int, int)> onChanged;
    std::function<void(int)>      onLearnClicked;

    // Build the layout from a list of (sectionName, params) pairs.
    void setSections(const std::vector<std::pair<juce::String,
                                                  std::vector<ParameterDef>>>& sections);

    void updateParameter(int paramId, int value);
    void setControlsEnabled(bool enabled);
    void setLearnMode(bool active);
    void setMidiMappings(const std::map<int,int>& paramToCC);

    // Reflows blocks to wrap within getWidth(); updates own height.
    juce::Rectangle<int> getPreferredUnwrappedBounds() const;
    juce::Rectangle<int> getLayoutBoundsForWidth(int pageWidth) const;
    juce::Rectangle<int> getCurrentLayoutBounds() const;
    void resized() override;
    void paint(juce::Graphics&) override;

private:
    juce::OwnedArray<SectionBlock>  blocks;
    std::map<int, SectionBlock*>    paramToBlock;

    static constexpr int BLOCK_GAP_X = 8;
    static constexpr int BLOCK_GAP_Y = 4;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SynthPageComponent)
};

// ----------------------------------------------------------------------------
// ParameterPanel
// Tabbed view — one tab per PageDef.  Tabs are ALWAYS interactive so the user
// can browse the parameter set even before connecting.  Individual controls are
// enabled/disabled independently via setControlsEnabled().
// ----------------------------------------------------------------------------
class ParameterPanel : public juce::Component
{
public:
    ParameterPanel();

    std::function<void(int paramId, int value)> onParameterChanged;
    std::function<void()> onRequestFitWindow;

    // Fired when a control is clicked while learn mode is active.
    std::function<void(int paramId)> onLearnClicked;

    // Rebuild for a new synth profile (pass nullptr to clear).
    void rebuildForProfile(SynthProfile* profile);

    // Sync a value received from the synth into the UI.
    void updateParameter(int paramId, int value);
    void updateParameters(const std::map<int, int>& values);

    // Enable / disable the controls without touching the tab bar.
    void setControlsEnabled(bool enabled);

    // Enter / exit MIDI-learn click-intercept mode.
    void setLearnMode(bool active);

    // Push CC indicator dots to every control (call after rebuild or assignment).
    void setMidiMappings(const std::map<int,int>& paramToCC);
    juce::Rectangle<int> getPreferredContentBounds(int maxPanelWidth = 0,
                                                   int maxPanelHeight = 0) const;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    void applyCardSizePreset(ControlCardSizePreset preset);
    void syncVisiblePageLearnMode(int newTabIndex = -1);
    static int comboIdForPreset(ControlCardSizePreset preset);
    static ControlCardSizePreset presetFromComboId(int comboId);

    std::unique_ptr<juce::TabbedComponent>   tabs;
    juce::OwnedArray<juce::Viewport>         viewports;
    juce::OwnedArray<SynthPageComponent>     pages;
    std::map<int, SynthPageComponent*>       paramToPage;

    juce::Label emptyLabel;
    juce::ComboBox cardSizeCombo;
    juce::TextButton fitButton;
    bool        learnModeActive = false;
    int         activeLearnPageIndex = -1;
    bool        controlsEnabled = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterPanel)
};
