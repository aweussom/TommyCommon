// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Michi71
// Changed 2026-12-17 for the Tommy instruments (UPSTREAM.md)
// Parameters.h - the parameters every product shares (instrument, level, MK8 chain, reverb, player) and the product's own
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Product.h"

namespace tw
{
namespace ids
{
    // instrument and output
    inline constexpr const char* instrument = "instrument";
    inline constexpr const char* volume = "volume";
    // the MK8 preamp and effect chain (pmp::Mk8Effects), in the units of the Rhodes V8 Pro plugin
    inline constexpr const char* fxOn = "fx_on";
    inline constexpr const char* fxVolume = "fx_volume";
    inline constexpr const char* fxDrive = "fx_drive";
    inline constexpr const char* fxEnvelope = "fx_envelope";
    inline constexpr const char* fxBass = "fx_bass";
    inline constexpr const char* fxMid = "fx_mid";
    inline constexpr const char* fxMidFreq = "fx_mid_freq";
    inline constexpr const char* fxTreble = "fx_treble";
    inline constexpr const char* panOn = "pan_on";
    inline constexpr const char* panWave = "pan_wave";
    inline constexpr const char* panRate = "pan_rate";
    inline constexpr const char* panDepth = "pan_depth";
    inline constexpr const char* compOn = "comp_on";
    inline constexpr const char* compAmount = "comp_amount";
    inline constexpr const char* compMakeup = "comp_makeup";
    inline constexpr const char* chorusOn = "chorus_on";
    inline constexpr const char* chorusRate = "chorus_rate";
    inline constexpr const char* chorusDepth = "chorus_depth";
    inline constexpr const char* phaserOn = "phaser_on";
    inline constexpr const char* phaserRate = "phaser_rate";
    inline constexpr const char* phaserDepth = "phaser_depth";
    inline constexpr const char* delayOn = "delay_on";
    inline constexpr const char* delayTime = "delay_time";
    inline constexpr const char* delayFeedback = "delay_feedback";
    inline constexpr const char* delayMix = "delay_mix";
    inline constexpr const char* delayPingPong = "delay_pingpong";
    // the FDN reverb at the end of the chain (Reverb.h), independent of the FX switch
    inline constexpr const char* reverbOn = "reverb_on";
    inline constexpr const char* reverbMix = "reverb_mix";
    inline constexpr const char* reverbSize = "reverb_size";
    inline constexpr const char* reverbDecay = "reverb_decay";
    inline constexpr const char* reverbDamping = "reverb_damping";
    inline constexpr const char* reverbPredelay = "reverb_predelay";
    inline constexpr const char* reverbWidth = "reverb_width";
    // strike variation: every note-on's velocity scatters a little (Humanize.h)
    inline constexpr const char* humanize = "humanize";
    inline constexpr const char* midiPrograms = "midi_programs"; // a MIDI program change loads a factory preset. No preset carries it
    // polyphony limit for slower computers: over it a new key makes the quietest voice fade out (a rebuild of the instrument)
    inline constexpr const char* polyphony = "polyphony";
    // fits the plugin to the keyboard: bends the velocity of every note-on (VelocityCurve.h)
    inline constexpr const char* velocityCurve = "velocity_curve";
    // the keys shifted by semitones, and the pitch of the whole instrument in cents (a rebuild of the instrument)
    inline constexpr const char* transpose = "transpose";
    inline constexpr const char* tune = "tune";
} // namespace ids

const std::vector<Instrument>& instruments();
const Instrument& instrument (int index); // clamped to the table
int instrumentIndex (const juce::String& preset); // -1 if unknown
juce::StringArray instrumentNames();
juce::String instrumentId (int index);

// the choices of the polyphony parameter and the voice limit of each (0: every key)
const juce::StringArray& polyphonyChoices();
int polyphonyVoices (int choice);

const FamilyInfo& familyOf (int instrumentIndex);

// the controls of a family's main panel, in its order
juce::StringArray panelIds (const FamilyInfo& family);
// every control of any family's main panel (the reset button)
const juce::StringArray& allPanelIds();
const Control* findControl (const juce::String& id); // nullptr: not one of the product's
int controlIndex (const juce::String& id);           // -1: not one of the product's
// the short name of a control on the panel of a family
juce::String controlLabel (const juce::String& id, const FamilyInfo& family);

// what a control does, one sentence for its tooltip; empty for an unknown ID. family: for a text that differs there
juce::String parameterHelp (const juce::String& id, const FamilyInfo* family = nullptr);

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// every parameter ID, in layout order (presets, tests)
const juce::StringArray& allParameterIds();
} // namespace tw
