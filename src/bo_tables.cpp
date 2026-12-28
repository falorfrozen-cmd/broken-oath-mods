#include "bo_tables.h"
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include "common.h"
#include "ue.h"

namespace tables {
namespace {

// ---------------------------------------------------------------------------
// Original values: the first time we touch a value it is remembered; every later write is
// computed from that original, and RestoreAll() puts all of them back.
// ---------------------------------------------------------------------------
std::unordered_map<float*, float> g_origF;
std::unordered_map<uint8_t*, uint8_t> g_origB;

void SetF(float* p, float v) {
    auto it = g_origF.find(p);
    if (it == g_origF.end()) g_origF.emplace(p, *p);
    if (*p != v) *p = v;
}
std::unordered_map<int32_t*, int32_t> g_origI;
void SetI(int32_t* p, int32_t v) {
    if (!g_origI.count(p)) g_origI.emplace(p, *p);
    *p = v;
}
int32_t OrigI(int32_t* p) {
    auto it = g_origI.find(p);
    return it == g_origI.end() ? *p : it->second;
}
float OrigF(float* p) {
    auto it = g_origF.find(p);
    return it == g_origF.end() ? *p : it->second;
}
void SetB(uint8_t* p, uint8_t v) {
    if (!g_origB.count(p)) g_origB.emplace(p, *p);
    if (*p != v) *p = v;
}
uint8_t OrigB(uint8_t* p) {
    auto it = g_origB.find(p);
    return it == g_origB.end() ? *p : it->second;
}

// ---------------------------------------------------------------------------
// Locating the tables
// ---------------------------------------------------------------------------
struct Off {
    bool ok = false;
    // BOScalingDef
    int rarity = -1, loot = -1, xpPenalty = -1, gem = -1;
    // BOLootScale
    int itemChanceScale = -1, rarityWeights = -1, riftItemChanceScale = -1, riftMagicItemChance = -1, eliteSureChance = -1;
    int eliteRareChance = -1, eliteUniqueChance = -1, namedUniqueChance = -1, bossRareChance = -1, bossUniqueChance = -1,
        guardianUniqueChance = -1;
    // BOScalingDef.Economy (BOEconomyScale)
    int economy = -1, refundGoldPerLevel = -1;
    // BOFeelDef slow motion
    int bossKillSlowMo = -1, lootSlowMo = -1;
    int duplicateGemXp = -1, xpFloor = -1;
    // BORarityWeightsAt
    int rwMagic = -1, rwRare = -1, rwUnique = -1, rwSize = 0;
    // BOLevelValue
    int lvV = -1, lvSize = 0;
    // BOXpPenalty / BOGemScale
    int perLevel = -1, xpGrantCap = -1, xpOnlyInUse = -1;
    // BOFeelDef
    int dodgeCd = -1;
    int riftGoldScale = -1;  // BOLootScale
    // BOScalingDef.Rift.Progress.ThresholdShare (offset inside BOScalingDef), size of
    // BORiftProgressScale and ThresholdShare inside it
    int riftProgress = -1, progSize = 0, thresholdShare = -1;
} g_o;

// A field reached through nested struct properties ("Rift.EssenceOrbs.Magnet"): offset from
// the outer struct and whether it is an int. Missing -> off -1 (that feature stays off).
struct Field {
    int off = -1;
    bool isInt = false;
    uint8_t mask = 0xFF;  // BoolProperty: the bit(s) of the byte at `off`
    explicit operator bool() const { return off >= 0; }
};
Field Path(void* strct, const char* path) {
    Field f;
    int off = 0;
    std::string rest = path;
    while (strct && !rest.empty()) {
        size_t dot = rest.find('.');
        std::string part = rest.substr(0, dot);
        auto p = ue::FindProperty(strct, part.c_str());
        if (!p) return f;
        off += p.offset;
        if (dot == std::string::npos) {
            f.off = off;
            f.isInt = p.type == "IntProperty";
            if (p.type == "BoolProperty") {  // FBoolProperty: FieldSize, ByteOffset, ByteMask, FieldMask
                int ps = ue::FPropertySize();
                if (ps > 0) {
                    f.off += ReadOr<uint8_t>((uint8_t*)p.field + ps + 1, 0);
                    f.mask = ReadOr<uint8_t>((uint8_t*)p.field + ps + 3, 0xFF);
                    if (!f.mask) f.mask = 0xFF;
                }
            }
            return f;
        }
        rest = rest.substr(dot + 1);
        strct = ue::PropertyStruct(p.field);
    }
    return f;
}

struct Extra {
    bool ok = false;
    // BOScalingDef
    Field content, magicBase, magicMax, rareBase, rareMax, bigPackMax;
    Field skillGem, supportGem, bossSupportGem;  // the flat chances the new loot rolls (the curve above is the old one)
    Field lifeBase, dmgBase, gLifeBase, gLifeMax, gLifeGate, gLifePin, magnet, gemChanceScale;
    // BORiftContentBand
    Field bandMonsters, bandPacks;
    int bandSize = 0;
    // BORiftLayoutBand: the pack table ruptures are built from since Patch 127 (inside BORiftData)
    Field layMaxML, layMonsters, layPacks;
    int laySize = 0;
    // BOWagonPrices / BOSigilsDef (inside BORiftData)
    Field wGBase, wGPerML, wCurio;
    std::vector<Field> wItems;
    Field sGuardian, sPerSlot, sRare, sStrongbox, sShatter, sStock, sMaxDanger, sPrice;
    // v0.6 - BOScalingDef
    Field manaRegen, lifeRegen, esDelay, esPct, leech, resCap, resHard, resPerAct, resMax, resPerStep;
    Field manaCostAt, primal[5], dryPity, notablePity, enrFrom, enrRift, enrGate, enrPin, wuMl1, wuMl80, wuFloor;
    Field ladderDeathless, reqBase, reqPerLevel, reqOffClass, reqOffMove;
    // BOFeelDef
    std::vector<Field> shakeF, hitStopF;
    Field manaOnHit;
    // BORuneRules
    Field rSockFromML, rSock, rJewFromML, rJew, rJewWeapon, rDrop, rJewDrop, rFuse, rUnbind, rCarve;
    // BORivenAtlasDef
    Field aOpens, aFirst, aBand, aFastSec, aFast, aDeathless;
    // BOSkillDef
    Field kId, kMana, kCd, kCdLate, kMinCd, kChanCost, kChanMove;
    int skillSize = 0;
} g_x;

void ResolveExtra() {
    if (g_x.ok) return;
    void* ss = ue::FindClass("ScriptStruct");
    auto S = [&](const char* n) { return ue::FindObject(n, ss); };
    void *sc = S("BOScalingDef"), *band = S("BORiftContentBand"), *wp = S("BOWagonPrices"), *sg = S("BOSigilsDef");
    if (!sc) return;
    Extra x;
    x.content = Path(sc, "Rift.Content");
    x.magicBase = Path(sc, "Rift.MagicPerRift.base"), x.magicMax = Path(sc, "Rift.MagicPerRift.max");
    x.rareBase = Path(sc, "Rift.RaresPerRift.base"), x.rareMax = Path(sc, "Rift.RaresPerRift.max");
    x.bigPackMax = Path(sc, "Rift.BigPackMax");
    x.lifeBase = Path(sc, "MonsterLife.base"), x.dmgBase = Path(sc, "MonsterDamage.base");
    x.gLifeBase = Path(sc, "Rift.GuardianLife.base"), x.gLifeMax = Path(sc, "Rift.GuardianLife.max");
    x.gLifeGate = Path(sc, "Rift.GuardianLife.Gate"), x.gLifePin = Path(sc, "Rift.GuardianLife.Pinnacle");
    x.magnet = Path(sc, "Rift.EssenceOrbs.Magnet");
    x.gemChanceScale = Path(sc, "Loot.GemChanceScale");
    x.skillGem = Path(sc, "Gem.SkillGemChance"), x.supportGem = Path(sc, "SupportGemChance");
    x.bossSupportGem = Path(sc, "BossDrop.SupportGemChance");
    if (band) {
        x.bandMonsters = Path(band, "Monsters"), x.bandPacks = Path(band, "Packs"), x.bandSize = ue::StructSize(band);
    }
    if (void* lay = S("BORiftLayoutBand")) {
        x.layMaxML = Path(lay, "MaxML"), x.layMonsters = Path(lay, "Monsters"), x.layPacks = Path(lay, "Packs");
        x.laySize = ue::StructSize(lay);
    }
    if (wp) {
        x.wGBase = Path(wp, "GBase"), x.wGPerML = Path(wp, "GPerML"), x.wCurio = Path(wp, "Curio");
        for (const char* n : {"Magic", "Rare", "SupportGem", "SkillGem", "Sigil", "Curio", "CommissionSkill", "CommissionSupport"})
            if (Field f = Path(wp, n)) x.wItems.push_back(f);
    }
    if (sg) {
        x.sStock = Path(sg, "Drops.GemwrightStock"), x.sMaxDanger = Path(sg, "Drops.GemwrightMaxDanger");
        x.sPrice = Path(sg, "Drops.PriceFactor");
        x.sGuardian = Path(sg, "Drops.Guardian"), x.sPerSlot = Path(sg, "Drops.GuardianPerSlotted");
        x.sRare = Path(sg, "Drops.Rare"), x.sStrongbox = Path(sg, "Drops.Strongbox");
        x.sShatter = Path(sg, "Flags.bShatterOnDeath");
    }
    {
        void* fl = S("BOFeelDef");
        x.manaRegen = Path(sc, "Hero.ManaRegenPct"), x.lifeRegen = Path(sc, "Hero.LifeRegenPct");
        x.esDelay = Path(sc, "Hero.EsRechargeDelay"), x.esPct = Path(sc, "Hero.EsRechargePct");
        x.leech = Path(sc, "Hero.LeechRatePct");
        x.resCap = Path(sc, "Hero.ResistCap"), x.resHard = Path(sc, "Hero.ResistHardCap");
        x.resPerAct = Path(sc, "Hero.ResistPenaltyPerAct"), x.resMax = Path(sc, "Hero.ResistPenaltyMax");
        x.resPerStep = Path(sc, "Rift.ResistPenaltyPerStep");
        x.manaCostAt = Path(sc, "Gem.ManaCostAtGemLevel");
        const char* pr[5] = {"Loot.PrimalChance", "Loot.PinnaclePrimalChance", "Loot.CorePrimalChance", "Loot.LordPrimalChance",
                             "Loot.PrimalChance71"};
        for (int i = 0; i < 5; ++i) x.primal[i] = Path(sc, pr[i]);
        x.dryPity = Path(sc, "Loot.DryPitySeconds"), x.notablePity = Path(sc, "Loot.NotablePitySeconds");
        x.enrFrom = Path(sc, "Rift.Enrage.FromML"), x.enrRift = Path(sc, "Rift.Enrage.Rift");
        x.enrGate = Path(sc, "Rift.Enrage.Gate"), x.enrPin = Path(sc, "Rift.Enrage.Pinnacle");
        x.wuMl1 = Path(sc, "Rift.WindUp.AtML1"), x.wuMl80 = Path(sc, "Rift.WindUp.AtML80"), x.wuFloor = Path(sc, "Rift.WindUp.floor");
        x.ladderDeathless = Path(sc, "Rift.LadderUnlockNeedsDeathless");
        x.reqBase = Path(sc, "Gem.ReqBase"), x.reqPerLevel = Path(sc, "Gem.ReqPerCharLevel");
        x.reqOffClass = Path(sc, "Gem.OffClassReqFloor"), x.reqOffMove = Path(sc, "Gem.OffClassMoveReqFloor");
        if (fl) {
            for (const char* n : {"ShakeTranslate", "ShakeRotate", "ShakeRoll", "KickMelee", "KickSlam", "KickLeap", "KickHurt",
                                  "HurtShakeScale"})
                if (Field f = Path(fl, n)) x.shakeF.push_back(f);
            for (const char* n : {"HeroHitStopMax", "MonsterHitStopMax"})
                if (Field f = Path(fl, n)) x.hitStopF.push_back(f);
            x.manaOnHit = Path(fl, "BasicManaOnHit");
        }
        if (void* rr = S("BORuneRules")) {
            x.rSockFromML = Path(rr, "SocketFromML"), x.rSock = Path(rr, "SocketChance");
            x.rJewFromML = Path(rr, "JewelSocketFromML"), x.rJew = Path(rr, "JewelSocketChance");
            x.rJewWeapon = Path(rr, "JewelSocketChanceWeapon"), x.rDrop = Path(rr, "DropChance");
            x.rJewDrop = Path(rr, "JewelDropChance"), x.rFuse = Path(rr, "FuseGold"), x.rUnbind = Path(rr, "UnbindGold");
            x.rCarve = Path(rr, "CarveGoldPerLevel");
        }
        if (void* at = S("BORivenAtlasDef")) {
            x.aOpens = Path(at, "OpensAtBestML"), x.aFirst = Path(at, "FirstLevel"), x.aBand = Path(at, "RivenBand");
            x.aFastSec = Path(at, "StepFastSeconds"), x.aFast = Path(at, "StepFast"), x.aDeathless = Path(at, "StepFastNeedsDeathless");
        }
        if (void* sk = S("BOSkillDef")) {
            x.kId = Path(sk, "ID"), x.kMana = Path(sk, "ManaCost"), x.kCd = Path(sk, "Cooldown");
            x.kCdLate = Path(sk, "CooldownLate"), x.kMinCd = Path(sk, "MinCooldown");
            x.kChanCost = Path(sk, "Channel.CostPerSec"), x.kChanMove = Path(sk, "Channel.MoveMult");
            x.skillSize = ue::StructSize(sk);
        }
    }
    x.ok = true;
    g_x = x;
    Log("tables: extra fields - content %d, life %d, magnet %d, gem %d, wagon %zu, sigil flag %d", x.content.off,
        x.lifeBase.off, x.magnet.off, x.gemChanceScale.off, x.wItems.size(), x.sShatter.off);
}

int P(void* s, const char* n) {
    auto p = s ? ue::FindProperty(s, n) : ue::PropInfo{};
    return p ? p.offset : -1;
}

bool ResolveOffsets() {
    if (g_o.ok) return true;
    void* ss = ue::FindClass("ScriptStruct");
    auto S = [&](const char* n) { return ue::FindObject(n, ss); };
    void *sc = S("BOScalingDef"), *ls = S("BOLootScale"), *rs = S("BORarityScale"), *rw = S("BORarityWeightsAt"),
         *lv = S("BOLevelValue"), *xp = S("BOXpPenalty"), *gm = S("BOGemScale"), *fl = S("BOFeelDef");
    if (!sc || !ls || !rs || !rw || !lv || !xp || !gm || !fl) return false;
    Off o;
    o.rarity = P(sc, "Rarity"), o.loot = P(sc, "Loot"), o.xpPenalty = P(sc, "XpLevelPenalty"), o.gem = P(sc, "Gem");
    o.itemChanceScale = P(ls, "ItemChanceScale"), o.rarityWeights = P(ls, "RarityWeights");
    o.riftItemChanceScale = P(ls, "RiftItemChanceScale");
    o.riftMagicItemChance = P(ls, "RiftMagicItemChance"), o.eliteSureChance = P(ls, "EliteSureChance");
    o.eliteRareChance = P(ls, "EliteRareChance"), o.eliteUniqueChance = P(ls, "EliteUniqueChance");
    o.namedUniqueChance = P(ls, "NamedUniqueChance"), o.bossRareChance = P(ls, "BossRareChance");
    o.bossUniqueChance = P(ls, "BossUniqueChance"), o.guardianUniqueChance = P(ls, "GuardianUniqueChance");
    void* ec = S("BOEconomyScale");
    o.economy = P(sc, "Economy"), o.refundGoldPerLevel = P(ec, "RefundGoldPerLevel");
    o.bossKillSlowMo = P(fl, "BossKillSlowMo"), o.lootSlowMo = P(fl, "LootSlowMo");
    o.duplicateGemXp = P(gm, "DuplicateGemXp"), o.xpFloor = P(xp, "floor");
    (void)rs;
    o.rwMagic = P(rw, "Magic"), o.rwRare = P(rw, "Rare"), o.rwUnique = P(rw, "Unique"), o.rwSize = ue::StructSize(rw);
    o.lvV = P(lv, "V"), o.lvSize = ue::StructSize(lv);
    o.perLevel = P(xp, "PerLevel");
    o.xpGrantCap = P(gm, "XpGrantCap"), o.xpOnlyInUse = P(gm, "bXpOnlyInUse");
    o.dodgeCd = P(fl, "DodgeCooldown");
    o.riftGoldScale = P(ls, "RiftGoldScale");
    {
        void *rsc = S("BORiftScale"), *ps = S("BORiftProgressScale");
        int rift = P(sc, "Rift"), prog = P(rsc, "Progress");
        o.thresholdShare = P(ps, "ThresholdShare"), o.progSize = ps ? ue::StructSize(ps) : 0;
        if (rift >= 0 && prog >= 0) o.riftProgress = rift + prog;
    }
    int all[] = {o.loot, o.xpPenalty, o.gem, o.itemChanceScale, o.rarityWeights, o.riftItemChanceScale,
                 o.riftMagicItemChance, o.eliteSureChance, o.eliteRareChance, o.eliteUniqueChance, o.namedUniqueChance,
                 o.bossRareChance, o.bossUniqueChance, o.guardianUniqueChance, o.economy, o.refundGoldPerLevel,
                 o.bossKillSlowMo, o.lootSlowMo, o.duplicateGemXp, o.xpFloor,
                 o.rwMagic, o.rwRare, o.rwUnique, o.lvV, o.perLevel, o.xpGrantCap, o.xpOnlyInUse, o.dodgeCd};
    for (int v : all)
        if (v < 0) return false;
    if (o.rwSize <= 0 || o.lvSize <= 0) return false;
    if (o.riftProgress < 0 || o.thresholdShare < 0 || o.progSize < o.thresholdShare + 4) o.riftProgress = -1;  // optional
    o.ok = true;
    g_o = o;
    Log("tables: offsets resolved (Loot +0x%X, Gem +0x%X, XpLevelPenalty +0x%X)", o.loot, o.gem, o.xpPenalty);
    return true;
}

void* LiveInstance(const char* cls) {
    void* c = ue::FindClass(cls);
    if (!c) return nullptr;
    int n = ue::NumObjects();
    for (int i = 0; i < n; ++i) {
        void* o = ue::ObjectAt(i);
        if (o && !ue::IsCDO(o) && ue::ClassOf(o) == c) return o;
    }
    return nullptr;
}

bool Float(uint8_t* p, float want, float tol = 0.0005f) {
    float v = 0;
    return Read(p, v) && std::fabs(v - want) < tol;
}

struct Located {
    void* itemDb = nullptr;
    int itemDbIdx = -1;
    uint8_t* scaling = nullptr;
    void* gameData = nullptr;
    int gameDataIdx = -1;
    std::vector<uint8_t*> feel;
    // rupture progress rules: the BOScalingDef copy plus the BORiftRulesDef copy in BORiftData
    void* riftData = nullptr;
    int riftDataIdx = -1;
    std::vector<uint8_t*> progress;
    uint8_t* wagon = nullptr;   // BOWagonPrices in BORiftData
    uint8_t* sigils = nullptr;  // BOSigilsDef in BORiftData
    uint8_t* layout = nullptr;  // TArray<BORiftLayoutBand> in BORiftData (not a reflected property)
    uint8_t* atlas = nullptr;   // BORivenAtlasDef in BORiftData
    uint8_t* runes = nullptr;   // BORuneRules in BOItemDatabase
    int runesIdx = -2;
    uint8_t* skills = nullptr;  // TArray<BOSkillDef> in BOGameDataSubsystem
    int skillsNum = 0, skillsIdx = -2;
    int scannedIdx = -2;        // BORiftData index the wagon/sigil scan ran for
} g_at;

// The objects holding the tables are game-instance subsystems that live as long as the
// game; if one is gone anyway, its memory is not ours to write: forget its values.
bool OwnersAlive() {
    if (g_at.itemDb && !ue::IsLive(g_at.itemDb, g_at.itemDbIdx)) return false;
    if (g_at.gameData && !ue::IsLive(g_at.gameData, g_at.gameDataIdx)) return false;
    if (g_at.riftData && !ue::IsLive(g_at.riftData, g_at.riftDataIdx)) return false;
    return true;
}


// value of a numeric field as the game had it (original if we changed it)
float OrigNum(uint8_t* p, bool isInt);
struct Arr {
    uint8_t* data;
    int32_t num, max;
};

bool NumAt(uint8_t* b, const Field& f, float want) {
    if (!f) return false;
    int32_t raw = 0;
    if (!Read(b + f.off, raw)) return false;
    float v = OrigNum(b + f.off, f.isInt);
    return std::fabs(v - want) < 0.0005f * (std::fabs(want) > 1.f ? std::fabs(want) : 1.f);
}
bool FloatAt(uint8_t* b, const Field& f, float want) {
    float v = 0;
    if (!f || !Read(b + f.off, v)) return false;
    // compare with the original if we changed it
    auto it = g_origF.find(reinterpret_cast<float*>(b + f.off));
    if (it != g_origF.end()) v = it->second;
    return std::fabs(v - want) < 0.0005f * (std::fabs(want) > 1.f ? std::fabs(want) : 1.f);
}

// Values from Data/Rifts/wagon.json (GBase 20, GPerML 0.35, Curio 200) and sigils.json
// (BandOneDownsideScale 0.5, Drops Guardian 0.3 / GuardianPerSlotted 0.06 / Rare 0.012 /
// Strongbox 0.2) find the two blocks once; the changed values come from reflection.
void ScanRiftData() {
    if (!g_at.riftData || g_at.scannedIdx == g_at.riftDataIdx) return;
    g_at.scannedIdx = g_at.riftDataIdx;
    g_at.wagon = g_at.sigils = g_at.layout = nullptr;
    uint8_t* b = static_cast<uint8_t*>(g_at.riftData);
    int size = ue::StructSize(ue::ClassOf(g_at.riftData));
    for (int o = 0x30; o + 0x60 <= size; o += 4) {
        uint8_t* p = b + o;
        if (!g_at.wagon && FloatAt(p, g_x.wGBase, 20.f) && FloatAt(p, g_x.wGPerML, 0.35f) && FloatAt(p, g_x.wCurio, 200.f)) {
            g_at.wagon = p;
            Log("tables: wagon prices at BORiftData+0x%X", o);
        }
        if (!g_at.sigils && FloatAt(p, g_x.sStrongbox, 0.2f) && NumAt(p, g_x.sStock, 2.f) &&
            NumAt(p, g_x.sMaxDanger, 2.f) && FloatAt(p, g_x.sPrice, 1.2f)) {
            g_at.sigils = p;
            Log("tables: sigil rules at BORiftData+0x%X", o);
        }
    }
    // the pack bands: three rows, rising MaxML, the last one open (999)
    for (int o = 0x30; g_x.laySize > 0 && o + 16 <= size; o += 8) {
        Arr a{};
        if (!Read(b + o, a) || a.num != 3 || !LooksLikePtr(a.data)) continue;
        int32_t last = 0, ml = 0, mon = 0, packs = 0;
        bool ok = true;
        for (int i = 0; ok && i < 3; ++i) {
            uint8_t* e = a.data + (size_t)i * g_x.laySize;
            ok = Read(e + g_x.layMaxML.off, ml) && Read(e + g_x.layMonsters.off, mon) && Read(e + g_x.layPacks.off, packs) &&
                 ml > last && mon >= 20 && mon <= 2000 && packs >= 5 && packs <= 400 && packs < mon;
            last = ml;
        }
        if (ok && last == 999) {
            g_at.layout = b + o;
            Log("tables: rupture pack bands at BORiftData+0x%X", o);
            break;
        }
    }
}

// BORiftData holds rift_rules.json's BORiftRulesDef. Its Progress block is found by matching the
// bytes of the BOScalingDef copy (the same values from the same JSON), read before any change.
void LocateProgress() {
    if (g_o.riftProgress < 0 || !g_at.scaling) return;
    if (g_at.riftData && ue::IsLive(g_at.riftData, g_at.riftDataIdx) && !g_at.progress.empty()) return;
    g_at.progress.clear();
    uint8_t* mine = g_at.scaling + g_o.riftProgress;
    g_at.progress.push_back(mine);
    uint8_t want[0x40] = {};
    int n = g_o.progSize > 0x40 ? 0x40 : g_o.progSize;
    if (!SafeRead(mine, want, n)) return;
    // compare with the original ThresholdShare in case we already changed it
    float orig = OrigF(reinterpret_cast<float*>(mine + g_o.thresholdShare));
    memcpy(want + g_o.thresholdShare, &orig, 4);
    if (g_at.riftData && !ue::IsLive(g_at.riftData, g_at.riftDataIdx)) RestoreAll();
    g_at.riftData = LiveInstance("BORiftData");
    g_at.scannedIdx = -2;  // a new BORiftData: scan it again
    g_at.wagon = g_at.sigils = g_at.layout = nullptr;
    if (!g_at.riftData) return;
    g_at.riftDataIdx = ue::IndexOf(g_at.riftData);
    ResolveExtra();
    ScanRiftData();
    uint8_t* b = static_cast<uint8_t*>(g_at.riftData);
    int size = ue::StructSize(ue::ClassOf(g_at.riftData));
    for (int o = 0x30; o + n <= size; o += 4) {
        uint8_t got[0x40];
        if (!SafeRead(b + o, got, n)) continue;
        float th = OrigF(reinterpret_cast<float*>(b + o + g_o.thresholdShare));
        memcpy(got + g_o.thresholdShare, &th, 4);
        if (memcmp(got, want, n) == 0) {
            g_at.progress.push_back(b + o);
            Log("tables: rupture progress rules at BORiftData+0x%X", o);
            break;
        }
    }
}

// BOScalingDef inside BOItemDatabase: MonsterXp curve (K 0.475, P 0.46) and
// MonsterResistPerLevel 0.36 from Data/Gameplay/scaling.json. Feel: dodge values of feel.json.
// The signature is only used to find the copy once; the values we change come from
// reflection offsets.
bool Locate() {
    bool dbOk = g_at.itemDb && ue::IsLive(g_at.itemDb, g_at.itemDbIdx) && g_at.scaling;
    bool gdOk = g_at.gameData && ue::IsLive(g_at.gameData, g_at.gameDataIdx) && !g_at.feel.empty();
    if (dbOk && gdOk) {
        LocateProgress();
        return true;
    }
    static DWORD lastTry = 0;
    if (GetTickCount() - lastTry < 3000) return false;
    lastTry = GetTickCount();
    if (!OwnersAlive()) RestoreAll();  // drops the values of objects that are gone
    if (!dbOk) g_at.runesIdx = -2, g_at.runes = nullptr;
    if (!gdOk) g_at.skillsIdx = -2, g_at.skills = nullptr;
    if (!dbOk) {
        g_at.itemDb = LiveInstance("BOItemDatabase");
        g_at.scaling = nullptr;
        if (g_at.itemDb) {
            g_at.itemDbIdx = ue::IndexOf(g_at.itemDb);
            uint8_t* b = static_cast<uint8_t*>(g_at.itemDb);
            int size = ue::StructSize(ue::ClassOf(g_at.itemDb));
            for (int o = 0x30; o + 0x40 <= size; o += 8)
                if (Float(b + o + 0x28, 0.475f) && Float(b + o + 0x2C, 0.46f) && Float(b + o + 0x30, 0.36f)) {
                    g_at.scaling = b + o;
                    Log("tables: BOScalingDef at BOItemDatabase+0x%X", o);
                    break;
                }
        }
    }
    if (!gdOk) {
        g_at.gameData = LiveInstance("BOGameDataSubsystem");
        g_at.feel.clear();
        if (g_at.gameData) {
            g_at.gameDataIdx = ue::IndexOf(g_at.gameData);
            uint8_t* b = static_cast<uint8_t*>(g_at.gameData);
            int size = ue::StructSize(ue::ClassOf(g_at.gameData));
            for (int o = 0x30; o + 0x40 <= size; o += 8)
                if (Float(b + o + 0x18, 0.08f) && Float(b + o + 0x24, 0.36f, 0.001f) && Float(b + o + 0x28, 1900.f, 0.5f)) {
                    g_at.feel.push_back(b + o);
                    Log("tables: BOFeelDef at BOGameDataSubsystem+0x%X", o);
                }
        }
    }
    if (g_at.scaling && !g_at.feel.empty()) LocateProgress();
    return g_at.scaling && !g_at.feel.empty();
}


template <class F>
void ForEachIn(uint8_t* arrAddr, int elemSize, F f) {
    Arr a{};
    if (!Read(arrAddr, a) || a.num <= 0 || a.num > 4096 || !LooksLikePtr(a.data)) return;
    for (int i = 0; i < a.num; ++i) f(a.data + (size_t)i * elemSize);
}

int g_weightRows = 0, g_chanceRows = 0;

float Clamp01(float v) { return v > 1.f ? 1.f : v; }

void Scale(uint8_t* p, float factor, bool chance) {
    float* v = reinterpret_cast<float*>(p);
    float want = OrigF(v) * factor;
    SetF(v, chance ? Clamp01(want) : want);
}

// every V of a TArray<BOLevelValue> (level -> value curve)
void ScaleCurve(uint8_t* arr, float factor, bool chance, int* rows = nullptr) {
    int n = 0;
    ForEachIn(arr, g_o.lvSize, [&](uint8_t* e) {
        Scale(e + g_o.lvV, factor, chance);
        ++n;
    });
    if (rows) *rows = n;
}

// int or float field scaled from its original value; ints stay >= 1 when they started above 0
void ScaleN(uint8_t* p, bool isInt, float factor, float maxV = 0.f) {
    if (isInt) {
        int32_t* v = reinterpret_cast<int32_t*>(p);
        int32_t o = OrigI(v);
        float want = std::round(o * factor);
        if (maxV > 0.f && want > maxV) want = (o > maxV ? (float)o : maxV);
        if (o > 0 && want < 1.f) want = 1.f;
        SetI(v, (int32_t)want);
    } else {
        float* v = reinterpret_cast<float*>(p);
        float want = OrigF(v) * factor;
        if (maxV > 0.f && want > maxV) want = (OrigF(v) > maxV ? OrigF(v) : maxV);
        SetF(v, want);
    }
}
void ScaleField(uint8_t* base, const Field& fl, float factor, float maxV = 0.f) {
    if (fl) ScaleN(base + fl.off, fl.isInt, factor, maxV);
}

float OrigNum(uint8_t* p, bool isInt) {
    return isInt ? (float)OrigI(reinterpret_cast<int32_t*>(p)) : OrigF(reinterpret_cast<float*>(p));
}
void SetNum(uint8_t* p, bool isInt, float v) {
    if (isInt) SetI(reinterpret_cast<int32_t*>(p), (int32_t)std::lround(v));
    else SetF(reinterpret_cast<float*>(p), v);
}
float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
// probability field x factor, never above 1 (or the original if that was already higher)
void ScaleChance(uint8_t* b, const Field& fl, float m) {
    if (!fl) return;
    float o = OrigNum(b + fl.off, fl.isInt);
    float want = o * m;
    SetNum(b + fl.off, fl.isInt, want > 1.f ? (o > 1.f ? o : 1.f) : want);
}
// only the field's own bit(s) change; the other bits of the byte stay as they are
void SetBool(uint8_t* b, const Field& fl, bool on, uint8_t v) {
    if (!fl) return;
    uint8_t* p = b + fl.off;
    uint8_t now = 0;
    if (!Read(p, now)) return;
    uint8_t bits = on ? (v ? fl.mask : 0) : (OrigB(p) & fl.mask);
    SetB(p, (uint8_t)((now & ~fl.mask) | bits));
}
// every element of a TArray<float> (chance = clamp to 1) or TArray<int32>
void ScaleArray(uint8_t* b, const Field& fl, bool ints, float m, bool chance) {
    if (!fl) return;
    ForEachIn(b + fl.off, 4, [&](uint8_t* e) {
        if (ints) {
            ScaleN(e, true, m);
        } else {
            float o = OrigF(reinterpret_cast<float*>(e)), want = o * m;
            SetF(reinterpret_cast<float*>(e), chance && want > 1.f ? (o > 1.f ? o : 1.f) : want);
        }
    });
}

// BORuneRules in BOItemDatabase: runes.json SocketFromML 30, SocketChance 0.45,
// JewelSocketFromML 16, JewelSocketChance 0.2, JewelSocketChanceWeapon 0.4
void LocateRunes() {
    if (!g_at.itemDb || g_at.runesIdx == g_at.itemDbIdx) return;
    g_at.runesIdx = g_at.itemDbIdx;
    g_at.runes = nullptr;
    uint8_t* b = static_cast<uint8_t*>(g_at.itemDb);
    int size = ue::StructSize(ue::ClassOf(g_at.itemDb));
    for (int o = 0x30; o + 0x160 <= size; o += 4) {
        uint8_t* p = b + o;
        Arr drop{};
        float first = 0.f;
        if ((NumAt(p, g_x.rSockFromML, 15.f) || NumAt(p, g_x.rSockFromML, 30.f)) && NumAt(p, g_x.rSock, 0.45f) && g_x.rDrop &&
            Read(p + g_x.rDrop.off, drop) && drop.num >= 3 && drop.num <= 8 && LooksLikePtr(drop.data) && Read(drop.data, first) &&
            std::fabs(OrigF(reinterpret_cast<float*>(drop.data)) - 0.001575f) < 0.00001f) {
            g_at.runes = p;
            Log("tables: rune rules at BOItemDatabase+0x%X", o);
            break;
        }
    }
}

bool LooksLikeId(uint8_t* fstr) {
    struct {
        const wchar_t* data;
        int32_t num, max;
    } s{};
    if (!Read(fstr, s) || !LooksLikePtr(s.data) || s.num < 2 || s.num > 64) return false;
    wchar_t buf[65] = {};
    if (!SafeRead(s.data, buf, sizeof(wchar_t) * s.num)) return false;
    for (int i = 0; i < s.num - 1; ++i)
        if (!((buf[i] >= L'a' && buf[i] <= L'z') || (buf[i] >= L'0' && buf[i] <= L'9') || buf[i] == L'_')) return false;
    return buf[s.num - 1] == 0;
}

// TArray<BOSkillDef> in BOGameDataSubsystem (hero skills: punch, slash, ...): the array whose
// element size is BOSkillDef's and whose first entries have skill ids and sane cooldowns
void LocateSkills() {
    if (!g_at.gameData || g_at.skillsIdx == g_at.gameDataIdx || g_x.skillSize <= 0 || !g_x.kId || !g_x.kCd) return;
    g_at.skillsIdx = g_at.gameDataIdx;
    g_at.skills = nullptr;
    uint8_t* b = static_cast<uint8_t*>(g_at.gameData);
    int size = ue::StructSize(ue::ClassOf(g_at.gameData));
    for (int o = 0x30; o + 16 <= size; o += 8) {
        Arr a{};
        if (!Read(b + o, a) || a.num < 10 || a.num > 4000 || a.max < a.num || !LooksLikePtr(a.data)) continue;
        bool ok = true;
        for (int i = 0; i < 3 && ok; ++i) {
            uint8_t* e = a.data + (size_t)i * g_x.skillSize;
            float cd = -1;
            ok = LooksLikeId(e + g_x.kId.off) && Read(e + g_x.kCd.off, cd) && cd >= 0.f && cd < 600.f;
        }
        if (ok) {
            g_at.skills = b + o;
            g_at.skillsNum = a.num;
            Log("tables: %d skill definitions at BOGameDataSubsystem+0x%X", a.num, o);
            break;
        }
    }
}

// The riven atlas rules (riven_atlas.json) are a global in the game's .data section:
// OpensAtBestML 79 (78 before Patch 129), FirstLevel 80, RivenBand 8, StepFastSeconds 300, StepFast 2.
void LocateAtlas() {
    static bool tried = false;
    if (tried || g_at.atlas || !g_x.aOpens || !g_x.aFastSec) return;
    tried = true;
    auto* mod = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + reinterpret_cast<IMAGE_DOS_HEADER*>(mod)->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (strncmp(reinterpret_cast<const char*>(sec[i].Name), ".data", 8) != 0) continue;
        uint8_t* b = mod + sec[i].VirtualAddress;
        size_t n = sec[i].Misc.VirtualSize;
        for (size_t o = 0; o + 0x40 <= n; o += 4) {
            uint8_t* p = b + o;
            if ((NumAt(p, g_x.aOpens, 79.f) || NumAt(p, g_x.aOpens, 78.f)) && NumAt(p, g_x.aFirst, 80.f) && NumAt(p, g_x.aBand, 8.f) &&
                NumAt(p, g_x.aFastSec, 300.f) && NumAt(p, g_x.aFast, 2.f)) {
                g_at.atlas = p;
                Log("tables: riven atlas rules at .data+0x%zX", o);
                return;
            }
        }
    }
    Log("tables: riven atlas rules not found");
}

// The map prize chart (reward_clock.json) is where most sigils come from now. It is a global array in
// .data, one 56-byte band per rupture level: int FromRL at +0, then the shares rare item / Sigil /
// Rune / Ember as doubles from +8 (they add up to 1). A higher sigil share is taken out of rare items.
struct PrizeBand { int32_t fromRl, maps; double rare, sigil, rune, ember, door; int32_t bundle, pad; };
static_assert(sizeof(PrizeBand) == 56, "band layout");
void ScalePrizeSigils(float factor) {
    static PrizeBand* bands = nullptr;
    static double rare0[64], sigil0[64];
    static int count = 0;
    static bool tried = false;
    if (!tried && factor != 1.f) {
        tried = true;
        auto* mod = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + reinterpret_cast<IMAGE_DOS_HEADER*>(mod)->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections && !bands; ++i) {
            if (strncmp(reinterpret_cast<const char*>(sec[i].Name), ".data", 8) != 0) continue;
            uint8_t* b = mod + sec[i].VirtualAddress;
            for (size_t o = 0; o + 16 <= sec[i].Misc.VirtualSize && !bands; o += 8) {
                auto* data = *reinterpret_cast<PrizeBand**>(b + o);
                int num = *reinterpret_cast<int32_t*>(b + o + 8), max = *reinterpret_cast<int32_t*>(b + o + 12);
                if (num < 4 || num > 64 || max < num || max > 128 || reinterpret_cast<uintptr_t>(data) < 0x10000 || (reinterpret_cast<uintptr_t>(data) & 7)) continue;
                PrizeBand got[64];
                if (!SafeRead(data, got, sizeof(PrizeBand) * num) || got[0].fromRl != 1) continue;
                bool ok = true, anySigil = false;
                for (int k = 0; k < num && ok; ++k) {
                    const PrizeBand& r = got[k];
                    double sum = r.rare + r.sigil + r.rune + r.ember;
                    ok = r.rare > 0.0 && r.sigil >= 0.0 && r.rune >= 0.0 && r.ember >= 0.0 && sum > 0.99 && sum < 1.01 &&
                         r.door > 0.0 && r.door <= 1.0 && (k == 0 || r.fromRl > got[k - 1].fromRl);
                    anySigil |= r.sigil > 0.0;
                }
                if (!ok || !anySigil) continue;
                bands = data, count = num;
                for (int k = 0; k < num; ++k) rare0[k] = got[k].rare, sigil0[k] = got[k].sigil;
                Log("tables: map prize chart at .data+0x%zX (%d bands)", o, num);
            }
        }
        if (!bands) Log("tables: map prize chart not found");
    }
    for (int k = 0; k < count; ++k) {
        double both = rare0[k] + sigil0[k], want = sigil0[k] * factor;
        if (want > both) want = both;
        bands[k].sigil = want, bands[k].rare = both - want;
    }
}

