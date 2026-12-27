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
// Check immediately after a call when zero is also a valid result.
bool      lastNativeSucceeded();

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
inline Hash   VI_GET_PLAYER_CHARACTER_HASH(int index) { return core::invoke<Hash>(0x6BB683FC651CCE47ull, index); }
inline BOOL   IS_PLAYER_SWITCH_IN_PROGRESS() { return core::invoke<BOOL>(0xAD6886E212DF34E0ull); }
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
inline BOOL    IS_ENTITY_DEAD(Entity e) { return core::invoke<BOOL>(0x18AFB44582A4E077ull, e); }
inline BOOL    IS_ENTITY_IN_AIR(Entity e) { return core::invoke<BOOL>(0xB68DFF497791C813ull, e); }
inline Vector3 GET_ENTITY_ROTATION(Entity e, int order) { return core::invoke<Vector3>(0x3CD34B701F635079ull, e, order); }
inline void    SET_ENTITY_ROTATION(Entity e, Vector3 rotation, int order, BOOL checkDead) { core::invoke<void>(0x0121BBE16337CEB2ull, e, rotation, order, checkDead); }
inline void    SET_ENTITY_VELOCITY(Entity e, Vector3 vel) { core::invoke<void>(0x91692E90E3664484ull, e, vel); }
inline Vector3 GET_ENTITY_FORWARD_VECTOR(Entity e) { return core::invoke<Vector3>(0xA44F6468DBED263Full, e); }
inline BOOL    IS_ENTITY_IN_WATER(Entity e) { return core::invoke<BOOL>(0x53BB98DC221A3EDAull, e); }
inline Vector3 GET_ENTITY_SPEED_VECTOR(Entity e, BOOL local) { return core::invoke<Vector3>(0x95BE623A0D24F67Eull, e, local); }
inline void    APPLY_LOCAL_FORCE(Entity e, Vector3 force) { core::invoke<void>(0xCCC0F63B0EA170A2ull, e, 1, force, Vector3{}, 0, TRUE, TRUE, TRUE, FALSE, TRUE); }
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
inline void  SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(Entity p, BOOL toggle) { core::invoke<void>(0x16F545DA2066C11Aull, p, toggle); }
inline void  SET_RAGDOLL_BLOCKING_FLAGS(Entity p, int flags) { core::invoke<void>(0x988D727BD996A138ull, p, flags); }
inline void  CLEAR_RAGDOLL_BLOCKING_FLAGS(Entity p, Hash flags) { core::invoke<void>(0x302FF5B42792EFE0ull, p, flags); }
inline BOOL  IS_PED_IN_PARACHUTE_FREE_FALL(Entity p) { return core::invoke<BOOL>(0xF0E3EDFF82317425ull, p); }
inline BOOL  IS_PED_GETTING_UP(Entity p) { return core::invoke<BOOL>(0x0D0FF113D58B1E2Aull, p); }
inline BOOL  IS_PED_DIVING(Entity p) { return core::invoke<BOOL>(0x901064EEAAD847DBull, p); }
inline BOOL  IS_PED_DEAD_OR_DYING(Entity p, BOOL p1) { return core::invoke<BOOL>(0x7736AFC7CCE82124ull, p, p1); }
inline BOOL  IS_PED_ON_FOOT(Entity p) { return core::invoke<BOOL>(0x4C80A64DFE011982ull, p); }
inline BOOL  IS_PED_WALKING(Entity p) { return core::invoke<BOOL>(0xD464F8E521B3E7B4ull, p); }
inline BOOL  IS_PED_RUNNING(Entity p) { return core::invoke<BOOL>(0xE890D75D3AD79003ull, p); }
inline BOOL  IS_PED_SPRINTING(Entity p) { return core::invoke<BOOL>(0xD3F03E97A81BA832ull, p); }
inline BOOL  IS_PED_FALLING(Entity p) { return core::invoke<BOOL>(0x0E3B205C046D5EFDull, p); }
inline BOOL  IS_PED_RAGDOLL(Entity p) { return core::invoke<BOOL>(0xA7E3A4AAB81B1688ull, p); }
inline BOOL  IS_PED_SWIMMING(Entity p) { return core::invoke<BOOL>(0xED6A4B3D621CD89Cull, p); }
inline BOOL  IS_PED_CLIMBING(Entity p) { return core::invoke<BOOL>(0xB74019DCAC1734B0ull, p); }
inline BOOL  IS_PED_VAULTING(Entity p) { return core::invoke<BOOL>(0x0A8CF4A1EE838F2Eull, p); }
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
inline int  GET_MAX_WANTED_LEVEL() { return core::invoke<int>(0x1D4867B52FB3052Eull); }
inline void SET_MAX_WANTED_SCORE(int score) { core::invoke<void>(0xEA51341D15921F32ull, score); }
inline void BLOCK_AMBIENT_REACTIONS_THIS_FRAME() { core::invoke<void>(0xBB7A09AC66EE0B5Dull, TRUE); }
inline void SUPPRESS_SHOCKING_EVENTS_THIS_FRAME() { core::invoke<void>(0xB1B1B1967B66B052ull); }
inline void SET_MAX_WANTED_LEVEL(int maxLevel) { core::invoke<void>(0x11DC91E6D75B42D3ull, maxLevel); }
inline void SET_POLICE_IGNORE_PLAYER(Entity p, BOOL toggle) { core::invoke<void>(0x3CDC5451252F7504ull, p, toggle); }
inline void SET_EVERYONE_IGNORE_PLAYER(Entity p, BOOL toggle) { core::invoke<void>(0x76DA47ADCB9CF589ull, p, toggle); }
inline void SET_DISABLE_PLAYER_WANTED_LEVEL(Entity p, BOOL toggle) { core::invoke<void>(0xC6E004E4798B2EC7ull, p, toggle); }
inline void SET_RELATIONSHIP_BETWEEN_GROUPS(int relationship, Hash group1, Hash group2) { core::invoke<void>(0xC8A5C85240DA1476ull, relationship, group1, group2); }

