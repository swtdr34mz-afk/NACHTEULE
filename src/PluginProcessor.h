/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Engine.h"
#include "Preamp.h"
#include "Fx.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

/* the parameters (their IDs never change after a release) */
namespace nt {
enum Param { VOICING, DISTANCE, HAMMER, BELL, DECAY, NOISE, SPREAD, COMP, DRIVE, LOW, MID, FREQ, HIGH,
             VRATE, VDEPTH, VWAVE, CRATE, CDEPTH, CMIX, DTIME, DFEED, DMIX, RDECAY, RTONE, RMIX, CLEARLOW, SAG, VOL, NPARAM };
/* how the keys and the player's room are set up: not part of a sound */
juce::String shownAs(int param, float value);      /* a value as the display and the host show it */
inline bool ofTheSound(int p) { return p != VOL && p != SAG; }
struct Def { const char *id, *name; float lo, hi, def, mid; const char *unit; };       /* mid: the value at the knob's middle */
inline const Def DEF[NPARAM] = {
    { "voicing", "VOICING", -1, 1, 0.57f, 0, "" }, { "distance", "DISTANCE", -1, 1, 0.57f, 0, "" }, { "hammer", "HAMMER", -1, 1, 0, 0, "" },
    { "bell", "BELL", 0, 2, 0, 1, "" }, { "decay", "DECAY", 0.3f, 2, 1.3f, 1, "x" }, { "noise", "NOISE", 0, 2, 1, 1, "" }, { "spread", "SPREAD", 0, 1, 0.35f, 0.5f, "" },
    { "comp", "COMP", 0, 1, 0, 0.5f, "" }, { "drive", "DRIVE", 0, 1, 0, 0.5f, "" }, { "low", "LOW", -15, 15, 4, 0, "dB" }, { "mid", "MID", -15, 15, 11, 0, "dB" },
    { "freq", "FREQ", 100, 2000, 1400, 450, "Hz" }, { "high", "HIGH", -15, 15, 7, 0, "dB" },
    { "vrate", "RATE", 0.1f, 20, 1, 2, "Hz" }, { "vdepth", "DEPTH", 0, 1, 0.35f, 0.5f, "" }, { "vwave", "WAVE", 0, 3, 3, 1.5f, "" },
    { "crate", "RATE", 0.05f, 6, 0.45f, 0.8f, "Hz" }, { "cdepth", "DEPTH", 0, 1, 0.5f, 0.5f, "" }, { "cmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "dtime", "TIME", 0.06f, 0.8f, 0.38f, 0.3f, "s" }, { "dfeed", "FEEDBACK", 0, 0.95f, 0.35f, 0.475f, "" }, { "dmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "rdecay", "DECAY", 0.4f, 12, 2.4f, 2.4f, "sec" }, { "rtone", "TONE", 0, 1, 0.45f, 0.5f, "" }, { "rmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "clearlow", "CLEAR LOW", 0, 1, 1, 0.5f, "" },
    { "sag", "SAG", 0, 3, 3, 1.5f, "" },
    { "vol", "VOLUME", -30, 12, 0, -6, "dB" } };
inline const char *const GROUP[NPARAM] = { "tine", "tine", "tine", "tine", "tine", "tine", "output", "preamp", "preamp", "eq", "eq", "eq", "eq", "vibrato", "vibrato", "vibrato",
    "chorus", "chorus", "chorus", "delay", "delay", "delay", "reverb", "reverb", "reverb", "tine", "feel", "output" };
/* sounds to learn from; whatever is not named stands on its start value */
struct Set { int p; float v; };
/* DECAY and NOISE got a new way after 1.0 ("curve" 2 in a project, "format" 2 in a sound) */
constexpr int CURVE = 2;
inline float fromBefore(int p, float v) { return p == DECAY ? ne::standsAt(ne::decayOf, v, DEF[p].lo, DEF[p].hi) : p == NOISE ? ne::standsAt(ne::noiseOf, v, DEF[p].lo, DEF[p].hi) : v; }
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "VELVET", { { SPREAD, 0.45f }, { VOICING, -0.1f }, { DISTANCE, 0.2f }, { HAMMER, -0.4f }, { DECAY, 1.2f }, { NOISE, 0.8f }, { COMP, 0.25f }, { DRIVE, 0.1f }, { LOW, 4 }, { MID, 4 }, { FREQ, 600 }, { HIGH, -3 }, { VRATE, 0.6f }, { VDEPTH, 0.45f }, { CMIX, 0.3f }, { CRATE, 0.3f }, { RMIX, 0.14f }, { RDECAY, 1.8f } } },
        { "NEON FOG", { { SPREAD, 0.8f }, { VOICING, 0.3f }, { DISTANCE, 0.2f }, { HAMMER, -0.5f }, { DECAY, 1.55f }, { NOISE, 0.68f }, { BELL, 0.25f }, { DRIVE, 0.08f }, { LOW, 1 }, { MID, 3 }, { FREQ, 900 }, { HIGH, -3 }, { VRATE, 0.18f }, { VDEPTH, 0.6f }, { CMIX, 0.5f }, { CRATE, 0.22f }, { CDEPTH, 0.7f }, { RMIX, 0.5f }, { RDECAY, 6 }, { RTONE, 0.4f }, { DMIX, 0.28f }, { DTIME, 0.52f }, { DFEED, 0.5f } } },
        { "NIGHT SHIFT", { { SPREAD, 0.81f }, { DRIVE, 0.49f }, { FREQ, 800 }, { HIGH, 0 }, { CMIX, 0.37f }, { RDECAY, 6.4f }, { RMIX, 0.45f } } } };
    return p;
}
}

class NachteuleProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    NachteuleProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NACHTEULE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return (int)nt::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override { return index >= 0 && index < getNumPrograms() ? nt::presets()[(size_t)index].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    float level(int key) const { return shown[key].load(); }
    int strikes(int key) const { return struck[key].load(); }      /* for the panel: how often a hammer hit, and whether the damper is off the tine */
    bool open(int key) const { return lifted[key].load(); }
    float eye(int side) const { return lamp[side].load(); }        /* the vibrato's left and right, 0..1 */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }      /* the player's own sound that is loaded, else empty */
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void render(float *l, float *r, int n);
    void controls();
    ne::Engine engine; ne::Preamp pre; ne::Fx fx;
    ne::PreParams now; float vol = 1;
    juce::RangedAudioParameter *params[nt::NPARAM] {};
    std::atomic<float> *raw[nt::NPARAM] {};
    std::atomic<float> shown[ne::SHOWN] {}, lamp[2] {};
    std::atomic<int> struck[ne::SHOWN] {}; std::atomic<bool> lifted[ne::SHOWN] {};
    juce::CriticalSection nameLock; juce::String user;
    /* SAG: the hammer has weight, it arrives later the softer the key is played */
    struct Move { int in = 0, note = 0; float speed = 0, cut = 0; bool on = false; };
    void put(Move); void run(const Move &);
    Move moves[256]; int waiting = 0, lag[128] {}; ne::Sag sag;
    int down[128] {}, untilControls = 0;
    std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NachteuleProcessor)
};
