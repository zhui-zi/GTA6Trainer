#pragma once
#include <cstdint>
#include <string>

namespace progress {

// Character indices matching GTA VI protagonist keys.
constexpr int kCharLucia = 0;
constexpr int kCharJason = 1;

// Fitness / Wellbeing attribute slots (0..4).
constexpr int kAttrMuscle  = 0;  // Muscle / Physique (ped attr #29, gym 'muscle')
constexpr int kAttrHealth  = 1;  // Max Health / Vitality (ped attr #30)
constexpr int kAttrStamina = 2;  // Max Stamina / Cardio (ped attr #31, gym 'cardio')
constexpr int kAttrMelee   = 3;  // Max Melee Stamina / Strength (ped attr #32)
constexpr int kAttrFocus   = 4;  // Max Focus (ped attr #33, gym 'focus')
constexpr int kAttrCount   = 5;

struct FitnessInfo {
    int rank    = -1;  // current rank (base + bonus), or -1 if unavailable
    int maxRank = -1;  // table max rank, or -1 if unavailable
    int pct     = -1;  // 0..100 normalized percentage, or -1 if unavailable
};

void init(uint8_t* gameBase);
void tick();

// Fitness / Attributes (0..100%)
bool        isFitnessAvailable();
FitnessInfo getFitnessInfo(int character, int attrSlot);
int         getFitnessRank(int character, int attrSlot);  // returns 0..100 pct, or -1 if unavailable
std::string setFitnessRank(int character, int attrSlot, int pct, bool zh);
std::string setAllFitnessRanks(int character, const int pcts[kAttrCount], bool zh);

// The four score bands and the Irredeemable condition.
constexpr int kIrredeemable = 4;
constexpr int kProfileCount = kIrredeemable + 1;
bool isCriminalProfileAvailable();
int  getCriminalProfileLevel(int character);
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
std::string refillCarriedAmmo(bool zh);

// Wardrobe / Permanent Clothing Ownership
struct WardrobeGrantResult {
    int submitted    = 0;
    int pending      = 0;
    int alreadyOwned = 0;
    int unsupported  = 0;
};
bool isWardrobeGrantAvailable();
WardrobeGrantResult grantWardrobeGarments(const uint32_t* items, int count);

}  // namespace progress