// Weapons / Combat
inline void SET_PED_INFINITE_AMMO_CLIP(Entity p, BOOL toggle) { core::invoke<void>(0x494358BE0455E1F9ull, p, toggle); }
inline void ADD_EXPLOSION(Vector3 pos, int type, float damageScale, BOOL audible, BOOL invisible, float camShake) { core::invoke<void>(0x6256DACF8290A709ull, pos, type, damageScale, audible, invisible, camShake); }
inline BOOL REFILL_AMMO_IN_CURRENT_PED_WEAPON(Entity p) { return core::invoke<BOOL>(0x543FAA0BF5D54848ull, p); }
inline BOOL IS_PED_CARRYING_WEAPON(Entity p, Hash weapon) { return core::invoke<BOOL>(0x2BD74AAD0D65E791ull, p, weapon); }
inline Hash GET_PED_AMMO_TYPE_FROM_WEAPON(Entity p, Hash weapon) { return core::invoke<Hash>(0xCD94608B80152C74ull, p, weapon); }
inline BOOL GET_MAX_AMMO(Entity p, int* out, Hash weapon) { return core::invoke<BOOL>(0x85DF36CC23E9EDD3ull, p, out, weapon); }
inline int  GET_PED_AMMO_BY_TYPE(Entity p, Hash type) { return core::invoke<int>(0xAA86B93EC62DDFCEull, p, type); }
inline void SET_PED_AMMO_BY_TYPE(Entity p, Hash type, int count) { core::invoke<void>(0xEE189281A02E1E0Full, p, type, count, 0); }
inline bool IS_WEAPON_VALID(Hash weapon) { return core::invoke<bool>(0xA30CCB4C6C838EE9ull, weapon); }
inline BOOL HAS_PED_GOT_WEAPON(Entity p, Hash weapon, int mode, BOOL p3) { return core::invoke<BOOL>(0x770BD74372134FD0ull, p, weapon, mode, p3); }
inline BOOL GET_CURRENT_PED_WEAPON(Entity p, Any outWeaponPtr, int p2, BOOL p3) { return core::invoke<BOOL>(0x465FE2ABC5781BB4ull, p, outWeaponPtr, p2, p3); }
inline void SET_CURRENT_PED_WEAPON(Entity p, Hash weapon, BOOL equipNow, int p3, BOOL p4, BOOL p5, int p6) { core::invoke<void>(0xAB6883F352096D4Dull, p, weapon, equipNow, p3, p4, p5, p6); }
inline void GIVE_WEAPON_COLLECTION_TO_PED(Entity p, Hash collection, Hash reason) { core::invoke<void>(0x338DA2FB7665FB50ull, p, collection, reason); }

