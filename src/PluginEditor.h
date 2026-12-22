/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
/* A plain working panel for the listening versions: every control in reach, the 73 tines glow behind glass. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdKofi.h"

namespace nt_ui {
class Panel;
class Control : public juce::Component      /* a knob; WAVE and CLEAR LOW are buttons */
{
public:
    Control(Panel &p, int param);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { over = false; repaint(); }
    juce::String text() const;
    const int param; const bool button;
    float drawn = -1;
private:
    Panel &panel; float start = 0; bool open = false, over = false;
};
class Tines : public juce::Component
{
public:
    explicit Tines(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    bool step();
private:
    Panel &panel; float glow[ne::NK] {};
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1200, H = 660;
    explicit Panel(NachteuleProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    NachteuleProcessor &proc;
    juce::OwnedArray<Control> controls;
    Tines tines;
    swtd::KofiButton kofi;
    juce::Image tag;
private:
    void timerCallback() override;
    int seen = -1;
};
}
class NachteuleEditor : public juce::AudioProcessorEditor
{
public:
    explicit NachteuleEditor(NachteuleProcessor &);
    ~NachteuleEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff121013)); }
    void resized() override;
    nt_ui::Panel panel;
private:
    NachteuleProcessor &proc; bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NachteuleEditor)
};