// Leech under the new rules (resources.json) is "a share of your pool per second of skill use, times
// the skill's LeechShare": there is no LeechRatePct any more. The skills are a global map in .data,
// 48-byte records: FString id at +0, double Seconds at +16, double LeechShare at +24.
struct SkillCost { const wchar_t* id; int32_t num, max; double seconds, share, hold, pad; };
static_assert(sizeof(SkillCost) == 48, "skill cost layout");
void ScaleSkillLeech(float factor) {
    static SkillCost* rows = nullptr;
    static double share0[512];
    static int count = 0;
    static bool tried = false;
    if (!tried && factor != 1.f) {
        tried = true;
        auto* mod = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(mod + reinterpret_cast<IMAGE_DOS_HEADER*>(mod)->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);
        static SkillCost got[512];
        for (int i = 0; i < nt->FileHeader.NumberOfSections && !rows; ++i) {
            if (strncmp(reinterpret_cast<const char*>(sec[i].Name), ".data", 8) != 0) continue;
            uint8_t* b = mod + sec[i].VirtualAddress;
            for (size_t o = 0; o + 16 <= sec[i].Misc.VirtualSize && !rows; o += 8) {
                auto* data = *reinterpret_cast<SkillCost**>(b + o);
                int num = *reinterpret_cast<int32_t*>(b + o + 8), max = *reinterpret_cast<int32_t*>(b + o + 12);
                if (num < 60 || num > 512 || max < num || max > 1024 || reinterpret_cast<uintptr_t>(data) < 0x10000 || (reinterpret_cast<uintptr_t>(data) & 7)) continue;
                if (!SafeRead(data, got, sizeof(SkillCost) * num)) continue;
                bool ok = true;
                int full = 0, none = 0;
                for (int k = 0; k < num && ok; ++k) {
                    const SkillCost& r = got[k];
                    ok = reinterpret_cast<uintptr_t>(r.id) > 0x10000 && r.num > 2 && r.num < 64 && r.max >= r.num && r.max < 128 &&
                         r.seconds >= 0.0 && r.seconds < 60.0 && r.share >= 0.0 && r.share <= 10.0;
                    full += r.share == 1.0, none += r.share == 0.0;
                }
                if (!ok || full < num / 4 || none < 5) continue;
                rows = data, count = num;
                for (int k = 0; k < num; ++k) share0[k] = got[k].share;
                Log("tables: skill leech shares at .data+0x%zX (%d skills)", o, num);
            }
        }
        if (!rows) Log("tables: skill leech shares not found");
    }
    for (int k = 0; k < count; ++k) rows[k].share = share0[k] * factor;
}

