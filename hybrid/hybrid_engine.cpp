// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments (common/UPSTREAM.md)
// hybrid_engine.cpp - the hybrid engine (a sampled attack into computed modes) behind tw::engines::SoundEngine; built with pmp
// renamed to pmp_hybrid
#include "hybrid_engine.h"

#include <core/engine.h>

#include <algorithm>
#include <cmath>

namespace tw::engines
{
namespace
{
    class HybridEngine final : public SoundEngine
    {
    public:
        HybridEngine (const pmp::Params& p, const pmp::HybridVoicing& v) : engine_ (p), voicing_ (v)
        {
            engine_.setHybridVoicing (voicing_);
        }

        // the engine carries its bank to any rate itself (its own resampler): no second resampler in the plugin
        double rateFor (double hostRate) const override { return hostRate; }
        void prepare (double rate) override
        {
            if (rate == engine_.sampleRate())
                return;
            engine_.setSampleRate (rate);
            engine_.setHybridVoicing (voicing_); // the player is rebuilt for the rate
        }
        void noteOn (int, int note, int velocity) override { engine_.noteOn (note, velocity); }
        void noteOff (int, int note) override { engine_.noteOff (note); }
        void controller (int cc, int value) override { engine_.processMidiController (cc, value); }
        void allNotesOff() override { engine_.allNotesOff(); }
        void process (float* left, float* right, int frames) override // the engine is mono
        {
            engine_.process (left, frames);
            std::copy_n (left, frames, right);
        }
        int activeKeys() const override { return engine_.activeKeys(); }
        int lowestKey() const override { return std::max (pmp::kFirstKey, int (std::lround (engine_.params().keysLo))); }
        int highestKey() const override { return std::min (pmp::kLastKey, int (std::lround (engine_.params().keysHi))); }

    private:
        pmp::Engine engine_;
        pmp::HybridVoicing voicing_;
    };
} // namespace

std::unique_ptr<SoundEngine> createHybridEngine (const Setup& setup, std::string* error)
{
    pmp::Params p;
    if (!p.loadPreset (setup.preset, error))
        return nullptr;
    p.trimDb += float (setup.trimDb);
    p.maxVoices = float (std::max (0, setup.maxVoices));
    pmp::HybridVoicing v;
    v.hardness = setup.value ("voicing_hardness");
    v.decay = setup.value ("voicing_decay");
    v.unison = setup.value ("voicing_unison");
    v.stretch = setup.value ("voicing_stretch");
    return std::make_unique<HybridEngine> (p, v);
}
} // namespace tw::engines
