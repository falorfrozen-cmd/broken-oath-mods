// Broken Oath Plus: gold.
//
// Since Patch 127 the gold piles come from several places in the game's rules, and no one value
// covers them. Every pile is picked up the same way: the pile's text is read as a number and
// added to the hero's gold. The mod puts a small detour on that "add gold" function and
// multiplies the amount only when the call comes from the pickup, so the game still does the
// counting and its wallet check stays right. In place only while the option is not 1.
#include "bo_gold.h"
#include <intrin.h>
#include <algorithm>
#include <cmath>
#include "bo_detour.h"

namespace gold {
namespace {

// push rbx; sub rsp, 0x20; mov r8, [rcx+x]; xor eax, eax
constexpr uint8_t kEntry[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x8B, 0x81};
constexpr size_t kStolen = 15;

using AddGold = uint64_t (*)(void*, int32_t);

detour::Detour g_add;
const uint8_t* g_afterPickup = nullptr;  // where the pickup's call returns to
bool g_failed = false;
float g_mult = 1.f;

uint64_t Hook(void* self, int32_t amount) {
    if (_ReturnAddress() == g_afterPickup && amount > 0)
        amount = static_cast<int32_t>(std::min(static_cast<double>(amount) * g_mult, 1000000000.0));
    return reinterpret_cast<AddGold>(g_add.trampoline)(self, amount);
}

// The pickup: call [_wtoi]; mov edx, eax; mov rcx, r13; call AddGold
uint8_t* Find() {
    uint8_t* text = nullptr;
    size_t tn = 0;
    if (!detour::Section(".text", text, tn)) return nullptr;
    uint8_t* found = nullptr;
    for (size_t i = 0; i + 16 <= tn; ++i) {
        uint8_t* c = text + i;
        if (c[0] != 0xFF || c[1] != 0x15 || c[6] != 0x8B || c[7] != 0xD0 || c[8] != 0x49 || c[9] != 0x8B || c[10] != 0xCD ||
            c[11] != 0xE8)
            continue;
        int32_t rel = 0;
        memcpy(&rel, c + 12, 4);
        uint8_t* to = c + 16 + rel;
        if (to < text || to + 32 > text + tn || memcmp(to, kEntry, sizeof(kEntry)) != 0 || to[13] != 0x33 || to[14] != 0xC0)
            continue;
        if (found) return nullptr;  // ambiguous: change nothing
        found = to;
        g_afterPickup = c + 16;
    }
    return found;
}

bool Prepare() {
    if (g_add.trampoline) return true;
    if (g_failed) return false;
    if (!g_add.Prepare(Find(), kStolen)) {
        g_failed = true;
        Log("gold: the game's pickup code was not found");
        return false;
    }
    Log("gold: pickup function found");
    return true;
}

}  // namespace

void Tick(float mult) {
    g_mult = std::clamp(mult, 1.f, 10.f);
    bool want = g_mult > 1.001f;
    if (want == g_add.on || (want && !Prepare())) return;
    if (g_add.Set(want, reinterpret_cast<const void*>(&Hook)))
        Log("gold: %s", g_add.on ? "picked up gold is changed" : "game code restored");
}

void Restore() { g_add.Set(false, nullptr); }

bool Failed() { return g_failed; }

}  // namespace gold