void ApplyV6(const Factors& f) {
    LocateAtlas();
    ScalePrizeSigils(Clampf(f.sigilDrops, 1.f, 5.f));
    ScaleSkillLeech(f.leech < 1.f ? 1.f : f.leech);
    uint8_t* sc = g_at.scaling;
    // regeneration, energy shield, leech
    ScaleField(sc, g_x.manaRegen, f.manaRegen);
    if (g_x.lifeRegen) SetNum(sc + g_x.lifeRegen.off, g_x.lifeRegen.isInt, OrigNum(sc + g_x.lifeRegen.off, false) + Clampf(f.lifeRegen, 0.f, 5.f));
    ScaleField(sc, g_x.esPct, f.esRecharge);
    if (g_x.esDelay) {
        float o = OrigNum(sc + g_x.esDelay.off, false), want = o / (f.esRecharge < 1.f ? 1.f : f.esRecharge);
        SetNum(sc + g_x.esDelay.off, false, want < 0.5f ? (o < 0.5f ? o : 0.5f) : want);
    }
    ScaleField(sc, g_x.leech, f.leech);
    // resistances: penalty x factor, caps + bonus (never above 90)
    for (const Field* fl : {&g_x.resPerAct, &g_x.resMax, &g_x.resPerStep}) ScaleField(sc, *fl, Clampf(f.resistPenalty, 0.f, 1.f));
    for (const Field* fl : {&g_x.resCap, &g_x.resHard})
        if (*fl) {
            float o = OrigNum(sc + fl->off, fl->isInt), want = o + Clampf(f.resistCap, 0.f, 15.f);
            SetNum(sc + fl->off, fl->isInt, want > 90.f ? (o > 90.f ? o : 90.f) : want);
        }
    // mana cost by gem level (the game clamps each entry to 0.5 - 2)
    if (g_x.manaCostAt) ScaleArray(sc, g_x.manaCostAt, false, Clampf(f.manaCost, 0.25f, 1.f), false);
    // primal uniques and pity timers (never under 30 s)
    for (const Field& fl : g_x.primal) {
        if (!fl) continue;
        float o = OrigNum(sc + fl.off, fl.isInt), want = o * Clampf(f.primal, 1.f, 10.f);
        SetNum(sc + fl.off, fl.isInt, want > 0.5f ? (o > 0.5f ? o : 0.5f) : want);
    }
    for (const Field* fl : {&g_x.dryPity, &g_x.notablePity})
        if (*fl) {
            float o = OrigNum(sc + fl->off, fl->isInt), want = o * Clampf(f.pity, 0.25f, 1.f);
            SetNum(sc + fl->off, fl->isInt, want < 30.f ? (o < 30.f ? o : 30.f) : want);
        }
    // bosses: enrage timers (or never), attack wind-up
    for (const Field* fl : {&g_x.enrRift, &g_x.enrGate, &g_x.enrPin}) ScaleField(sc, *fl, Clampf(f.enrage, 1.f, 3.f));
    if (g_x.enrFrom) SetNum(sc + g_x.enrFrom.off, g_x.enrFrom.isInt, f.noEnrage ? 9999.f : OrigNum(sc + g_x.enrFrom.off, g_x.enrFrom.isInt));
    for (const Field* fl : {&g_x.wuMl1, &g_x.wuMl80, &g_x.wuFloor}) ScaleField(sc, *fl, Clampf(f.windUp, 0.7f, 1.5f));
    // riven ladder and atlas: no deathless clear needed
    SetBool(sc, g_x.ladderDeathless, f.noDeathless, 0);
    if (g_at.atlas) SetBool(g_at.atlas, g_x.aDeathless, f.noDeathless, 0);
    // gem attribute requirements
    for (const Field* fl : {&g_x.reqBase, &g_x.reqPerLevel, &g_x.reqOffClass, &g_x.reqOffMove}) ScaleField(sc, *fl, Clampf(f.gemReq, 0.f, 1.f));
    // sigil drops
    if (g_at.sigils)
        for (const Field* fl : {&g_x.sGuardian, &g_x.sPerSlot, &g_x.sRare, &g_x.sStrongbox}) ScaleChance(g_at.sigils, *fl, Clampf(f.sigilDrops, 1.f, 5.f));
    // feel: screen shake / camera kick, hit-stop, basic attack mana on hit
    for (uint8_t* fd : g_at.feel) {
        for (const Field& fl : g_x.shakeF) ScaleField(fd, fl, Clampf(f.shake, 0.f, 1.f));
        for (const Field& fl : g_x.hitStopF) ScaleField(fd, fl, Clampf(f.hitStop, 0.f, 1.f));
        ScaleField(fd, g_x.manaOnHit, Clampf(f.manaOnHit, 1.f, 5.f));
    }
    // runes and jewels: drops and sockets x factor, crafting gold x factor (at least 1 gold)
    LocateRunes();
    if (g_at.runes) {
        uint8_t* r = g_at.runes;
        float d = Clampf(f.runeDrops, 1.f, 5.f), c = Clampf(f.runeCost, 0.f, 1.f);
        for (const Field* fl : {&g_x.rSock, &g_x.rJew, &g_x.rJewWeapon}) ScaleChance(r, *fl, d);
        ScaleArray(r, g_x.rDrop, false, d, true);
        ScaleArray(r, g_x.rJewDrop, false, d, true);
        ScaleArray(r, g_x.rFuse, true, c, false);
        ScaleArray(r, g_x.rUnbind, true, c, false);
        ScaleField(r, g_x.rCarve, c);
    }
    // skills: cooldowns (never under the skill's own minimum or 0.25 s), mana cost, channel move
    LocateSkills();
    if (g_at.skills) {
        float cdm = Clampf(f.cooldown, 0.25f, 1.f), mm = Clampf(f.manaCost, 0.25f, 1.f), cm = Clampf(f.channelMove, 1.f, 1.75f);
        ForEachIn(g_at.skills, g_x.skillSize, [&](uint8_t* e) {
            float minCd = g_x.kMinCd ? OrigNum(e + g_x.kMinCd.off, false) : 0.f;
            float floor = minCd > 0.25f ? minCd : 0.25f;
            for (const Field* fl : {&g_x.kCd, &g_x.kCdLate}) {
                if (!*fl) continue;
                float o = OrigNum(e + fl->off, false), want = o * cdm;
                SetNum(e + fl->off, false, want < floor ? (o < floor ? o : floor) : want);
            }
            ScaleField(e, g_x.kMana, mm);
            ScaleField(e, g_x.kChanCost, mm);
            if (g_x.kChanMove) {
                float o = OrigNum(e + g_x.kChanMove.off, false), want = o * cm;
                SetNum(e + g_x.kChanMove.off, false, want > 1.f ? (o > 1.f ? o : 1.f) : want);
            }
        });
    }
}

