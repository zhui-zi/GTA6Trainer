#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>
#include "types.h"

namespace core {
void      nativeInit(uint64_t id);
void      nativePush64(uint64_t cell);
uint64_t* nativeCall();
bool      nativeExists(uint64_t id);

template <typename T>
inline void pushArg(const T& v) {
    static_assert(sizeof(T) <= 16, "Native argument exceeds 2 cells");
    if constexpr (std::is_same_v<T, bool>) {
        nativePush64(v ? 1ull : 0ull);
    } else if constexpr (sizeof(T) <= 8) {
        uint64_t c = 0;
        std::memcpy(&c, &v, sizeof(T));
        nativePush64(c);
    } else {
        uint64_t c[2] = {0, 0};
        std::memcpy(c, &v, sizeof(T));
        nativePush64(c[0]);
        nativePush64(c[1]);
    }
}

template <typename R, typename... Args>
inline R invoke(uint64_t id, Args... args) {
    nativeInit(id);
    (pushArg(args), ...);
    uint64_t* ret = nativeCall();
    if constexpr (!std::is_void_v<R>) {
        R out{};
        if constexpr (std::is_same_v<R, bool>) {
            out = (ret[0] & 0xFF) != 0;
        } else {
            std::memcpy(static_cast<void*>(&out), ret, sizeof(R));
        }
        return out;
    }
}
}  // namespace core

// Verified GTA VI (build 1.0.2.1 / PE timestamp 1794606036) native wrappers.
namespace N {

// Core / Player
inline Entity PLAYER_PED_ID() { return core::invoke<Entity>(0x6471F11FF69D8A77ull); }
inline int    GET_PLAYER_INDEX() { return core::invoke<int>(0x26A8372BB81C7A4Full); }
inline int    GET_FRAME_COUNT() { return core::invoke<int>(0x030EFF3E882056A7ull); }
inline int    GET_ID_OF_THIS_THREAD() { return core::invoke<int>(0x9410969FAAADA3CBull); }
inline float  GET_FRAME_TIME() { return core::invoke<float>(0xEB31C3C7A18DFDD6ull); }

// Entity
inline void    SET_ENTITY_INVINCIBLE(Entity e, BOOL toggle) { core::invoke<void>(0x3BD903475A3C78C9ull, e, toggle); }
inline void    SET_ENTITY_HEALTH(Entity e, int health, Entity instigator, BOOL p3, BOOL p4) { core::invoke<void>(0x742054EA53D89812ull, e, health, instigator, p3, p4); }
inline int     GET_ENTITY_HEALTH(Entity e) { return core::invoke<int>(0x158C3F087DC97878ull, e); }
inline int     GET_ENTITY_MAX_HEALTH(Entity e, BOOL p1) { return core::invoke<int>(0x92E8F3C3EA28A89Full, e, p1); }
inline void    SET_ENTITY_VISIBLE(Entity e, BOOL toggle) { core::invoke<void>(0x37B27ED0E86B4B03ull, e, toggle); }
inline void    SET_ENTITY_PROOFS(Entity e, int mask, BOOL toggle) { core::invoke<void>(0x9076F4470511F663ull, e, mask, toggle); }
inline void    FREEZE_ENTITY_POSITION(Entity e, BOOL toggle) { core::invoke<void>(0x294E68AB82610485ull, e, toggle); }
inline void    SET_ENTITY_COLLISION(Entity e, BOOL toggle, BOOL keepPhysics, BOOL p3) { core::invoke<void>(0xF6BAC47309907DF6ull, e, toggle, keepPhysics, p3); }
inline Vector3 GET_ENTITY_COORDS(Entity e, BOOL alive) { return core::invoke<Vector3>(0x6C660BB25792A0F9ull, e, alive); }
inline void    SET_ENTITY_COORDS(Entity e, Vector3 pos, BOOL xAxis, BOOL yAxis, BOOL zAxis, BOOL clearArea, float heading) { core::invoke<void>(0xF9F5FD94F97BC258ull, e, pos, xAxis, yAxis, zAxis, clearArea, heading); }
inline float   GET_ENTITY_HEADING(Entity e) { return core::invoke<float>(0x91D0AAF83DCF226Aull, e); }
inline void    SET_ENTITY_HEADING(Entity e, float heading) { core::invoke<void>(0xBA3B9AE430D463F9ull, e, heading); }
inline float   GET_ENTITY_SPEED(Entity e) { return core::invoke<float>(0x5ACC207E04945AEFull, e); }
inline Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity e, Vector3 offset) { return core::invoke<Vector3>(0x4F1ED7B7E7660CD7ull, e, offset); }
inline BOOL    HAS_COLLISION_LOADED_AROUND_ENTITY(Entity e) { return core::invoke<BOOL>(0xAD4630A3414E9FF6ull, e); }
inline BOOL    DOES_ENTITY_EXIST(Entity e) { return core::invoke<BOOL>(0xD1F0E9882BD42914ull, e); }
inline BOOL    IS_ENTITY_A_PED(Entity e) { return core::invoke<BOOL>(0xD225B15A307E896Eull, e); }
inline uint64_t GET_ENTITY_MODEL(Entity e) { return core::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e); }
inline void    SET_ENTITY_AS_MISSION_ENTITY(Entity e, BOOL p1, BOOL p2) { core::invoke<void>(0xF7D1A79123E63D77ull, e, p1, p2); }
inline void    DELETE_ENTITY(Any entityPtr) { core::invoke<void>(0x42E65B68B32C7387ull, entityPtr); }
inline void    DELETE_VEHICLE(Any vehPtr) { core::invoke<void>(0x73B58F071DF56F62ull, vehPtr); }
inline void    DELETE_PED(Any pedPtr) { core::invoke<void>(0x066C9A3A33F10EBFull, pedPtr); }
inline BOOL    CHANGE_PLAYER_PED(int playerIdx, Entity ped, BOOL p2, BOOL p3, BOOL p4) { return core::invoke<BOOL>(0x0AB768C90340657Cull, playerIdx, ped, p2, p3, p4); }

