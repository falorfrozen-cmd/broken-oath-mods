#pragma once
// Broken Oath Plus: essence orb pickup radius. Game thread only.
namespace orbs {
// mult > 1: an orb within mult x 520 cm of `pawn` flies to the hero as soon as it lands
// (1 = the game's code untouched).
void Tick(float mult, void* pawn);
void Restore();
bool Failed();  // the game's orb code was not found
}  // namespace orbs
