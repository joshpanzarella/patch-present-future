#pragma once

#include <JuceHeader.h>
#include "AppIdentity.h"
#include <map>

// ----------------------------------------------------------------------------
// MidiLearnManager
// Manages CC-to-parameter assignments for MIDI learn.
//
// State machine:
//   Idle           — normal operation; incoming CCs are applied to mapped params
//   WaitingForCC   — learn mode on, waiting for the user to move a hardware knob
//   WaitingForParam — CC captured; waiting for the user to click a parameter
//
// Assignments are persisted per-synth as JSON:
//   <AppData>/patch-preset-future/MidiLearn/<SynthName>.json
// ----------------------------------------------------------------------------
class MidiLearnManager
{
public:
    enum class State { Idle, WaitingForCC, WaitingForParam };

    MidiLearnManager()
    {
        AppIdentity::migrateLegacySubdirectoryIfNeeded("MidiLearn");
    }

    State getState()     const noexcept { return state; }
    bool  isLearning()   const noexcept { return state != State::Idle; }
    int   getPendingCC() const noexcept { return pendingCC; }

    // Enter / exit learn mode.
    void startLearning();
    void stopLearning();

    // Call with every incoming CC message.  If in WaitingForCC state the CC is
    // captured and the state advances to WaitingForParam.  Returns true when a
    // CC was just captured so the caller can update its UI.
    bool handleIncomingCC(int ccNumber);

    // Assign the captured CC to a param and return to WaitingForCC so the user
    // can immediately map the next knob.  No-op if no CC is pending.
    void assignPending(int paramId);

    // ---------- query --------------------------------------------------------
    // Returns the paramId mapped to this CC, or -1 if none.
    int getParamForCC(int cc) const;

    // Returns the CC mapped to this paramId, or -1 if none.
    int getCCForParam(int paramId) const;

    // Remove a single assignment (e.g. from a right-click menu).
    void clearParam(int paramId);

    // Remove all assignments.
    void clearAll();

    // Replace the current mappings with a new paramId->CC map.
    void setMappings(const std::map<int,int>& mappings);

    // Full paramId→CC map (used to push indicators to the UI after a rebuild).
    const std::map<int,int>& getParamMappings() const { return paramToCC; }

    // ---------- persistence --------------------------------------------------
    void save(const juce::String& synthName) const;
    void load(const juce::String& synthName);

private:
    State state     = State::Idle;
    int   pendingCC = -1;

    std::map<int,int> ccToParam;   // CC#   -> paramId
    std::map<int,int> paramToCC;   // paramId -> CC#

    juce::File getFile(const juce::String& synthName) const;
};
