#pragma once
// A small inline detour for the two game functions Broken Oath Plus changes. The stolen
// instructions must be position independent: they run from a trampoline. Game thread only.
#include <cstdint>
#include <cstring>
#include "common.h"

namespace detour {

inline bool Section(const char* name, uint8_t*& base, size_t& size) {
    auto* mod = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + reinterpret_cast<IMAGE_DOS_HEADER*>(mod)->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (strncmp(reinterpret_cast<const char*>(sec[i].Name), name, 8) == 0) {
            base = mod + sec[i].VirtualAddress;
            size = sec[i].Misc.VirtualSize;
            return true;
        }
    return false;
}

inline void JumpBytes(uint8_t* out, const void* to) {  // jmp [rip+0]; dq to
    const uint8_t op[6] = {0xFF, 0x25, 0, 0, 0, 0};
    memcpy(out, op, 6);
    memcpy(out + 6, &to, 8);
}

constexpr size_t kJump = 14, kMax = 32;

struct Detour {
    uint8_t* target = nullptr;
    uint8_t* trampoline = nullptr;
    uint8_t saved[kMax] = {};
    size_t stolen = 0;
    bool on = false;

    // Copy the first `n` bytes (whole instructions, n >= 14) into a trampoline.
    bool Prepare(uint8_t* at, size_t n) {
        if (trampoline) return true;
        if (!at || n < kJump || n > kMax) return false;
        auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!t) return false;
        memcpy(saved, at, n);
        memcpy(t, at, n);
        JumpBytes(t + n, at + n);
        DWORD old = 0;
        VirtualProtect(t, 64, PAGE_EXECUTE_READ, &old);
        target = at, stolen = n, trampoline = t;
        return true;
    }

    bool Write(const uint8_t* bytes) {
        DWORD old = 0;
        if (!VirtualProtect(target, kJump, PAGE_EXECUTE_READWRITE, &old)) return false;
        memcpy(target, bytes, kJump);
        VirtualProtect(target, kJump, old, &old);
        FlushInstructionCache(GetCurrentProcess(), target, kJump);
        return true;
    }

    // Returns true when the state changed.
    bool Set(bool want, const void* hook) {
        if (!target || want == on) return false;
        if (!want) {
            if (!Write(saved)) return false;
        } else {
            uint8_t jump[kJump];
            JumpBytes(jump, hook);
            if (!Write(jump)) return false;
        }
        on = want;
        return true;
    }
};

}  // namespace detour