void ApplyExtra(const Factors& f) {
    ResolveExtra();
    uint8_t* sc = g_at.scaling;
    // Monster density of ruptures (read when a rupture is built): monsters and packs per
    // level band, magic and rare counts, the biggest pack. Never the band levels.
    float d = f.density < 0.5f ? 0.5f : (f.density > 2.f ? 2.f : f.density);
    if (g_x.content && g_x.bandSize > 0)
        ForEachIn(sc + g_x.content.off, g_x.bandSize, [&](uint8_t* e) {
            ScaleField(e, g_x.bandMonsters, d);
            ScaleField(e, g_x.bandPacks, d);
        });
    if (g_at.layout)
        ForEachIn(g_at.layout, g_x.laySize, [&](uint8_t* e) {
            ScaleField(e, g_x.layMonsters, d);
            ScaleField(e, g_x.layPacks, d);
        });
    for (const Field* fl : {&g_x.magicBase, &g_x.magicMax, &g_x.rareBase, &g_x.rareMax}) ScaleField(sc, *fl, d);
    ScaleField(sc, g_x.bigPackMax, d, 20.f);
    // Monster life and damage (base of the level curves; K/P untouched) and guardian life
    ScaleField(sc, g_x.lifeBase, f.monLife);
    ScaleField(sc, g_x.dmgBase, f.monDamage);
    for (const Field* fl : {&g_x.gLifeBase, &g_x.gLifeMax, &g_x.gLifeGate, &g_x.gLifePin}) ScaleField(sc, *fl, f.monLife);
    // Essence orb pickup radius
    ScaleField(sc, g_x.magnet, f.orbMagnet);
    // Gem drops: the level curve only (like ItemChanceScale)
    for (const Field* fl : {&g_x.skillGem, &g_x.supportGem, &g_x.bossSupportGem}) ScaleChance(sc, *fl, f.gemDrops);
    if (g_x.gemChanceScale) ScaleCurve(sc + g_x.gemChanceScale.off, f.gemDrops, false);
    // Settler Wagon item prices (not the gold base, which also sizes world-event gold)
    if (g_at.wagon) {
        float w = f.wagonPrice < 0.1f ? 0.1f : (f.wagonPrice > 1.f ? 1.f : f.wagonPrice);
        for (const Field& fl : g_x.wItems) ScaleField(g_at.wagon, fl, w);
    }
    // Sigils survive death
    if (g_at.sigils && g_x.sShatter) SetBool(g_at.sigils, g_x.sShatter, f.keepSigils, 0);
}