// Ped / Player
inline void  VI_SET_PED_VITAL(Entity p, float val, int idx) { core::invoke<void>(0xC3357AF4A6E5DEC9ull, p, val, idx); }
inline float VI_GET_PED_VITAL_MAX(Entity p, int idx) { return core::invoke<float>(0x9B2B5774602469A3ull, p, idx); }
inline void  SET_PED_CAN_RAGDOLL(Entity p, BOOL toggle) { core::invoke<void>(0xA95AB1D54ED7C88Full, p, toggle); }
inline void  SET_PED_MOVE_RATE_OVERRIDE(Entity p, float rate) { core::invoke<void>(0x5AF5C62EF7A407F0ull, p, rate); }
inline void  SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(Entity p, int state) { core::invoke<void>(0xE4B883B7859ACA96ull, p, state); }
inline void  CLEAR_PED_TASKS_IMMEDIATELY(Entity p, BOOL p1, BOOL p2) { core::invoke<void>(0x834CDF67555CB075ull, p, p1, p2); }
inline BOOL  IS_PED_SHOOTING(Entity p) { return core::invoke<BOOL>(0x32F80E5ECB9E97D7ull, p); }
inline BOOL  IS_PED_JUMPING(Entity p) { return core::invoke<BOOL>(0xFF5F4068312543A6ull, p); }
inline BOOL  IS_PED_MALE(Entity p) { return core::invoke<BOOL>(0x8B7745B99260A055ull, p); }
inline BOOL  IS_PED_HUMAN(Entity p) { return core::invoke<BOOL>(0x566D8862467FF9E2ull, p); }
inline BOOL  GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(int playerIdx, Any outEntityPtr) { return core::invoke<BOOL>(0xF47CF152597E83EEull, playerIdx, outEntityPtr); }
inline BOOL  GET_PLAYER_TARGET_ENTITY(int playerIdx, Any outEntityPtr) { return core::invoke<BOOL>(0x6637598F5199C222ull, playerIdx, outEntityPtr); }

