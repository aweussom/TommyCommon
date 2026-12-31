// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments (UPSTREAM.md)
#include "Parameters.h"

#include <cmath>

namespace tw
{
const std::vector<Instrument>& instruments() { return product().instruments; }

const Instrument& instrument (int index)
{
    const auto& all = instruments();
    return all[size_t (juce::jlimit (0, int (all.size()) - 1, index))];
}

int instrumentIndex (const juce::String& preset)
{
    const auto& all = instruments();
    for (size_t i = 0; i < all.size(); ++i)
        if (preset == all[i].preset)
            return int (i);
    return -1;
}

juce::StringArray instrumentNames()
{
    juce::StringArray names;
    for (const auto& i : instruments())
        names.add (i.name);
    return names;
}

juce::String instrumentId (int index) { return instrument (index).preset; }

namespace
{
    constexpr int kPolyphony[] = { 0, 64, 48, 32, 24, 16, 12, 8 };
}

const juce::StringArray& polyphonyChoices()
{
    static const juce::StringArray choices { "All", "64", "48", "32", "24", "16", "12", "8" };
    return choices;
}

int polyphonyVoices (int choice)
{
    return kPolyphony[juce::jlimit (0, int (std::size (kPolyphony)) - 1, choice)];
}

const FamilyInfo& familyOf (int index) { return product().families[size_t (instrument (index).family)]; }

juce::StringArray panelIds (const FamilyInfo& family)
{
    juce::StringArray list;
    for (const auto& g : family.groups)
        for (const auto* id : g.ids)
            list.add (id);
    return list;
}

const juce::StringArray& allPanelIds()
{
    static const auto all = [] {
        juce::StringArray list;
        for (const auto& f : product().families)
            for (const auto& id : panelIds (f))
                list.addIfNotAlreadyThere (id);
        return list;
    }();
    return all;
}

int controlIndex (const juce::String& id)
{
    const auto& all = product().controls;
    for (size_t i = 0; i < all.size(); ++i)
        if (id == all[i].id)
            return int (i);
    return -1;
}

const Control* findControl (const juce::String& id)
{
    const int i = controlIndex (id);
    return i < 0 ? nullptr : &product().controls[size_t (i)];
}

juce::String controlLabel (const juce::String& id, const FamilyInfo& family)
{
    for (const auto& [key, label] : family.labels)
        if (id == key)
            return juce::String::fromUTF8 (label);
    const auto* c = findControl (id);
    return c != nullptr ? juce::String::fromUTF8 (c->label) : id;
}

juce::String parameterHelp (const juce::String& id, const FamilyInfo* family)
{
    if (family != nullptr)
        for (const auto& [key, text] : family->helps)
            if (id == key)
                return juce::String::fromUTF8 (text);
    if (const auto* c = findControl (id))
        return juce::String::fromUTF8 (c->help);
    struct Help
    {
        const char* id;
        const char* text;
    };
    const Help help[] = {
        { ids::instrument, "The instrument. A switch builds it in the background; the previous one fades out." },
        { ids::volume, "Output level after the effects. A limiter and a soft clip follow: watch the meter." },
        { ids::humanize, "Strike variation: every note-on's velocity scatters a little, so no two strikes are the same." },
        { ids::midiPrograms, "A MIDI program change loads the factory preset of that number. Off: program changes are ignored." },
        { ids::velocityCurve, "Bends the velocity: positive values make a light touch play louder, negative ones softer." },
        { ids::polyphony, "The most keys that sound at once, for slower computers. Over the limit the quietest voice fades out." },
        { ids::transpose, "Shifts the keys by semitones." },
        { ids::tune, "The pitch of the whole instrument in cents, to a band's or a recording's reference." },
        { ids::fxOn, "The whole MK8 effect chain on or off (the reverb has its own switch)." },
        { ids::fxDrive, "Preamp drive: diode saturation, from clean to growl." },
        { ids::fxEnvelope, "Touch wah: the harder you play, the further up the mid band moves (no effect at Mid 0 dB)." },
        { ids::fxVolume, "Preamp level into the effects that follow." },
        { ids::fxBass, "Bass shelf, -15 to +15 dB." },
        { ids::fxMid, "Mid band, -15 to +15 dB, at the frequency of Mid Freq." },
        { ids::fxMidFreq, "Centre frequency of the mid band." },
        { ids::fxTreble, "Treble shelf, -15 to +15 dB." },
        { ids::panOn, "Vari-Pan on or off: moves the sound between left and right (a tremolo on a mono output)." },
        { ids::panWave, "Shape of the Vari-Pan's movement." },
        { ids::panRate, "Speed of the Vari-Pan." },
        { ids::panDepth, "How far the Vari-Pan moves the sound to the sides." },
        { ids::compOn, "Compressor on or off." },
        { ids::compAmount, "How strongly the compressor evens out loud and soft strikes." },
        { ids::compMakeup, "Gain after the compressor, to make up for the level it takes away." },
        { ids::chorusOn, "Chorus on or off." },
        { ids::chorusRate, "Speed of the chorus." },
        { ids::chorusDepth, "Depth of the chorus: how far its delay moves, in milliseconds." },
        { ids::phaserOn, "Phaser on or off." },
        { ids::phaserRate, "Speed of the phaser's sweep." },
        { ids::phaserDepth, "Depth of the phaser's sweep." },
        { ids::delayOn, "Delay on or off." },
        { ids::delayTime, "Time between the echoes." },
        { ids::delayFeedback, "How much of each echo feeds the next: more feedback, more repeats." },
        { ids::delayMix, "Level of the echoes against the direct sound." },
        { ids::delayPingPong, "The echoes alternate between left and right." },
        { ids::reverbOn, "Reverb on or off, independent of the FX switch." },
        { ids::reverbMix, "Level of the reverb against the direct sound." },
        { ids::reverbSize, "Size of the room." },
        { ids::reverbDecay, "Reverberation time (RT60), 0.3 to 10 s." },
        { ids::reverbDamping, "How fast the high frequencies die away in the room." },
        { ids::reverbPredelay, "Time before the reverb sets in: keeps the attack clear." },
        { ids::reverbWidth, "Stereo width of the reverb." },
    };
    for (const auto& h : help)
        if (id == h.id)
            return juce::String::fromUTF8 (h.text);
    return {};
}

namespace
{
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
    using juce::AudioParameterBool;
    using juce::AudioParameterChoice;
    using juce::AudioParameterFloat;
    using juce::NormalisableRange;
    using juce::ParameterID;