// Fitness / Character Attributes, Criminal Profile & Relationship (build 1.0.2.1 verified IDs)
inline int   GET_ATTRIBUTE_RANK(Entity p, int attrIdx) { return core::invoke<int>(0xD6FBF21F5B371DC1ull, p, attrIdx); }
inline void  SET_ATTRIBUTE_BASE_RANK(Entity p, int attrIdx, int rank) { core::invoke<void>(0xA2B82B1AA25ED1FDull, p, attrIdx, rank); }
inline int   VI_GET_CHARACTER_ID(Hash character) { return core::invoke<int>(0x0CDE8ACB5D22736Dull, character); }
inline int   VI_GET_CHAR_ATTRIBUTE_RANK(int id, int attrIdx) { return core::invoke<int>(0x5BEA2E0B99571F5Aull, id, attrIdx); }
inline void  VI_SET_CHAR_ATTRIBUTE_RANK(int id, int attrIdx, int rank) { core::invoke<void>(0xC9441974E6FA0BD7ull, id, attrIdx, rank); }
inline BOOL  VI_STAT_ID_IS_VALID(Any statIdPtr) { return core::invoke<BOOL>(0xE368BC003B701E68ull, statIdPtr); }
inline BOOL  VI_STAT_ID_GET_INT(Any statIdPtr, Any outIntPtr) { return core::invoke<BOOL>(0x37FD10C1898043D5ull, statIdPtr, outIntPtr); }
inline BOOL  VI_STAT_ID_SET_INT(Any statIdPtr, int value) { return core::invoke<BOOL>(0x6A19A1115B220A20ull, statIdPtr, value); }
inline int   VI_GET_CRIMINAL_PROFILE_LEVEL(Hash charKey) { return core::invoke<int>(0x6FD083FFCF8D1155ull, charKey); }
inline int   VI_GET_CRIMINAL_PROFILE_STATE(Hash charKey) { return core::invoke<int>(0x8E7E5529D775CC9Full, charKey); }
inline void  VI_RESET_CRIMINAL_PROFILE_STATE(Hash charKey, int state) { core::invoke<void>(0xB99BA0E3611EFFBBull, charKey, state); }
inline void  VI_SET_CRIMINAL_PROFILE_SCORE(Hash charKey, float score) { core::invoke<void>(0x4FA3A918D3A62600ull, charKey, score); }
inline float VI_GET_RELATIONSHIP_POINTS() { return core::invoke<float>(0x90E741FD01D39097ull); }
inline void  VI_SET_RELATIONSHIP_POINTS(int points, uint32_t flags) { core::invoke<void>(0xE511D254B392363Dull, points, flags); }
inline void  VI_SET_RELATIONSHIP_GRADE(int grade) { core::invoke<void>(0x3F29BC097139E9E0ull, grade); }

