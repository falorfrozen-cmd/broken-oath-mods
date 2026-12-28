#pragma once
// Broken Oath Plus: monster life. Game thread only.
namespace monsters {
// Monsters get `lifeMult` times their own life from the first hit on (1 = the game's code untouched).
void Tick(float lifeMult);
void Restore();
bool Failed();  // the game's life code was not found
}  // namespace monsters
