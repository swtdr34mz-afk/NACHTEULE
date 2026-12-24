/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/NACHTEULE/Presets (they stay through every update). VOLUME and SAG are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("NACHTEULE").getChildFile("Presets"), old = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("NACHTEULE").getChildFile("Presets");
    if (old.isDirectory() && now.createDirectory()) {      /* the listening versions kept them elsewhere: they move, once, and replace nothing */
        for (auto &f : old.findChildFiles(juce::File::findFiles, false, "*.nachteule")) { const auto to = now.getChildFile(f.getFileName()); if (!to.exists()) f.moveFileTo(to); else if (to.hasIdenticalContentTo(f)) f.deleteFile(); }
        if (old.getNumberOfChildFiles(juce::File::findFiles) == 0) old.deleteFile();
    }
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".nachteule"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.nachteule")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(NachteuleProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("NACHTEULE"); x.setAttribute("format", nt::CURVE);
    for (int i = 0; i < nt::NPARAM; i++) if (nt::ofTheSound(i)) x.setAttribute(nt::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); return n;
}
inline bool load(NachteuleProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("NACHTEULE")) return false;
    for (int i = 0; i < nt::NPARAM; i++) if (nt::ofTheSound(i)) { auto *q = p.param(i); double v = x->getDoubleAttribute(nt::DEF[i].id, nt::DEF[i].def); if (!std::isfinite(v)) v = nt::DEF[i].def; else if (x->getIntAttribute("format", 1) < nt::CURVE && x->hasAttribute(nt::DEF[i].id)) v = nt::fromBefore(i, (float)v); q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(nt::DEF[i].lo, nt::DEF[i].hi, (float)v))); }
    p.setUserName(name); return true;
}
}
