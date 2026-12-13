#pragma once
#include <cstdint>
#include <string>

namespace progress {

// Character indices matching GTA VI protagonist keys.
constexpr int kCharLucia = 0;
constexpr int kCharJason = 1;

// Fitness / Wellbeing attribute indices (0..3).
constexpr int kAttrHealth  = 0;  // Max Health / Physique
constexpr int kAttrStamina = 1;  // Max Stamina / Cardio
constexpr int kAttrMelee   = 2;  // Max Melee Stamina / Strength
constexpr int kAttrFocus   = 3;  // Max Focus

void init(uint8_t* gameBase);
void tick();

// Fitness / Attributes (0..100)
bool isFitnessAvailable();
int  getFitnessRank(int character, int attrIdx);  // returns 0..100, or -1 if unavailable
std::string setFitnessRank(int character, int attrIdx, int rank, bool zh);
std::string setAllFitnessRanks(int character, const int ranks[4], bool zh);

// Criminal Profile (levels 0..3: 0=Professional, 1=Hardened, 2=Violent, 3=Psycho)
bool isCriminalProfileAvailable();
int  getCriminalProfileLevel(int character);  // returns 0..3, or -1 if unavailable
std::string setCriminalProfileLevel(int character, int targetLevel, bool zh);

// Relationship / Intimacy (0..100)
bool  isRelationshipAvailable();
float getRelationshipPoints();  // returns 0..100, or -1 if unavailable
std::string setRelationshipPoints(int points, bool zh);

// Weapon Spawner & Ammo
bool isWeaponSpawnerAvailable();
bool ownsWeapon(uint32_t weaponHash);
std::string requestWeapon(uint32_t weaponHash, uint32_t ammoQty, const std::string& label,
                          bool autoEquip, bool zh);
std::string refillCurrentWeaponAmmo(bool zh);

// Wardrobe / Permanent Clothing Ownership
struct WardrobeGrantResult {
    int granted      = 0;
    int alreadyOwned = 0;
    int unsupported  = 0;
};
bool isWardrobeGrantAvailable();
WardrobeGrantResult grantWardrobeGarments(const uint32_t* items, int count);

}  // namespace progress
