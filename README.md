# Broken Oath Mod Loader + Broken Oath Plus

Source code of two mods for **Broken Oath** (playtest, Unreal Engine 5.8, Windows).
Türkçe: [README_TR.md](README_TR.md).

| | What it is |
|---|---|
| **Broken Oath Mod Loader** | `dwmapi.dll`: in-game mod panel (F7), loader for `mod.json` mods and native plugins |
| **Broken Oath Plus** | plugin of the loader: 51 options - progress (XP, gold, gem XP, materials, endgame currencies, unlimited Forge Potential), loot (drops, rarity, gems, runes, primal uniques, sigils), combat (regen, mana, cooldowns, resistances, dodge, shake, hit-stop, difficulty), bosses, ruptures (progress, density) and the Settler Wagon (1-gold refresh, prices) |

**Offline heroes only.** Mods run only while the local hero is an offline hero (solo or
offline co-op). Online heroes — ladders, the player market, online leagues — are never
touched: on the main menu or with an online hero every mod is switched off and the game's
values come back. No game file is changed.

Mod makers: [docs/MODDING.md](docs/MODDING.md) and [sdk/dml_plugin.h](sdk/dml_plugin.h).

License: [MIT](LICENSE). Dear ImGui is MIT as well ([THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)).

## Install (players)
1. Copy `dwmapi.dll` and the `Mods` folder into
   `Broken Oath Playtest\BrokenOath\Binaries\Win64\`.
2. Start the game, enter with an offline hero, press **F7**.
3. In the Mods tab switch **Broken Oath Plus** on and tick "Allow native code".

Remove: delete `dwmapi.dll` (and the `Mods` folder).

## How it works
* **No other tools.** `dwmapi.dll` is a proxy of the system DLL (forwarders in `src/exports.h`)
  that the game loads from its own folder.
* **Own Unreal reflection** (`src/ue.cpp`): finds GObjects/GNames and the reflection layout at
  runtime (UE 5.5 and 5.8 layouts), walks classes and properties, calls UFunctions.
* **Offline gate** (`src/core.cpp`): reads the local hero's `BOCharacterRecord` (Realm,
  OnlineId, OnlineVersion) every tick; mods are enabled only for an offline hero.
* **Panel** (`src/overlay.cpp`): a separate top-most, non-activating window with its own D3D11
  device and Dear ImGui. The game's renderer is never hooked and focus is never taken.
* **Mod loader** (`src/modloader.cpp`): `Mods/<folder>/mod.json`, one shared value registry
  (set / add / multiply, restored when a mod stops), native plugins after "Allow native code".
* **Broken Oath Plus** (`src/bo_plus.cpp`, `src/bo_tables.cpp`, `src/bo_tunes.cpp`): top-ups of
  hero XP, gem XP, crafting materials and endgame currencies, gold through the game's own gold
  pile size (`RiftGoldScale`, so the game's wallet audit stays right), `MaxWalkSpeed` scaling that
  leaves slows and dashes alone, and rule-table changes (`BOScalingDef`, `BOFeelDef`,
  `BORuneRules`, skill definitions, rift rules, the wagon refresh price) that are written back
  when it stops.

## Build
Visual Studio 2022+ with the C++ workload, then run `build.bat`:

| Output | |
|---|---|
| `build\dwmapi.dll` | Mod Loader |
| `build\plus\BrokenOathPlus.dll` | Broken Oath Plus plugin |
| `build\plugin\ExamplePlugin.dll` | SDK example |

Crash addresses in the logs (`dwmapi.dll+0x...`) can be matched with `build\*.map`.

## Notes
* Third-party: [Dear ImGui](https://github.com/ocornut/imgui) v1.92.9b (MIT), in `vendor/imgui`.
  See `THIRD_PARTY_NOTICES.txt`.
* Not affiliated with Crater Studios. Broken Oath is in playtest and changes often; the loader
  finds everything at runtime, but a patch can still break a feature.