// Vehicle
inline bool   IS_MODEL_A_VEHICLE(uint64_t key) { return core::invoke<bool>(0xD21824F5CAB09D98ull, key); }
inline bool   IS_MODEL_VALID(uint64_t key) { return core::invoke<bool>(0xF848F103C6D37271ull, key); }
inline void   REQUEST_MODEL(uint64_t key) { core::invoke<void>(0x9DB903CF05D701C5ull, key, FALSE); }
inline bool   HAS_MODEL_LOADED(uint64_t key) { return core::invoke<bool>(0x622A2E49ED7C4747ull, key); }
inline void   SET_MODEL_AS_NO_LONGER_NEEDED(uint64_t key) { core::invoke<void>(0xD742B065B5269106ull, key); }
inline Ped    GET_PED_IN_VEHICLE_SEAT(Vehicle v, int seat) { return core::invoke<Ped>(0x8F49AC9944BF22DDull, v, seat); }
inline int    GET_VEHICLE_NUMBER_OF_PASSENGERS(Vehicle v) { return core::invoke<int>(0x8832864DA60C0E9Aull, v); }
inline Entity GET_VEHICLE_PED_IS_USING(Entity p, BOOL p1) { return core::invoke<Entity>(0xE5D157829F6B52FEull, p, p1); }
inline void   SET_VEHICLE_FIXED(Entity v) { core::invoke<void>(0x562E51A9867EED7Dull, v); }
inline void   SET_VEHICLE_DIRT_LEVEL(Entity v, float dirt) { core::invoke<void>(0x116EA2F58A73CB9Full, v, dirt); }
inline void   REMOVE_DECALS_FROM_VEHICLE(Entity v) { core::invoke<void>(0x28D1EA2EEAD34512ull, v); }
inline float  VI_GET_INTERIOR_DIRT(Entity v) { return core::invoke<float>(0x5F025CB9FDEB6D7Dull, v); }
inline void   VI_SET_INTERIOR_DIRT(Entity v, float dirt) { core::invoke<void>(0x5575CDEB38C8B5A0ull, v, dirt); }
inline void   VI_CLEAR_VEHICLE_DIRT(Entity v) { core::invoke<void>(0x64F3F1110638A77Eull, v); }
inline void   SET_VEHICLE_WET_LEVEL(Entity v, float wet) { core::invoke<void>(0x9042E078A5544F60ull, v, wet); }
inline void   SET_VEHICLE_TYRES_CAN_BURST(Entity v, BOOL toggle) { core::invoke<void>(0xCAEF901A142F5B16ull, v, toggle); }
inline void   SET_VEHICLE_FORWARD_SPEED(Entity v, float speed, BOOL p2) { core::invoke<void>(0x60ED09180606D50Bull, v, speed, p2); }
inline BOOL   SET_VEHICLE_ON_GROUND_PROPERLY(Entity v, BOOL p1, int p2, BOOL p3) { return core::invoke<BOOL>(0xFE1F80AD8D9CCCDAull, v, p1, p2, p3); }
inline void   SET_VEHICLE_ENGINE_ON(Entity v, BOOL value, BOOL instantly, BOOL noAutoTurnOn) { core::invoke<void>(0x3465D18749B305EBull, v, value, instantly, noAutoTurnOn); }
inline void   SET_VEHICLE_ENGINE_HEALTH(Entity v, float health) { core::invoke<void>(0x74B9AB107423A466ull, v, health); }
inline void   SET_VEHICLE_BODY_HEALTH(Entity v, float health) { core::invoke<void>(0x0D73985FAA33551Bull, v, health); }
inline void   SET_VEHICLE_PETROL_TANK_HEALTH(Entity v, float health) { core::invoke<void>(0x1C4136B3954D6E71ull, v, health); }
inline void   SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(Entity v, BOOL toggle) { core::invoke<void>(0x17EEABE3B407ECE5ull, v, toggle); }
inline void   SET_VEHICLE_CAN_BREAK(Entity v, BOOL toggle) { core::invoke<void>(0x4B9B99EE3A1262A6ull, v, toggle); }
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
inline BOOL    GET_WATER_HEIGHT_NO_WAVES(Vector3 pos, float* height) { return core::invoke<BOOL>(0x5D9D3FC0230C96F5ull, pos, height); }
inline Vector3 GET_GAMEPLAY_CAM_ROT(int order) { return core::invoke<Vector3>(0xA7D6A859FDAD2D4Aull, order); }
inline Vector3 GET_GAMEPLAY_CAM_COORD() { return core::invoke<Vector3>(0xF467A691A6ACDFDFull); }

// World / Time / Weather
inline void SET_CLOCK_TIME(int h, int m, int s, BOOL p3) { core::invoke<void>(0x04D21127C5AD3A60ull, h, m, s, p3); }
inline int  GET_CLOCK_HOURS() { return core::invoke<int>(0x3D4E6E6637D30DF7ull); }
inline int  GET_CLOCK_MINUTES() { return core::invoke<int>(0x47DC2440B1E9DDCEull); }
inline int  GET_CLOCK_SECONDS() { return core::invoke<int>(0x9D4A0F7F49EFE541ull); }
inline void PAUSE_CLOCK(BOOL toggle, BOOL p1) { core::invoke<void>(0x6D40C881B2E5A6F3ull, toggle, p1); }
inline Hash GET_NEXT_WEATHER_TYPE_HASH_NAME() { return core::invoke<Hash>(0x09D5557CAEFDE2C9ull); }
inline Hash GET_PREV_WEATHER_TYPE_HASH_NAME() { return core::invoke<Hash>(0x4358CD16B414BD51ull); }
inline void SET_WEATHER_TYPE(Hash weather, BOOL persist) { core::invoke<void>(0x01F6A4A5A6E8B0E5ull, weather, TRUE, persist, FALSE, 0.0f, persist ? 2 : 0, FALSE); }
inline void CLEAR_OVERRIDE_WEATHER() { core::invoke<void>(0x9001C33C7F5C670Eull); }
inline void GET_FORCED_WEATHER(Hash* persistent, Hash* other) { core::invoke<void>(0x0A2C87B322A9F541ull, persistent, other); }
inline void SET_RANDOM_WEATHER_TYPE(BOOL p0, BOOL p1) { core::invoke<void>(0x1354C38D91A58041ull, p0, p1); }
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
inline BOOL INVENTORY_GET_GUID_FROM_ITEMID(int inv, const void* root, Hash item, Hash slot, void* guid) { return core::invoke<BOOL>(0xE7A37576779202C1ull, inv, root, item, slot, guid); }
inline BOOL INVENTORY_GET_INVENTORY_ITEM(int inv, const void* guid, void* data, BOOL equipped) { return core::invoke<BOOL>(0x3B546F7668FF1710ull, inv, guid, data, equipped); }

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
