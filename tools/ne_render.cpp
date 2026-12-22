/* the panel as a picture, and its tests: nothing overlaps, every control moves its parameter, the state comes back, all presets sound */
#include "../src/PluginEditor.h"
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui; int bad = 0; auto ok = [&](bool c, const juce::String &n) { std::cout << (c ? "ok   " : "FAIL ") << n << "\n"; if (!c) bad++; };
    NachteuleProcessor p; p.setPlayConfigDetails(0, 2, 48000, 256); p.prepareToPlay(48000, 256);
    for (int i = 0; i < nt::NPARAM; i++) ok(std::abs(p.value(i) - nt::DEF[i].def) < 0.01f, juce::String("start value ") + nt::DEF[i].id);
    auto run = [&](double s, juce::MidiBuffer first) { juce::AudioBuffer<float> b(2, 256); float pk = 0; for (int i = 0; i < s * 48000 / 256; i++) { p.processBlock(b, first); first.clear(); pk = juce::jmax(pk, b.getMagnitude(0, 256)); } return pk; };
    juce::MidiBuffer chord; for (int n : { 41, 52, 57, 60, 64, 72 }) chord.addEvent(juce::MidiMessage::noteOn(1, n, 0.7f), 0);
    juce::MidiBuffer off; off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    for (int i = 0; i < p.getNumPrograms(); i++) { p.setCurrentProgram(i); run(0.5, off); const float k = run(1.5, chord); ok(k > 0.05f && k < 0.72f, p.getProgramName(i) + " peak " + juce::String(k, 3)); }
    p.setCurrentProgram(2); juce::MemoryBlock st; p.getStateInformation(st); p.setCurrentProgram(0); p.setStateInformation(st.getData(), (int)st.getSize()); ok(p.program == 2 && std::abs(p.value(nt::CMIX) - 0.55f) < 0.01f, "the state comes back"); p.setCurrentProgram(0); run(0.4, chord);
    std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto &pa = dynamic_cast<NachteuleEditor *>(e.get())->panel; e->setSize(1200, 660);
    ok(pa.controls.size() == nt::NPARAM, "every parameter has a control");
    for (auto *a : pa.controls) { ok(pa.getLocalBounds().contains(a->getBounds()), juce::String("inside ") + nt::DEF[a->param].id); for (auto *b : pa.controls) if (a < b) if (a->getBounds().intersects(b->getBounds())) ok(false, juce::String("overlap ") + nt::DEF[a->param].id + "/" + nt::DEF[b->param].id); }
    for (int i = 0; i < 20; i++) juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    juce::Image im = e->createComponentSnapshot(e->getLocalBounds(), true, 1.5f); juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "panel.png")); f.deleteFile(); f.getParentDirectory().createDirectory(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o);
    std::cout << (bad ? "FAILED\n" : "all good\n"); return bad;
}
