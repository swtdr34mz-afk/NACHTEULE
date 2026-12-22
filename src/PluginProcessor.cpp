/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace nt;

juce::AudioProcessorValueTreeState::ParameterLayout NachteuleProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p];
        const juce::ParameterID id { d.id, 1 };
        const juce::String name = juce::String(GROUP[p]) + " " + juce::String(d.name).toLowerCase();
        if (p == VWAVE) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "square", "ramp", "triangle", "sine" }, 3)); continue; }
        juce::NormalisableRange<float> r(d.lo, d.hi);
        r.setSkewForCentre(d.mid);
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, r, d.def, juce::AudioParameterFloatAttributes().withLabel(d.unit)));
    }
    return l;
}
NachteuleProcessor::NachteuleProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "NACHTEULE", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool NachteuleProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo();
}
static ne::Voicing voicing(const NachteuleProcessor &p)
{
    ne::Voicing v; v.voicing = p.value(VOICING); v.distance = p.value(DISTANCE); v.hammer = p.value(HAMMER); v.bell = 0.5f * p.value(BELL);
    v.decay = p.value(DECAY); v.mechanics = p.value(NOISE); v.spread = p.value(SPREAD); v.cleanLow = p.value(CLEARLOW) > 0.5f ? 1.0f : 0.0f; return v;
}
static ne::PreParams preamp(const NachteuleProcessor &p)
{
    ne::PreParams q; q.comp = p.value(COMP); q.drive = p.value(DRIVE); q.low = p.value(LOW); q.mid = p.value(MID); q.midHz = p.value(FREQ); q.high = p.value(HIGH);
    q.panRate = p.value(VRATE); q.panDepth = p.value(VDEPTH); q.panWave = juce::roundToInt(p.value(VWAVE)); return q;
}
void NachteuleProcessor::prepareToPlay(double sr, int block)
{
    engine.prepare(sr, voicing(*this));
    now = preamp(*this); pre.prepare(sr); pre.set(now); fx.prepare(sr); setLatencySamples(fx.latency());
    vol = juce::Decibels::decibelsToGain(value(VOL));
    untilControls = 0;
    std::fill(std::begin(down), std::end(down), 0);
    L.assign((size_t)juce::jmax(block, 512), 0.0f); R = L;
}
/* every 32 samples: the knobs, gliding (no zipper noise) */
void NachteuleProcessor::controls()
{
    const auto t = preamp(*this);
    auto glide = [](float &a, float b) { a += (b - a) * 0.12f; };
    glide(now.comp, t.comp); glide(now.drive, t.drive); glide(now.low, t.low); glide(now.mid, t.mid); glide(now.midHz, t.midHz); glide(now.high, t.high);
    glide(now.panRate, t.panRate); glide(now.panDepth, t.panDepth); now.panWave = t.panWave;
    pre.set(now); engine.setVoicing(voicing(*this));
    ne::FxParams f; f.choRate = value(CRATE); f.choDepth = value(CDEPTH); f.choMix = value(CMIX); f.rvDecay = value(RDECAY); f.rvTone = value(RTONE); f.rvMix = value(RMIX);
    f.dlTime = value(DTIME); f.dlFb = value(DFEED); f.dlMix = value(DMIX); fx.set(f);
}
void NachteuleProcessor::handle(const juce::MidiMessage &m)
{
    if (m.isNoteOn()) {
        const int n = m.getNoteNumber();
        int below = 0; for (int i = 0; i < n; i++) if (down[i] > 0) below = 1;
        engine.noteOn(n, 0.12f + 0.88f * m.getFloatVelocity(), below && n < 56 ? 0.45f * juce::jmin(1.0f, (float)(56 - n) / 8.0f) : 0.0f);      /* CLEAR LOW: crowded low notes make room for the lowest */
        down[n]++; int k = n; while (k < ne::LO) k += 12; while (k > ne::HI) k -= 12; struck[juce::jlimit(0, ne::SHOWN - 1, k - ne::LO - ne::E1)]++;
    } else if (m.isNoteOff()) {
        const int n = m.getNoteNumber(); down[n] = 0; engine.noteOff(n);
    } else if (m.isController() && m.getControllerNumber() == 64) engine.pedal((float)m.getControllerValue() / 127.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.allOff(); std::fill(std::begin(down), std::end(down), 0); }
}
void NachteuleProcessor::render(float *l, float *r, int n)
{
    float mid[32], side[32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int part = juce::jmin(n, untilControls); engine.render(mid, side, part); const float level = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        for (int i = 0; i < part; i++) { pre.run(mid[i], side[i], l[i], r[i]); vol += (level - vol) * 0.002f; l[i] *= vol * 0.45f; r[i] *= vol * 0.45f; fx.run(l[i], r[i]); }
        l += part; r += part; n -= part; untilControls -= part;
    }
}
void NachteuleProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    if ((int)L.size() < n) { L.assign((size_t)n, 0.0f); R = L; }
    int pos = 0;
    for (const auto meta : midi) {
        const int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { render(L.data() + pos, R.data() + pos, at - pos); pos = at; }
        const auto msg = meta.getMessage();
        if (!midiLearn.handle(msg, *this)) handle(msg);
    }
    if (pos < n) render(L.data() + pos, R.data() + pos, n - pos);
    if (buf.getNumChannels() >= 2) { buf.copyFrom(0, 0, L.data(), n); buf.copyFrom(1, 0, R.data(), n); }
    else if (buf.getNumChannels() == 1) for (int i = 0; i < n; i++) buf.setSample(0, i, 0.5f * (L[(size_t)i] + R[(size_t)i]));
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float lv[ne::SHOWN] {}; bool up[ne::SHOWN] {};      /* the panel shows 73 keys; what lies outside moves the outermost */
    for (int k = 0; k < ne::NK; k++) { const int i = juce::jlimit(0, ne::SHOWN - 1, k - ne::E1); lv[i] = juce::jmax(lv[i], engine.level(k)); up[i] |= engine.open(k); }
    for (int i = 0; i < ne::SHOWN; i++) { shown[i] = lv[i]; lifted[i] = up[i]; }
    const float sway = now.panDepth * pre.sway(); lamp[0] = juce::jlimit(0.0f, 1.0f, 0.5f - 0.5f * sway); lamp[1] = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * sway);
}
void NachteuleProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    program = index; setUserName({});
    float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def;
    for (auto &s : presets()[(size_t)index].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (p != VOL) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void NachteuleProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState();
    st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr);
    midiLearn.save(st, *this);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void NachteuleProcessor::setStateInformation(const void *data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            auto t = juce::ValueTree::fromXml(*xml);
            uiScale = (double)t.getProperty("uiScale", 0.0);
            program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString());
            midiLearn.load(t, *this); apvts.replaceState(t);
        }
}
juce::AudioProcessorEditor *NachteuleProcessor::createEditor() { return new NachteuleEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new NachteuleProcessor(); }
