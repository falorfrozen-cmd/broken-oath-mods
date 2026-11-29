#pragma once
// Broken Oath Plus: game tunables kept in static memory and found from the code: the Settler
// Wagon refresh price, the Guardian Rivenstone chance and the spin skill area cap.
// Game thread only.
#include <string>

namespace tunes {
void Tick(bool freeRefresh);  // applies (true) or restores (false)
void TickRivenstone(float mult);  // Guardian Rivenstone chance x mult (1 = restore)
void TickSpin(bool uncapped);       // spin skills drawn at their full area
void RestoreAll();
bool Found();
std::string Status();
std::string RivenStatus();
std::string SpinStatus();
}  // namespace tunes