    constexpr int kVersion = 1;

    std::unique_ptr<AudioParameterFloat> number (const char* id, const char* name, NormalisableRange<float> range,
        float def, const char* unit, int decimals = 1)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, kVersion }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals, unit] (float v, int) {
                    if (std::abs (v) < 0.5f * std::pow (10.0f, float (-decimals)))
                        v = 0.0f; // no "-0.00" from the rounding of a range around zero
                    return juce::String (v, decimals) + (*unit ? juce::String (" ") + unit : juce::String());
                }));
    }

    NormalisableRange<float> skewed (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    std::unique_ptr<AudioParameterBool> toggle (const char* id, const char* name, bool def)
    {
        return std::make_unique<AudioParameterBool> (ParameterID { id, kVersion }, name, def);
    }

    // A list of one: JUCE gives it a range of nothing, and the value a host reads is 0 / 0 (a host showed "-nan" for a product's
    // one instrument, 2026-12-31). Its value is 0, whatever is asked.
    struct OnlyChoice final : AudioParameterChoice
    {
        using AudioParameterChoice::AudioParameterChoice;
        float getValue() const override { return 0.0f; }
        float getDefaultValue() const override { return 0.0f; }
        float getValueForText (const juce::String&) const override { return 0.0f; }
    };

    std::unique_ptr<AudioParameterChoice> choice (const char* id, const char* name, const juce::StringArray& list, int def)
    {
        if (list.size() == 1)
            return std::make_unique<OnlyChoice> (ParameterID { id, kVersion }, name, list, 0);
        return std::make_unique<AudioParameterChoice> (ParameterID { id, kVersion }, name, list, def);
    }
} // namespace

