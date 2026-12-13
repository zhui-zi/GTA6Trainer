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

// Applies one or more garment item hashes directly onto the current protagonist ped
// via the game's Appearance Request pipeline (no ped model swap).
// If cleanStart is true, starts from body-only capture (keeps face/hair/body, clears old clothes).
std::string applyGarments(const uint32_t* items, int count, const std::string& label,
                          bool cleanStart, bool zh);

// Removes a single clothing slot (e.g. hats, masks, jackets) from the protagonist.
std::string removeClothingSlot(uint32_t slotHash, const std::string& label, bool zh);

// Strips the protagonist down to body only (mode 0 capture), auto-saving original look first.
std::string stripToBody(bool zh);

// Manually saves the protagonist's current look for later restoration.
std::string saveCurrentLook(bool zh);

// Restores the saved look onto the protagonist.
std::string restoreSavedLook(bool zh);

bool hasSavedLook();

// Polled once per game tick to finish pending async spawns and appearance requests.
void tick(bool vehGod);

}  // namespace spawn
