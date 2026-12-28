# Broken Oath Mod Loader 1.0.1

A mod loader and in-game mod menu for **Broken Oath** (playtest).
Press **F7** in game to open the panel.

**Offline heroes only.** Mods run only while you play an offline hero (solo or offline
co-op). On the main menu or with an online hero (ladders, player market, online leagues)
every mod is switched off and the game gets its own values back. No game file is changed.

* One file (`dwmapi.dll`). No other tools.
* Mods are folders in `BrokenOath\Binaries\Win64\Mods\`. Switch them on and off in the
  **Mods** tab; their settings appear right there.
* A crashing mod is switched off instead of the game crashing.
* The panel never takes the game's focus and stays on the game's screen.
* English, Türkçe, Français, Deutsch, العربية, 繁體中文, 简体中文 (Settings tab).
* Developer tab: a live inspector of the running game for mod makers.

## Install
Extract the archive into the game folder (Asteroid launcher:
`%LOCALAPPDATA%\Asteroid Games\Broken Oath`; Steam: `Broken Oath Playtest`), so that
`BrokenOath\Binaries\Win64\dwmapi.dll` exists). Start the game, enter with an offline
hero and press **F7**.

## Install a mod
Put the mod's folder into `BrokenOath\Binaries\Win64\Mods\`, start the game (or press
**Reload mods**) and switch it on in the **Mods** tab. A mod that contains a program file
(plugin DLL) also needs **Allow native code** — tick it only for mods you trust.

## Uninstall
Delete `dwmapi.dll` from `BrokenOath\Binaries\Win64\` (and the `Mods` and
`BrokenOathModLoader` folders, `BOMod.ini`, `BOMod.log` if you like).

## Make mods
`docs\MODDING.md` explains plugins (`sdk\dml_plugin.h`), the offline-hero check, where
Broken Oath keeps its rules and the developer commands. An example plugin is included
in `Mods\ExamplePlugin` (switched off), its source in `sdk\example`.

## Notes
* Broken Oath is a playtest: a game update can change what the loader relies on.
* Problems: attach `BrokenOath\Binaries\Win64\BOMod.log` to your report.
* Uses Dear ImGui (MIT license), see `THIRD_PARTY_NOTICES.txt`.
* Source code (MIT License): https://github.com/falorfrozen-cmd/broken-oath-mods
