/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "WindowSize.h"
using namespace nt_ui; using namespace nt; using juce::Colour;

namespace {
const Colour INK(0xffece4d8), DIM(0xff9d948a), AMBER(0xffffa445), PLATE(0xff1f1b20), LINE(0xff39323a);
juce::Font font(float h, bool bold = true) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
struct Group { const char *title; int x, y, w; std::vector<int> p; };
const std::vector<Group> &groups()
{
    static const std::vector<Group> g {
        { "TINE", 30, 250, 616, { VOICING, DISTANCE, HAMMER, BELL, DECAY, NOISE, CLEARLOW } },
        { "PREAMP", 666, 250, 504, { COMP, DRIVE, LOW, MID, FREQ, HIGH } },
        { "VIBRATO", 30, 436, 270, { VRATE, VDEPTH, VWAVE } }, { "CHORUS", 320, 436, 270, { CRATE, CDEPTH, CMIX } },
        { "PHASER", 610, 436, 270, { PRATE, PDEPTH, PMIX } }, { "DELAY", 900, 436, 270, { DTIME, DFEED, DMIX } } };
    return g;
}
constexpr int GH = 168, CW = 80, CH = 112;
const juce::Rectangle<int> GLASS(30, 86, 1140, 144), PREV(424, 24, 40, 40), NEXT(736, 24, 40, 40), NAME(464, 24, 272, 40);
}

Control::Control(Panel &p, int pr) : param(pr), button(pr == VWAVE || pr == CLEARLOW), panel(p) { setMouseCursor(button ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor); }
juce::String Control::text() const
{
    const float v = panel.proc.value(param); auto &d = DEF[param];
    if (param == CLEARLOW) return v > 0.5f ? "ON" : "OFF";
    if (param == VWAVE) { const char *n[] = { "SQUARE", "RAMP", "TRIANGLE", "SINE" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    const juce::String u(d.unit);
    if (u == "dB") return (v > 0.05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (u == "Hz") return juce::String(v, v < 10 ? 2 : 0) + " Hz";
    if (u == "s") return juce::String(juce::roundToInt(v * 1000)) + " ms";
    if (u == "x") return juce::String(v, 2) + " x";
    const int pc = juce::roundToInt(v * 100); return (d.lo < 0 && pc > 0 ? "+" : "") + juce::String(pc);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); drawn = n;
    const bool learn = panel.proc.midiLearn.isLearning(pr->getParameterIndex());
    const float cx = (float)getWidth() * 0.5f, cy = 40;
    if (button) {
        const bool lit = param == VWAVE || n > 0.5f; juce::Rectangle<float> r(cx - 34, cy - 15, 68, 30);
        g.setColour(Colour(0xff151216)); g.fillRoundedRectangle(r, 5); g.setColour(lit ? AMBER.withAlpha(0.75f) : LINE); g.drawRoundedRectangle(r, 5, 1.4f);
        g.setColour(lit ? AMBER : DIM); g.setFont(font(12)); g.drawText(text(), r, juce::Justification::centred, false);
    } else {
        constexpr float A = 2.356f; const float R = 29, a = -A + 2 * A * n, z = -A + 2 * A * pr->convertTo0to1(juce::jlimit(DEF[param].lo, DEF[param].hi, 0.0f));
        juce::Path t; t.addCentredArc(cx, cy, R + 6, R + 6, 0, -A, A, true); g.setColour(LINE); g.strokePath(t, juce::PathStrokeType(3));
        const float from = DEF[param].lo < 0 && DEF[param].hi > 0 ? z : -A;
        juce::Path v; v.addCentredArc(cx, cy, R + 6, R + 6, 0, juce::jmin(from, a), juce::jmax(from, a) + 0.001f, true); g.setColour(AMBER); g.strokePath(v, juce::PathStrokeType(3));
        g.setGradientFill(juce::ColourGradient(Colour(0xff4b444c), cx - 14, cy - R, Colour(0xff18151a), cx + 14, cy + R, false)); g.fillEllipse(cx - R, cy - R, 2 * R, 2 * R);
        g.setGradientFill(juce::ColourGradient(Colour(0xff39333a), cx, cy - R, Colour(0xff28232a), cx, cy + R, false)); g.fillEllipse(cx - R + 4, cy - R + 4, 2 * R - 8, 2 * R - 8);
        g.setColour(INK); g.drawLine(cx + std::sin(a) * 10, cy - std::cos(a) * 10, cx + std::sin(a) * 23, cy - std::cos(a) * 23, 3);
    }
    if (learn) { g.setColour(AMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 6, 2); }
    g.setColour(over || open ? AMBER : INK); g.setFont(font(13.5f));
    if (param == VOL && !(over || open)) return;
    g.drawText((over || open) && !button ? text() : juce::String(DEF[param].name), 0, param == VOL ? 66 : 80, getWidth(), param == VOL ? 16 : 20, juce::Justification::centred, false);
}
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    start = p->getValue(); open = true; swtd::gestureBegin(p);
    if (button) { const int n = p->getNumSteps(); p->setValueNotifyingHost((float)((juce::roundToInt(start * (float)(n - 1)) + 1) % n) / (float)(n - 1)); }
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open || button) return;
    panel.proc.param(param)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 200.0f)));
}
void Control::mouseUp(const juce::MouseEvent &) { if (open) { open = false; swtd::gestureEnd(panel.proc.param(param)); repaint(); } }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (button || e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0 || button) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f));
}

