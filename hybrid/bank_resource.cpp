// SPDX-License-Identifier: GPL-3.0-or-later
#include "bank_resource.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace tommy
{
Bank bankResource (const char* name)
{
    struct alignas (16) Block
    {
        uint8_t bytes[16];
    };
    static std::mutex mutex;
    static std::map<std::string, std::pair<std::unique_ptr<Block[]>, size_t>> banks; // one copy for all the instances
    const std::lock_guard lock (mutex);

    auto& [memory, size] = banks[name];
    if (memory == nullptr)
    {
        HMODULE module = nullptr; // the plug-in's DLL, not the host's program
        GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR> (&bankResource), &module);
        const auto found = FindResourceA (module, name, "BANK");
        const auto loaded = found != nullptr ? LoadResource (module, found) : nullptr;
        const void* data = loaded != nullptr ? LockResource (loaded) : nullptr;
        if (data == nullptr)
            return { nullptr, 0 };
        size = SizeofResource (module, found);
        memory = std::make_unique<Block[]> ((size + 15) / 16);
        std::memcpy (memory.get(), data, size);
    }
    return { memory[0].bytes, size };
}
} // namespace tommy
