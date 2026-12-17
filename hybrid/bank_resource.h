// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
namespace tommy
{
struct Bank
{
    const uint8_t* data;
    size_t size;
};
// a bank of this module's resources, copied once to 16-byte aligned memory (HybridBank::attach needs it); {nullptr, 0}: not in it.
// Not real-time safe: the engine asks for it while it is built.
Bank bankResource (const char* name);
} // namespace tommy
