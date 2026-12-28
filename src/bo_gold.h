#pragma once
// Broken Oath Plus: gold. Game thread only.
namespace gold {
// Gold picked up off the ground is worth `mult` times as much (1 = the game's code untouched).
void Tick(float mult);
void Restore();
bool Failed();  // the game's pickup code was not found
}  // namespace gold
