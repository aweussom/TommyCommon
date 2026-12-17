// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sound_engine.h>
namespace tw::engines
{
std::unique_ptr<SoundEngine> createHybridEngine (const Setup& setup, std::string* error);
}
