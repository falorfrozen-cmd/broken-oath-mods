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
        if (c[0] != 0x4C || c[1] != 0x8D || c[2] != 0x05) continue;  // lea r8, [rip+disp32]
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

}  // namespace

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

void RestoreAll() { Tick(false); }

bool Found() { return g_state == 1; }

std::string Status() { return g_status; }

}  // namespace tunes
