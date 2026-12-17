// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <InstrumentVoice.h>
#include <Parameters.h>
#include <PluginProcessor.h>
#include <PresetManager.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <map>
#include <vector>

namespace tommy_test
{
struct Event
{
    double time; // seconds
    juce::MidiMessage message;
};

struct Audio
{
    std::vector<float> left, right;
    double rms = 0.0, peak = 0.0, load = 0.0, worst = 0.0;
    bool finite = true;
};

inline void setParam (PluginProcessor& p, const char* id, float value)
{
    auto* param = dynamic_cast<juce::RangedAudioParameter*> (p.state().getParameter (id));
    REQUIRE (param != nullptr);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

inline void start (PluginProcessor& p, double rate, int block = 512)
{
    p.setRateAndBufferSizeDetails (rate, block);
    p.prepareToPlay (rate, block);
}

inline Audio render (PluginProcessor& p, double seconds, const std::vector<Event>& events)
{
    const double rate = p.getSampleRate();
    const int block = p.getBlockSize(), total = int (seconds * rate);
    Audio a;
    juce::AudioBuffer<float> buffer (2, block);
    double sum = 0.0, time = 0.0;
    for (int at = 0; at < total; at += block)
    {
        juce::MidiBuffer midi;
        for (const auto& e : events)
            if (const int place = int (e.time * rate); place >= at && place < at + block)
                midi.addEvent (e.message, place - at);
        buffer.clear();
        const auto t0 = juce::Time::getHighResolutionTicks();
        p.processBlock (buffer, midi);
        const double spent = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        time += spent;
        a.worst = std::max (a.worst, spent * rate / block);
        for (int i = 0; i < block; ++i)
        {
            const float l = buffer.getSample (0, i), r = buffer.getSample (1, i);
            a.finite = a.finite && std::isfinite (l) && std::isfinite (r);
            a.left.push_back (l);
            a.right.push_back (r);
            sum += 0.5 * (double (l) * l + double (r) * r);
            a.peak = std::max (a.peak, double (std::max (std::abs (l), std::abs (r))));
        }
    }
    a.rms = std::sqrt (sum / double (a.left.size()));
    a.load = time * rate / double (a.left.size());
    return a;
}

// empty blocks until the engine for the present parameters plays (it is built on the loader's thread)
inline bool waitForInstrument (PluginProcessor& p, double seconds = 60.0)
{
    const auto until = juce::Time::getMillisecondCounterHiRes() + seconds * 1000.0;
    juce::AudioBuffer<float> buffer (2, p.getBlockSize());
    juce::MidiBuffer midi;
    while (juce::Time::getMillisecondCounterHiRes() < until)
    {
        p.processBlock (buffer, midi);
        if (p.instrumentReady() && !p.ringingOut())
            return true;
        if (!p.instrumentReady())
            juce::Thread::sleep (2);
    }
    return false;
}

// the amplitude at one frequency
inline double goertzel (const std::vector<float>& x, double rate, double hz)
{
    double re = 0.0, im = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * double (i) / double (x.size()));
        const double a = 2.0 * juce::MathConstants<double>::pi * hz * double (i) / rate;
        re += w * x[i] * std::cos (a);
        im += w * x[i] * std::sin (a);
    }
    return 4.0 * std::hypot (re, im) / double (x.size());
}

template <class T>
std::vector<T*> findAll (juce::Component& root)
{
    std::vector<T*> all;
    if (auto* t = dynamic_cast<T*> (&root))
        all.push_back (t);
    for (auto* child : root.getChildren())
        for (auto* t : findAll<T> (*child))
            all.push_back (t);
    return all;
}

inline juce::File outFolder()
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("TOMMY_OUT", {});
    if (!juce::File::isAbsolutePath (path))
        SKIP ("TOMMY_OUT is not set");
    juce::File folder (path);
    folder.createDirectory();
    return folder;
}

inline void writeWav (const juce::File& file, const Audio& a, double rate)
{
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> out = file.createOutputStream();
    REQUIRE (out != nullptr);
    auto writer = juce::WavAudioFormat().createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24));
    REQUIRE (writer != nullptr);
    const float* channels[] { a.left.data(), a.right.data() };
    writer->writeFromFloatArrays (channels, 2, int (a.left.size()));
}
} // namespace tommy_test