// Wanted / Police
inline void CLEAR_PLAYER_WANTED_LEVEL(Entity p) { core::invoke<void>(0x6D738559B1B46693ull, p); }
inline void VI_RAISE_PLAYER_WANTED_LEVEL(Entity p, int level) { core::invoke<void>(0x88C97E5E37D82C5Full, p, level); }
inline int  GET_PLAYER_WANTED_LEVEL(Entity p) { return core::invoke<int>(0xF6740262543ACD06ull, p); }
inline void SET_MAX_WANTED_LEVEL(int maxLevel) { core::invoke<void>(0x11DC91E6D75B42D3ull, maxLevel); }
inline void SET_POLICE_IGNORE_PLAYER(Entity p, BOOL toggle) { core::invoke<void>(0x3CDC5451252F7504ull, p, toggle); }
inline void SET_EVERYONE_IGNORE_PLAYER(Entity p, BOOL toggle) { core::invoke<void>(0x76DA47ADCB9CF589ull, p, toggle); }
inline void SET_DISABLE_PLAYER_WANTED_LEVEL(Entity p, BOOL toggle) { core::invoke<void>(0xC6E004E4798B2EC7ull, p, toggle); }
inline void SET_RELATIONSHIP_BETWEEN_GROUPS(int relationship, Hash group1, Hash group2) { core::invoke<void>(0xC8A5C85240DA1476ull, relationship, group1, group2); }

// Weapons / Combat
inline void SET_PED_INFINITE_AMMO_CLIP(Entity p, BOOL toggle) { core::invoke<void>(0x494358BE0455E1F9ull, p, toggle); }
inline void ADD_EXPLOSION(Vector3 pos, int type, float damageScale, BOOL audible, BOOL invisible, float camShake) { core::invoke<void>(0x6256DACF8290A709ull, pos, type, damageScale, audible, invisible, camShake); }
inline BOOL REFILL_AMMO_IN_CURRENT_PED_WEAPON(Entity p) { return core::invoke<BOOL>(0x543FAA0BF5D54848ull, p); }
inline BOOL IS_WEAPON_VALID(Hash weapon) { return core::invoke<BOOL>(0xA30CCB4C6C838EE9ull, weapon); }
inline BOOL HAS_PED_GOT_WEAPON(Entity p, Hash weapon, int mode, BOOL p3) { return core::invoke<BOOL>(0x770BD74372134FD0ull, p, weapon, mode, p3); }
inline BOOL GET_CURRENT_PED_WEAPON(Entity p, Any outWeaponPtr, int p2, BOOL p3) { return core::invoke<BOOL>(0x465FE2ABC5781BB4ull, p, outWeaponPtr, p2, p3); }
inline void SET_CURRENT_PED_WEAPON(Entity p, Hash weapon, BOOL equipNow, int p3, BOOL p4, BOOL p5, int p6) { core::invoke<void>(0xAB6883F352096D4Dull, p, weapon, equipNow, p3, p4, p5, p6); }
inline void GIVE_WEAPON_COLLECTION_TO_PED(Entity p, Hash collection, Hash reason) { core::invoke<void>(0x338DA2FB7665FB50ull, p, collection, reason); }

