// Broken Oath Plus: Dragonling points.
//
// The game works out a Dragonling's total in one function, from the Dragon Ruptures and Riven
// Tiers the hero has cleared. (An old hero's kept points are only shown, not counted, so writing
// them does nothing.) The mod puts a small detour on that function and raises its answer to the
// chosen number. Nothing is written to the hero's record; switched off, the total is the game's.
#include "bo_dragon.h"
#include <algorithm>
#include "bo_detour.h"

namespace dragon {
namespace {

// mov [rsp+0x18], rbx; mov [rsp+0x20], rsi; push rbp; push rdi; push r12
constexpr uint8_t kEntry[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x55, 0x57, 0x41, 0x54};
constexpr size_t kStolen = sizeof(kEntry);
// total = max(kept, earned): mov ebx,[r14+?]; mov rcx,r14; call ?; add eax,[rsp+0x58]; lea ecx,[rax+rsi]; cmp; cmovl
constexpr int kBody[] = {0x41, 0x8B, 0x9E, -1, -1, -1, -1, 0x49, 0x8B, 0xCE, 0xE8, -1, -1, -1, -1,
                         0x03, 0x44, 0x24, 0x58, 0x8D, 0x0C, 0x30, 0x3B, 0xD9, 0x0F, 0x4C, 0xD9};

using Total = int32_t (*)(void*);

detour::Detour g_total;
bool g_failed = false;
int g_floor = 0;

int32_t Hook(void* hero) {
    return std::max(reinterpret_cast<Total>(g_total.trampoline)(hero), static_cast<int32_t>(g_floor));
}

uint8_t* Find() {
    uint8_t* text = nullptr;
    size_t tn = 0;
    if (!detour::Section(".text", text, tn)) return nullptr;
    constexpr size_t n = sizeof(kBody) / sizeof(kBody[0]);
    uint8_t* body = nullptr;
    for (size_t i = 0; i + n <= tn; ++i) {
        size_t k = 0;
        while (k < n && (kBody[k] < 0 || text[i + k] == kBody[k])) ++k;
        if (k != n) continue;
        if (body) return nullptr;  // ambiguous: change nothing
        body = text + i;
    }
    if (!body) return nullptr;
    for (uint8_t* p = body - kStolen; p > text && p > body - 0x1000; --p)
        if (memcmp(p, kEntry, kStolen) == 0) return p;
    return nullptr;
}

bool Prepare() {
    if (g_total.trampoline) return true;
    if (g_failed) return false;
    if (!g_total.Prepare(Find(), kStolen)) {
        g_failed = true;
        Log("dragonling: the game's points code was not found");
        return false;
    }
    Log("dragonling: points function found");
    return true;
}

}  // namespace

void Tick(int floor) {
    g_floor = std::clamp(floor, 0, 60);
    bool want = g_floor > 0;
    if (want == g_total.on || (want && !Prepare())) return;
    if (g_total.Set(want, reinterpret_cast<const void*>(&Hook)))
        Log("dragonling: %s", g_total.on ? "the points total is raised" : "game code restored");
}

void Restore() { g_total.Set(false, nullptr); }

bool Failed() { return g_failed; }

}  // namespace dragon