Layout createParameterLayout()
{
    // the effect values the MK8 section of the earlier engine's presets carried (they stay the defaults of saved projects)
    struct
    {
        float fxVolume = 53, fxDrive = 25, fxEnvelope = 0, fxBass = 3, fxMid = -3, fxMidFreq = 500, fxTreble = 3;
        float fxPanOn = 1, fxPanWave = 3, fxPanRate = 1, fxPanDepth = 50;
        float fxCompOn = 1, fxCompAmount = 40, fxCompMakeup = 4;
        float fxChorusOn = 0, fxChorusRate = 2, fxChorusDepth = 1;
        float fxPhaserOn = 0, fxPhaserRate = 1, fxPhaserDepth = 40;
        float fxDelayOn = 1, fxDelayTime = 0.25f, fxDelayFeedback = 25, fxDelayMix = 25, fxDelayPingPong = 1;
    } const d;
    Layout layout;

    auto inst = std::make_unique<juce::AudioProcessorParameterGroup> ("inst", "Instrument", "|");
    inst->addChild (choice (ids::instrument, "Instrument", instrumentNames(), 0));
    inst->addChild (number (ids::volume, "Volume", { -48.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    if (product().strikes)
        inst->addChild (number (ids::humanize, "Humanize", { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    layout.add (std::move (inst));

    if (product().mk8)
    {
    auto fx = std::make_unique<juce::AudioProcessorParameterGroup> ("fx", "Effects", "|");
    fx->addChild (toggle (ids::fxOn, "FX On", false));
    fx->addChild (number (ids::fxVolume, "Preamp Level", { 0.0f, 100.0f, 0.1f }, d.fxVolume, "%", 0));
    fx->addChild (number (ids::fxDrive, "Drive", { 0.0f, 100.0f, 0.1f }, d.fxDrive, "%", 0));
    fx->addChild (number (ids::fxEnvelope, "Envelope", { 0.0f, 100.0f, 0.1f }, d.fxEnvelope, "%", 0));
    fx->addChild (number (ids::fxBass, "Bass", { -15.0f, 15.0f, 0.1f }, d.fxBass, "dB"));
    fx->addChild (number (ids::fxMid, "Mid", { -15.0f, 15.0f, 0.1f }, d.fxMid, "dB"));
    fx->addChild (number (ids::fxMidFreq, "Mid Freq", skewed (100.0f, 2000.0f, 450.0f), d.fxMidFreq, "Hz", 0));
    fx->addChild (number (ids::fxTreble, "Treble", { -15.0f, 15.0f, 0.1f }, d.fxTreble, "dB"));
    fx->addChild (toggle (ids::panOn, "Vari-Pan On", d.fxPanOn > 0.5f));
    fx->addChild (std::make_unique<AudioParameterChoice> (ParameterID { ids::panWave, kVersion }, "Vari-Pan Wave",
        juce::StringArray { "Square", "Ramp", "Triangle", "Sine" }, juce::jlimit (0, 3, int (d.fxPanWave + 0.5f))));
    fx->addChild (number (ids::panRate, "Vari-Pan Rate", skewed (0.1f, 20.0f, 2.0f), d.fxPanRate, "Hz", 2));
    fx->addChild (number (ids::panDepth, "Vari-Pan Depth", { 0.0f, 100.0f, 0.1f }, d.fxPanDepth, "%", 0));
    fx->addChild (toggle (ids::compOn, "Compressor On", d.fxCompOn > 0.5f));
    fx->addChild (number (ids::compAmount, "Compressor Amount", { 0.0f, 100.0f, 0.1f }, d.fxCompAmount, "%", 0));
    fx->addChild (number (ids::compMakeup, "Compressor Makeup", { 0.0f, 20.0f, 0.1f }, d.fxCompMakeup, "dB"));
    fx->addChild (toggle (ids::chorusOn, "Chorus On", d.fxChorusOn > 0.5f));
    fx->addChild (number (ids::chorusRate, "Chorus Rate", skewed (0.2f, 20.0f, 2.0f), d.fxChorusRate, "Hz", 2));
    fx->addChild (number (ids::chorusDepth, "Chorus Depth", { 0.0f, 10.0f, 0.01f }, d.fxChorusDepth, "ms", 2));
    fx->addChild (toggle (ids::phaserOn, "Phaser On", d.fxPhaserOn > 0.5f));
    fx->addChild (number (ids::phaserRate, "Phaser Rate", skewed (0.1f, 10.0f, 1.0f), d.fxPhaserRate, "Hz", 2));
    fx->addChild (number (ids::phaserDepth, "Phaser Depth", { 0.0f, 100.0f, 0.1f }, d.fxPhaserDepth, "%", 0));
    fx->addChild (toggle (ids::delayOn, "Delay On", d.fxDelayOn > 0.5f));
    fx->addChild (number (ids::delayTime, "Delay Time", skewed (0.01f, 4.0f, 0.5f), juce::jmax (0.01f, d.fxDelayTime), "s", 2));
    fx->addChild (number (ids::delayFeedback, "Delay Feedback", { 0.0f, 100.0f, 0.1f }, d.fxDelayFeedback, "%", 0));
    fx->addChild (number (ids::delayMix, "Delay Mix", { 0.0f, 100.0f, 0.1f }, d.fxDelayMix, "%", 0));
    fx->addChild (toggle (ids::delayPingPong, "Delay Ping-Pong", d.fxDelayPingPong > 0.5f));
    layout.add (std::move (fx));
    }

    auto reverb = std::make_unique<juce::AudioProcessorParameterGroup> ("reverb", "Reverb", "|");
    reverb->addChild (toggle (ids::reverbOn, "Reverb On", false));
    reverb->addChild (number (ids::reverbMix, "Reverb Mix", { 0.0f, 100.0f, 0.1f }, 25.0f, "%", 0));
    reverb->addChild (number (ids::reverbSize, "Reverb Size", { 0.0f, 100.0f, 0.1f }, 50.0f, "%", 0));
    reverb->addChild (number (ids::reverbDecay, "Reverb Decay", skewed (0.3f, 10.0f, 2.0f), 2.0f, "s", 2));
    reverb->addChild (number (ids::reverbDamping, "Reverb Damping", { 0.0f, 100.0f, 0.1f }, 50.0f, "%", 0));
    reverb->addChild (number (ids::reverbPredelay, "Reverb Pre-Delay", { 0.0f, 200.0f, 0.1f }, 20.0f, "ms", 0));
    reverb->addChild (number (ids::reverbWidth, "Reverb Width", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0));
    layout.add (std::move (reverb));
    layout.add (toggle (ids::midiPrograms, "MIDI Program Change", false));

    // the product's own controls, in its order
    auto own = std::make_unique<juce::AudioProcessorParameterGroup> ("own", "Voicing", "|");
    for (const auto& c : product().controls)
        switch (c.kind)
        {
            case ControlKind::Toggle:
                own->addChild (toggle (c.id, c.name, c.def > 0.5f));
                break;
            case ControlKind::Choice:
            {
                juce::StringArray choices;
                for (const auto* s : c.choices)
                    choices.add (juce::String::fromUTF8 (s));
                own->addChild (choice (c.id, c.name, choices, int (c.def)));
                break;
            }
            case ControlKind::Drawbar:
            case ControlKind::Number:
                own->addChild (number (c.id, c.name, { c.lo, c.hi, std::pow (10.0f, float (-c.decimals)) }, c.def, c.unit, c.decimals));
                break;
        }
    layout.add (std::move (own));

    // the polyphony limit (an engine setting: a change rebuilds the instrument); last, after the voicing
    if (product().strikes)
    {
    auto engine = std::make_unique<juce::AudioProcessorParameterGroup> ("engine", "Engine", "|");
    engine->addChild (std::make_unique<AudioParameterChoice> (ParameterID { ids::polyphony, kVersion }, "Polyphony",
        polyphonyChoices(), 0));
    layout.add (std::move (engine));
    }

    // how the instrument answers the player: the velocity curve, transpose, tune (presets store them like every parameter)
    auto player = std::make_unique<juce::AudioProcessorParameterGroup> ("player", "Player", "|");
    if (product().strikes)
        player->addChild (number (ids::velocityCurve, "Velocity Curve", { -100.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    player->addChild (number (ids::transpose, "Transpose", { -12.0f, 12.0f, 1.0f }, 0.0f, "st", 0));
    player->addChild (number (ids::tune, "Tune", { -100.0f, 100.0f, 0.1f }, 0.0f, "ct", 1));
    layout.add (std::move (player));

    return layout;
}

const juce::StringArray& allParameterIds()
{
    static const auto all = [] {
        juce::StringArray list { ids::instrument, ids::volume, ids::transpose, ids::tune, ids::reverbOn, ids::reverbMix,
            ids::reverbSize, ids::reverbDecay, ids::reverbDamping, ids::reverbPredelay, ids::reverbWidth, ids::midiPrograms };
        if (product().mk8)
            list.addArray (juce::StringArray { ids::fxOn, ids::fxVolume, ids::fxDrive, ids::fxEnvelope, ids::fxBass, ids::fxMid,
                ids::fxMidFreq, ids::fxTreble, ids::panOn, ids::panWave, ids::panRate, ids::panDepth, ids::compOn, ids::compAmount,
                ids::compMakeup, ids::chorusOn, ids::chorusRate, ids::chorusDepth, ids::phaserOn, ids::phaserRate, ids::phaserDepth,
                ids::delayOn, ids::delayTime, ids::delayFeedback, ids::delayMix, ids::delayPingPong });
        if (product().strikes)
            list.addArray (juce::StringArray { ids::humanize, ids::velocityCurve, ids::polyphony });
        for (const auto& c : product().controls)
            list.add (c.id);
        return list;
    }();
    return all;
}

Module reverbModule()
{
    return { "Reverb", ids::reverbMix, "Mix", "", ids::reverbOn, false,
        { { ids::reverbMix, "Mix" }, { ids::reverbSize, "Size" }, { ids::reverbDecay, "Decay" }, { ids::reverbDamping, "Damping" },
            { ids::reverbPredelay, "Pre-Delay" }, { ids::reverbWidth, "Width" } } };
}

std::vector<Module> mk8Modules()
{
    return {
        { "Preamp", ids::fxDrive, "Drive", "", nullptr, true,
            { { ids::fxDrive, "Drive" }, { ids::fxEnvelope, "Envelope" }, { ids::fxVolume, "Level" } } },
        { "Equalizer", nullptr, "Tone", "3-band", nullptr, true,
            { { ids::fxBass, "Bass" }, { ids::fxMid, "Mid" }, { ids::fxMidFreq, "Mid Freq" }, { ids::fxTreble, "Treble" } } },
        { "Vari-Pan", ids::panRate, "Rate", "", ids::panOn, true,
            { { ids::panWave, "Wave" }, { ids::panRate, "Rate" }, { ids::panDepth, "Depth" } } },
        { "Compressor", ids::compAmount, "Amount", "", ids::compOn, true,
            { { ids::compAmount, "Amount" }, { ids::compMakeup, "Make-up" } } },
        { "Chorus", ids::chorusDepth, "Depth", "", ids::chorusOn, true,
            { { ids::chorusRate, "Rate" }, { ids::chorusDepth, "Depth" } } },
        { "Phaser", ids::phaserDepth, "Depth", "", ids::phaserOn, true,
            { { ids::phaserRate, "Rate" }, { ids::phaserDepth, "Depth" } } },
        { "Delay", ids::delayTime, "Time", "", ids::delayOn, true,
            { { ids::delayTime, "Time" }, { ids::delayFeedback, "Feedback" }, { ids::delayMix, "Mix" },
                { ids::delayPingPong, "Ping-Pong" } } },
        reverbModule(),
    };
}

std::vector<Cell> strikeCells()
{
    return {
        { "HUMANIZE", "Per-strike variation", ids::humanize },
        { "VELOCITY", "Velocity curve", ids::velocityCurve },
        { "VOICES", "Polyphony limit", ids::polyphony },
        { "MIDI LEARN", "Assign any available CC", nullptr, "Right-click a control" },
        { "MASTER", "Post-FX output", ids::volume },
    };
}
} // namespace tw
