#pragma once
// Broken Oath Plus: monster damage. Game thread only.
namespace damage {
// The hits monsters land on the hero are multiplied by `mult` (1 = the game's code untouched).
void Tick(float mult);
void Restore();
bool Failed();  // the game's damage code was not found
}  // namespace damage
