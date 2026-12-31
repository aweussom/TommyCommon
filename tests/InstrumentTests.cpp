// SPDX-License-Identifier: GPL-3.0-or-later
// InstrumentTests.cpp - what every Tommy instrument must pass, whatever its engine. No sound card and no MIDI port is opened.
#include "TestHelpers.h"

#include <PluginEditor.h>

#include <catch2/catch_test_macros.hpp>

#include <cmath>

using namespace tommy_test;

TEST_CASE ("The product table is sound", "[product]")
{
    const auto& p = tw::product();
    REQUIRE (!p.instruments.empty());
    CHECK (p.cells.size() <= 5);
    for (const auto& i : p.instruments)
        CHECK (size_t (i.family) < p.families.size());
    for (const auto& f : p.families)
        for (const auto& id : tw::panelIds (f))
        {
            INFO (id);
            CHECK (tw::findControl (id) != nullptr);
        }
    PluginProcessor plugin;
    for (const auto& id : tw::allParameterIds())
    {
        INFO (id);
        CHECK (plugin.state().getParameter (id) != nullptr);
        CHECK (tw::parameterHelp (id).length() > 15);
        CHECK (tw::parameterHelp (id).endsWithChar ('.'));
    }
    CHECK (plugin.getParameters().size() == tw::allParameterIds().size() + 1); // and "Ready", which no state holds
    for (const auto& m : p.modules)
        for (const auto& [id, label] : m.items)
            CHECK (plugin.state().getParameter (id) != nullptr);
    for (const auto& preset : p.presets)
    {
        INFO (preset.name);
        CHECK (tw::instrumentIndex (preset.instrument) >= 0);
        for (const auto& [id, value] : preset.values)
        {
            INFO (id);
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (plugin.state().getParameter (id));
            REQUIRE (param != nullptr);
            CHECK (param->getNormalisableRange().getRange().getStart() <= value);
            CHECK (param->getNormalisableRange().getRange().getEnd() >= value);
        }
    }
}

TEST_CASE ("A new instance is the first factory preset, whose name it shows", "[product][presets]")
{
    PluginProcessor plugin;
    const auto& first = tw::product().presets.front();
    CHECK (int (plugin.state().getRawParameterValue (tw::ids::instrument)->load()) == tw::instrumentIndex (first.instrument));
    for (const auto& [id, value] : first.values)
    {
        INFO (id);
        CHECK (std::abs (plugin.state().getRawParameterValue (id)->load() - value) < 1e-3f);
    }
}