bool Tines::step()
{
    bool moved = false;
    for (int i = 0; i < ne::NK; i++) { const float t = std::pow(juce::jlimit(0.0f, 1.0f, panel.proc.level(i) * 1.3f), 0.45f), o = glow[i]; glow[i] += (t - o) * (t > o ? 0.7f : 0.25f); if (glow[i] < 0.004f) glow[i] = 0; moved |= std::abs(glow[i] - o) > 0.002f || (o > 0 && glow[i] <= 0); }
    return moved;
}
void Tines::paint(juce::Graphics &g)
{
    const float w = (float)getWidth(), h = (float)getHeight(), dx = (w - 60) / (float)ne::NK;
    for (int i = 0; i < ne::NK; i++) {
        const float x = 30 + dx * ((float)i + 0.5f), len = 98 - 66 * std::pow((float)i / (ne::NK - 1), 0.75f), top = 18, a = glow[i];
        if (a > 0) for (int k = 4; k > 0; k--) { const float s = (float)k * 2.6f; g.setColour(AMBER.withAlpha(0.11f * a)); g.fillRoundedRectangle(x - 1.5f - s, juce::jmax(2.0f, top - s), 3 + 2 * s, len + 2 * s, s + 1.5f); }
        g.setColour(Colour(0xff4d4549).interpolatedWith(a > 0.6f ? Colour(0xfffff0d0) : AMBER, juce::jmin(1.0f, a * 1.6f))); g.fillRoundedRectangle(x - 1.5f, top, 3, len, 1.5f);
    }
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.05f), 0, 0, juce::Colours::transparentWhite, w * 0.25f, h, false)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 8);
}

