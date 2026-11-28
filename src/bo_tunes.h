#pragma once
// Broken Oath Plus: the Settler Wagon refresh price (two static floats found from the code).
// Game thread only.
#include <string>

namespace tunes {
void Tick(bool freeRefresh);  // applies (true) or restores (false)
void RestoreAll();
bool Found();
std::string Status();
}  // namespace tunes