TEST_CASE ("Every instrument plays, stays finite, releases and falls silent", "[audio]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    for (int i = 0; i < int (tw::instruments().size()); ++i)
    {
        INFO (tw::instrumentId (i));
        setParam (plugin, tw::ids::instrument, float (i));
        if (tw::product().mk8)
            setParam (plugin, tw::ids::fxOn, 0.0f);
        setParam (plugin, tw::ids::reverbOn, 0.0f);
        REQUIRE (waitForInstrument (plugin));
        const auto quiet = render (plugin, 0.2, {});
        CHECK (quiet.peak < 0.01);
        const auto held = render (plugin, 1.0, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
        CHECK (held.finite);
        CHECK (held.rms > 0.005);
        CHECK (held.peak <= 1.0);
        render (plugin, 1.5, { { 0.0, juce::MidiMessage::noteOff (1, 60) } });
        const auto after = render (plugin, 0.3, {});
        CHECK (after.rms < held.rms * 0.05);
        WARN (tw::instrumentId (i) << ": rms " << 20.0 * std::log10 (held.rms) << " dB, peak " << 20.0 * std::log10 (held.peak)
                                   << " dB, after the release " << 20.0 * std::log10 (after.rms + 1e-9) << " dB");
    }
}

TEST_CASE ("A note sounds in tune at every host rate and block size", "[audio]")
{
    for (const double rate : { 44100.0, 48000.0, 96000.0 })
        for (const int block : { 64, 441, 1024 })
        {
            INFO (rate << " Hz, " << block);
            PluginProcessor plugin;
            start (plugin, rate, block);
            REQUIRE (waitForInstrument (plugin));
            const auto a = render (plugin, 1.5, { { 0.0, juce::MidiMessage::noteOn (1, 69, juce::uint8 (90)) } });
            CHECK (a.finite);
            CHECK (a.rms > 0.005);
            const double a4 = goertzel (a.left, rate, 440.0), off = std::max (goertzel (a.left, rate, 415.3), goertzel (a.left, rate, 466.2));
            CHECK (a4 > 5.0 * off);
        }
}

TEST_CASE ("Any setting of the controls stays finite", "[audio][controls]")
{
    juce::Random random (20261217);
    for (int i = 0; i < int (tw::instruments().size()); ++i)
        for (int round = 0; round < 8; ++round)
        {
            tw::VoiceConfig config;
            config.instrument = i;
            juce::String text;
            for (const auto& c : tw::product().controls)
            {
                const float hi = c.kind == tw::ControlKind::Choice ? float (c.choices.size() - 1) : c.hi;
                const float at = round % 2 == 0 ? random.nextFloat() : random.nextBool() ? 1.0f : 0.0f;
                float v = c.lo + at * (hi - c.lo);
                if (c.kind != tw::ControlKind::Number)
                    v = std::round (v);
                config.controls.push_back (v);
                text << " " << c.id << "=" << v;
            }
            INFO (tw::instrumentId (i) << text);
            tw::InstrumentVoice voice (config);
            voice.prepare (48000.0, 512);
            REQUIRE (!voice.silent());
            std::vector<float> l (512), r (512);
            double sum = 0.0;
            for (int b = 0; b < 40; ++b)
            {
                if (b == 0)
                    for (const int note : { 30, 45, 60, 72, 88 })
                        voice.noteOn (0, note, 127);
                if (b == 20)
                    voice.allNotesOff();
                voice.render (l.data(), r.data(), 512);
                for (int k = 0; k < 512; ++k)
                    sum += double (l[size_t (k)]) * l[size_t (k)] + double (r[size_t (k)]) * r[size_t (k)];
            }
            CHECK (std::isfinite (sum));
            CHECK (!voice.failed());
        }
}

TEST_CASE ("The state goes out and comes back", "[state]")
{
    juce::MemoryBlock saved;
    std::map<juce::String, float> values;
    {
        PluginProcessor plugin;
        juce::Random random (7);
        for (const auto& id : tw::allParameterIds())
        {
            plugin.state().getParameter (id)->setValueNotifyingHost (random.nextFloat());
            values[id] = plugin.state().getRawParameterValue (id)->load();
        }
        plugin.getStateInformation (saved);
    }
    PluginProcessor other;
    other.setStateInformation (saved.getData(), int (saved.getSize()));
    for (const auto& [id, v] : values)
    {
        INFO (id);
        CHECK (std::abs (other.state().getRawParameterValue (id)->load() - v) < 1e-2f * std::max (1.0f, std::abs (v)));
    }
}

TEST_CASE ("Every factory preset loads by its MIDI program and plays", "[presets]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    plugin.state().getParameter (tw::ids::midiPrograms)->setValueNotifyingHost (1.0f);
    for (int k = 0; k < int (tw::product().presets.size()); ++k)
    {
        const auto& preset = tw::product().presets[size_t (k)];
        INFO (preset.name);
        render (plugin, 0.02, { { 0.0, juce::MidiMessage::programChange (1, k) } });
        plugin.dispatchMidi();
        CHECK (int (plugin.state().getRawParameterValue (tw::ids::instrument)->load()) == tw::instrumentIndex (preset.instrument));
        for (const auto& [id, value] : preset.values)
        {
            INFO (id);
            CHECK (std::abs (plugin.state().getRawParameterValue (id)->load() - value) < 1e-2f * std::max (1.0f, std::abs (value)));
        }
        REQUIRE (waitForInstrument (plugin));
        const auto a = render (plugin, 0.4, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
        CHECK (a.finite);
        CHECK (a.rms > 0.003);
        render (plugin, 0.1, { { 0.0, juce::MidiMessage::allSoundOff (1) } });
    }
}

TEST_CASE ("The editor opens for every instrument, at any size, with its details and the about box", "[editor]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
    REQUIRE (editor != nullptr);
    for (int i = 0; i < int (tw::instruments().size()); ++i)
    {
        setParam (plugin, tw::ids::instrument, float (i));
        REQUIRE (waitForInstrument (plugin));
        juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
    }
    editor->setSize (660, 460);
    editor->setSize (1320, 920);
    for (auto* b : findAll<juce::Button> (*editor))
        if (b->getTooltip().startsWith ("About"))
            b->onClick();
    plugin.editorBeingDeleted (editor.get());
    editor.reset(); // with the about box open
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    SUCCEED();
}

// pictures of the panel: TOMMY_OUT=<folder> Tests "[.snapshot]"; TOMMY_SCALE for a larger one
TEST_CASE ("Editor snapshot", "[.snapshot]")
{
    const auto folder = outFolder();
    PluginProcessor plugin;
    start (plugin, 48000.0);
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
    auto picture = [&] (const juce::String& name) {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (250);
        juce::File file = folder.getChildFile (juce::String (tw::product().name) + "-" + name + ".png");
        file.deleteFile();
        juce::FileOutputStream out (file);
        REQUIRE (juce::PNGImageFormat().writeImageToStream (editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f), out));
    };
    editor->setSize (1320, 920);
    int shown = -1;
    for (int i = 0; i < int (tw::instruments().size()); ++i)
        if (tw::instrument (i).family != shown)
        {
            shown = tw::instrument (i).family;
            setParam (plugin, tw::ids::instrument, float (i));
            REQUIRE (waitForInstrument (plugin));
            render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
            picture (tw::instrumentId (i));
        }
    // the module with the most controls, opened with a click: they must all have room
    const auto& modules = tw::product().modules;
    const auto most = std::max_element (modules.begin(), modules.end(), [] (const auto& x, const auto& y) { return x.items.size() < y.items.size(); });
    if (most != modules.end())
        for (auto* c : findAll<juce::Component> (*editor))
            if (c->getName() == "module " + juce::String (most->title))
            {
                const auto now = juce::Time::getCurrentTime();
                const juce::Point<float> at (20.0f, 60.0f);
                const juce::MouseEvent click (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, now, at, now, 1, false);
                c->mouseUp (click);
                picture ("module");
                break;
            }
    for (auto* b : findAll<juce::Button> (*editor))
        if (b->getTooltip().startsWith ("About"))
            b->onClick();
    picture ("about");
    plugin.editorBeingDeleted (editor.get());
}

// WAV files to listen to: TOMMY_OUT=<folder> Tests "[.render]"
TEST_CASE ("Render every instrument to a file", "[.render]")
{
    const auto folder = outFolder();
    PluginProcessor plugin;
    start (plugin, 48000.0);
    for (int i = 0; i < int (tw::instruments().size()); ++i)
    {
        setParam (plugin, tw::ids::instrument, float (i));
        REQUIRE (waitForInstrument (plugin));
        std::vector<Event> score;
        double t = 0.0;
        for (const auto& chord : { std::array { 36, 60, 63, 67, 70 }, std::array { 41, 60, 63, 65, 69 }, std::array { 46, 58, 62, 65, 69 },
                 std::array { 39, 58, 62, 63, 67 } })
        {
            for (const int note : chord)
            {
                score.push_back ({ t, juce::MidiMessage::noteOn (1, note, juce::uint8 (85)) });
                score.push_back ({ t + 1.4, juce::MidiMessage::noteOff (1, note) });
            }
            t += 1.5;
        }
        const auto a = render (plugin, t + 2.0, score);
        writeWav (folder.getChildFile (juce::String (tw::product().name) + "-" + tw::instrumentId (i) + ".wav"), a, 48000.0);
        CHECK (a.finite);

        // touch and pedal: one key from soft to hard, the low and the high end, an arpeggio that rings under the pedal
        score.clear();
        t = 0.0;
        auto play = [&score] (double at, double length, int note, int velocity) {
            score.push_back ({ at, juce::MidiMessage::noteOn (1, note, juce::uint8 (velocity)) });
            score.push_back ({ at + length, juce::MidiMessage::noteOff (1, note) });
        };
        for (int v = 10; v <= 125; v += 23, t += 0.45)
            play (t, 0.4, 60, v);
        for (const int note : { 29, 36, 41, 84, 91, 96 })
        {
            play (t, 0.7, note, 85);
            t += 0.75;
        }
        score.push_back ({ t, juce::MidiMessage::controllerEvent (1, 64, 127) });
        for (const int note : { 41, 48, 53, 57, 60, 65, 69, 72, 77, 72, 69, 65 })
        {
            play (t, 0.2, note, 50 + (note - 41));
            t += 0.22;
        }
        play (t, 2.5, 41, 70);
        score.push_back ({ t + 3.0, juce::MidiMessage::controllerEvent (1, 64, 0) });
        const auto b = render (plugin, t + 5.0, score);
        writeWav (folder.getChildFile (juce::String (tw::product().name) + "-" + tw::instrumentId (i) + "-touch.wav"), b, 48000.0);
        CHECK (b.finite);
    }
}

// share of one core's real time: Tests "[.cpu]"
TEST_CASE ("Every parameter tells the host a number from 0 to 1", "[state]")
{
    // a list of one (a product with one instrument) once told 0 / 0
    PluginProcessor plugin;
    start (plugin, 48000.0);
    for (auto* p : plugin.getParameters())
    {
        INFO (p->getName (64));
        CHECK (std::isfinite (p->getValue()));
        CHECK ((p->getValue() >= 0.0f && p->getValue() <= 1.0f));
        CHECK (std::isfinite (p->getDefaultValue()));
        CHECK ((p->getDefaultValue() >= 0.0f && p->getDefaultValue() <= 1.0f));
        CHECK (std::isfinite (p->getValueForText (p->getCurrentValueAsText())));
        p->setValueNotifyingHost (p->getValue());
        CHECK (std::isfinite (p->getValue()));
    }
}

TEST_CASE ("CPU load", "[.cpu]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0, 256);
    for (int i = 0; i < int (tw::instruments().size()); ++i)
    {
        setParam (plugin, tw::ids::instrument, float (i));
        REQUIRE (waitForInstrument (plugin));
        juce::String line = tw::instrumentId (i).paddedRight (' ', 18);
        for (const int keys : { 1, 5, 10, 24 })
        {
            std::vector<Event> chord { { 0.0, juce::MidiMessage::controllerEvent (1, 64, 127) } };
            for (int k = 0; k < keys; ++k)
                chord.push_back ({ 0.0, juce::MidiMessage::noteOn (1, 36 + k * 2, juce::uint8 (100)) });
            const auto a = render (plugin, 2.0, chord);
            line << "  " << keys << " keys " << juce::String (a.load * 100.0, 1) << " % (worst block " << juce::roundToInt (a.worst * 100.0) << " %)";
            render (plugin, 3.0, { { 0.0, juce::MidiMessage::controllerEvent (1, 64, 0) }, { 0.0, juce::MidiMessage::allSoundOff (1) } });
        }
        WARN (line);
    }
}

TEST_CASE ("The editor draws its text in Inter", "[editor]")
{
    PluginProcessor plugin;
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
    const auto name = juce::Font (juce::FontOptions (12.0f)).getTypefacePtr()->getName();
    CHECK (name == "Inter");
    plugin.editorBeingDeleted (editor.get());
}

TEST_CASE ("CC11 is the expression pedal: smooth, and back at 127", "[midi]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    if (auto* rotor = plugin.state().getParameter ("rotary_on")) // its turning changes the level by itself
        rotor->setValueNotifyingHost (0.0f);
    auto level = [&] (int value) {
        render (plugin, 0.5, { { 0.0, juce::MidiMessage::controllerEvent (1, 11, value) } });
        const auto a = render (plugin, 0.5, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) }, { 0.45, juce::MidiMessage::noteOff (1, 60) } });
        render (plugin, 1.5, {});
        return 20.0 * std::log10 (double (a.rms) + 1e-9);
    };
    const double full = level (127), half = level (64), again = level (127);
    WARN ("CC11 at 127, 64, 127: " << full << ", " << half << ", " << again << " dB");
    CHECK (half < full - 4.0);
    CHECK (half > full - 25.0);
    CHECK (std::abs (again - full) < 2.0); // Humanize scatters the strikes
}

