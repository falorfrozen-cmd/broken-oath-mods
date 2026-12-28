// Broken Oath Plus: essence orb pickup radius.
//
// Since the New Meta every orb a monster drops is a "progress" orb. It never reads the Magnet
// number of the rules: its tick has its own fixed numbers - after 1.6 s it flies to a hero
// within 520 cm, after 3.2 s from anywhere. The mod puts a small detour on that tick and starts
// the flight itself, as soon as the orb has landed, when it is within mult x 520 cm.
#include "bo_orbs.h"
#include <algorithm>
#include "bo_detour.h"

namespace orbs {
namespace {

// mov [rsp+0x18], rbx; push rbp; lea rbp, [rsp-0x10]; sub rsp, 0x110
constexpr uint8_t kEntry[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0xF0,
                              0x48, 0x81, 0xEC, 0x10, 0x01, 0x00, 0x00};
constexpr size_t kStolen = sizeof(kEntry);
// cmp byte [rbx+0x2f9], 0; mov rcx, rbx; je +?; movaps xmm1, xmm7; call base tick
constexpr int kBody[] = {0x80, 0xBB, 0xF9, 0x02, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xCB, 0x74, -1, 0x0F, 0x28, 0xCF, 0xE8};

// the orb
constexpr size_t kFlying = 0x2F8, kProgress = 0x2F9, kAge = 0x2E8, kSpeed = 0x2EC, kPos = 0x2D0;
// an actor's root component and its world position
constexpr size_t kRoot = 0x1B8, kWorldPos = 0x210;
constexpr double kGameRadius = 520.0;
constexpr float kLanded = 0.53f;       // the age the game's own orb code waits for
constexpr float kFlightSpeed = 260.f;  // what the game sets when it starts a flight

using TickFn = void (*)(void*, float);

detour::Detour g_tick;
bool g_failed = false;
float g_mult = 1.f;
void* g_pawn = nullptr;

void Pull(uint8_t* orb) {
    uint8_t flying = 1, progress = 0;
    float age = 0.f;
    if (!Read(orb + kProgress, progress) || !progress || !Read(orb + kFlying, flying) || flying ||
        !Read(orb + kAge, age) || !(age > kLanded))
        return;
    uint8_t* root = nullptr;
    double hero[2], at[2];
    if (!g_pawn || !Read(static_cast<uint8_t*>(g_pawn) + kRoot, root) || !root || !SafeRead(root + kWorldPos, hero, sizeof(hero)) ||
        !SafeRead(orb + kPos, at, sizeof(at)))
        return;
    double dx = at[0] - hero[0], dy = at[1] - hero[1], r = kGameRadius * g_mult;
    if (!(dx * dx + dy * dy < r * r)) return;
    const uint8_t on = 1;
    SafeWrite(orb + kSpeed, &kFlightSpeed, sizeof(kFlightSpeed));
    SafeWrite(orb + kFlying, &on, 1);
}

void Hook(void* orb, float dt) {
    reinterpret_cast<TickFn>(g_tick.trampoline)(orb, dt);
    Pull(static_cast<uint8_t*>(orb));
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
    for (uint8_t* p = body - kStolen; p > text && p > body - 0x200; --p)
        if (memcmp(p, kEntry, kStolen) == 0) return p;
    return nullptr;
}

bool Prepare() {
    if (g_tick.trampoline) return true;
    if (g_failed) return false;
    if (!g_tick.Prepare(Find(), kStolen)) {
        g_failed = true;
        Log("orbs: the game's orb code was not found");
        return false;
    }
    Log("orbs: orb tick found");
    return true;
}

}  // namespace

void Tick(float mult, void* pawn) {
    g_mult = std::clamp(mult, 1.f, 4.f);
    g_pawn = pawn;
    bool want = g_mult > 1.f && pawn;
    if (want == g_tick.on || (want && !Prepare())) return;
    if (g_tick.Set(want, reinterpret_cast<const void*>(&Hook)))
        Log("orbs: %s", g_tick.on ? "the pickup radius is raised" : "game code restored");
}

void Restore() { g_tick.Set(false, nullptr); }

bool Failed() { return g_failed; }

}  // namespace orbs
