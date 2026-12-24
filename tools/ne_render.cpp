/* the panel as a picture, and its tests: nothing overlaps, every control moves its parameter, the state comes back, all presets sound */
#include "../src/PluginEditor.h"
#include "../src/UserPresets.h"
#include "../src/TipsText.h"
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui; int bad = 0; auto ok = [&](bool c, const juce::String &n) { std::cout << (c ? "ok   " : "FAIL ") << n << "\n"; if (!c) bad++; };
    NachteuleProcessor p; p.setPlayConfigDetails(0, 2, 48000, 256); p.prepareToPlay(48000, 256);
    for (int i = 0; i < nt::NPARAM; i++) ok(std::abs(p.value(i) - nt::DEF[i].def) < 0.01f, juce::String("start value ") + nt::DEF[i].id);
    auto run = [&](double s, juce::MidiBuffer first) { juce::AudioBuffer<float> b(2, 256); float pk = 0; for (int i = 0; i < s * 48000 / 256; i++) { p.processBlock(b, first); first.clear(); pk = juce::jmax(pk, b.getMagnitude(0, 256)); } return pk; };
    juce::MidiBuffer chord; for (int n : { 41, 52, 57, 60, 64, 72 }) chord.addEvent(juce::MidiMessage::noteOn(1, n, 0.7f), 0);
    juce::MidiBuffer off; off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    for (int i = 0; i < p.getNumPrograms(); i++) { p.setCurrentProgram(i); run(0.5, off); const float k = run(1.5, chord); ok(k > 0.05f && k < 0.72f, p.getProgramName(i) + " peak " + juce::String(k, 3)); }
    p.setCurrentProgram(2); juce::MemoryBlock st; p.getStateInformation(st); p.setCurrentProgram(0); p.setStateInformation(st.getData(), (int)st.getSize()); ok(p.program == 2 && std::abs(p.value(nt::CMIX) - 0.5f) < 0.01f, "the state comes back"); p.setCurrentProgram(0); run(0.4, chord);
    { /* SAG: soft keys speak later than hard ones, no key hangs, the sounds leave it alone */
        auto *sg = p.param(nt::SAG); ok(p.value(nt::SAG) == 3, "SAG starts heavy"); sg->setValueNotifyingHost(0.0f); auto first = [&](float v) { run(4, off); juce::AudioBuffer<float> b(2, 16); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(1, 60, v), 0); int at = -1; for (int i = 0; i < 300 && at < 0; i++) { p.processBlock(b, m); m.clear(); if (p.level(32) > 0) at = i; } juce::MidiBuffer o; o.addEvent(juce::MidiMessage::noteOff(1, 60), 0); p.processBlock(b, o); return at * 16 / 48.0f; };
        const float a0 = first(0.3f); sg->setValueNotifyingHost(1.0f); const float s1 = first(0.25f), h1 = first(1.0f); std::cout << "     first tone: off " << a0 << " ms, heavy soft " << s1 << " ms, heavy hard " << h1 << " ms\n"; ok(s1 > h1 + 8 && s1 < 32 && h1 < 8, "a soft key takes longer");
        juce::MidiBuffer m; juce::Random rnd(3); for (int i = 0; i < 400; i++) { const int n = 40 + rnd.nextInt(40), t = rnd.nextInt(24000); m.addEvent(juce::MidiMessage::noteOn(1, n, 0.1f + 0.9f * rnd.nextFloat()), t); m.addEvent(juce::MidiMessage::noteOff(1, n), t + rnd.nextInt(900)); }
        for (int n = 40; n < 80; n++) m.addEvent(juce::MidiMessage::noteOff(1, n), 24990); juce::AudioBuffer<float> big(2, 25000); p.prepareToPlay(48000, 25000); p.processBlock(big, m); run(0.3, {}); bool hang = false; for (int i = 0; i < 73; i++) hang |= p.open(i); ok(!hang, "no key hangs after wild playing"); 
        p.setCurrentProgram(2); ok(p.value(nt::SAG) == 3, "a sound does not change SAG"); const float k = (run(2, off), run(1.5, chord)); ok(k > 0.05f && k < 0.72f, "SAG heavy, peak " + juce::String(k, 3)); p.setCurrentProgram(0); run(0.5, off); p.prepareToPlay(48000, 256); }
    { const auto old = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("NACHTEULE").getChildFile("Presets"); old.createDirectory(); old.getChildFile("MOVED TEST.nachteule").replaceWithText("<NACHTEULE drive=\"0.42\"/>");
      ok(userpresets::names().contains("MOVED TEST") && !old.exists() && userpresets::load(p, "MOVED TEST") && std::abs(p.value(nt::DRIVE) - 0.42f) < 0.001f, "sounds from the listening versions move along"); userpresets::file("MOVED TEST").deleteFile(); p.setCurrentProgram(0); }
    { /* projects and sounds from 1.0 keep their DECAY and NOISE; new ones come back as they were left */
        auto real = [&] { return std::pair<float, float>(ne::decayOf(p.value(nt::DECAY)), ne::noiseOf(p.value(nt::NOISE))); }; auto near = [](float a, float b) { return std::abs(a - b) < 0.02f; };
        for (auto o : { std::pair<float, float>(1.3f, 1.5f), { 0.3f, 0.4f }, { 2.0f, 2.0f }, { 0.8f, 0.0f } }) {
            auto t = p.apvts.copyState(); for (auto c : t) { if (c["id"] == juce::var("decay")) c.setProperty("value", o.first, nullptr); if (c["id"] == juce::var("noise")) c.setProperty("value", o.second, nullptr); } t.removeProperty("curve", nullptr);
            juce::MemoryBlock b; if (auto x = t.createXml()) juce::AudioProcessor::copyXmlToBinary(*x, b); p.setStateInformation(b.getData(), (int)b.getSize()); auto r = real(); ok(near(r.first, o.first) && near(r.second, o.second), "a 1.0 project keeps DECAY " + juce::String(o.first) + ", NOISE " + juce::String(o.second));
            const float d = p.value(nt::DECAY), n = p.value(nt::NOISE); p.getStateInformation(b); p.setCurrentProgram(1); p.setStateInformation(b.getData(), (int)b.getSize()); ok(near(d, p.value(nt::DECAY)) && near(n, p.value(nt::NOISE)), "  and saved again it stays there");
            userpresets::file("OLD ONE").replaceWithText("<NACHTEULE format=\"1\" decay=\"" + juce::String(o.first) + "\" noise=\"" + juce::String(o.second) + "\"/>"); userpresets::load(p, "OLD ONE"); r = real(); ok(near(r.first, o.first) && near(r.second, o.second), "  a 1.0 sound too"); }
        userpresets::file("OLD ONE").deleteFile(); p.setCurrentProgram(0); ok(near(p.value(nt::NOISE), 1), "INIT afterwards"); }
    { /* a host that sends more than it announced; the same notes in one big block or in small ones */
        auto take = [&](int block) { p.prepareToPlay(48000, 512); std::vector<float> o; juce::AudioBuffer<float> b(2, block); juce::MidiBuffer m(chord); for (int i = 0; i < 12288; i += block) { p.processBlock(b, m); m.clear(); o.insert(o.end(), b.getReadPointer(0), b.getReadPointer(0) + block); } return o; };
        p.param(nt::VDEPTH)->setValueNotifyingHost(0.0f); take(256); const auto a = take(256), c = take(4096); double d = 0, s = 0; for (size_t i = 0; i < a.size(); i++) { d += std::pow(a[i] - c[i], 2); s += a[i] * a[i]; } ok(s > 0 && d < s * 1e-4, "a block larger than announced"); p.setCurrentProgram(0); p.prepareToPlay(48000, 256); }
    { /* the player's own sounds */
        const juce::String t = "TEST " + juce::String::toHexString(juce::Random::getSystemRandom().nextInt()); auto *d = p.param(nt::DRIVE); d->setValueNotifyingHost(0.31f); const auto n = userpresets::save(p, t, {}); ok(n == t.toUpperCase(), "own sound saved"); ok(p.userName() == n && userpresets::names().contains(n), "own sound in the list");
        const auto n2 = userpresets::save(p, t, {}); ok(n2 == n + " 2", "a second one with this name replaces nothing"); d->setValueNotifyingHost(0.9f); p.setCurrentProgram(1); ok(p.userName().isEmpty(), "a built-in sound clears the name");
        ok(userpresets::load(p, n) && std::abs(d->getValue() - 0.31f) < 0.001f, "own sound comes back"); juce::MemoryBlock b; p.getStateInformation(b); p.setCurrentProgram(0); p.setStateInformation(b.getData(), (int)b.getSize()); ok(p.userName() == n, "its name comes back with the project");
        ok(userpresets::save(p, " ../ ", {}).isEmpty() || !userpresets::folder().getParentDirectory().getChildFile(".nachteule").exists(), "a bad name stays in the folder"); userpresets::file(n).deleteFile(); userpresets::file(n2).deleteFile(); p.setCurrentProgram(0); run(0.4, chord); }
    { /* a new player sees the welcome card, once */
        welcome::stateFile("NACHTEULE").deleteFile(); std::unique_ptr<juce::AudioProcessorEditor> w(p.createEditor()); w->setSize(1500, 960); static_cast<NachteuleEditor &>(*w).sharp(); const auto im = w->createComponentSnapshot(w->getLocalBounds());
        const juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots").getChildFile("welcome.png")); f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o);
        ok(welcome::pending("NACHTEULE"), "the welcome card waits for a new player"); welcome::seen("NACHTEULE"); }
    std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto &ed = dynamic_cast<NachteuleEditor &>(*e); auto &pa = ed.panel;
    ok(pa.controls.size() == nt::NPARAM, "every parameter has a control");
    for (int i = 0; i < nt::NPARAM; i++) { int n = 0; for (auto *c : pa.controls) n += c->param == i; ok(n == 1, juce::String("one control for ") + nt::DEF[i].id); }
    /* the edges: a point just inside each knob hits this knob and no neighbour */
    for (auto *a : pa.controls) { if (a->lamp) { const int x = a->getWidth() - 3; for (auto q : { juce::Point<int>(2, 2), { x, 2 }, { 2, 49 }, { x, 49 } }) ok(pa.getComponentAt(a->getPosition() + q) == a, "edge of the lamp"); continue; } const float r = 40.0f; const float c = (float)a->getWidth() * 0.5f - 6.0f; for (int k = 0; k < 8; k++) { const float w = (float)k * 0.7854f; const auto at = a->getPosition().toFloat() + juce::Point<float>(c + r * std::cos(w), c + r * std::sin(w)); if (pa.getComponentAt(at) != a) ok(false, juce::String("edge ") + nt::DEF[a->param].id); } }
    for (int i = 0; i < nt::NPARAM; i++) { auto *q = p.param(i); bool fine = true; for (float v : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) { const auto w = q->getText(v, 64); fine &= w.isNotEmpty() && w.length() < 12 && std::abs(q->getValueForText(w) - v) < (i == nt::CLEARLOW ? 0.51f : i == nt::SAG || i == nt::VWAVE ? 0.34f : 0.02f); } ok(fine, juce::String("shown and typed value ") + nt::DEF[i].id + " " + q->getText(0.75f, 64)); }
    { int without = 0; for (auto *c : pa.controls) { juce::String n(nt::DEF[c->param].name), g(nt::GROUP[c->param]); g = g.toUpperCase(); bool has = false; for (auto &t : kTips) has |= n == t.key || g + " " + n == t.key; if (!has) { without++; std::cout << "no tooltip: " << g << " " << n << "\n"; } } ok(without == 0, "every control has a tooltip"); }
    const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots"); dir.createDirectory();
    auto shot = [&](const juce::String &name) { juce::Image im = e->createComponentSnapshot(e->getLocalBounds(), true, 1.0f); juce::File f(dir.getChildFile(name + ".png")); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); return im; };
    auto play = [&](juce::MidiBuffer m, double s) { juce::AudioBuffer<float> b(2, 800); for (int i = 0; i < s * 60; i++) { p.processBlock(b, m); m.clear(); pa.tick(1.0f / 60); } };
    const double t0 = juce::Time::getMillisecondCounterHiRes(); e->setSize(1500, 960); ed.sharp(); std::cout << "pictures made in " << juce::Time::getMillisecondCounterHiRes() - t0 << " ms\n";
    play(off, 1.5); ok(pa.action.still(), "at rest nothing moves"); const auto rest = shot("panel");
    play(chord, 0.018); shot("strike"); play({}, 0.05); shot("swing"); ok(!pa.action.still(), "a chord moves the hammers");
    juce::MidiBuffer all; for (int n = 28; n <= 100; n++) all.addEvent(juce::MidiMessage::noteOn(1, n, 0.9f), 0);
    play(all, 0.02); double busy = 0; for (int i = 0; i < 30; i++) { juce::AudioBuffer<float> b(2, 800); juce::MidiBuffer m; p.processBlock(b, m); const double t1 = juce::Time::getMillisecondCounterHiRes(); pa.tick(1.0f / 60); busy += juce::Time::getMillisecondCounterHiRes() - t1; } std::cout << "all 73 keys: " << busy / 30 << " ms a frame\n";
    play(off, 0.06); shot("release"); play({}, 3); ok(pa.action.still(), "after the release all is still again"); const auto end = shot("end");
    { int diff = 0; for (int y = 50; y < 470; y += 3) for (int x = 60; x < 1440; x += 3) if (std::abs(rest.getPixelAt(x, y).getBrightness() - end.getPixelAt(x, y).getBrightness()) > 0.02f) diff++; ok(diff == 0, "the picture is back at rest (" + juce::String(diff) + ")"); }
    p.param(nt::CLEARLOW)->setValueNotifyingHost(0.0f); p.param(nt::SAG)->setValueNotifyingHost(1.0f); play({}, 0.05); pa.askName(); shot("name");
    pa.mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), { 700.0f, 940.0f }, {}, 0, 0, 0, 0, 0, &pa, &pa, {}, { 700.0f, 940.0f }, {}, 1, false));
    p.setUserName("MY RAINY SUNDAY BALLAD 2"); play({}, 0.05); shot("long"); p.setCurrentProgram(0);
    for (int w : { 750, 2250 }) { e->setSize(w, w * 960 / 1500); ed.sharp(); play({}, 0.05); shot("w" + juce::String(w)); }
    std::cout << (bad ? "FAILED\n" : "all good\n"); return bad;
}