void Apply(const Factors& f) {
    uint8_t* sc = g_at.scaling;
    uint8_t* loot = sc + g_o.loot;
    // Item quantity. A drop rolls ItemChance(monster rank) x ItemChanceScale(level): only the
    // level curve is scaled (scaling both would square the factor). Rift, magic-monster and
    // elite chances are probabilities and stay <= 1.
    ScaleCurve(loot + g_o.itemChanceScale, f.lootQty, false, &g_chanceRows);
    Scale(loot + g_o.riftItemChanceScale, f.lootQty, true);
    Scale(loot + g_o.riftMagicItemChance, f.lootQty, true);
    Scale(loot + g_o.eliteSureChance, f.lootQty, true);
    // Item rarity. Normal weights stay (scaling them too would cancel out); magic rises gently
    // (sqrt) so it does not crowd out rare and red; direct rare/red chances of elites, named
    // monsters, bosses and guardians rise with the factor.
    g_weightRows = 0;
    float magic = std::sqrt(f.lootRarity);
    ForEachIn(loot + g_o.rarityWeights, g_o.rwSize, [&](uint8_t* e) {
        Scale(e + g_o.rwMagic, magic, false);
        Scale(e + g_o.rwRare, f.lootRarity, false);
        Scale(e + g_o.rwUnique, f.lootRarity, false);
        ++g_weightRows;
    });
    ScaleCurve(loot + g_o.eliteRareChance, f.lootRarity, true);
    ScaleCurve(loot + g_o.bossRareChance, f.lootRarity, true);
    ScaleCurve(loot + g_o.bossUniqueChance, f.lootRarity, true);
    ScaleCurve(loot + g_o.guardianUniqueChance, f.lootRarity, true);
    Scale(loot + g_o.eliteUniqueChance, f.lootRarity, true);
    Scale(loot + g_o.namedUniqueChance, f.lootRarity, true);
    // Experience penalty for out-levelling monsters: no loss per level and a floor of 100 %.
    {
        float* per = reinterpret_cast<float*>(sc + g_o.xpPenalty + g_o.perLevel);
        float* floor = reinterpret_cast<float*>(sc + g_o.xpPenalty + g_o.xpFloor);
        SetF(per, f.noXpPenalty ? 0.f : OrigF(per));
        SetF(floor, f.noXpPenalty ? 1.f : OrigF(floor));
    }
    // Gems: the per-kill cap (a share of a level) and duplicate-gem XP rise with the factor
    // (both <= 1 level); the rest of the gem multiplier is a top-up in bo_plus.cpp.
    {
        Scale(sc + g_o.gem + g_o.xpGrantCap, f.gemXp, true);
        Scale(sc + g_o.gem + g_o.duplicateGemXp, f.gemXp, true);
        static Field inUseF;
        if (!inUseF) inUseF = Path(ue::FindObject("BOScalingDef", ue::FindClass("ScriptStruct")), "Gem.bXpOnlyInUse");
        if (inUseF) SetBool(sc, inUseF, f.gemsOffBar, 0);
    }
    // Passive tree refund cost
    {
        float* v = reinterpret_cast<float*>(sc + g_o.economy + g_o.refundGoldPerLevel);
        SetF(v, f.freeRespec ? 0.f : OrigF(v));
    }
    ApplyExtra(f);
    ApplyV6(f);
    // Gold: every gold pile in a rupture is RiftGoldScale x its amount (scaling.json). Bigger piles
    // are picked up and counted by the game itself, so its wallet audit stays right.
    if (g_o.riftGoldScale >= 0) Scale(loot + g_o.riftGoldScale, f.gold, false);
    // Rupture progress: the share of the rupture's monster points needed to open the boss is
    // divided by the factor (never under 0.05). Rifts read it when they are built.
    for (uint8_t* pg : g_at.progress) {
        float* th = reinterpret_cast<float*>(pg + g_o.thresholdShare);
        float want = OrigF(th) / (f.rupture < 1.f ? 1.f : f.rupture);
        SetF(th, want < 0.05f ? 0.05f : want);
    }
    // Dodge cooldown, never below 0.5 s (shorter than the roll itself would chain i-frames);
    // slow motion on boss kills / loot
    for (uint8_t* fd : g_at.feel) {
        float* cd = reinterpret_cast<float*>(fd + g_o.dodgeCd);
        float want = OrigF(cd) * f.dodgeCd;
        SetF(cd, want < 0.5f ? (OrigF(cd) < 0.5f ? OrigF(cd) : 0.5f) : want);
        for (int off : {g_o.bossKillSlowMo, g_o.lootSlowMo}) {
            float* v = reinterpret_cast<float*>(fd + off);
            SetF(v, f.noSlowMo ? 1.f : OrigF(v));  // a time scale: 1 is normal speed, 0 freezes the world
        }
    }
}

}  // namespace