// Fitness / Character Attributes, Criminal Profile & Relationship (build 1.0.2.1 verified IDs)
inline int   GET_ATTRIBUTE_RANK(Entity p, int attrIdx) { return core::invoke<int>(0xD6FBF21F5B371DC1ull, p, attrIdx); }
inline void  SET_ATTRIBUTE_BASE_RANK(Entity p, int attrIdx, int rank) { core::invoke<void>(0xA2B82B1AA25ED1FDull, p, attrIdx, rank); }
inline void  VI_SET_CHAR_ATTRIBUTE_RANK(Hash charKey, int attrIdx, int rank) { core::invoke<void>(0xC9441974E6FA0BD7ull, charKey, attrIdx, rank); }
inline BOOL  VI_STAT_ID_GET_INT(Any statIdPtr, Any outIntPtr) { return core::invoke<BOOL>(0x37FD10C1898043D5ull, statIdPtr, outIntPtr); }
inline BOOL  VI_STAT_ID_SET_INT(Any statIdPtr, int value) { return core::invoke<BOOL>(0x6A19A1115B220A20ull, statIdPtr, value); }
inline int   VI_GET_CRIMINAL_PROFILE_LEVEL(Hash charKey) { return core::invoke<int>(0x6FD083FFCF8D1155ull, charKey); }
inline int   VI_GET_CRIMINAL_PROFILE_STATE(Hash charKey) { return core::invoke<int>(0x8E7E5529D775CC9Full, charKey); }
inline void  VI_RESET_CRIMINAL_PROFILE_STATE(Hash charKey, int state) { core::invoke<void>(0xB99BA0E3611EFFBBull, charKey, state); }
inline void  VI_TRIGGER_CRIMINAL_PROFILE_EVENT(Hash charKey, Hash action, Vector3 pos) { core::invoke<void>(0x708516B9C4A33070ull, charKey, action, pos); }
inline void  VI_SET_CRIMINAL_PROFILE_SCORE(Hash charKey, float score) { core::invoke<void>(0x4FA3A918D3A62600ull, charKey, score); }
inline float VI_GET_RELATIONSHIP_POINTS() { return core::invoke<float>(0x90E741FD01D39097ull); }
inline void  VI_SET_RELATIONSHIP_POINTS(int points, uint32_t flags) { core::invoke<void>(0xE511D254B392363Dull, points, flags); }
inline void  VI_SET_RELATIONSHIP_GRADE(int grade) { core::invoke<void>(0x3F29BC097139E9E0ull, grade); }

