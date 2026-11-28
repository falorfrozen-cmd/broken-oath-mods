# Broken Oath Mod Loader — making mods

The loader is `BrokenOath\Binaries\Win64\dwmapi.dll`. It loads every folder in
`BrokenOath\Binaries\Win64\Mods\` that contains a `mod.json`. Players switch mods on and
off in the **Mods** tab of the F7 panel; loader settings are saved in `BOMod.ini`.

Most mods need no programming: a mod is one JSON file that declares **controls** (what
the player sees), **effects** (what changes in the game) and **hotkeys**. For anything
else a mod can ship a small **native plugin** (C ABI, `sdk\dml_plugin.h`).

## 0. The one rule: offline heroes only

Broken Oath keeps **online** heroes (ladders, the player market, online leagues) apart from
**offline** heroes, and checks online play with its own anti-cheat. The loader enforces
this for every mod:

* Mods run only while the local player's hero is an **offline** hero — alone or in offline
  co-op (the game only lets offline heroes play with offline heroes). On the main menu,
  while loading, or with an online hero every effect, hotkey and plugin is switched off and
  every changed value goes back to the game. The panel header says which state applies.
* Developer commands that change the game (`set`, `setattr`, `call`, `tp`, `exec`, ...) are
  refused unless an offline hero is in the game.
* Never edit files under `BrokenOath\Data\` or the `.pak/.ucas/.utoc` files: they are sealed
  (`Data\_seal98.txt`) and changing them flags online play. Do not use `-BODataOverlay`.
  Do not edit `.sav`/`.seal109` files.
* Rule tables (`BOItemDatabase`, `BOGameDataSubsystem`) live as long as the game and are
  shared with online play in the same session: whatever you change there must be put back
  when your mod is disabled. The loader's `ContributeProperty` registry does that for you;
  a plugin that writes memory itself must restore it in `OnDisable`.
* Players who enable "Share play data online" in the game's settings send anonymous
  telemetry (including from offline play); suggest turning it off while modding.

## 1. Design

* **Nothing is patched on disk.** Everything happens in memory while the game runs.
* **Mods cannot fight.** Every change goes through one registry; if two mods change the
  same value both apply in order and the Mods tab shows "shares values with …".
* **Crashes are contained.** Effects and plugins run inside a fault guard; a mod that
  crashes three times is switched off and shows the reason.
* **Safe memory access.** Objects are found by name through Unreal's reflection (no fixed
  addresses; works on Unreal Engine 5.8 and the frequent playtest patches).

## 2. mod.json

Comments (`//`, `/* */`) and trailing commas are allowed.

```jsonc
{
  "schema": 1,
  "id": "my-mod",                               // letters, digits, - _ . (unique, keep it)
  "name": { "en": "My mod", "tr": "Modum" },
  "version": "1.0.0",
  "author": "you",
  "description": { "en": "What it does." },
  "controls": [ ... ],
  "effects":  [ ... ],
  "hotkeys":  [ ... ],
  "plugin": "MyPlugin.dll"                      // optional native plugin in the same folder
}
```

Texts may be a string or an object of languages: `en`, `tr`, `fr`, `de`, `ar`, `zh-Hant`,
`zh-Hans` (English is the fallback).

### 2.1 Controls

| type     | fields                                                      | value |
|----------|-------------------------------------------------------------|-------|
| `slider` | `min`, `max`, `default`, `format` (`"%.2fx"`), `log` (bool) | number |
| `int`    | `min`, `max`, `default`, `format` (`"%d"`)                  | whole number |
| `toggle` | `default` (true/false)                                      | 0 / 1 |
| `button` | `actions` (see 2.4)                                         | — |

### 2.2 Effects

Active while the mod is on (and an offline hero is in the game) and, if given, while
`"when": "$toggleId"` (or `"!$toggleId"`) is true. `value` is a number, `true`/`false` or
`"$controlId"`. `mode` is `multiply` (default), `set` or `add`.

**attribute** — a hero attribute of `BOAttributeSet`: `Life`, `MaxLife`, `LifeRegen`,
`Mana`, `MaxMana`, `ManaRegen`, `Armour`, `CritChance`, `CritMultiplier`, `AttackSpeed`,
`CastSpeed`, `MoveSpeed`, `Strength`, `Dexterity`, `Intelligence`, `DamageIncrease`,
`SpellDamage`, `IncomingDamage`. The game rebuilds attributes from its stat sheet (gear,
level, buffs), so the registry re-applies your change every tick.

```json
{ "type": "attribute", "attribute": "ManaRegen", "value": "$regen" }
```

**property** — any float / double / int / bool field reachable by reflection:

```json
{ "type": "property", "target": "pawn", "path": "CharacterMovement.MaxAcceleration", "value": 1.5 }
```

* `target` — `pawn`, `pc`, `ps`, `world`, `engine`, `gi`, `attrset`, `cdo:Class`,
  `first:Class`, `near:Class`, or a dotted path from one of those.
* `class` — every live instance of a class (found in the background).
* `path` — property names separated by dots; `*` = every array/map element, `[3]` = one
  element, `[Key]` = one map entry.

Note: most `BO*` classes keep their data in C++ members without reflection; `BO*` structs
(`BOCharacterRecord`, `BOScalingDef`, `BOFeelDef`, ...) are fully reflected. Values that are
not reachable by a property path need a plugin (see `src\bo_tables.cpp` in the source for how
Broken Oath Plus finds `BOScalingDef` inside `BOItemDatabase`).

**lock** — keeps an attribute at its maximum: `{ "type": "lock", "attribute": "Mana", "max": "MaxMana" }`

