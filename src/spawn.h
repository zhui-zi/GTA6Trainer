#pragma once
#include <cstdint>
#include <string>

namespace spawn {

enum class VehKind : uint8_t {
    Ground = 0,
    LargeGround,
    Aircraft,
    LargeAircraft,
    Boat,
};

void init(uint8_t* gameBase);
bool isAvailable();

// Starts an async vehicle spawn in front of the player with ground placement
// and optional replacement of the previous spawned vehicle.
// Returns empty string if started, or an error description.
std::string requestVehicle(uint64_t modelKey, const std::string& label,
                           VehKind kind, bool warpInto, bool replaceLast, bool vehGod);

// Starts an async ped spawn and switches the player into that ped (for outfits/uniforms).
// Returns empty string if started, or an error description.
std::string requestPedSwitch(uint64_t modelKey, const std::string& label, bool zh);

// Restores the player's parked original character.
// Returns empty string on success, or an error description.
std::string restoreOwnPed(bool zh);

bool isChangedPed();

// Polled once per game tick to finish pending async spawns and settle protection.
void tick(bool vehGod);

}  // namespace spawn