TEST_CASE ("The level of every factory preset", "[.presetlevels]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    for (int k = 0; k < int (tw::product().presets.size()); ++k)
    {
        plugin.presets().loadFactory (k);
        REQUIRE (waitForInstrument (plugin));
        render (plugin, 0.3, {});
        std::vector<Event> chord;
        for (const int note : { 48, 55, 60, 64, 67 })
            chord.push_back ({ 0.01, juce::MidiMessage::noteOn (1, note, juce::uint8 (90)) });
        const auto a = render (plugin, 2.0, chord);
        std::printf ("%d | %s | %.1f dB\n", k, tw::product().presets[size_t (k)].name, 20.0 * std::log10 (double (a.rms) + 1e-9));
        render (plugin, 2.0, { { 0.0, juce::MidiMessage::allNotesOff (1) } });
    }
}

// WAV files of factory presets with their effects: TOMMY_OUT=<folder> TOMMY_PRESETS="16 17" Tests "[.renderpresets]"
TEST_CASE ("Render factory presets to files", "[.renderpresets]")
{
    const auto folder = outFolder();
    PluginProcessor plugin;
    start (plugin, 48000.0);
    for (const auto& k : juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("TOMMY_PRESETS", {}), false))
    {
        plugin.presets().loadFactory (k.getIntValue());
        REQUIRE (waitForInstrument (plugin));
        render (plugin, 0.5, {});
        std::vector<Event> score;
        double t = 0.0;
        auto play = [&score] (double at, double length, int note) {
            score.push_back ({ at, juce::MidiMessage::noteOn (1, note, juce::uint8 (90)) });
            score.push_back ({ at + length, juce::MidiMessage::noteOff (1, note) });
        };
        for (const auto& chord : { std::array { 48, 60, 64, 67 }, std::array { 53, 60, 65, 69 }, std::array { 55, 59, 62, 67 }, std::array { 48, 60, 64, 67 } })
        {
            for (const int note : chord)
                play (t, 1.4, note);
            t += 1.5;
        }
        for (const int note : { 67, 69, 71, 72, 76, 74, 72, 71, 69, 67, 72 })
        {
            play (t, note == 72 && t > 8.5 ? 1.5 : 0.23, note);
            t += 0.25;
        }
        writeWav (folder.getChildFile (juce::String (tw::product().name) + "-preset" + k + ".wav"), render (plugin, t + 2.5, score), 48000.0);
    }
}