**console** — a console command when the effect turns on (`"on"`) and another when it turns
off (`"off"`): `{ "type": "console", "on": "stat fps", "off": "stat none", "when": "$showFps" }`.
A command that fails (for example while loading) is tried again on the next tick.

### 2.3 Hotkeys

```json
{ "key": "F8", "toggle": "$myToggle" }
```

Keys: F1–F24, A–Z, 0–9, Numpad0–9, Insert, Delete, Home, End, PageUp, PageDown, Pause,
Space, Tab, arrows, Backspace, Enter, with `Ctrl+`, `Shift+`, `Alt+`. F7 is the panel.

### 2.4 Actions (buttons and hotkeys)

| action | does |
|--------|------|
| `{ "command": "..." }` | a developer command (section 4) |
| `{ "console": "..." }` | a game console command |
| `{ "set": "controlId", "value": 1 }` | changes one of the mod's controls |
| `{ "plugin": "name" }` | calls the plugin's `OnAction("name")` |

## 3. Native plugins (API 3)

Build a DLL with `sdk\dml_plugin.h` and export `DmlInit`. See `sdk\example\ExamplePlugin.c`
and the source of Broken Oath Plus (`src\bo_plus.cpp`, `src\bo_tables.cpp`, `src\bo_tunes.cpp`).

Where Broken Oath keeps its rules (found in 0.6, offsets come from reflection unless noted):
* `BOItemDatabase`: `BOScalingDef` (by value signature) and `BORuneRules` (runes.json signature).
* `BOGameDataSubsystem`: two `BOFeelDef` copies and `TArray<BOSkillDef>` (hero skills).
* `BORiftData`: `BORiftRulesDef` progress block, `BOWagonPrices`, `BOSigilsDef`.
* exe `.data`: `BORivenAtlasDef` (riven_atlas.json signature) and the static floats the code
  reads its config tunables into (e.g. `WagonRefreshRares113`): find the wide name literal in
  `.rdata`, the `lea r8, [literal]` that passes it to the config read, and the following
  `movss [rip+x], xmm` store. Editing the config text later does nothing - it is read once.
* Items: `BOItemInstance.ForgeSpent` (Forge Potential left = max - spent) in
  `BOCharacterRecord.Items` and `BOStashSave.Tabs[].Items`.
* Gold: change `BOLootScale.RiftGoldScale` (pile size) rather than the wallet - the game audits
  the wallet against what it saw you earn (`Wallet75 ... AUDIT MISMATCH`).

| Host function | |
|---|---|
| `Log`, `Exec`, `Console` | log line, developer command, game console |
| `GetControl` / `SetControl` | the controls declared in your mod.json |
| `GetAttribute` / `SetAttribute` | hero attributes (`BOAttributeSet`) |
| `ContributeProperty` | change a value through the shared registry (combined, restored when you stop) |
| `ClaimAttribute` / `GetAttributeFactor` | attributes you manage yourself |
| `GetLanguage`, `ModFolder`, `ModsEnabled` | UI language, your folder, the global switch (0 unless an offline hero plays) |
| `IsOfflineHero(why, size)` (3) | 1 for an offline hero (solo or offline co-op); else 0 and the reason |
| `GetHeroRecord()` (3) | the offline hero's `BOCharacterRecord` in memory (`Experience`, `gold`, `Summary`, `GemXp`, ...) |
| `GetLocalPawn()` (3) | the local `BOHeroCharacter` |
| `imguiContext`, `imguiAlloc`, `imguiFree` | draw panel tabs with Dear ImGui of the same version |

Rules:
* A plugin is only loaded after the player ticks **Allow native code** for that mod.
* `OnEnable`, `OnDisable`, `OnTick`, `OnAction`, `OnCommand` run on the game thread;
  `GetTabCount`, `GetTabName`, `DrawTab` on the panel thread. **Never touch game memory from
  `DrawTab`**: copy what you show into a snapshot in `OnTick`.
* The loader calls `OnDisable` whenever the offline check fails (menu, loading, online hero)
  and `OnEnable` again later: give every value back in `OnDisable`.
* Keep `OnTick` short (no full object scans every tick): the game reports a frozen game thread
  (5 s) as a hang.
* Build with `/MD` and a version resource: small DLLs without version info get antivirus
  false positives.

## 4. Finding what to change (Developer tab)

Commands can also be written to `BOMod_cmd.txt` next to the loader; output goes to
`BOMod_out.txt`.

| command | example |
|---------|---------|
| `dump <package>` | `dump /Script/BrokenOath` — every class/struct with fields and offsets → `BOMod_dump.txt` |
| `names <text>` | `names Gem` |
| `find <Class> [max]` | `find BOMonster` |
| `props <target> [filter]` | `props pawn.Attributes` |
| `get` / `set <target> <prop> [value]` | `get pawn.CharacterMovement MaxWalkSpeed` |
| `sig <Class> <Function>`, `call <target> <Function> [p=v ...]` | functions |
| `pos`, `tp x y z`, `exec <console>` | position, teleport, console |
| `mods`, `modreload`, `modon <id> 0/1`, `modset <id> <control> <v>` | mod loader |

Reload a plugin without restarting the game: `modon <id> 0`, wait a few seconds,
`modreload`, replace the DLL, `modon <id> 1`.

## 5. Checklist before publishing

* `id` is unique and stays the same between versions.
* Test: switch the mod on, off, go to the main menu and back — values must come back.
* Never ship edited game data files; never change items beyond legal values (the game trims
  and flags impossible items).
* If you ship a plugin DLL, publish its source.