// Vehicle
inline Entity GET_VEHICLE_PED_IS_USING(Entity p, BOOL p1) { return core::invoke<Entity>(0xE5D157829F6B52FEull, p, p1); }
inline void   SET_VEHICLE_FIXED(Entity v) { core::invoke<void>(0x562E51A9867EED7Dull, v); }
inline void   SET_VEHICLE_DIRT_LEVEL(Entity v, float dirt) { core::invoke<void>(0x116EA2F58A73CB9Full, v, dirt); }
inline void   SET_VEHICLE_TYRES_CAN_BURST(Entity v, BOOL toggle) { core::invoke<void>(0xCAEF901A142F5B16ull, v, toggle); }
inline void   SET_VEHICLE_FORWARD_SPEED(Entity v, float speed, BOOL p2) { core::invoke<void>(0x60ED09180606D50Bull, v, speed, p2); }
inline BOOL   SET_VEHICLE_ON_GROUND_PROPERLY(Entity v, BOOL p1, int p2, BOOL p3) { return core::invoke<BOOL>(0xFE1F80AD8D9CCCDAull, v, p1, p2, p3); }
inline void   SET_VEHICLE_ENGINE_ON(Entity v, BOOL value, BOOL instantly, BOOL noAutoTurnOn) { core::invoke<void>(0x3465D18749B305EBull, v, value, instantly, noAutoTurnOn); }
inline void   SET_VEHICLE_ENGINE_HEALTH(Entity v, float health) { core::invoke<void>(0x74B9AB107423A466ull, v, health); }
inline void   SET_VEHICLE_BODY_HEALTH(Entity v, float health) { core::invoke<void>(0x0D73985FAA33551Bull, v, health); }
inline void   SET_VEHICLE_PETROL_TANK_HEALTH(Entity v, float health) { core::invoke<void>(0x1C4136B3954D6E71ull, v, health); }
inline void   SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(Entity v, BOOL toggle) { core::invoke<void>(0x17EEABE3B407ECE5ull, v, toggle); }
inline void   SET_VEHICLE_CHEAT_POWER_INCREASE(Entity v, float mult) { core::invoke<void>(0xAD41E5E73182066Bull, v, mult); }
inline void   SET_VEHICLE_DOORS_LOCKED(Entity v, int status) { core::invoke<void>(0xF8A2AA2669087595ull, v, status); }
inline void   SET_VEHICLE_ENGINE_CAN_DEGRADE(Entity v, BOOL toggle) { core::invoke<void>(0x58E3D977B71B3EC8ull, v, toggle); }
inline void   SET_DISABLE_VEHICLE_ENGINE_FIRES(Entity v, BOOL toggle) { core::invoke<void>(0xD4F946A12EB911A0ull, v, toggle); }
inline void   SET_PED_INTO_VEHICLE(Entity p, Entity v, int seat) { core::invoke<void>(0x61E3F9C208A4F29Dull, p, v, seat); }
inline void   SET_VEHICLE_IS_STOLEN(Entity v, BOOL stolen) { core::invoke<void>(0x200DA36593CD037Eull, v, stolen); }
inline void   SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(Entity v, BOOL owned) { core::invoke<void>(0x12C6863A44A5C057ull, v, owned); }
inline void   SET_VEHICLE_INFLUENCES_WANTED_LEVEL(Entity v, BOOL toggle) { core::invoke<void>(0x02AFE25D3E7BD0BFull, v, toggle); }
inline void   SET_VEHICLE_NEEDS_TO_BE_HOTWIRED(Entity v, BOOL toggle) { core::invoke<void>(0xEF7185CF3B34C7C6ull, v, toggle); }
inline void   VI_SET_ENTITY_CAN_BE_STOLEN(Entity e, BOOL canBeStolen) { core::invoke<void>(0x61DEA2C9752A9062ull, e, canBeStolen); }
inline void   SET_SIREN_WITH_NO_DRIVER(Entity v, BOOL toggle) { core::invoke<void>(0x4691430DE010F97Cull, v, toggle); }
inline void   SET_VEHICLE_HAS_MUTED_SIRENS(Entity v, BOOL toggle) { core::invoke<void>(0xA8F21F3C1960BF50ull, v, toggle); }
inline void   SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON(Entity v, BOOL toggle) { core::invoke<void>(0x313396396BBC68B5ull, v, toggle); }

// Police Vehicle Population Sets (build 1.0.2.1 verified IDs)
inline uint32_t GET_PED_JURISDICTION(Entity p) { return core::invoke<uint32_t>(0xDF23DD34C99FFEF8ull, p); }
inline uint32_t GET_JURISDICTION_VEHICLE_SET(uint32_t jur, uint32_t role) { return core::invoke<uint32_t>(0x285428D440A82814ull, jur, role); }
inline void     RESOLVE_VEHICLE_POP_SET(uint32_t popSet, Any outModelPtr, Any outEntryPtr) { core::invoke<void>(0x132937CB80C520A3ull, popSet, outModelPtr, outEntryPtr); }

// Map / Teleport / Camera
inline BOOL    IS_WAYPOINT_ACTIVE() { return core::invoke<BOOL>(0x3954A11BDFD4E440ull); }
inline Vector3 GET_WAYPOINT_COORDS() { return core::invoke<Vector3>(0x3C0878C4D64CF2F8ull); }
inline BOOL    GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(Vector3 pos, Any outZPtr, Any outNormalPtr) { return core::invoke<BOOL>(0x9CE61954D5D63565ull, pos, outZPtr, outNormalPtr); }
inline void    REQUEST_COLLISION_AT_COORD(Vector3 pos) { core::invoke<void>(0x9D5FCC36F5C8DF0Eull, pos); }
inline Vector3 GET_GAMEPLAY_CAM_COORD() { return core::invoke<Vector3>(0xF467A691A6ACDFDFull); }

