// SPDX-License-Identifier: GPL-3.0-or-later
// viewer [--sound] <plugin.vst3> ... - a window for each. Without --sound the plug-ins run into memory and no sound card or MIDI port is opened.
// With it they play through Windows' default output (shared, so other programs keep theirs), and the MIDI keyboards play the window in front.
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
    void initialise (const juce::String&) override
    {
        juce::VST3PluginFormat format;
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
        int place = 0;
        for (const auto& file : getCommandLineParameterArray())
        {
            if (file == "--sound")
                continue;
            juce::OwnedArray<juce::PluginDescription> found;
            format.findAllTypesForFile (found, file.unquoted());
            juce::String error;
            auto p = found.isEmpty() ? nullptr : format.createInstanceFromDescription (*found[0], 48000.0, 480, error);
            if (p == nullptr)
            {
                std::fprintf (stderr, "cannot open %s %s\n", file.toRawUTF8(), error.toRawUTF8());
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
