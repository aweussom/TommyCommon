// SPDX-License-Identifier: GPL-3.0-or-later
// Product.h - what makes one instrument differ from another: names, instruments, controls, effect modules, presets.
//
// The shell (everything else in this folder) is the same for TommyEPiano, TommyOrgan and TommyGrand. Each of them defines
// tw::product() in its own product/Product.cpp, and an engine behind tw::engines::SoundEngine. Nothing in the shell may
// name a product.
#pragma once

#include <sound_engine.h>

#include <memory>
#include <string>
#include <vector>

namespace tw
{
enum class ControlKind
{
    Number,  // a knob
    Drawbar, // an organ's drawbar, 0..8, pulled down
    Choice,
    Toggle
};

// A parameter that belongs to the product. The id is saved in projects and presets: never rename it.
struct Control
{
    const char* id;
    const char* name;  // in the host and in the tooltip
    const char* label; // on the panel
    const char* help;  // one sentence for the tooltip
    ControlKind kind = ControlKind::Number;
    float lo = 0.0f, hi = 1.0f, def = 0.0f;
    const char* unit = "";
    int decimals = 0;
    std::vector<const char*> choices {}; // Choice
    bool live = false;                   // moves while notes sound; else a change rebuilds the engine in the background
    unsigned colour = 0;                 // Drawbar: the cap, 0xffrrggbb
};

// controls under one title in the main panel
struct ControlGroup
{
    const char* title;
    std::vector<const char*> ids;
};

// a kind of instrument: its heading in the browser and the controls its panel shows
struct FamilyInfo
{
    const char* heading; // "TINE PIANOS"
    const char* single;  // "TINE PIANO"
    const char* line;    // one sentence under the name
    const char* badge;   // "PHYSICAL MODEL"
    const char* status;  // the status line; the engine's rate follows
    std::vector<ControlGroup> groups;
    std::vector<std::pair<const char*, const char*>> labels {}; // a control's label here, where it differs
    std::vector<std::pair<const char*, const char*>> helps {};  // ... and its help
};

struct Instrument
{
    int family;         // index into Product::families
    const char* preset; // the engine's preset id
    const char* name;   // shown in the instrument choice
    float trimDb;       // the level balance on top of the engine preset
    float fxLevelDb;    // its level into the MK8 chain against the level the chain is fitted to (Mk8Effects::setInputLevel)
};

// a module of the strip, and the controls a click on it opens
struct Module
{
    const char* title;
    const char* valueId; // the value shown on the module; nullptr: the fixed text
    const char* valueName;
    const char* fixed;
    const char* switchId; // nullptr: always on
    bool underChain;      // follows the MK8 chain's switch
    std::vector<std::pair<const char*, const char*>> items; // id, label
};

// a cell of the performance row; without an id only its text
struct Cell
{
    const char* label;
    const char* note;
    const char* id;
    const char* text = "";
};

struct FactoryPreset
{
    const char* name;
    const char* instrument; // the engine's preset id
    std::vector<std::pair<const char*, float>> values;
};

// a CC that moves a live control, at the sample it arrives. A choice or a toggle is a switch: below 64 low, from 64 high.
struct CcLink
{
    int cc;
    const char* id;
    float low, high;
};

struct Product
{
    const char* name;  // "TommyTines": the state's tag and the preset folder. Never rename it; the host's name comes from CMake.
    const char* title; // at the top left
    const char* tagline;
    const char* footer; // under the instruments
    const char* about;
    std::vector<const char*> credits;
    std::vector<std::pair<const char*, const char*>> links; // text, URL

    const char* panelTitle;
    const char* panelNote;
    const char* resetText;
    const char* stripTitle;
    const char* stripNote;

    bool mk8;     // the MK8 effect chain and its parameters
    bool strikes; // velocity matters: Humanize, Velocity, Voices

    std::vector<FamilyInfo> families;
    std::vector<Instrument> instruments; // the index is saved in projects: new ones at the end
    std::vector<Control> controls;       // new ones at the end
    std::vector<Module> modules;
    std::vector<Cell> cells;            // five at most
    std::vector<FactoryPreset> presets; // the place is the MIDI program: new ones at the end
    std::vector<CcLink> ccLinks;

    std::unique_ptr<engines::SoundEngine> (*create) (int family, const engines::Setup& setup, std::string* error);

    // Milliseconds from a note-on to its note that the product's engines take of themselves, every one of them and for every note
    // (a guitar's pick lies on the string before the note sounds). The plug-in tells the host, on top of the resampler's delay.
    double engineLatencyMs = 0.0;
};

const Product& product(); // the product's own product/Product.cpp

// the modules and cells the pianos share
std::vector<Module> mk8Modules();
Module reverbModule();
std::vector<Cell> strikeCells();
} // namespace tw
