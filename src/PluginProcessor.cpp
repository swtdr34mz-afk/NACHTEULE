/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
#include "WindowSize.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace nt;

juce::String nt::shownAs(int param, float v)
{
    auto &d = DEF[param];
    if (param == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (param == CLEARLOW) return v > 0.5f ? "ON" : "OFF";
    if (param == VWAVE) { const char *n[] = { "SQUARE", "RAMP", "TRIANGLE", "SINE" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    const juce::String u(d.unit);
    if (u == "dB") return (v > 0.05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (u == "Hz") return (v < 10 ? juce::String(v, 2) : juce::String(juce::roundToInt(v))) + " Hz";
    if (u == "s") return juce::String(juce::roundToInt(v * 1000)) + " ms";
    if (u == "sec") return juce::String(v, 1) + " s";
    if (u == "x") return juce::String(ne::decayOf(v), 2) + " x";
    const int pc = juce::roundToInt(v * 100); return (d.lo < 0 && pc > 0 ? "+" : "") + juce::String(pc);
}
juce::AudioProcessorValueTreeState::ParameterLayout NachteuleProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p];
        const juce::ParameterID id { d.id, 1 };
        const juce::String name = juce::String(GROUP[p]) + " " + juce::String(d.name).toLowerCase();
        if (p == SAG) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "off", "light", "medium", "heavy" }, 3)); continue; }
        if (p == CLEARLOW) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "off", "on" }, 1)); continue; }
        if (p == VWAVE) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "square", "ramp", "triangle", "sine" }, 3)); continue; }
        juce::NormalisableRange<float> r(d.lo, d.hi);
        r.setSkewForCentre(d.mid);
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, r, d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { const float v = t.getFloatValue(); const juce::String u(DEF[p].unit); if (u == "x") { float a = DEF[p].lo, b = DEF[p].hi; for (int i = 0; i < 24; i++) { const float m = 0.5f * (a + b); (ne::decayOf(m) < v ? a : b) = m; } return 0.5f * (a + b); } return u == "s" ? v * 0.001f : u.isEmpty() ? v * 0.01f : v; })));
    }
    return l;
}
NachteuleProcessor::NachteuleProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "NACHTEULE", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("touch", 3)); k != 3) params[SAG]->setValueNotifyingHost((float)k / 3.0f);
}
bool NachteuleProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo();
}
static ne::Voicing voicing(const NachteuleProcessor &p)
{
    ne::Voicing v; v.voicing = p.value(VOICING); v.distance = p.value(DISTANCE); v.hammer = p.value(HAMMER); v.bell = 0.5f * p.value(BELL);
    v.decay = ne::decayOf(p.value(DECAY)); v.mechanics = ne::noiseOf(p.value(NOISE)); v.click = ne::clickOf(p.value(NOISE)); v.spread = p.value(SPREAD); v.cleanLow = p.value(CLEARLOW) > 0.5f ? 1.0f : 0.0f; return v;
}
static ne::PreParams preamp(const NachteuleProcessor &p)
{
    ne::PreParams q; q.comp = p.value(COMP); q.drive = p.value(DRIVE); q.low = p.value(LOW); q.mid = p.value(MID); q.midHz = p.value(FREQ); q.high = p.value(HIGH);
    q.panRate = p.value(VRATE); q.panDepth = p.value(VDEPTH); q.panWave = juce::roundToInt(p.value(VWAVE)); return q;
}
void NachteuleProcessor::prepareToPlay(double sr, int block)
{
    engine.prepare(sr, voicing(*this));
    now = preamp(*this); pre.prepare(sr); sag.prepare(sr); waiting = 0; pre.set(now); fx.prepare(sr); setLatencySamples(fx.latency());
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
    sag.set(value(SAG) / 3.0f); pre.set(now); engine.setVoicing(voicing(*this));
    ne::FxParams f; f.choRate = value(CRATE); f.choDepth = value(CDEPTH); f.choMix = value(CMIX); f.rvDecay = value(RDECAY); f.rvTone = value(RTONE); f.rvMix = value(RMIX);
    f.dlTime = value(DTIME); f.dlFb = value(DFEED); f.dlMix = value(DMIX); fx.set(f);
}
void NachteuleProcessor::handle(const juce::MidiMessage &m)
{
    if (m.isNoteOn()) {
        if (tuning.skips(m.getNoteNumber())) return;
        const int n = m.getNoteNumber();
        int below = 0; for (int i = 0; i < n; i++) if (down[i] > 0) below = 1;
        const float s = value(SAG) / 3.0f, v = m.getFloatVelocity(); Move h; h.on = true; h.note = n;
        h.speed = s > 0 ? 0.12f * (1 - 0.75f * s) + (1 - 0.12f * (1 - 0.75f * s)) * std::pow(v, 1 + 0.9f * s) : 0.12f + 0.88f * v;      /* a heavier key wants more force for the same tone */
        h.cut = below && n < 56 ? 0.45f * juce::jmin(1.0f, (float)(56 - n) / 8.0f) : 0.0f;      /* CLEAR LOW: crowded low notes make room for the lowest */
        h.in = lag[n] = juce::roundToInt(s * (3.0f + 24.0f * std::pow(1 - v, 1.4f)) * 0.001f * (float)getSampleRate());
        put(h); down[n]++;
    } else if (m.isNoteOff()) {
        const int n = m.getNoteNumber(); down[n] = 0; Move h; h.note = n; h.in = lag[n]; put(h);
    } else if (m.isController() && m.getControllerNumber() == 64) engine.pedal((float)m.getControllerValue() / 127.0f);
    else if (m.isController() && m.getControllerNumber() == 121) engine.pedal(0.0f);   /* (121: all controllers back - the pedal is up) */
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { engine.allOff(); waiting = 0; std::fill(std::begin(down), std::end(down), 0); }
}
void NachteuleProcessor::put(Move h)
{
    for (int i = 0; i < waiting; i++) if (moves[i].note == h.note) h.in = juce::jmax(h.in, moves[i].in + 1);      /* one key never overtakes itself */
    if (h.in <= 0 || waiting >= 256) run(h); else moves[waiting++] = h;
}
void NachteuleProcessor::run(const Move &h)
{
    if (!h.on) { engine.noteOff(h.note); return; }
    engine.noteOn(h.note, h.speed, h.cut); int k = h.note; while (k < ne::LO) k += 12; while (k > ne::HI) k -= 12; struck[juce::jlimit(0, ne::SHOWN - 1, k - ne::LO - ne::E1)]++;
}
void NachteuleProcessor::render(float *l, float *r, int n)
{
    float mid[32], side[32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        int part = juce::jmin(n, untilControls); for (int i = 0; i < waiting; i++) part = juce::jmin(part, juce::jmax(1, moves[i].in));
        engine.render(mid, side, part); const float level = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        for (int i = 0; i < part; i++) { pre.run(mid[i], side[i], l[i], r[i]); sag.run(l[i], r[i]); vol += (level - vol) * 0.002f; l[i] *= vol * 0.45f; r[i] *= vol * 0.45f; fx.run(l[i], r[i]); }
        l += part; r += part; n -= part; untilControls -= part;
        for (int i = 0; i < waiting; i++) moves[i].in -= part;
        for (int i = 0; i < waiting;) { if (moves[i].in > 0) { i++; continue; } const Move h = moves[i]; for (int j = i + 1; j < waiting; j++) moves[j - 1] = moves[j]; waiting--; run(h); }
    }
}
void NachteuleProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; tuning.update(); engine.tuned = tuning.semis;
    const int n = buf.getNumSamples();
    if (L.empty()) return;
    /* in pieces of the buffer's size: a host may send more than it announced, and nothing is allocated here */
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); }
        else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, 0.5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    int pos = 0;
    for (const auto meta : midi) {
        const int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { out(pos, at); pos = at; }
        const auto msg = meta.getMessage();
        if (!midiLearn.handle(msg, *this)) handle(msg);
    }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float lv[ne::SHOWN] {}; bool up[ne::SHOWN] {};      /* the panel shows 73 keys; what lies outside moves the outermost */
    for (int k = 0; k < ne::NK; k++) { const int i = juce::jlimit(0, ne::SHOWN - 1, k - ne::E1); lv[i] = juce::jmax(lv[i], engine.level(k)); up[i] |= engine.open(k); }
    for (int i = 0; i < ne::SHOWN; i++) { shown[i] = lv[i]; lifted[i] = up[i]; }
    const float sway = now.panDepth * pre.sway(); lamp[0] = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * sway); lamp[1] = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * sway);
}
void NachteuleProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    program = index; setUserName({});
    float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def;
    for (auto &s : presets()[(size_t)index].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void NachteuleProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState();
    st.setProperty("uiScale", uiScale, nullptr); st.setProperty("curve", CURVE, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr);
    midiLearn.save(st, *this);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void NachteuleProcessor::setStateInformation(const void *data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            auto t = juce::ValueTree::fromXml(*xml);
            if ((int)t.getProperty("curve", 1) < CURVE) for (int p : { DECAY, NOISE }) {
                auto c = t.getChildWithProperty("id", DEF[p].id); const float v = c.isValid() ? (float)c.getProperty("value", 0.0) : 0.0f;
                if (c.isValid() && std::isfinite(v)) c.setProperty("value", fromBefore(p, v), nullptr);
            }
            uiScale = (double)t.getProperty("uiScale", 0.0);
            program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString());
            midiLearn.load(t, *this); apvts.replaceState(t);
        }
}
juce::AudioProcessorEditor *NachteuleProcessor::createEditor() { return new NachteuleEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new NachteuleProcessor(); }
