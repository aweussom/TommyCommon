// SPDX-License-Identifier: GPL-3.0-or-later
// viewer <plugin.vst3> ... - a window for each. The plug-ins run into memory: no juce_audio_devices here, so nothing can be heard or recorded.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

struct Viewer final : juce::JUCEApplication
{
    struct Window final : juce::DocumentWindow
    {
        Window (std::unique_ptr<juce::AudioPluginInstance> p, std::function<void (Window*)> closed)
            : DocumentWindow (p->getName() + " (no sound)", juce::Colours::darkgrey, closeButton | minimiseButton), plugin (std::move (p)), onClose (std::move (closed))
        {
            plugin->enableAllBuses();
            plugin->prepareToPlay (48000.0, 480);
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
    struct Clock final : juce::Timer
    {
        explicit Clock (Viewer& v) : viewer (v) { startTimer (10); }
        void timerCallback() override
        {
            for (auto* w : viewer.windows)
                w->run();
        }
        Viewer& viewer;
    };

    const juce::String getApplicationName() override { return "viewer"; }
    const juce::String getApplicationVersion() override { return "0.1"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const juce::String&) override
    {
        juce::VST3PluginFormat format;
        int place = 0;
        for (const auto& file : getCommandLineParameterArray())
        {
            juce::OwnedArray<juce::PluginDescription> found;
            format.findAllTypesForFile (found, file.unquoted());
            juce::String error;
            auto p = found.isEmpty() ? nullptr : format.createInstanceFromDescription (*found[0], 48000.0, 480, error);
            if (p == nullptr)
            {
                std::fprintf (stderr, "cannot open %s %s\n", file.toRawUTF8(), error.toRawUTF8());
                continue;
            }
            auto* w = windows.add (new Window (std::move (p), [this] (Window* x) {
                juce::MessageManager::callAsync ([this, x] {
                    windows.removeObject (x);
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
        clock = std::make_unique<Clock> (*this);
    }
    void shutdown() override
    {
        clock = nullptr;
        windows.clear();
    }
    juce::OwnedArray<Window> windows;
    std::unique_ptr<Clock> clock;
};
START_JUCE_APPLICATION (Viewer)
