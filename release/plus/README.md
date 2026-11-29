# Broken Oath Plus 0.7.0

51 options for **offline heroes** of Broken Oath (playtest), in one tab of the Mod
Loader's F7 panel. Needs the **Broken Oath Mod Loader**.

Tabs: **Progress** (XP, gem XP, penalties, respec, gem requirements), **Loot & Craft**
(drops, rarity, primal, pity, gems, runes, gold, materials, unlimited Forge Potential,
rune crafting gold), **Hero** (movement, cooldowns, uncapped spin skill area, mana, regeneration, energy shield,
leech, resistances), **Enemies** (monster life/damage, boss enrage and wind-up),
**Endgame** (rupture progress, density, essence orbs, sigils, endgame currencies, Rivenstone
chance and amount, Dragonling and Atlas points, Riven Atlas, Settler Wagon 1-gold refresh and prices), **Effects** (screen shake, hit-stop,
slow motion). Search box, per-tab reset, right-click a value for its default.

Online heroes are never affected and no game file is changed; every value goes back when
an option or the mod is switched off. Unlimited Forge Potential refills the items
themselves, so refilled items stay refilled.

## Install
1. Install the Broken Oath Mod Loader.
2. Extract this archive into the game folder `Broken Oath Playtest`
   (`BrokenOath\Binaries\Win64\Mods\BrokenOathPlus\BrokenOathPlus.dll` must exist).
3. In game, with an offline hero: **F7** → **Mods** → tick **Broken Oath Plus** and
   **Allow native code**.

## Uninstall
Switch it off in the Mods tab and delete `BrokenOath\Binaries\Win64\Mods\BrokenOathPlus`.

## Notes
* Loot and rule changes reach new drops; rupture progress and density apply from the next rupture.
* With big multipliers consider switching off *Settings → Share play data online* in the game.
* Log: `Mods\BrokenOathPlus\BrokenOathPlus.log`. Uses Dear ImGui (MIT license).
* Source code (MIT License): https://github.com/falorfrozen-cmd/broken-oath-mods