// World / Time / Weather
inline void SET_CLOCK_TIME(int h, int m, int s, BOOL p3) { core::invoke<void>(0x04D21127C5AD3A60ull, h, m, s, p3); }
inline int  GET_CLOCK_HOURS() { return core::invoke<int>(0x3D4E6E6637D30DF7ull); }
inline int  GET_CLOCK_MINUTES() { return core::invoke<int>(0x47DC2440B1E9DDCEull); }
inline int  GET_CLOCK_SECONDS() { return core::invoke<int>(0x9D4A0F7F49EFE541ull); }
inline void PAUSE_CLOCK(BOOL toggle, BOOL p1) { core::invoke<void>(0x6D40C881B2E5A6F3ull, toggle, p1); }
inline void SET_WEATHER_TYPE(Hash weatherHash, BOOL p1, BOOL p2, BOOL p3, float p4, BOOL p5, BOOL p6) { core::invoke<void>(0x01F6A4A5A6E8B0E5ull, weatherHash, p1, p2, p3, p4, p5, p6); }
inline void CLEAR_WEATHER_TYPE_PERSIST() { core::invoke<void>(0xECE1B51627A201A3ull); }
inline void SET_TIME_SCALE(float scale) { core::invoke<void>(0xAF7AB7A9697D509Full, scale); }
inline void SET_GRAVITY_LEVEL(int level) { core::invoke<void>(0x469B4D7149A5CD26ull, level); }
inline void CLEAR_AREA(Vector3 pos, float radius, int flags) { core::invoke<void>(0x15882A4EC477D569ull, pos, radius, flags); }
inline void SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(float mult) { core::invoke<void>(0x20E10293D13ADD21ull, mult); }
inline void SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(float mult) { core::invoke<void>(0x5E3FC76785AA9EBCull, mult); }
inline void SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float mult) { core::invoke<void>(0x03D84ECC9F9C8B14ull, mult); }
inline void SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float mult) { core::invoke<void>(0x6F1E15F3E06E2BBBull, mult); }
inline void SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float mult) { core::invoke<void>(0xC729E2B501205689ull, mult); }
inline void SET_ALL_RANDOM_PEDS_FLEE_THIS_FRAME(Entity p) { core::invoke<void>(0xD0E214F52A3E6759ull, p); }

// Inventory / Cash
inline int INVENTORY_GET_INVENTORY_ID_FROM_PED(Entity p) { return core::invoke<int>(0x5C09919CEC2DCB5Dull, p); }
inline int INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(int inv, Hash item, BOOL p2) { return core::invoke<int>(0x0368842118780FA2ull, inv, item, p2); }

// Appearance / Protagonist Clothing (build 1.0.2.1 verified IDs)
inline uint32_t CREATE_APPEARANCE_REQUEST() { return core::invoke<uint32_t>(0xF3C87E2F9F2FF6B1ull); }
inline BOOL     CAPTURE_PED_LOOK_BODY(Entity p, uint32_t req) { return core::invoke<BOOL>(0xC4A66B60B1AB2291ull, p, req); }
inline BOOL     CAPTURE_PED_LOOK_FULL(Entity p, uint32_t req) { return core::invoke<BOOL>(0xB50C7619AE6B8700ull, p, req); }
inline uint32_t GET_GARMENT_VARIANT_FOR_PED(Entity p, uint32_t item) { return core::invoke<uint32_t>(0x8822848B713C385Eull, p, item); }
inline BOOL     ADD_LOOK_ITEM(uint32_t req, uint64_t packedItemAndVariant) { return core::invoke<BOOL>(0x702229C7017811F7ull, req, packedItemAndVariant); }
inline BOOL     REMOVE_LOOK_SLOT(uint32_t req, uint32_t slotHash) { return core::invoke<BOOL>(0xE046A2B252AF148Full, req, slotHash); }
inline BOOL     SETTLE_LOOK_REQUEST(uint32_t req, uint64_t key, Entity p, int p3) { return core::invoke<BOOL>(0x445E49C55E96BD9Eull, req, key, p, p3); }
inline void     RELEASE_APPEARANCE_REQUEST(uint32_t req) { core::invoke<void>(0x8D7FC24751107432ull, req); }

}  // namespace N
