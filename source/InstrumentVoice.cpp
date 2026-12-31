// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments (UPSTREAM.md)
#include "InstrumentVoice.h"

#include "Parameters.h"

#include <cmath>
#include <utility>

namespace tw
{
InstrumentVoice::InstrumentVoice (const VoiceConfig& config) : config_ (config)
{
    const auto& inst = instrument (config.instrument);
    engines::Setup setup;
    setup.preset = inst.preset;
    for (size_t i = 0; i < config.controls.size(); ++i)
        setup.controls.emplace_back (product().controls[i].id, config.controls[i]);
    setup.trimDb = inst.trimDb;
    setup.maxVoices = config.maxVoices;
    setup.strikeScatter = false; // the strike variation is the plugin's Humanize, for every instrument
    std::string err;
    engine_ = product().create (inst.family, setup, &err);
    if (engine_ == nullptr)
        status_ = "Not available (" + juce::String (err) + ")";
}

int InstrumentVoice::latencyFor (double hostRate)
{
    const double lowestRatio = juce::jmin (1.0, kCalibrationRate / hostRate) * std::exp2 (-kMaxTuneCents / 1200.0);
    const double engine = product().engineLatencyMs * 1e-3 * hostRate * std::exp2 (kMaxTuneCents / 1200.0);
    return int (std::ceil (Resampler::kHalfTaps / lowestRatio + engine));
}

void InstrumentVoice::delay (float* left, float* right, int n)
{
    if (padLeft_.empty())
        return;
    for (int i = 0; i < n; ++i)
    {
        std::swap (left[i], padLeft_[padAt_]);
        std::swap (right[i], padRight_[padAt_]);
        if (++padAt_ == padLeft_.size())
            padAt_ = 0;
    }
}

void InstrumentVoice::prepare (double hostRate, int maxFrames, int latencyFrames)
{
    padLeft_.clear();
    padRight_.clear();
    padAt_ = 0;
    hostRate_ = hostRate;
    maxFrames_ = juce::jmax (1, maxFrames);
    if (engine_ == nullptr)
        return;
    engineRate_ = engine_->rateFor (hostRate_);
    engine_->prepare (engineRate_);
    // the tuning rides on the rate conversion: reading the engine's output faster raises every pitch (and shortens the
    // decay by the same 6 % at most); a hybrid voice, at the host rate otherwise, gets the resampler for it
    const double ratio = engineRate_ / hostRate_ * std::exp2 (double (config_.tuneCents) / 1200.0);
    resample_ = std::abs (ratio - 1.0) > 1e-9;
    if (resample_)
        resampler_.prepare (ratio, maxFrames_);
    padLeft_.assign (size_t (juce::jmax (0, int (std::lround (double (latencyFrames) - ownLatency())))), 0.0f);
    padRight_ = padLeft_;

    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    const auto rate = juce::String (engineRate_ / 1000.0, 1) + " kHz";
    status_ = juce::String::fromUTF8 (familyOf (config_.instrument).status) + dot + rate;
}

bool InstrumentVoice::finite (const float* x, int n) const
{
    float sum = 0.0f;
    for (int i = 0; i < n; ++i)
        sum += x[i] * 0.0f; // NaN or inf times 0 is NaN
    return sum == sum;
}

// A non-finite sample must never reach the effect chain and the host (it breaks the delay and the limiter for good, and a
// host may crash on it): the voice falls silent instead. The voicing guards (adapters) keep the engines finite; this is the
// last line.
void InstrumentVoice::render (float* left, float* right, int n)
{
    jassert (n <= maxFrames_);
    if (engine_ == nullptr || failed())
    {
        juce::FloatVectorOperations::clear (left, n);
        juce::FloatVectorOperations::clear (right, n);
        return;
    }
    auto silence = [&] {
        failed_.store (true);
        juce::FloatVectorOperations::clear (left, n);
        juce::FloatVectorOperations::clear (right, n);
    };
    if (!resample_)
    {
        engine_->process (left, right, n);
        if (!finite (left, n) || !finite (right, n))
            silence();
        delay (left, right, n);
        return;
    }
    if (const int m = resampler_.inputNeeded (n); m > 0)
    {
        float* l = resampler_.writeLeft();
        float* r = resampler_.writeRight();
        engine_->process (l, r, m);
        if (!finite (l, m) || !finite (r, m))
        {
            silence();
            return;
        }
        resampler_.appended (m);
    }
    resampler_.process (left, right, n);
    delay (left, right, n);
}
} // namespace tw
