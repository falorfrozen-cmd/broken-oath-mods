// Broken Oath Plus: the Settler Wagon refresh price.
//
// The game reads its tunables WagonRefreshRares113 (0.5) and WagonRefreshStep113 (0.5) from the
// config once and keeps them in two function-local static floats:
//   price = G(ML) x Rare x Rares x (1 + Step x refreshes), at least 1 gold.
// Both statics are found from the code: the wide string literal of each name in .rdata, the
// `lea r8, [name]` that passes it to the config read in .text, and the `movss [rip+x], xmm`
// that stores the result right after. Setting both to 0 makes every refresh cost 1 gold. The
// original values are written back as soon as the mod stops applying. Game thread only.
#include "bo_tunes.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include "common.h"

namespace tunes {
namespace {

struct Section {
    uint8_t* base = nullptr;
    size_t size = 0;
};

bool FindSection(const char* name, Section& out) {
    auto* mod = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(mod);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (strncmp(reinterpret_cast<const char*>(sec[i].Name), name, 8) == 0) {
            out.base = mod + sec[i].VirtualAddress;
            out.size = sec[i].Misc.VirtualSize;
            return true;
        }
    return false;
}

uint8_t* FindBytes(const Section& s, const void* pat, size_t n) {
    const uint8_t* p = static_cast<const uint8_t*>(pat);
    for (size_t i = 0; i + n <= s.size; i += 2)
        if (s.base[i] == p[0] && memcmp(s.base + i, p, n) == 0) return s.base + i;
    return nullptr;
}

// the float a config read of `name` is stored into (nullptr if the code is not as expected)
float* FindStatic(const Section& text, const Section& rdata, const wchar_t* name) {
    std::wstring lit(name);
    uint8_t* str = FindBytes(rdata, lit.c_str(), (lit.size() + 1) * sizeof(wchar_t));
    if (!str) return nullptr;
    float* found = nullptr;
    for (size_t i = 0; i + 7 <= text.size; ++i) {
        uint8_t* c = text.base + i;
        // lea reg, [rip+disp32] (r8 for a plain config read, rdx for a command-line override)
        if ((c[0] != 0x4C && c[0] != 0x48) || c[1] != 0x8D || (c[2] & 0xC7) != 0x05) continue;
        int32_t d;
        memcpy(&d, c + 3, 4);
        if (c + 7 + d != str) continue;
        // movss [rip+disp32], xmmN within the next 0x60 bytes
        for (int k = 7; k < 0x60 && i + k + 8 <= text.size; ++k) {
            uint8_t* m = c + k;
            if (m[0] == 0xF3 && m[1] == 0x0F && m[2] == 0x11 && (m[3] & 0xC7) == 0x05) {
                int32_t d2;
                memcpy(&d2, m + 4, 4);
                float* t = reinterpret_cast<float*>(m + 8 + d2);
                // the store must land in the exe's writable data and hold a sane value
                Section data;
                float v = -1.f;
                if (!FindSection(".data", data) || (uint8_t*)t < data.base || (uint8_t*)t + 4 > data.base + data.size ||
                    !Read(t, v) || !(v >= 0.f && v <= 10.f))
                    return nullptr;
                if (found && found != t) return nullptr;  // two read sites must agree
                found = t;
                break;
            }
        }
    }
    return found;
}

struct Knob {
    const wchar_t* name;
    float* at = nullptr;
    float orig = 0.f;
    bool haveOrig = false, changed = false;
};
Knob g_knobs[] = {{L"WagonRefreshRares113"}, {L"WagonRefreshStep113"}};
int g_state = 0;  // 0 not searched, 1 found, 2 not found
std::string g_status = "not searched";

// A float the mod sets. The game may (re)initialise the value after we wrote it: whatever
// differs from what we last wrote is taken as the new original.
struct Tuned {
    float* at = nullptr;
    float orig = 0.f, written = 0.f;
    bool have = false;
    float Original() {  // the game's own value right now
        float cur = 0.f;
        Read(at, cur);
        return (have && cur == written) ? orig : cur;
    }
    void Apply(float want) {
        float cur;
        if (!at || !Read(at, cur)) return;
        if (!have || cur != written) orig = cur, have = true;
        if (cur != want) SafeWrite(at, &want, sizeof(float));
        written = want;
    }
    void Restore() {
        float cur;
        if (at && have && Read(at, cur) && cur == written) SafeWrite(at, &orig, sizeof(float));
        have = false;
    }
};

uint8_t* LeaTarget(uint8_t* c) {  // c points at a 7-byte lea reg, [rip+disp32]
    int32_t d;
    memcpy(&d, c + 3, 4);
    return c + 7 + d;
}

// --- Rivenstone drop chance -------------------------------------------------------------
// The game reads [r100.RIVENSTONE] once into a static struct { bool bOn; int FromRL, ToRL;
// float Lo, Hi, PastPct, Max; }: a Guardian kill rolls Lo at FromRL rising to Hi at ToRL, a
// little more past it, at most Max. The reader stores each key at [rbx+off] (rbx = the struct):
// `lea r9, [rbx+off]` right before `lea r8, [L"key"]`. Its only caller passes the static struct
// with `lea rbx, [rip+x]; mov rdx, rbx`.
Tuned g_rivLo, g_rivHi, g_rivMax;
int g_rivState = 0;
std::string g_rivStatus = "not searched";

// the `lea r8, [L"name"]` in .text and the struct offset loaded into r9 just before it
uint8_t* FindKeyRead(const Section& text, const Section& rdata, const wchar_t* name, int& off) {
    std::wstring lit(name);
    uint8_t* str = FindBytes(rdata, lit.c_str(), (lit.size() + 1) * sizeof(wchar_t));
    if (!str) return nullptr;
    for (size_t i = 0x20; i + 7 <= text.size; ++i) {
        uint8_t* c = text.base + i;
        if (c[0] != 0x4C || c[1] != 0x8D || c[2] != 0x05 || LeaTarget(c) != str) continue;
        for (int k = 4; k <= 0x14; ++k) {  // lea r9, [rbx+imm8] = 4C 8D 4B imm8
            uint8_t* m = c - k;
            if (m[0] == 0x4C && m[1] == 0x8D && m[2] == 0x4B) {
                off = m[3];
                return c;
            }
        }
    }
    return nullptr;
}

bool FindRivenstone() {
    Section text, rdata, data;
    if (!FindSection(".text", text) || !FindSection(".rdata", rdata) || !FindSection(".data", data)) return false;
    int oLo = -1, oHi = -1, oMax = -1;
    uint8_t* site = FindKeyRead(text, rdata, L"RivenstoneLo100", oLo);
    if (!site || !FindKeyRead(text, rdata, L"RivenstoneHi100", oHi) || !FindKeyRead(text, rdata, L"RivenstoneMax100", oMax))
        return false;
    if (oLo == oHi || oHi == oMax || oLo == oMax) return false;
    // the reader function begins after the int3 padding before the read site
    uint8_t* fn = nullptr;
    for (uint8_t* p = site; p > site - 0x400 && p - 2 > text.base; --p)
        if (p[-1] == 0xCC && p[-2] == 0xCC) {
            fn = p;
            break;
        }
    if (!fn) return false;
    uint8_t* strct = nullptr;
    for (size_t i = 0x20; i + 5 <= text.size; ++i) {
        uint8_t* c = text.base + i;
        if (c[0] != 0xE8) continue;
        int32_t d;
        memcpy(&d, c + 1, 4);
        if (c + 5 + d != fn) continue;
        for (int k = 7; k <= 0x20; ++k) {  // lea rbx/rdx, [rip+disp32] before the call
            uint8_t* m = c - k;
            if (m[0] == 0x48 && m[1] == 0x8D && (m[2] == 0x1D || m[2] == 0x15)) {
                uint8_t* t = LeaTarget(m);
                if (t >= data.base && t + 0x20 <= data.base + data.size) {
                    if (strct && strct != t) return false;  // two callers must agree
                    strct = t;
                    break;
                }
            }
        }
    }
    if (!strct) return false;
    float lo, hi, mx;
    if (!Read(strct + oLo, lo) || !Read(strct + oHi, hi) || !Read(strct + oMax, mx)) return false;
    // before the game's first read the struct is still zero; a set one holds small chances
    bool sane = (lo == 0.f && hi == 0.f && mx == 0.f) || (lo > 0.f && lo <= hi && hi <= mx && mx < 1.f);
    if (!sane) return false;
    g_rivLo.at = reinterpret_cast<float*>(strct + oLo);
    g_rivHi.at = reinterpret_cast<float*>(strct + oHi);
    g_rivMax.at = reinterpret_cast<float*>(strct + oMax);
    Log("tunes: rivenstone chance %.5f..%.5f, at most %.5f", lo, hi, mx);
    return true;
}

// --- Spin skill area -------------------------------------------------------------------
// A spin skill's effect is drawn at min(area scale, MaxScale): [r74.CYCAREA] MaxScale, 2 by
// default, kept in a static float (the config read clamps it to 3, the drawing does not).
Tuned g_spinCap;
int g_spinState = 0;
std::string g_spinStatus = "not searched";

// --- Item quantity / rarity of a run ----------------------------------------------------
// Since the New Meta (Patch 127) the level curves the drops used to read are gone; a rupture's
// drops add its modifiers (BORiftModifiers: ItemQuantityPct +0, ItemRarityPct +4, the numbers
// sigils raise) to the hero's own. The director keeps that struct in a non-reflected member; its
// offset is read from the drop code: around the "BOLootSimRarity=" switch it multiplies
// [director + Q] and [director + Q + 4].
int g_runOff = 0;  // 0 not searched, > 0 offset of the modifiers in the director, -1 not found

int FindRunModsOffset() {
    Section text, rdata;
    if (!FindSection(".text", text) || !FindSection(".rdata", rdata)) return -1;
    std::wstring lit(L"BOLootSimRarity=");
    uint8_t* str = FindBytes(rdata, lit.c_str(), (lit.size() + 1) * sizeof(wchar_t));
    if (!str) return -1;
    int found = -1;
    for (size_t i = 0x200; i + 0x200 < text.size; ++i) {
        uint8_t* c = text.base + i;
        if (c[0] != 0x48 || c[1] != 0x8D || (c[2] & 0xC7) != 0x05 || LeaTarget(c) != str) continue;
        // mulss xmm, dword [r13 + disp32] = F3 41 0F 59 (mod 10, rm 101) disp32
        std::vector<int32_t> disps;
        for (uint8_t* m = c - 0x180; m < c + 0x100; ++m)
            if (m[0] == 0xF3 && m[1] == 0x41 && m[2] == 0x0F && m[3] == 0x59 && (m[4] & 0xC7) == 0x85) {
                int32_t d;
                memcpy(&d, m + 5, 4);
                disps.push_back(d);
            }
        for (int32_t q : disps)
            for (int32_t r : disps)
                if (r == q + 4 && q > 0x100 && q < 0x4000) {
                    if (found > 0 && found != q) return -1;
                    found = q;
                }
    }
    return found;
}

struct Added {  // a float the game sets and the mod adds a bonus to
    float* at = nullptr;
    float base = 0.f, written = 0.f;
    bool have = false;
    void Apply(float bonus, bool newRun) {
        float cur;
        if (!at || !Read(at, cur)) return;
        if (!have)
            base = cur;
        else if (cur != written)  // a new run resets it; inside a run the game adds to it
            base = (!newRun && cur > written) ? base + (cur - written) : cur;
        have = true;
        float want = base + bonus;
        if (cur != want) SafeWrite(at, &want, sizeof(float));
        written = want;
    }
    void Restore() {
        float cur;
        if (at && have && Read(at, cur) && cur == written) SafeWrite(at, &base, sizeof(float));
        have = false;
    }
};
Added g_qty, g_rar;
void* g_runDirector = nullptr;
unsigned g_runKey = 0;

}  // namespace

bool TickRunLoot(void* director, unsigned run, float quantityMult, float rarityMult) {
    float q = (quantityMult > 1.0001f ? quantityMult - 1.f : 0.f) * 100.f;
    float r = (rarityMult > 1.0001f ? rarityMult - 1.f : 0.f) * 100.f;
    if (g_runOff == 0) {
        if (q <= 0.f && r <= 0.f) return false;
        g_runOff = FindRunModsOffset();
        Log("tunes: run item quantity/rarity %s (director+0x%X)", g_runOff > 0 ? "found" : "not found",
            g_runOff > 0 ? g_runOff : 0);
    }
    if (g_runOff <= 0) return false;
    if (director != g_runDirector) {  // another zone: the old one is gone, nothing to give back
        g_runDirector = director;
        g_qty.have = g_rar.have = false;
    }
    if (!director) return true;
    uint8_t* mods = static_cast<uint8_t*>(director) + g_runOff;
    g_qty.at = reinterpret_cast<float*>(mods);
    g_rar.at = reinterpret_cast<float*>(mods + 4);
    bool newRun = run != g_runKey;
    g_runKey = run;
    if (q <= 0.f) g_qty.Restore();
    else g_qty.Apply(q, newRun);
    if (r <= 0.f) g_rar.Restore();
    else g_rar.Apply(r, newRun);
    return true;
}

void Tick(bool freeRefresh) {
    if (g_state == 0) {
        if (!freeRefresh) return;
        Section text, rdata;
        bool ok = FindSection(".text", text) && FindSection(".rdata", rdata);
        for (auto& k : g_knobs) {
            k.at = ok ? FindStatic(text, rdata, k.name) : nullptr;
            ok = ok && k.at;
        }
        g_state = ok ? 1 : 2;
        g_status = ok ? "refresh price rules found" : "refresh price rules not found (the gold is refunded instead)";
        Log("tunes: %s", g_status.c_str());
        if (ok) Log("tunes: rares %.3f, step %.3f", *g_knobs[0].at, *g_knobs[1].at);
    }
    if (g_state != 1) return;
    for (auto& k : g_knobs) {
        float v = 0.f;
        if (!Read(k.at, v)) continue;
        static const float zero = 0.f;
        if (freeRefresh) {
            // the game sets the static on its first read; remember whatever it put there
            if (v != 0.f && v > 0.f && v <= 10.f) {
                k.orig = v;
                k.haveOrig = true;
                SafeWrite(k.at, &zero, sizeof(float));
            }
            k.changed = true;
        } else if (k.changed) {
            if (k.haveOrig) SafeWrite(k.at, &k.orig, sizeof(float));
            k.changed = false;
        }
    }
}

void TickRivenstone(float mult) {
    bool want = mult > 1.0001f;
    if (g_rivState == 0) {
        if (!want) return;
        g_rivState = FindRivenstone() ? 1 : 2;
        g_rivStatus = g_rivState == 1 ? "rivenstone chance found" : "rivenstone chance not found";
        Log("tunes: %s", g_rivStatus.c_str());
    }
    if (g_rivState != 1) return;
    if (!want) {
        g_rivLo.Restore(), g_rivHi.Restore(), g_rivMax.Restore();
        return;
    }
    float lo = g_rivLo.Original(), hi = g_rivHi.Original(), mx = g_rivMax.Original();
    if (!(lo > 0.f && lo <= hi && hi <= mx && mx < 1.f)) return;  // not read by the game yet
    if (mult >= 999.5f) mult = 1e6f;  // the top of the slider: every Guardian drops one
    g_rivLo.Apply(std::min(lo * mult, 1.f));
    g_rivHi.Apply(std::min(hi * mult, 1.f));
    g_rivMax.Apply(std::min(mx * mult, 1.f));
}

void TickSpin(bool uncapped) {
    if (g_spinState == 0) {
        if (!uncapped) return;
        Section text, rdata;
        float* at = FindSection(".text", text) && FindSection(".rdata", rdata) ? FindStatic(text, rdata, L"BOCycArea74Max=") : nullptr;
        g_spinCap.at = at;
        g_spinState = at ? 1 : 2;
        g_spinStatus = at ? "spin area cap found" : "spin area cap not found";
        Log("tunes: %s", g_spinStatus.c_str());
        if (at) Log("tunes: spin area cap x%.2f", *at);
    }
    if (g_spinState != 1) return;
    if (!uncapped) {
        g_spinCap.Restore();
        return;
    }
    float cap = g_spinCap.Original();
    if (!(cap > 0.f && cap <= 10.f)) return;  // not read by the game yet
    g_spinCap.Apply(1000.f);  // no cap: the effect follows the skill's area
}

void RestoreAll() {
    g_qty.Restore();
    g_rar.Restore();
    Tick(false);
    TickRivenstone(1.f);
    TickSpin(false);
}

bool Found() { return g_state == 1; }

std::string Status() { return g_status; }
std::string RivenStatus() { return g_rivStatus; }
std::string SpinStatus() { return g_spinStatus; }

}  // namespace tunes
