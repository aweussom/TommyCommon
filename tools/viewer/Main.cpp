// SPDX-License-Identifier: GPL-3.0-or-later
// viewer [--sound] <plugin.vst3> ... - a window for each. Without --sound the plug-ins run into memory and no sound card or MIDI port is opened.
// viewer --check <plugin.vst3> ... - no window, no sound: plays a key on every instrument of the finished plug-in and fails if one is silent.
// viewer --check --programs=127/0/0,126/8/45 <plugin.vst3> - the same for kits chosen by bank MSB/LSB and program; tells the level, silent or not.
// The tests cannot see that: they are a program of their own, with their own copy of everything linked in.
// With --sound they play through Windows' default output (shared, so other programs keep theirs), and the MIDI keyboards play the window in front.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

struct Viewer final : juce::JUCEApplication
{
    struct Window final : juce::DocumentWindow
    {
        Window (std::unique_ptr<juce::AudioPluginInstance> p, bool sound, double rate, int block, std::function<void (Window*)> closed)
            : DocumentWindow (p->getName() + (sound ? "" : " (no sound)"), juce::Colours::darkgrey, closeButton | minimiseButton), plugin (std::move (p)), onClose (std::move (closed))
        {
            plugin->enableAllBuses();
            plugin->setRateAndBufferSizeDetails (rate, block);
            plugin->prepareToPlay (rate, block);
            setUsingNativeTitleBar (true);
            if (auto* e = plugin->createEditorIfNeeded())
            {
                setResizable (e->isResizable(), false);
                setContentOwned (e, true);
            }
        }
        ~Window() override
        {
            clearContentComponent();
            plugin->releaseResources();
        }
        void closeButtonPressed() override { onClose (this); }
        void run() // ten milliseconds of silence in, the result thrown away: the meters and the keyboard live
        {
            juce::AudioBuffer<float> b (juce::jmax (plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels()), 480);
            b.clear();
            juce::MidiBuffer m;
            plugin->processBlock (b, m);
        }
        std::unique_ptr<juce::AudioPluginInstance> plugin;
        std::function<void (Window*)> onClose;
    };
    struct Player final : juce::AudioIODeviceCallback, juce::MidiInputCallback
    {
        explicit Player (Viewer& v) : viewer (v) {}
        void audioDeviceAboutToStart (juce::AudioIODevice* d) override
        {
            rate = d->getCurrentSampleRate();
            block = d->getCurrentBufferSizeSamples();
            incoming.reset (rate);
            const juce::ScopedLock l (viewer.lock);
            for (auto* w : viewer.windows)
            {
                w->plugin->releaseResources();
                w->plugin->setRateAndBufferSizeDetails (rate, block);
                w->plugin->prepareToPlay (rate, block);
            }
        }
        void audioDeviceStopped() override {}
        void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m) override { incoming.addMessageToQueue (m); }
        void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* out, int outs, int n, const juce::AudioIODeviceCallbackContext&) override
        {
            for (int c = 0; c < outs; ++c)
                juce::FloatVectorOperations::clear (out[c], n);
            juce::MidiBuffer played, none;
            incoming.removeNextBlockOfMessages (played, n);
            const juce::ScopedTryLock l (viewer.lock);
            if (!l.isLocked())
                return;
            for (auto* w : viewer.windows)
            {
                juce::AudioBuffer<float> b (juce::jmax (w->plugin->getTotalNumInputChannels(), w->plugin->getTotalNumOutputChannels()), n);
                b.clear();
                none.clear();
                w->plugin->processBlock (b, w == viewer.front.load() ? played : none);
                for (int c = 0; c < juce::jmin (outs, 2, b.getNumChannels()); ++c)
                    juce::FloatVectorOperations::add (out[c], b.getReadPointer (c), n);
            }
            for (int c = 0; c < outs; ++c)
                juce::FloatVectorOperations::clip (out[c], out[c], -1.0f, 1.0f, n);
        }
        Viewer& viewer;
        juce::MidiMessageCollector incoming;
        double rate = 48000.0;
        int block = 480;
    };
    struct Clock final : juce::Timer
    {
        explicit Clock (Viewer& v) : viewer (v) { startTimer (10); }
        void timerCallback() override
        {
            for (auto* w : viewer.windows)
                if (viewer.player == nullptr)
                    w->run();
                else if (w->isActiveWindow())
                    viewer.front = w;
        }
        Viewer& viewer;
    };

    const juce::String getApplicationName() override { return "viewer"; }
    const juce::String getApplicationVersion() override { return "0.1"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    static bool check (juce::AudioPluginInstance& p, const juce::StringArray& programs)
    {
        constexpr int n = 480;
        p.setRateAndBufferSizeDetails (48000.0, n);
        p.prepareToPlay (48000.0, n);
        juce::AudioBuffer<float> b (juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), n);
        double phase = 0;
        auto run = [&] (double seconds, int note) // in real time: the instruments are built in the background
        {
            float peak = 0;
            for (int i = 0; i < int (seconds * 100); ++i)
            {
                juce::MidiBuffer midi;
                b.clear();
                if (note > 0 && i == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, juce::uint8 (100)), 0);
                if (note > 0 && i == int (seconds * 80))
                    midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
                if (note > 0 && p.getTotalNumInputChannels() > 0) // an effect gets a tone
                    for (int s = 0; s < n; ++s, phase += 0.0576)
                        for (int c = 0; c < p.getTotalNumInputChannels(); ++c)
                            b.setSample (c, s, 0.1f * float (std::sin (phase)));
                p.processBlock (b, midi);
                peak = juce::jmax (peak, b.getMagnitude (0, n));
                juce::MessageManager::getInstance()->runDispatchLoopUntil (note > 0 ? 1 : 5);
            }
            return peak;
        };
        for (const auto& address : programs)
        {
            const auto parts = juce::StringArray::fromTokens (address, "/", {});
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 0, parts[0].getIntValue()), 0);
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 32, parts[1].getIntValue()), 0);
            midi.addEvent (juce::MidiMessage::programChange (1, parts[2].getIntValue()), 0);
            b.clear();
            p.processBlock (b, midi);
            run (5.0, 0);
            for (const int key : { 36, 38, 42 })
                std::fprintf (stderr, "%s: program %s key %d %.1f dB\n", p.getName().toRawUTF8(), address.toRawUTF8(), key, juce::Decibels::gainToDecibels (run (1.0, key)));
        }
        if (!programs.isEmpty())
        {
            p.releaseResources();
            return true;
        }
        juce::AudioProcessorParameter* choice = nullptr;
        for (auto* q : p.getParameters())
            if (q->getName (64) == "Instrument")
                choice = q;
        // A list of one has no steps to a VST3 host, and JUCE then answers with its number for "any value" (0x7fffffff): the one
        // instrument was played over and over, for ever (Wacoustic, 2026-12-31).
        const int steps = choice != nullptr ? choice->getNumSteps() : 1;
        const int count = steps >= 1 && steps <= 1024 ? steps : 1;
        bool good = true;
        for (int i = 0; i < count; ++i)
        {
            if (choice != nullptr)
                choice->setValueNotifyingHost (count > 1 ? float (i) / float (count - 1) : 0.0f);
            float peak = 0;
            for (int tries = 0; tries < 4 && peak < 1e-3f; ++tries)
            {
                run (1.0, 0);
                peak = run (1.0, 60);
            }
            good = good && peak >= 1e-3f;
            std::fprintf (stderr, "%s: %s %.1f dB%s\n", p.getName().toRawUTF8(), choice != nullptr ? choice->getCurrentValueAsText().toRawUTF8() : "", juce::Decibels::gainToDecibels (peak), peak >= 1e-3f ? "" : "  SILENT");
        }
        p.releaseResources();
        return good;
    }
    void initialise (const juce::String&) override
    {
        juce::VST3PluginFormat format;
        const bool checking = getCommandLineParameterArray().contains ("--check");
        const bool sound = getCommandLineParameterArray().contains ("--sound");
        if (sound)
        {
            player = std::make_unique<Player> (*this);
            player->incoming.reset (48000.0);
            const auto problem = devices.initialiseWithDefaultDevices (0, 2);
            auto* d = devices.getCurrentAudioDevice();
            std::fprintf (stderr, "sound: %s %s\n", d != nullptr ? (d->getTypeName() + ", " + d->getName() + ", " + juce::String (d->getCurrentSampleRate()) + " Hz, " + juce::String (d->getCurrentBufferSizeSamples())).toRawUTF8() : "none", problem.toRawUTF8());
            if (d != nullptr)
                player->rate = d->getCurrentSampleRate(), player->block = d->getCurrentBufferSizeSamples();
        }
        juce::StringArray programs;
        for (const auto& a : getCommandLineParameterArray())
            if (a.startsWith ("--programs="))
                programs.addTokens (a.fromFirstOccurrenceOf ("=", false, false), ",", {});
        int place = 0;
        for (const auto& file : getCommandLineParameterArray())
        {
            if (file.startsWith ("--"))
                continue;
            juce::OwnedArray<juce::PluginDescription> found;
            format.findAllTypesForFile (found, file.unquoted());
            juce::String error;
            auto p = found.isEmpty() ? nullptr : format.createInstanceFromDescription (*found[0], 48000.0, 480, error);
            if (p == nullptr)
            {
                std::fprintf (stderr, "cannot open %s %s\n", file.toRawUTF8(), error.toRawUTF8());
                setApplicationReturnValue (1);
                continue;
            }
            if (checking)
            {
                if (!check (*p, programs))
                    setApplicationReturnValue (1);
                continue;
            }
            auto* w = windows.add (new Window (std::move (p), sound, player != nullptr ? player->rate : 48000.0, player != nullptr ? player->block : 480, [this] (Window* x) {
                juce::MessageManager::callAsync ([this, x] {
                    front = nullptr;
                    {
                        const juce::ScopedLock l (lock);
                        windows.removeObject (x, false);
                    }
                    delete x;
                    if (windows.isEmpty())
                        quit();
                });
            }));
            w->setTopLeftPosition (60 + 70 * place, 60 + 45 * place);
            ++place;
            w->setVisible (true);
            w->toFront (true);
            std::fprintf (stderr, "%s %d x %d\n", w->plugin->getName().toRawUTF8(), w->getWidth(), w->getHeight());
        }
        if (windows.isEmpty())
            return quit();
        front = windows.getLast();
        if (sound)
        {
            devices.addAudioCallback (player.get());
            for (const auto& in : juce::MidiInput::getAvailableDevices())
            {
                devices.setMidiInputDeviceEnabled (in.identifier, true);
                std::fprintf (stderr, "MIDI: %s %s\n", in.name.toRawUTF8(), devices.isMidiInputDeviceEnabled (in.identifier) ? "open" : "in use elsewhere");
            }
            devices.addMidiInputDeviceCallback ({}, player.get());
        }
        clock = std::make_unique<Clock> (*this);
    }
    void shutdown() override
    {
        clock = nullptr;
        if (player != nullptr)
        {
            devices.removeMidiInputDeviceCallback ({}, player.get());
            devices.removeAudioCallback (player.get());
            devices.closeAudioDevice();
        }
        windows.clear();
    }
    juce::CriticalSection lock; // the list of windows, against the audio thread
    juce::OwnedArray<Window> windows;
    std::atomic<Window*> front { nullptr };
    juce::AudioDeviceManager devices;
    std::unique_ptr<Player> player;
    std::unique_ptr<Clock> clock;
};
START_JUCE_APPLICATION (Viewer)
