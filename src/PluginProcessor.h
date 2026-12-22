/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Engine.h"
#include "Preamp.h"
#include "Fx.h"
#include "SwtdMidiLearn.h"

/* the parameters (their IDs never change after a release) */
namespace nt {
enum Param { VOICING, DISTANCE, HAMMER, BELL, DECAY, NOISE, CLEARLOW, COMP, DRIVE, LOW, MID, FREQ, HIGH,
             VRATE, VDEPTH, VWAVE, CRATE, CDEPTH, CMIX, DTIME, DFEED, DMIX, RDECAY, RTONE, RMIX, VOL, NPARAM };
struct Def { const char *id, *name; float lo, hi, def, mid; const char *unit; };       /* mid: the value at the knob's middle */
inline const Def DEF[NPARAM] = {
    { "voicing", "VOICING", -1, 1, 0, 0, "" }, { "distance", "DISTANCE", -1, 1, 0, 0, "" }, { "hammer", "HAMMER", -1, 1, 0, 0, "" },
    { "bell", "BELL", 0, 2, 1, 1, "" }, { "decay", "DECAY", 0.3f, 2, 1, 1, "x" }, { "noise", "NOISE", 0, 2, 1, 1, "" }, { "clearlow", "CLEAR LOW", 0, 1, 1, 0.5f, "" },
    { "comp", "COMP", 0, 1, 0, 0.5f, "" }, { "drive", "DRIVE", 0, 1, 0, 0.5f, "" }, { "low", "LOW", -15, 15, 4, 0, "dB" }, { "mid", "MID", -15, 15, 1.5f, 0, "dB" },
    { "freq", "FREQ", 100, 2000, 990, 450, "Hz" }, { "high", "HIGH", -15, 15, -8, 0, "dB" },
    { "vrate", "RATE", 0.1f, 20, 1, 2, "Hz" }, { "vdepth", "DEPTH", 0, 1, 0.35f, 0.5f, "" }, { "vwave", "WAVE", 0, 3, 3, 1.5f, "" },
    { "crate", "RATE", 0.05f, 6, 0.45f, 0.8f, "Hz" }, { "cdepth", "DEPTH", 0, 1, 0.5f, 0.5f, "" }, { "cmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "dtime", "TIME", 0.06f, 0.8f, 0.38f, 0.3f, "s" }, { "dfeed", "FEEDBACK", 0, 0.95f, 0.35f, 0.475f, "" }, { "dmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "rdecay", "DECAY", 0.4f, 12, 2.4f, 2.4f, "sec" }, { "rtone", "TONE", 0, 1, 0.45f, 0.5f, "" }, { "rmix", "MIX", 0, 1, 0, 0.5f, "" },
    { "vol", "VOLUME", -30, 12, 0, -6, "dB" } };
inline const char *const GROUP[NPARAM] = { "tine", "tine", "tine", "tine", "tine", "tine", "tine", "preamp", "preamp", "eq", "eq", "eq", "eq", "vibrato", "vibrato", "vibrato",
    "chorus", "chorus", "chorus", "delay", "delay", "delay", "reverb", "reverb", "reverb", "output" };
/* sounds to learn from; whatever is not named stands on its start value */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "VELVET", { { VOICING, -0.35f }, { HAMMER, -0.4f }, { BELL, 0.8f }, { COMP, 0.3f }, { LOW, 3 }, { MID, 2.5f }, { FREQ, 420 }, { HIGH, -7 }, { VRATE, 0.6f }, { VDEPTH, 0.45f }, { CMIX, 0.3f }, { CRATE, 0.3f } } },
        { "NEON FOG", { { VOICING, 0.25f }, { HAMMER, -0.6f }, { DECAY, 1.8f }, { BELL, 1.2f }, { LOW, 0 }, { HIGH, -6 }, { VRATE, 0.18f }, { VDEPTH, 0.6f }, { CMIX, 0.55f }, { CRATE, 0.22f }, { CDEPTH, 0.7f }, { RMIX, 0.5f }, { RDECAY, 6 }, { RTONE, 0.4f }, { DMIX, 0.32f }, { DTIME, 0.52f }, { DFEED, 0.55f } } },
        { "LOW LIGHT", { { VOICING, 0.5f }, { DISTANCE, 0.35f }, { HAMMER, 0.2f }, { BELL, 0.5f }, { COMP, 0.5f }, { DRIVE, 0.12f }, { LOW, 5 }, { MID, 3 }, { FREQ, 700 }, { HIGH, -9 }, { VDEPTH, 0 } } } };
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
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void render(float *l, float *r, int n);
    void controls();
    ne::Engine engine; ne::Preamp pre; ne::Fx fx;
    ne::PreParams now; float vol = 1;
    juce::RangedAudioParameter *params[nt::NPARAM] {};
    std::atomic<float> *raw[nt::NPARAM] {};
    std::atomic<float> shown[ne::NK] {}, lamp[2] {};
    std::atomic<int> struck[ne::NK] {}; std::atomic<bool> lifted[ne::NK] {};
    int down[128] {}, untilControls = 0;
    std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NachteuleProcessor)
};