Panel::Panel(NachteuleProcessor &p) : proc(p), tines(*this)
{
    setSize(W, H);
    for (auto &gr : groups()) {
        const int n = (int)gr.p.size(), cell = (gr.w - 20) / n;
        for (int i = 0; i < n; i++) { auto *c = controls.add(new Control(*this, gr.p[(size_t)i])); c->setBounds(gr.x + 10 + cell * i + (cell - CW) / 2, gr.y + 42, CW, CH); addAndMakeVisible(c); }
    }
    auto *v = controls.add(new Control(*this, VOL)); v->setBounds(1090, 4, CW, 82); addAndMakeVisible(v);
    tines.setBounds(GLASS); addAndMakeVisible(tines);
    kofi.setBounds(30, 616, 30, 30); addAndMakeVisible(kofi);
    tag = juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, (size_t)BinaryData::swtdr34mztag_pngSize);
    startTimerHz(30);
}
void Panel::paint(juce::Graphics &g)
{
    g.setGradientFill(juce::ColourGradient(Colour(0xff2a252b), 0, 0, Colour(0xff151216), 0, (float)H, false)); g.fillAll();
    g.setColour(INK); g.setFont(font(34).withExtraKerningFactor(0.08f)); g.drawText("NACHTEULE", 30, 22, 370, 44, juce::Justification::centredLeft, false);
    g.setColour(PLATE); g.fillRoundedRectangle(PREV.getUnion(NEXT).toFloat(), 6); g.setColour(LINE); g.drawRoundedRectangle(PREV.getUnion(NEXT).toFloat(), 6, 1.2f);
    auto arrow = [&](juce::Rectangle<int> r, float d) { auto c = r.getCentre().toFloat(); juce::Path t; t.addTriangle(c.x - d * 5, c.y - 8, c.x - d * 5, c.y + 8, c.x + d * 7, c.y); g.setColour(AMBER); g.fillPath(t); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(INK); g.setFont(font(18)); g.drawText(proc.getProgramName(proc.program), NAME, juce::Justification::centred, false);
    g.setColour(Colour(0xff0c0a0d)); g.fillRoundedRectangle(GLASS.toFloat(), 8); g.setColour(LINE); g.drawRoundedRectangle(GLASS.toFloat(), 8, 1.4f);
    for (auto &gr : groups()) {
        juce::Rectangle<float> r((float)gr.x, (float)gr.y, (float)gr.w, (float)GH);
        g.setColour(PLATE); g.fillRoundedRectangle(r, 8); g.setColour(LINE); g.drawRoundedRectangle(r, 8, 1.2f);
        g.setColour(DIM); g.setFont(font(14).withExtraKerningFactor(0.12f)); g.drawText(gr.title, r.removeFromTop(34).withTrimmedLeft(16), juce::Justification::centredLeft, false);
    }
    g.setColour(DIM); g.setFont(font(12.5f, false)); g.drawText("listening version  -  right click: MIDI learn  -  double click: start value", 0, 616, W, 30, juce::Justification::centred, false);
    g.setColour(INK); g.setFont(font(13.5f)); g.drawText("VOLUME", 1000, 33, 84, 22, juce::Justification::centredRight, false);
    if (tag.isValid()) g.drawImageWithin(tag, 1030, 618, 140, 26, juce::RectanglePlacement::xRight | juce::RectanglePlacement::yMid);
}
void Panel::step(int d) { const int n = proc.getNumPrograms(); proc.setCurrentProgram((proc.program + d + n) % n); }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    if (PREV.contains(e.getPosition())) step(-1);
    else if (NEXT.contains(e.getPosition())) step(1);
    else if (NAME.contains(e.getPosition())) {
        juce::PopupMenu m; for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(i + 1, proc.getProgramName(i), true, i == proc.program);
        juce::Component::SafePointer<Panel> me(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(NAME)), [me](int r) { if (me != nullptr && r > 0) me->proc.setCurrentProgram(r - 1); });
    }
}
void Panel::timerCallback()
{
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-4f || proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (tines.step()) tines.repaint();
    if (seen != proc.program) { seen = proc.program; repaint(PREV.getUnion(NEXT)); }
}

NachteuleEditor::NachteuleEditor(NachteuleProcessor &p) : AudioProcessorEditor(p), panel(p), proc(p)
{
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(Panel::W / 2, Panel::H / 2, Panel::W * 2, Panel::H * 2);
    getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    double s = proc.uiScale > 0.1 ? proc.uiScale : winsize::last(1.0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double most = juce::jmin(a.getWidth() * 0.9 / Panel::W, a.getHeight() * 0.85 / Panel::H); s = juce::jmin(s, most); }
    s = juce::jlimit(0.5, 2.0, s);
    setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true;
}
NachteuleEditor::~NachteuleEditor() { if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
void NachteuleEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTransform(juce::AffineTransform::scale(s)); panel.setTopLeftPosition(0, 0);
    if (ready) proc.uiScale = s;
}
