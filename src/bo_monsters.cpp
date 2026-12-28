// Broken Oath Plus: monster life.
//
// Since Patch 127 a monster's life lives in the game's combat core, not in the data and not in
// its attribute set (that is only a copy for the screen). Every loss of life passes one core
// function, so the mod puts a small detour on it: the first time a monster is about to lose
// life, its life and maximum life in the core are multiplied. Damage numbers stay the game's
// own. The detour is in place only while the option is not 1. Game thread only.
#include "bo_monsters.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include "bo_detour.h"
#include "ue.h"

namespace monsters {
namespace {

// The combat record: a weak pointer to the actor, then (among others) two doubles.
constexpr int kActorIndex = 0, kMaxLife = 0xE8, kLife = 0xF0;

// mov rax, rsp; three register saves; push r14; sub rsp, 0x80
constexpr uint8_t kEntry[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18,
                              0x48, 0x89, 0x78, 0x20, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00};
constexpr size_t kStolen = 15;

// Ten arguments: four in registers, six on the stack (the damage is the first of those).
using LoseLife = uint64_t (*)(uint8_t*, void*, void*, void*, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

struct Scaled_ {
    int32_t index = 0, serial = 0;
    float factor = 1.f;
    double max = 0.0;  // the maximum life as we left it
};

detour::Detour g_lose;
bool g_failed = false;
float g_mult = 1.f;
void* g_monClass = nullptr;
std::unordered_map<uint8_t*, Scaled_> g_done;
std::unordered_map<void*, bool> g_isMonster;  // class -> is a BOMonster

void Scale(uint8_t* rec) {
    int32_t id[2] = {};
    double max = 0.0, life = 0.0;
    if (!SafeRead(rec + kActorIndex, id, sizeof(id)) || !SafeRead(rec + kMaxLife, &max, sizeof(max)) ||
        !SafeRead(rec + kLife, &life, sizeof(life)))
        return;
    if (!(max > 0.0 && max < 1e15 && life > 0.0 && life <= max * 1.001)) return;
    void* actor = ue::ObjectAt(id[0]);
    if (!actor) return;
    void* cls = ue::ClassOf(actor);
    auto known = g_isMonster.find(cls);
    if (known == g_isMonster.end()) known = g_isMonster.emplace(cls, ue::IsChildOf(cls, g_monClass)).first;
    if (!known->second) return;

    auto it = g_done.find(rec);
    bool same = it != g_done.end() && it->second.index == id[0] && it->second.serial == id[1] &&
                std::fabs(it->second.max - max) <= 0.001 * max;
    float have = same ? it->second.factor : 1.f;
    if (std::fabs(have - g_mult) < 0.001f) return;
    double r = g_mult / have;
    double newMax = max * r, newLife = life * r;
    if (!SafeWrite(rec + kMaxLife, &newMax, sizeof(newMax)) || !SafeWrite(rec + kLife, &newLife, sizeof(newLife))) return;
    if (g_done.size() > 20000) g_done.clear();
    g_done[rec] = {id[0], id[1], g_mult, newMax};
}

uint64_t Hook(uint8_t* rec, void* b, void* c, void* d, uint64_t e, uint64_t f, uint64_t g, uint64_t h, uint64_t i, uint64_t j) {
    if (rec) Scale(rec);
    return reinterpret_cast<LoseLife>(g_lose.trampoline)(rec, b, c, d, e, f, g, h, i, j);
}

// The function starts with kEntry and soon reads its record's life and takes the damage off:
//   cmp byte [rdi+x], 0 ; movsd xmm1, [rdi+0xF0] ; subsd xmm1, [rsp+0xB0]
uint8_t* Find() {
    uint8_t* text = nullptr;
    size_t tn = 0;
    if (!detour::Section(".text", text, tn)) return nullptr;
    static const uint8_t body[] = {0xF2, 0x0F, 0x10, 0x8F, kLife, 0, 0, 0, 0xF2, 0x0F, 0x5C, 0x8C, 0x24, 0xB0, 0, 0, 0};
    uint8_t* found = nullptr;
    for (size_t i = 0; i + 0x80 <= tn; ++i) {
        uint8_t* f = text + i;
        if (f[0] != 0x48 || memcmp(f, kEntry, sizeof(kEntry)) != 0) continue;
        for (size_t k = sizeof(kEntry); k + sizeof(body) <= 0x60; ++k)
            if (memcmp(f + k, body, sizeof(body)) == 0) {
                if (found) return nullptr;  // ambiguous: change nothing
                found = f;
                break;
            }
    }
    return found;
}

bool Prepare() {
    if (g_lose.trampoline) return true;
    if (g_failed) return false;
    g_monClass = ue::FindClass("BOMonster");
    if (!g_monClass) return false;
    if (!g_lose.Prepare(Find(), kStolen)) {
        g_failed = true;
        Log("monsters: the game's life code was not found");
        return false;
    }
    Log("monsters: life function found");
    return true;
}

}  // namespace

void Tick(float mult) {
    mult = std::clamp(mult, 0.25f, 5.f);
    g_mult = mult;
    bool want = std::fabs(mult - 1.f) > 0.001f;
    if (want == g_lose.on || (want && !Prepare())) return;
    if (g_lose.Set(want, reinterpret_cast<const void*>(&Hook)))
        Log("monsters: %s", g_lose.on ? "monster life is changed" : "game code restored");
    if (!g_lose.on) g_done.clear();
}

void Restore() { g_lose.Set(false, nullptr); }

bool Failed() { return g_failed; }

}  // namespace monsters
