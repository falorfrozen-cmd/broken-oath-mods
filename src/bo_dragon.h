#pragma once
// Broken Oath Plus: Dragonling points. Game thread only.
namespace dragon {
// The Dragonling has at least `floor` points to spend (0 = the game's code untouched).
void Tick(int floor);
void Restore();
bool Failed();  // the game's points function was not found
}  // namespace dragon
