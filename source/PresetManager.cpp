// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments (UPSTREAM.md)
#include "PresetManager.h"

#include "MidiLearn.h"
#include "Parameters.h"

namespace tw
{
namespace
{
    constexpr const char* kFactoryProperty = "presetFactory";

    const std::vector<FactoryPreset>& factoryPresets() { return product().presets; }
} // namespace

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : state_ (state), folder_ (defaultFolder()) {}

juce::File PresetManager::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (product().name).getChildFile ("Presets");
}

juce::StringArray PresetManager::factoryNames() const
{
    juce::StringArray names;
    for (const auto& f : factoryPresets())
        names.add (f.name);
    return names;
}

juce::StringArray PresetManager::userNames() const
{
    juce::StringArray names;
    for (const auto& f : folder_.findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExtension))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

std::vector<PresetManager::Entry> PresetManager::entries() const
{
    std::vector<Entry> all;
    for (const auto& n : factoryNames())
        all.push_back ({ n, true });
    for (const auto& n : userNames())
        all.push_back ({ n, false });
    return all;
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    return folder_.getChildFile (juce::File::createLegalFileName (name.trim()) + kExtension);
}

bool PresetManager::exists (const juce::String& name) const { return fileFor (name).existsAsFile(); }

// Every parameter once, to the preset's value or its default: resetting all of them first let the audio thread play a state
// between the two presets (the new one's switches with the defaults of everything else, at the old level).
void PresetManager::apply (const std::function<std::optional<float> (const juce::String&)>& valueOf)
{
    for (auto* p : state_.processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p); r != nullptr && r->paramID != ids::midiPrograms)
        {
            const auto value = valueOf (r->paramID);
            r->setValueNotifyingHost (value ? r->convertTo0to1 (*value) : r->getDefaultValue());
        }
}

void PresetManager::setCurrent (const juce::String& name, bool factory)
{
    state_.state.setProperty (kNameProperty, name, nullptr);
    state_.state.setProperty (kFactoryProperty, factory, nullptr);
}

bool PresetManager::loadFactory (int index)
{
    const auto& all = factoryPresets();
    if (index < 0 || index >= int (all.size()))
        return false;
    const auto& f = all[size_t (index)];
    apply ([&f] (const juce::String& id) -> std::optional<float> {
        if (id == ids::instrument)
            return float (juce::jmax (0, instrumentIndex (f.instrument)));
        std::optional<float> found; // a later entry of the list wins, as it did when they were set in turn
        for (const auto& [key, value] : f.values)
            if (id == key)
                found = value;
        return found;
    });
    setCurrent (f.name, true);
    return true;
}

bool PresetManager::loadUser (const juce::String& name)
{
    const auto xml = juce::XmlDocument::parse (fileFor (name));
    if (xml == nullptr || !xml->hasTagName (state_.state.getType()))
        return false;
    // through the parameters, not replaceState: the host hears every change, parameters missing in an old file get defaults
    const auto tree = juce::ValueTree::fromXml (*xml);
    apply ([&tree] (const juce::String& id) -> std::optional<float> {
        const auto child = tree.getChildWithProperty ("id", id);
        if (child.isValid() && child.hasProperty ("value"))
            return float (child.getProperty ("value"));
        return std::nullopt;
    });
    // a preset saved with MIDI assignments brings them along; one without keeps the current ones
    if (const auto map = tree.getChildWithName (MidiLearn::kTreeType); map.isValid())
    {
        if (const auto old = state_.state.getChildWithName (MidiLearn::kTreeType); old.isValid())
            state_.state.removeChild (old, nullptr);
        state_.state.appendChild (map.createCopy(), nullptr);
    }
    setCurrent (name.trim(), false);
    return true;
}

bool PresetManager::load (const Entry& entry)
{
    return entry.factory ? loadFactory (factoryNames().indexOf (entry.name)) : loadUser (entry.name);
}

bool PresetManager::save (const juce::String& name)
{
    const auto clean = name.trim();
    if (clean.isEmpty() || !folder_.createDirectory())
        return false;
    auto tree = state_.copyState();
    tree.setProperty (kNameProperty, clean, nullptr);
    tree.removeProperty (kFactoryProperty, nullptr);
    const auto xml = tree.createXml();
    if (xml == nullptr || !xml->writeTo (fileFor (clean)))
        return false;
    setCurrent (clean, false);
    return true;
}

bool PresetManager::remove (const juce::String& name)
{
    const auto f = fileFor (name);
    if (!f.existsAsFile() || !f.moveToTrash())
        return false;
    if (!currentIsFactory() && currentName() == name.trim())
        setCurrent ({}, false);
    return true;
}

bool PresetManager::step (int direction)
{
    const auto all = entries();
    if (all.empty())
        return false;
    int current = -1;
    for (int i = 0; i < int (all.size()); ++i)
        if (all[size_t (i)].name == currentName() && all[size_t (i)].factory == currentIsFactory())
            current = i;
    const int n = int (all.size());
    const int next = current < 0 ? (direction > 0 ? 0 : n - 1) : ((current + direction) % n + n) % n;
    return load (all[size_t (next)]);
}

juce::String PresetManager::currentName() const { return state_.state.getProperty (kNameProperty).toString(); }

bool PresetManager::currentIsFactory() const { return bool (state_.state.getProperty (kFactoryProperty, false)); }
} // namespace tw
