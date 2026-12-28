# Broken Oath Plus 0.8.0

44 options for **offline heroes** of Broken Oath (playtest), in one tab of the Mod
Loader's F7 panel. Needs the **Broken Oath Mod Loader**.

## New in 0.8.0 (Patch 127-129)

- Fixed: gem drops, sigil drops (also the sigil share of a map's reward chart), essence orb pickup
  radius, leech rate, Dragonling points (now applies while the option is on) and no slow motion
  (it no longer freezes the game on a boss kill).
- Removed, because the game no longer uses them: Rivenstone chance and Riven Atlas without deathless.
- The spin option is visual only and is now named after what it does: uncapped spin effect size.
- Monster life, monster damage and monster density work again. For monster life, damage and gold the
  mod patches one game function each in memory while the option is not x1, and puts it back.
  A monster's life changes at the first hit on it.
- Skill mana cost gives back part of every spend (the full cost is still needed to cast).
- Life and mana regeneration, rune and socket drops and crafting gold, and "sigils don't
  shatter" work again.
- Item drops and rarity are added to each rupture.
- Hidden, because the game removed them: primal unique chance, area resistance penalty,
  basic attack mana on hit. Also hidden, because the game's new combat core holds these numbers:
  skill cooldowns and move speed while channelling. Sigils now drop only from Strongboxes.

Tabs: **Progress** (XP, gem XP, penalties, respec, gem requirements), **Loot & Craft**
(drops, rarity, pity, gems, runes, gold, materials, unlimited Forge Potential,
rune crafting gold), **Hero** (movement, dodge cooldown, uncapped spin effect size, mana, regeneration, energy shield,
leech, maximum resistance), **Enemies** (monster life/damage, boss enrage and wind-up),
**Endgame** (rupture progress, density, essence orbs, sigils, endgame currencies, Rivenstone
amount, Dragonling and Atlas points, Settler Wagon 1-gold refresh and prices), **Effects** (screen shake, hit-stop,
slow motion). Search box, per-tab reset, right-click a value for its default.

Online heroes are never affected and no game file is changed; every value goes back when
an option or the mod is switched off. Unlimited Forge Potential refills the items
themselves, so refilled items stay refilled.

## Install
1. Install the Broken Oath Mod Loader.
2. Extract this archive into the game folder (Asteroid launcher:
   `%LOCALAPPDATA%\Asteroid Games\Broken Oath`; Steam: `Broken Oath Playtest`)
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