void RestoreAll() {
    ScalePrizeSigils(1.f);
    ScaleSkillLeech(1.f);
    if (!OwnersAlive()) {
        if (!g_origF.empty() || !g_origB.empty() || !g_origI.empty())
            Log("tables: a table owner is gone - %zu remembered values dropped", g_origF.size() + g_origB.size() + g_origI.size());
        g_origF.clear();
        g_origB.clear();
        g_origI.clear();
        return;
    }
    // each write on its own: one bad address never stops the others
    for (auto& kv : g_origF) SafeWrite(kv.first, &kv.second, sizeof(float));
    for (auto& kv : g_origB) SafeWrite(kv.first, &kv.second, 1);
    for (auto& kv : g_origI) SafeWrite(kv.first, &kv.second, sizeof(int32_t));
    if (!g_origF.empty() || !g_origB.empty() || !g_origI.empty())
        Log("tables: restored %zu values", g_origF.size() + g_origB.size() + g_origI.size());
    g_origF.clear();
    g_origB.clear();
    g_origI.clear();
}

void Tick(const Factors& f, bool on) {
    if (!on) {
        RestoreAll();
        return;
    }
    if (!ResolveOffsets() || !Locate()) return;
    Apply(f);
}

bool Ready() { return g_o.ok && g_at.scaling; }

bool HasLootCurves() {
    if (!g_o.ok || !g_at.scaling) return false;
    Arr a{};
    return Read(g_at.scaling + g_o.loot + g_o.itemChanceScale, a) && a.num > 0 && a.num <= 4096 && LooksLikePtr(a.data);
}

std::string Status() {
    char buf[256];
    snprintf(buf, sizeof(buf), "scaling %s, feel %d, progress %d, wagon %s, sigils %s, atlas %s, runes %s, skills %d, changed %zu",
             g_at.scaling ? "found" : "-", (int)g_at.feel.size(), (int)g_at.progress.size(), g_at.wagon ? "found" : "-",
             g_at.sigils ? "found" : "-", g_at.atlas ? "found" : "-", g_at.runes ? "found" : "-", g_at.skills ? g_at.skillsNum : 0,
             g_origF.size() + g_origB.size() + g_origI.size());
    return buf;
}

}  // namespace tables
