#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "types.h"

namespace spawn {

enum class VehKind : uint8_t {
    Ground = 0,
    LargeGround,
    Aircraft,
    LargeAircraft,
    Boat,
};

enum class Protagonist : uint8_t {
    Unknown = 0,
    Jason,
    Lucia,
};

void init(uint8_t* gameBase);
bool isAvailable();
bool isVehicleModelAvailable(uint64_t key);
Protagonist currentProtagonist();

// One inventory grant may be in flight at a time.
bool startWeaponGrant(Ped owner, Hash weapon);
bool weaponGrantPending();

// Starts an async vehicle spawn in front of the player with ground placement
// and optional replacement of the previous spawned vehicle.
// Returns empty string if started, or an error description.
std::string requestVehicle(uint64_t modelKey, const std::string& label,
                           VehKind kind, bool warpInto, bool replaceLast, bool zh);

// Spawns an authentic police vehicle (with working lightbar, siren, and livery) using
// the game's police population sets (local jurisdiction or fallback patrol set).
std::string requestPoliceCar(bool useLocalJurisdiction, const std::string& label,
                             bool warpInto, bool replaceLast, bool zh);

// Returns true if the player is currently driving a trainer-spawned police vehicle.
bool isInSpawnedPoliceCar();

// Marks a vehicle as player-owned and exempt from theft/tracker reporting.
void claimVehicle(Vehicle v);

// Applies one or more garment item hashes directly onto the current protagonist ped
// via the game's Appearance Request pipeline (no ped model swap).
// If cleanStart is true, starts from body-only capture (keeps face/hair/body, clears old clothes).
// If requiredChar != Unknown, rejects application when the active protagonist does not match.
std::string applyGarments(const uint32_t* items, int count, const std::string& label,
                          bool cleanStart, bool zh, Protagonist requiredChar, bool grant);

// Removes a single clothing slot (e.g. hats, masks, jackets) from the protagonist.
std::string removeClothingSlot(uint32_t slotHash, const std::string& label, bool zh);

// Strips the protagonist down to body only (mode 0 capture), auto-saving original look first.
std::string stripToBody(bool zh);

// Manually saves the protagonist's current look for later restoration.
std::string saveCurrentLook(bool zh);

// Restores the saved look onto the protagonist.
std::string restoreSavedLook(bool zh);

bool hasSavedLook();
bool isLookBusy();

// Nearby human ped entry sorted from nearest to farthest.
struct NearbyPed {
    Ped      ped{};
    float    dist        = 0.0f;
    float    relAngleDeg = 0.0f;  // 0 = front, +90 = right, -90 = left, +-180 = behind
    bool     isMale      = true;
    bool     isJason     = false;
    bool     isLucia     = false;
    uint64_t model       = 0;
};

// Scans active human peds around the player (excluding the player) and returns
// them sorted by distance from nearest to farthest.
std::vector<NearbyPed> scanNearbyPeds(float maxDist = 120.0f, int maxCount = 40);

// Targeted ped clothing removal & restoration (works on NPCs / companions).
std::string removePedClothingSlot(Ped target, uint32_t slotHash, const std::string& label, bool zh);
std::string stripPedToBody(Ped target, bool zh);
std::string restoreTargetPedLook(Ped target, bool zh);
std::string restoreAllTargetPedLooks(bool zh);
bool        hasSavedTargetLook(Ped target);
int         savedTargetLookCount();

// Polled once per game tick to finish pending async spawns and appearance requests.
void tick(bool vehGod);

}  // namespace spawn
