#pragma once
#include <cstdint>
#include <string>

namespace spawn {

void init(uint8_t* gameBase);
bool isAvailable();

// Starts an async vehicle spawn in front of the player.
// Returns empty string if started, or an error description.
std::string requestVehicle(uint64_t modelKey, const std::string& label, bool warpInto);

// Polled once per game tick to finish pending async vehicle spawns.
void tick();

}  // namespace spawn
