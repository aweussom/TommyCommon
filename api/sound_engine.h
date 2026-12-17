// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments: stereo, MIDI channels, controls by id, live controls (UPSTREAM.md)
// sound_engine.h - the one interface between the shared shell and an instrument's sound code
//
// An engine library includes only this header, and the shell reaches an engine only through it.
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace tw::engines
{
struct Setup
{
    std::string preset;                                  // the engine's preset id
    std::vector<std::pair<const char*, float>> controls; // the product's controls (Product.h) in its order: id, value
    double trimDb = 0.0;        // level on top of the preset
    bool strikeScatter = false; // the engine's own scatter of the hammer speed (off: the plugin's Humanize does it)
    int maxVoices = 0;          // polyphony limit (0: every key); over it the quietest voice fades out in 20-30 ms

    float value (const char* id, float fallback = 0.0f) const
    {
        for (const auto& [key, v] : controls)
            if (std::string (id) == key)
                return v;
        return fallback;
    }
};

class SoundEngine
{
public:
    virtual ~SoundEngine() = default;

    // the rate the engine computes at for a host rate; the plugin's resampler does the rest
    virtual double rateFor (double hostRate) const = 0;
    // prepares the engine for a rate (rateFor); not real-time safe
    virtual void prepare (double rate) = 0;

    // real time. channel: 0..15 (an organ's manuals; the pianos ignore it)
    virtual void noteOn (int channel, int note, int velocity) = 0;
    virtual void noteOff (int channel, int note) = 0;
    virtual void controller (int cc, int value) = 0;
    virtual void allNotesOff() = 0;
    // a live control moved (index into the product's controls); the others rebuild the engine
    virtual void setControl (int index, float value)
    {
        (void) index;
        (void) value;
    }
    // stereo, overwritten, at the prepared rate
    virtual void process (float* left, float* right, int frames) = 0;

    // the keys sounding now, incl. those fading out after a steal (tests, a meter)
    virtual int activeKeys() const = 0;

    // the instrument's keys (MIDI notes); outside them the engine stays silent
    virtual int lowestKey() const = 0;
    virtual int highestKey() const = 0;
};
} // namespace tw::engines
