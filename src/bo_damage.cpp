// Broken Oath Plus: monster damage.
//
// Since Patch 127 a monster's damage is no longer read from a factor in the data, and it is
// built anew for every attack. The one place all of it passes is the game's "hero takes a hit"
// function, so the mod puts a small detour on it: the hit's damage numbers are multiplied on
// the way in and put back on the way out. The detour is in place only while the option is not 1
// for an offline hero, and the original bytes are restored otherwise. Game thread only.
#include "bo_damage.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "bo_detour.h"

namespace damage {
namespace {

// Six damage types, as base and as shown: two arrays of doubles in the hit data.
constexpr int kHitAt = 0xA8, kHitNum = 12;
// push x8; lea rbp, [rsp - N]: position independent, so it can run from the trampoline
constexpr uint8_t kEntry[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55,
                              0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24};
constexpr size_t kStolen = 21;

using HeroTakes = double (*)(void*, void*, uint8_t*, void*);

detour::Detour g_hit;
bool g_failed = false;
float g_mult = 1.f;

double Hook(void* self, void* hero, uint8_t* hit, void* extra) {
    double v[kHitNum], scaled[kHitNum];
    bool changed = false;
    if (hit && g_mult != 1.f && SafeRead(hit + kHitAt, v, sizeof(v))) {
        bool sane = true;
        for (int i = 0; i < kHitNum; ++i) sane &= std::isfinite(v[i]) && v[i] >= 0.0 && v[i] < 1e12;
        for (int i = 0; i < kHitNum / 2; ++i) sane &= (v[i] > 0.0) == (v[i + kHitNum / 2] > 0.0);
        if (sane) {
            for (int i = 0; i < kHitNum; ++i) scaled[i] = v[i] * g_mult;
            changed = SafeWrite(hit + kHitAt, scaled, sizeof(scaled));
        }
    }
    double r = reinterpret_cast<HeroTakes>(g_hit.trampoline)(self, hero, hit, extra);
    if (changed) SafeWrite(hit + kHitAt, v, sizeof(v));
    return r;
}

// The function is the one that logs "HeroTakes refused": find that text, the code that loads
// it, and walk back to the function's first bytes.
uint8_t* Find() {
    uint8_t *text = nullptr, *rdata = nullptr;
    size_t tn = 0, rn = 0;
    if (!detour::Section(".text", text, tn) || !detour::Section(".rdata", rdata, rn)) return nullptr;
    static const wchar_t needle[] = L"HeroTakes refused";
    uint8_t* str = nullptr;
    for (size_t i = 0; !str && i + sizeof(needle) <= rn; i += 2)
        if (rdata[i] == 'H' && memcmp(rdata + i, needle, sizeof(needle)) == 0) str = rdata + i;
    if (!str) return nullptr;
    for (size_t i = 0; i + 7 <= tn; ++i) {
        uint8_t* c = text + i;
        if ((c[0] != 0x4C && c[0] != 0x48) || c[1] != 0x8D || (c[2] & 0xC7) != 0x05) continue;
        int32_t d;
        memcpy(&d, c + 3, 4);
        if (c + 7 + d != str) continue;
        for (size_t back = 0x20; back < 0x1000 && back <= i; ++back) {
            uint8_t* f = c - back;
            if (memcmp(f, kEntry, sizeof(kEntry)) == 0 && f[kStolen] == 0x48 && f[kStolen + 1] == 0x81 && f[kStolen + 2] == 0xEC)
                return f;
        }
    }
    return nullptr;
}

bool Prepare() {
    if (g_hit.trampoline) return true;
    if (g_failed) return false;
    if (!g_hit.Prepare(Find(), kStolen)) {
        g_failed = true;
        Log("damage: the game's damage code was not found");
        return false;
    }
    Log("damage: hit function found");
    return true;
}

}  // namespace

void Tick(float mult) {
    mult = std::clamp(mult, 0.25f, 3.f);
    g_mult = mult;
    bool want = std::fabs(mult - 1.f) > 0.001f;
    if (want == g_hit.on || (want && !Prepare())) return;
    if (g_hit.Set(want, reinterpret_cast<const void*>(&Hook)))
        Log("damage: %s", g_hit.on ? "monster hits are changed" : "game code restored");
}

// Last resort for a plugin DLL that is unloaded while the detour is still in place.
void Restore() { g_hit.Set(false, nullptr); }

bool Failed() { return g_failed; }

}  // namespace damage
