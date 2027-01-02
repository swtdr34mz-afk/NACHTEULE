/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
/* The instrument with its lid open: hammers, tines, tone bars and pickups move with every note; below them the front.
 * All parts are rendered 3D models (tools/design), this code only moves them. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"

namespace nt_ui {
class Panel;
class Control : public juce::Component      /* a knob; WAVE has four places; SAG and CLEAR LOW are the lamps beside the name */
{
public:
    Control(Panel &p, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    juce::String text() const;
    const int param; const bool wave, lamp;
    float drawn = -1;
private:
    void wear(int size);
    Panel &panel; float start = 0; bool open = false; const float shade; juce::Image made; int madeFor = 0;
};
class Action : public juce::Component       /* the 73 keys' mechanics */
{
public:
    explicit Action(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(false); }
    void paint(juce::Graphics &) override;
    void step(float dt);
    void fit(int w, int h);
    bool still() const;
private:
    enum { STATES = 10 };
    struct Key { int seen = 0; float t = 9, gone = 9, swing = 0; bool open = false; int a = 0, b = 0; float mix = 0, light = 0; int da = 0, db = 0; float dmix = 0, dlight = 0; /* d..: as drawn */ };
    void draw(int from, int to);
    Panel &panel; Key key[ne::SHOWN]; pics::Rgb state[STATES]; juce::Image out; bool first = true;
};
/* the ? in the instrument's own light */
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(NachteuleProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;      /* what the display shows there, for the tooltips */
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);                 /* the pictures for this many pixels per unit */
    void show(const Control *c) { shown = c; repaint(1056, 516, 358, 46); }
    void tick(float dt);
    NachteuleProcessor &proc;
    juce::OwnedArray<Control> controls;
    Action action;
    swtd::KofiButton kofi;
    Help help { "nachteule" };
    juce::Image back, tag; std::vector<juce::Image> knob; double px = 0; int knobSize = 0;
    juce::Typeface::Ptr face; float light() const { return juce::jmax(0.0f, lampLight); }
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; const Control *shown = nullptr; juce::String seen, note; double noteEnd = 0; float eye[2] { 0.5f, 0.5f }, lampLight = -1; double last = 0; float glow = 0;
};
}
class NachteuleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NachteuleEditor(NachteuleProcessor &);
    ~NachteuleEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0a0a)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); }
    nt_ui::Panel panel;
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    NachteuleProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NachteuleEditor)
};
