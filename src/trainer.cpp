#include "trainer.h"
#include "cash.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"
#include "outfits.h"
#include "progress.h"
#include "spawn.h"
#include "types.h"
#include "vehicles.h"
#include "weapons.h"

#include <windows.h>
#include <xinput.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace trainer {

namespace {

struct Landmark {
    const char* zh;
    const char* en;
    float x, y, z;
};

// Verified GTA VI build 1.0.2.1 Leonida / Vice City coordinates
constexpr Landmark kLandmarks[] = {
    {"罪恶都市市中心 (Downtown)",        "Vice City Downtown",        -510.0f,  -458.5f,   4.54f},
    {"罪恶都市国际机场 (VCIA)",          "Vice City Airport (VCIA)", -3764.1f,  -421.5f,   9.27f},
    {"市中心高空观景点",                 "Downtown Sky View",            4.3f,  -949.5f, 188.34f},
    {"海滨特技点 (Ocean Beach)",         "Ocean Beach Stunt",         1897.7f, -1475.6f,  11.84f},
    {"城市广场 (Boobie Time)",           "Boobie Time Plaza",         -679.3f,  1225.5f,   4.20f},
    {"北城商业区 (Amateur Hour)",        "North Commercial",          1455.6f,  1746.8f,   7.44f},
    {"东岸高地 (AudaCity East)",         "East Coast Heights",        1833.0f,   787.1f,  26.65f},
    {"北城高地 (AudaCity North)",        "North Heights",             1154.5f,  1912.1f,  26.89f},
    {"西郊公路 (Ambulance Chaser)",      "West Suburbs",             -5058.8f,  3654.2f,  36.00f},
    {"西海岸山丘 (Breakfast Run)",       "West Coast Hills",         -5366.9f,  3480.4f,  66.80f},
    {"最西海湾 (Afternoon Delight)",     "Far West Bay",             -6361.1f,  3588.8f,   7.72f},
    {"北部旷野 (Bad Driver)",            "Northern Wilds",           -1106.4f,  6478.7f,  31.39f},
};

struct WeatherPreset {
    const char* id;
    const char* zh;
    const char* en;
};

constexpr WeatherPreset kWeathers[] = {
    {"sunny",                   "晴朗",     "Sunny"},
    {"am_clear",                "晴空万里", "Clear"},
    {"highpressure",            "高压晴天", "High Pressure"},
    {"am_mixed",                "多云",     "Partly Cloudy"},
    {"fog",                     "薄雾",     "Light Fog"},
    {"am_fog",                  "大雾",     "Heavy Fog"},
    {"am_heavyrain",            "暴雨",     "Heavy Rain"},
    {"am_thunder_storm",        "雷暴",     "Thunderstorm"},
    {"am_thunder_lightning_au", "闪电风暴", "Lightning Storm"},
    {"am_tropical_storm",       "热带风暴", "Tropical Storm"},
    {"hurricane",               "飓风",     "Hurricane"},
};

constexpr float kMoveRates[]  = {1.0f, 1.4f, 1.8f, 2.3f, 3.0f};
constexpr float kVehPowers[]  = {1.0f, 2.0f, 4.0f, 8.0f, 16.0f};
constexpr float kTimeScales[] = {0.25f, 0.5f, 1.0f, 1.5f, 2.0f};

struct SavedPos {
    bool  valid = false;
    float x = 0, y = 0, z = 0;
};

struct State {
    bool  zh             = true;
    bool  godMode        = false;
    bool  neverWanted    = false;
    bool  policeIgnore   = false;
    bool  everyoneIgnore = false;
    bool  invisible      = false;
    bool  noRagdoll      = false;
    bool  noclip         = false;
    bool  autoRefillCash = false;
    int   moveRateIdx    = 0;
    int   gravityLevel   = 0;

    bool  infAmmo        = false;
    bool  explosiveAmmo  = false;
    bool  pedsFlee       = false;

    bool  vehGod             = false;
    bool  seatbelt           = false;
    bool  warpIntoVeh        = true;
    bool  replaceLastVeh     = true;
    bool  policeCarNoWanted  = true;
    int   vehPowerIdx        = 0;

    bool  policeDuty         = false;
    int   dutyUniformIdx     = 0;
    bool  sirenNoDriver      = false;
    bool  sirenMuted         = false;
    bool  forceSirenTraffic  = false;

    bool  pauseClock     = false;
    int   weatherIdx     = 0;
    int   timeScaleIdx   = 2;  // 1.0x
    bool  noTraffic      = false;
    bool  noPeds         = false;

    int   progCharIdx    = progress::kCharJason;  // 0=Lucia, 1=Jason
    int   fitnessRanks[2][4] = {{100, 100, 100, 100}, {100, 100, 100, 100}};
    int   crimTarget[2]  = {0, 0};
    int   relTarget      = 100;

    SavedPos slots[3];
} g_st;

// Deferred safe teleport state
struct TeleportTask {
    bool      active = false;
    Vector3   dest{};
    std::string label;
    ULONGLONG deadline = 0;
} g_tp;

enum class Page {
    Main,
    Player,
    Progress,
    Weapons,
    SpawnWeapCats,
    SpawnWeapList,
    Vehicle,
    SpawnVehCats,
    SpawnVehList,
    OutfitCats,
    OutfitPresets,
    OutfitPieces,
    OutfitRemove,
    PoliceDuty,
    Teleport,
    Landmarks,
    World,
    Settings
};

bool  g_menuOpen   = false;
bool  g_welcomed   = false;
Page  g_page         = Page::Main;
int   g_vehCatIdx    = 0;
int   g_weapCatIdx   = 0;
int   g_outfitCatIdx = 0;
int   g_sel          = 0;
int   g_scroll     = 0;
bool  g_wasNoclip         = false;
bool  g_wasInvis          = false;
bool  g_wasGod            = false;
bool  g_wasPoliceNoWanted = false;

constexpr int kMaxVisibleRows = 11;

const char* L(const char* zh, const char* en) {
    return g_st.zh ? zh : en;
}

std::wstring configPath() {
    return core::dataDir() + L"\\config.ini";
}

void saveConfig(bool showToast = false) {
    std::ofstream f(configPath().c_str(), std::ios::out | std::ios::trunc);
    if (!f) return;
    f << "zh=" << (g_st.zh ? 1 : 0) << "\n";
    f << "godMode=" << (g_st.godMode ? 1 : 0) << "\n";
    f << "neverWanted=" << (g_st.neverWanted ? 1 : 0) << "\n";
    f << "policeIgnore=" << (g_st.policeIgnore ? 1 : 0) << "\n";
    f << "everyoneIgnore=" << (g_st.everyoneIgnore ? 1 : 0) << "\n";
    f << "noRagdoll=" << (g_st.noRagdoll ? 1 : 0) << "\n";
    f << "autoRefillCash=" << (g_st.autoRefillCash ? 1 : 0) << "\n";
    f << "moveRateIdx=" << g_st.moveRateIdx << "\n";
    f << "gravityLevel=" << g_st.gravityLevel << "\n";
    f << "infAmmo=" << (g_st.infAmmo ? 1 : 0) << "\n";
    f << "explosiveAmmo=" << (g_st.explosiveAmmo ? 1 : 0) << "\n";
    f << "pedsFlee=" << (g_st.pedsFlee ? 1 : 0) << "\n";
    f << "vehGod=" << (g_st.vehGod ? 1 : 0) << "\n";
    f << "seatbelt=" << (g_st.seatbelt ? 1 : 0) << "\n";
    f << "warpIntoVeh=" << (g_st.warpIntoVeh ? 1 : 0) << "\n";
    f << "replaceLastVeh=" << (g_st.replaceLastVeh ? 1 : 0) << "\n";
    f << "policeCarNoWanted=" << (g_st.policeCarNoWanted ? 1 : 0) << "\n";
    f << "vehPowerIdx=" << g_st.vehPowerIdx << "\n";
    f << "noTraffic=" << (g_st.noTraffic ? 1 : 0) << "\n";
    f << "noPeds=" << (g_st.noPeds ? 1 : 0) << "\n";
    f << "dutyUniformIdx=" << g_st.dutyUniformIdx << "\n";
    f << "sirenNoDriver=" << (g_st.sirenNoDriver ? 1 : 0) << "\n";
    f << "sirenMuted=" << (g_st.sirenMuted ? 1 : 0) << "\n";
    f << "forceSirenTraffic=" << (g_st.forceSirenTraffic ? 1 : 0) << "\n";
    for (int i = 0; i < 3; ++i) {
        if (g_st.slots[i].valid) {
            f << "slot" << i << "=" << g_st.slots[i].x << " " << g_st.slots[i].y << " " << g_st.slots[i].z << "\n";
        }
    }
    if (showToast) overlay::toast(L("配置已保存", "Configuration saved"));
}

void loadConfig() {
    std::ifstream f(configPath().c_str());
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        if (k == "zh") g_st.zh = (v != "0");
        else if (k == "godMode") g_st.godMode = (v == "1");
        else if (k == "neverWanted") g_st.neverWanted = (v == "1");
        else if (k == "policeIgnore") g_st.policeIgnore = (v == "1");
        else if (k == "everyoneIgnore") g_st.everyoneIgnore = (v == "1");
        else if (k == "noRagdoll") g_st.noRagdoll = (v == "1");
        else if (k == "autoRefillCash") g_st.autoRefillCash = (v == "1");
        else if (k == "moveRateIdx") g_st.moveRateIdx = std::clamp(std::atoi(v.c_str()), 0, 4);
        else if (k == "gravityLevel") g_st.gravityLevel = std::clamp(std::atoi(v.c_str()), 0, 3);
        else if (k == "infAmmo") g_st.infAmmo = (v == "1");
        else if (k == "explosiveAmmo") g_st.explosiveAmmo = (v == "1");
        else if (k == "pedsFlee") g_st.pedsFlee = (v == "1");
        else if (k == "vehGod") g_st.vehGod = (v == "1");
        else if (k == "seatbelt") g_st.seatbelt = (v == "1");
        else if (k == "warpIntoVeh") g_st.warpIntoVeh = (v != "0");
        else if (k == "replaceLastVeh") g_st.replaceLastVeh = (v != "0");
        else if (k == "policeCarNoWanted") g_st.policeCarNoWanted = (v != "0");
        else if (k == "vehPowerIdx") g_st.vehPowerIdx = std::clamp(std::atoi(v.c_str()), 0, 4);
        else if (k == "noTraffic") g_st.noTraffic = (v == "1");
        else if (k == "noPeds") g_st.noPeds = (v == "1");
        else if (k == "dutyUniformIdx") g_st.dutyUniformIdx = std::clamp(std::atoi(v.c_str()), 0, 4);
        else if (k == "sirenNoDriver") g_st.sirenNoDriver = (v == "1");
        else if (k == "sirenMuted") g_st.sirenMuted = (v == "1");
        else if (k == "forceSirenTraffic") g_st.forceSirenTraffic = (v == "1");
        else if (k.rfind("slot", 0) == 0 && k.size() == 5) {
            int idx = k[4] - '0';
            if (idx >= 0 && idx < 3) {
                float x = 0, y = 0, z = 0;
                if (sscanf(v.c_str(), "%f %f %f", &x, &y, &z) == 3) {
                    g_st.slots[idx] = {true, x, y, z};
                }
            }
        }
    }
}

Entity currentMover() {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return p;
    Vehicle v = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    return v.valid() ? v : p;
}

void teleportRaw(Entity e, Vector3 pos) {
    if (!e.valid()) return;
    N::SET_ENTITY_COORDS(e, pos, FALSE, FALSE, FALSE, FALSE, -1.0f);
}

bool probeGroundZ(Vector3 pos, float* outZ) {
    static constexpr float kHeights[] = {100.f, 200.f, 350.f, 500.f, 700.f, 50.f, 20.f};
    for (float h : kHeights) {
        Vector3 probe{pos.x, pos.y, h, 0.0f};
        float foundZ = 0.0f;
        Vector3 normal{};
        if (N::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe, reinterpret_cast<Any>(&foundZ), reinterpret_cast<Any>(&normal))) {
            if (std::isfinite(foundZ) && foundZ > -50.0f) {
                *outZ = foundZ;
                return true;
            }
        }
    }
    return false;
}

void startSafeTeleport(Vector3 dest, const std::string& label) {
    g_tp.active   = true;
    g_tp.dest     = dest;
    g_tp.label    = label;
    g_tp.deadline = GetTickCount64() + 6000;
    float holdZ   = (dest.z > 5.0f) ? dest.z : 120.0f;
    teleportRaw(currentMover(), Vector3{dest.x, dest.y, holdZ, 0.0f});
    N::REQUEST_COLLISION_AT_COORD(Vector3{dest.x, dest.y, holdZ, 0.0f});
    overlay::toast(std::string(L("正在传送: ", "Teleporting: ")) + label);
}

void tickTeleport() {
    if (!g_tp.active) return;
    Entity e = currentMover();
    if (!e.valid()) { g_tp.active = false; return; }
    float holdZ = (g_tp.dest.z > 5.0f) ? g_tp.dest.z : 120.0f;
    N::REQUEST_COLLISION_AT_COORD(Vector3{g_tp.dest.x, g_tp.dest.y, holdZ, 0.0f});
    float gz = 0.0f;
    if (N::HAS_COLLISION_LOADED_AROUND_ENTITY(e) && probeGroundZ(g_tp.dest, &gz)) {
        teleportRaw(e, Vector3{g_tp.dest.x, g_tp.dest.y, gz + 1.0f, 0.0f});
        g_tp.active = false;
        overlay::toast(std::string(L("已到达: ", "Arrived: ")) + g_tp.label);
        return;
    }
    if (GetTickCount64() >= g_tp.deadline) {
        if (g_tp.dest.z > 1.0f) {
            teleportRaw(e, Vector3{g_tp.dest.x, g_tp.dest.y, g_tp.dest.z + 1.0f, 0.0f});
        }
        g_tp.active = false;
        overlay::toast(std::string(L("传送完成: ", "Teleported: ")) + g_tp.label);
    }
}

ULONGLONG g_lastAutoCashMs = 0;

void doAddCash() {
    int64_t before = cash::getCash();
    std::string err = cash::addStoryCash();
    if (!err.empty()) {
        overlay::toast(std::string(L("现金修改失败: ", "Cash failed: ")) + err);
        return;
    }
    int64_t after = cash::getCash();
    char buf[96];
    if (before >= 0 && after >= 0) {
        snprintf(buf, sizeof(buf), "%s$%lld -> $%lld", L("现金已增加: ", "Cash added: "),
                 static_cast<long long>(before), static_cast<long long>(after));
    } else {
        snprintf(buf, sizeof(buf), "%s", L("已触发故事模式现金秘籍 (+$250,000 / 满上限)", "Story cash cheat triggered"));
    }
    overlay::toast(buf);
}

void healPlayer() {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return;
    int maxHp = N::GET_ENTITY_MAX_HEALTH(p, FALSE);
    if (maxHp <= 0) maxHp = 200;
    N::SET_ENTITY_HEALTH(p, maxHp, Entity{}, FALSE, FALSE);
    for (int i = 0; i < 6; ++i) {
        float vmax = N::VI_GET_PED_VITAL_MAX(p, i);
        if (vmax > 0.0f) N::VI_SET_PED_VITAL(p, vmax, i);
    }
    overlay::toast(L("已补满生命与全部状态", "Health & vitals refilled"));
}

void repairVehicle() {
    Ped p = N::PLAYER_PED_ID();
    Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
    if (!v.valid()) {
        overlay::toast(L("当前未乘坐载具", "Not in a vehicle"));
        return;
    }
    N::SET_VEHICLE_FIXED(v);
    N::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
    N::SET_VEHICLE_ENGINE_HEALTH(v, 1000.0f);
    N::SET_VEHICLE_BODY_HEALTH(v, 1000.0f);
    N::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.0f);
    N::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
    overlay::toast(L("载具已修复并清洗", "Vehicle repaired & cleaned"));
}

void boostVehicle() {
    Ped p = N::PLAYER_PED_ID();
    Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
    if (!v.valid()) {
        overlay::toast(L("当前未乘坐载具", "Not in a vehicle"));
        return;
    }
    float cur = N::GET_ENTITY_SPEED(v);
    N::SET_VEHICLE_FORWARD_SPEED(v, std::max(cur + 28.0f, 55.0f), FALSE);
    overlay::toast(L("氮气推进!", "Nitro Boost!"));
}

constexpr Hash kGroupCop    = 0xA49E591Cu;
constexpr Hash kGroupPlayer = 0x6F0783F5u;
constexpr int  kRelRespect  = 1;
constexpr int  kRelNeutral  = 3;

// Maps dutyUniformIdx (0..4) to kPresetCat0 indices:
// 0: VCPD Slim Patrol, 1: Highway Trooper, 2: Tactical Duty Officer, 3: SWAT, 4: Undercover Detective
constexpr int kDutyUniformMap[] = {0, 1, 2, 3, 7};

void equipDutyUniform() {
    int idx = kDutyUniformMap[std::clamp(g_st.dutyUniformIdx, 0, 4)];
    const auto& set = kPresetCat0[idx];
    std::string label = L(set.zh, set.en);
    std::string err = spawn::applyGarments(set.items, set.count, label, true, g_st.zh);
    if (!err.empty()) overlay::toast(err);
}

void setPoliceDuty(bool on) {
    g_st.policeDuty = on;
    Ped p = N::PLAYER_PED_ID();
    if (on) {
        N::SET_RELATIONSHIP_BETWEEN_GROUPS(kRelRespect, kGroupCop, kGroupPlayer);
        N::SET_RELATIONSHIP_BETWEEN_GROUPS(kRelRespect, kGroupPlayer, kGroupCop);
        if (p.valid()) {
            N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
            N::SET_POLICE_IGNORE_PLAYER(p, TRUE);
            N::CLEAR_PLAYER_WANTED_LEVEL(p);
        }
        equipDutyUniform();
        spawn::requestPoliceCar(true, L("执勤警车", "Duty Police Car"),
                                g_st.warpIntoVeh, g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
        overlay::toast(L("已开启警察执勤：修身警服 + 真警车 + 全程免通缉", "Police Duty ON: Uniform + Cruiser + No Wanted"));
    } else {
        N::SET_RELATIONSHIP_BETWEEN_GROUPS(kRelNeutral, kGroupCop, kGroupPlayer);
        N::SET_RELATIONSHIP_BETWEEN_GROUPS(kRelNeutral, kGroupPlayer, kGroupCop);
        if (p.valid()) {
            if (!g_st.neverWanted) N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
            if (!g_st.policeIgnore) N::SET_POLICE_IGNORE_PLAYER(p, FALSE);
        }
        if (spawn::hasSavedLook()) {
            spawn::restoreSavedLook(g_st.zh);
        }
        overlay::toast(L("已结束警察执勤，恢复平民身份", "Police Duty OFF: Returned to civilian"));
    }
}

void applyWeather(int idx) {
    int count = static_cast<int>(sizeof(kWeathers) / sizeof(kWeathers[0]));
    if (idx < 0) idx = count - 1;
    if (idx >= count) idx = 0;
    g_st.weatherIdx = idx;
    N::SET_WEATHER_TYPE(joaat(kWeathers[idx].id), TRUE, FALSE, TRUE, 0.0f, FALSE, FALSE);
    overlay::toast(std::string(L("天气已切换: ", "Weather: ")) + L(kWeathers[idx].zh, kWeathers[idx].en));
}

void tickNoclip() {
    Entity e = currentMover();
    if (!e.valid()) return;
    N::FREEZE_ENTITY_POSITION(e, TRUE);
    N::SET_ENTITY_COLLISION(e, FALSE, FALSE, FALSE);
    Vector3 pos = N::GET_ENTITY_COORDS(e, FALSE);
    Vector3 cam = N::GET_GAMEPLAY_CAM_COORD();
    float dx = pos.x - cam.x;
    float dy = pos.y - cam.y;
    float dz = pos.z - cam.z;
    float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 0.01f) return;
    dx /= len; dy /= len; dz /= len;

    // Right vector (cross product of forward and up(0,0,1))
    float rx = dy;
    float ry = -dx;
    float rlen = std::sqrt(rx * rx + ry * ry);
    if (rlen > 0.001f) { rx /= rlen; ry /= rlen; }

    float dt = N::GET_FRAME_TIME();
    if (dt <= 0.0f || dt > 0.2f) dt = 0.016f;
    float speed = (core::keyDown(VK_SHIFT) ? 75.0f : 22.0f) * dt;

    float fwd   = (core::keyDown('W') ? 1.0f : 0.0f) - (core::keyDown('S') ? 1.0f : 0.0f);
    float right = (core::keyDown('D') ? 1.0f : 0.0f) - (core::keyDown('A') ? 1.0f : 0.0f);
    float up    = (core::keyDown(VK_SPACE) ? 1.0f : 0.0f) - (core::keyDown(VK_CONTROL) ? 1.0f : 0.0f);
    if (fwd == 0.0f && right == 0.0f && up == 0.0f) return;

    Vector3 next{
        pos.x + (dx * fwd + rx * right) * speed,
        pos.y + (dy * fwd + ry * right) * speed,
        pos.z + (dz * fwd + up) * speed,
        0.0f
    };
    teleportRaw(e, next);
}

void tickContinuousFeatures() {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return;

    if (g_st.godMode) {
        N::SET_ENTITY_INVINCIBLE(p, TRUE);
        g_wasGod = true;
    } else if (g_wasGod) {
        N::SET_ENTITY_INVINCIBLE(p, FALSE);
        g_wasGod = false;
    }

    if (g_st.neverWanted) {
        N::SET_MAX_WANTED_LEVEL(0);
        if (N::GET_PLAYER_WANTED_LEVEL(p) > 0) N::CLEAR_PLAYER_WANTED_LEVEL(p);
    }

    if (g_st.policeDuty || (g_st.policeCarNoWanted && spawn::isInSpawnedPoliceCar())) {
        N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
        N::SET_POLICE_IGNORE_PLAYER(p, TRUE);
        if (N::GET_PLAYER_WANTED_LEVEL(p) > 0) N::CLEAR_PLAYER_WANTED_LEVEL(p);
        g_wasPoliceNoWanted = true;
    } else if (g_wasPoliceNoWanted) {
        if (!g_st.neverWanted) N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
        if (!g_st.policeIgnore) N::SET_POLICE_IGNORE_PLAYER(p, FALSE);
        g_wasPoliceNoWanted = false;
    }

    if (g_st.policeIgnore)   N::SET_POLICE_IGNORE_PLAYER(p, TRUE);
    if (g_st.everyoneIgnore) N::SET_EVERYONE_IGNORE_PLAYER(p, TRUE);

    if (g_st.invisible) {
        N::SET_ENTITY_VISIBLE(p, FALSE);
        g_wasInvis = true;
    } else if (g_wasInvis) {
        N::SET_ENTITY_VISIBLE(p, TRUE);
        g_wasInvis = false;
    }

    if (g_st.noRagdoll) {
        N::SET_PED_CAN_RAGDOLL(p, FALSE);
    }

    if (g_st.moveRateIdx > 0) {
        N::SET_PED_MOVE_RATE_OVERRIDE(p, kMoveRates[g_st.moveRateIdx]);
    }

    if (g_st.noclip) {
        tickNoclip();
        g_wasNoclip = true;
    } else if (g_wasNoclip) {
        Entity e = currentMover();
        if (e.valid()) {
            N::FREEZE_ENTITY_POSITION(e, FALSE);
            N::SET_ENTITY_COLLISION(e, TRUE, TRUE, FALSE);
        }
        g_wasNoclip = false;
    }

    if (g_st.infAmmo) {
        N::SET_PED_INFINITE_AMMO_CLIP(p, TRUE);
    }

    if (g_st.explosiveAmmo && N::IS_PED_SHOOTING(p)) {
        Entity target{};
        int pidx = N::GET_PLAYER_INDEX();
        if (N::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(pidx, reinterpret_cast<Any>(&target)) && target.valid()) {
            Vector3 tc = N::GET_ENTITY_COORDS(target, FALSE);
            N::ADD_EXPLOSION(tc, 2, 1.0f, TRUE, FALSE, 0.35f);
        }
    }

    if (g_st.pedsFlee) {
        N::SET_ALL_RANDOM_PEDS_FLEE_THIS_FRAME(p);
    }

    if (g_st.seatbelt) {
        N::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, 1);
    }

    Vehicle v = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    if (v.valid()) {
        if (g_st.vehGod) {
            N::SET_ENTITY_INVINCIBLE(v, TRUE);
            N::SET_VEHICLE_TYRES_CAN_BURST(v, FALSE);
            N::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, FALSE);
            N::SET_VEHICLE_ENGINE_CAN_DEGRADE(v, FALSE);
            N::SET_DISABLE_VEHICLE_ENGINE_FIRES(v, TRUE);
        }
        if (g_st.vehPowerIdx > 0) {
            N::SET_VEHICLE_CHEAT_POWER_INCREASE(v, kVehPowers[g_st.vehPowerIdx]);
        }
        if (g_st.sirenNoDriver)     N::SET_SIREN_WITH_NO_DRIVER(v, TRUE);
        if (g_st.sirenMuted)        N::SET_VEHICLE_HAS_MUTED_SIRENS(v, TRUE);
        if (g_st.forceSirenTraffic) N::SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON(v, TRUE);
    }

    if (g_st.noTraffic) {
        N::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
    }
    if (g_st.noPeds) {
        N::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
    }

    if (g_st.autoRefillCash && cash::isAvailable()) {
        ULONGLONG now = GetTickCount64();
        if (now - g_lastAutoCashMs >= 3000) {
            int64_t cur = cash::getCash();
            if (cur >= 0 && cur < 15000) {
                g_lastAutoCashMs = now;
                cash::addStoryCash();
            }
        }
    }

    tickTeleport();
}

// ---------------------------------------------------------------------------
// Menu Model
// ---------------------------------------------------------------------------
enum class ItemKind { Action, Toggle, Choice, Submenu, Info };

struct MenuItem {
    std::string label;
    std::string value;
    ItemKind    kind = ItemKind::Action;
    bool        toggleState = false;
    std::function<void()>    onEnter;
    std::function<void(int)> onStep;
};

void openPage(Page p) {
    g_page   = p;
    g_sel    = 0;
    g_scroll = 0;
}

std::string pageTitle(Page p) {
    switch (p) {
        case Page::Main:          return L("主菜单", "Main Menu");
        case Page::Player:        return L("玩家选项", "Player");
        case Page::Progress:      return L("主角成长 — 健身 / 侧写 / 亲密度", "Fitness, Profile & Relationship");
        case Page::Weapons:       return L("武器与战斗", "Weapons & Combat");
        case Page::SpawnWeapCats: return L("刷出武器 — 选择分类 (106款)", "Spawn Weapon — Category (106)");
        case Page::SpawnWeapList: return L(kWeaponCategories[g_weapCatIdx].zh, kWeaponCategories[g_weapCatIdx].en);
        case Page::Vehicle:       return L("载具选项", "Vehicle");
        case Page::SpawnVehCats:  return L("刷出载具 — 选择分类", "Spawn Vehicle — Category");
        case Page::SpawnVehList:  return L(kVehCategories[g_vehCatIdx].zh, kVehCategories[g_vehCatIdx].en);
        case Page::OutfitCats:    return L("主角换装 — 70套穿搭与装备", "Protagonist Wardrobe (70 Sets)");
        case Page::OutfitPresets: return L(kOutfitPresetCategories[g_outfitCatIdx].zh, kOutfitPresetCategories[g_outfitCatIdx].en);
        case Page::OutfitPieces:  return L("单件警用与军旅装备", "Single Gear Pieces");
        case Page::OutfitRemove:  return L("脱下部位 / 清空服装", "Remove Clothing Slots");
        case Page::PoliceDuty:    return L("扮演警察 — 警察执勤模式", "Police Duty Roleplay");
        case Page::Teleport:      return L("传送功能", "Teleport");
        case Page::Landmarks:     return L("莱奥尼达热门地标", "Leonida Landmarks");
        case Page::World:         return L("世界与时间", "World & Time");
        case Page::Settings:      return L("系统与状态", "Settings & Info");
    }
    return "";
}

std::vector<MenuItem> buildItems(Page page) {
    std::vector<MenuItem> items;
    auto addSub = [&](const char* zh, const char* en, Page target) {
        items.push_back({L(zh, en), ">", ItemKind::Submenu, false, [=]() { openPage(target); }, nullptr});
    };
    auto addAct = [&](const char* zh, const char* en, std::function<void()> fn) {
        items.push_back({L(zh, en), "", ItemKind::Action, false, std::move(fn), nullptr});
    };
    auto addTog = [&](const char* zh, const char* en, bool& flag, std::function<void(bool)> onChanged = nullptr) {
        items.push_back({L(zh, en), flag ? L("开", "ON") : L("关", "OFF"), ItemKind::Toggle, flag,
                         [&flag, onChanged]() {
                             flag = !flag;
                             if (onChanged) onChanged(flag);
                             saveConfig(false);
                         },
                         [&flag, onChanged](int) {
                             flag = !flag;
                             if (onChanged) onChanged(flag);
                             saveConfig(false);
                         }});
    };
    auto addChoice = [&](const char* zh, const char* en, std::string val,
                         std::function<void(int)> step, std::function<void()> enter = nullptr) {
        items.push_back({L(zh, en), std::move(val), ItemKind::Choice, false,
                         enter ? std::move(enter) : [step]() { step(1); }, std::move(step)});
    };
    auto addInfo = [&](const char* zh, const char* en, std::string val) {
        items.push_back({L(zh, en), std::move(val), ItemKind::Info, false, nullptr, nullptr});
    };

    if (page == Page::Main) {
        addSub("玩家选项",                 "Player Options",            Page::Player);
        addSub("主角成长 (健身/侧写/亲密度)","Fitness / Profile / Rel.",  Page::Progress);
        {
            int64_t c = cash::getCash();
            char cbuf[48];
            if (c >= 0) snprintf(cbuf, sizeof(cbuf), "$%lld", static_cast<long long>(c));
            else snprintf(cbuf, sizeof(cbuf), "%s", L("+$250k", "+$250k"));
            items.push_back({L("增加现金 (补满随身现金)", "Add Cash (Refill Max)"), cbuf, ItemKind::Choice, false,
                             doAddCash, [](int) { doAddCash(); }});
        }
        addSub("武器与战斗 (含刷武器)",    "Weapons & Spawner (106)",   Page::Weapons);
        addSub("载具选项",                 "Vehicle Options",           Page::Vehicle);
        addSub("刷出载具 (273款)",         "Spawn Vehicle (273)",       Page::SpawnVehCats);
        addSub("扮演警察 / 执勤模式",      "Police Duty Roleplay",      Page::PoliceDuty);
        addSub("主角换装 (70套穿搭/装备)", "Protagonist Wardrobe (70)", Page::OutfitCats);
        addSub("传送功能",                 "Teleport",                  Page::Teleport);
        addSub("世界与时间",               "World & Time",              Page::World);
        addSub("系统与状态",               "Settings & Status",         Page::Settings);
    } else if (page == Page::Player) {
        addSub("主角成长 (健身/侧写/亲密度)", "Fitness / Profile / Rel.", Page::Progress);
        {
            int64_t c = cash::getCash();
            char cbuf[48];
            if (c >= 0) snprintf(cbuf, sizeof(cbuf), "$%lld", static_cast<long long>(c));
            else snprintf(cbuf, sizeof(cbuf), "%s", L("未读取", "N/A"));
            addInfo("当前随身现金", "Current Cash", cbuf);
        }
        addAct("增加现金 (+$250,000 / 满上限)", "Add Story Cash (Refill)", doAddCash);
        addTog("自动保持满现金 (<$15k自动补)", "Auto-Refill Cash (<$15k)", g_st.autoRefillCash);
        addTog("无敌模式", "God Mode", g_st.godMode, [](bool on) {
            if (!on) { Ped p = N::PLAYER_PED_ID(); if (p.valid()) N::SET_ENTITY_INVINCIBLE(p, FALSE); }
        });
        addAct("满血满状态", "Heal & Max Vitals", healPlayer);
        addTog("永不通缉", "Never Wanted", g_st.neverWanted, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            N::SET_MAX_WANTED_LEVEL(on ? 0 : 5);
            if (on && p.valid()) N::CLEAR_PLAYER_WANTED_LEVEL(p);
        });
        addAct("立即清除通缉", "Clear Wanted Level", []() {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::CLEAR_PLAYER_WANTED_LEVEL(p);
            overlay::toast(L("通缉已清除", "Wanted level cleared"));
        });
        {
            Ped p = N::PLAYER_PED_ID();
            int curW = p.valid() ? N::GET_PLAYER_WANTED_LEVEL(p) : 0;
            addChoice("通缉星级", "Wanted Level", std::to_string(curW) + " ★", [](int dir) {
                Ped pp = N::PLAYER_PED_ID();
                if (!pp.valid()) return;
                int w = std::clamp(N::GET_PLAYER_WANTED_LEVEL(pp) + dir, 0, 5);
                if (w == 0) {
                    N::CLEAR_PLAYER_WANTED_LEVEL(pp);
                } else {
                    g_st.neverWanted = false;
                    N::SET_MAX_WANTED_LEVEL(5);
                    N::CLEAR_PLAYER_WANTED_LEVEL(pp);
                    N::VI_RAISE_PLAYER_WANTED_LEVEL(pp, w);
                }
            });
        }
        addTog("警察无视玩家", "Police Ignore Player", g_st.policeIgnore, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_POLICE_IGNORE_PLAYER(p, on ? TRUE : FALSE);
        });
        addTog("全员无视玩家", "Everyone Ignore Player", g_st.everyoneIgnore, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_EVERYONE_IGNORE_PLAYER(p, on ? TRUE : FALSE);
        });
        addTog("隐身模式", "Invisible", g_st.invisible, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_ENTITY_VISIBLE(p, on ? FALSE : TRUE);
        });
        addTog("防摔倒 / 防布娃娃", "No Ragdoll", g_st.noRagdoll, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_PED_CAN_RAGDOLL(p, on ? FALSE : TRUE);
        });
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.1fx", kMoveRates[g_st.moveRateIdx]);
            addChoice("移动速度倍率", "Move Speed", buf, [](int dir) {
                int cnt = static_cast<int>(sizeof(kMoveRates) / sizeof(kMoveRates[0]));
                g_st.moveRateIdx = (g_st.moveRateIdx + dir + cnt) % cnt;
                Ped p = N::PLAYER_PED_ID();
                if (p.valid()) N::SET_PED_MOVE_RATE_OVERRIDE(p, kMoveRates[g_st.moveRateIdx]);
                saveConfig(false);
            });
        }
        addTog("自由穿墙飞行 (WASD/Space/Ctrl)", "Noclip (WASD/Space/Ctrl)", g_st.noclip);
        {
            static const char* kGravZh[] = {"正常", "低重力", "月球", "零重力"};
            static const char* kGravEn[] = {"Normal", "Low", "Moon", "Zero"};
            addChoice("重力等级", "Gravity Level", L(kGravZh[g_st.gravityLevel], kGravEn[g_st.gravityLevel]), [](int dir) {
                g_st.gravityLevel = (g_st.gravityLevel + dir + 4) % 4;
                N::SET_GRAVITY_LEVEL(g_st.gravityLevel);
                saveConfig(false);
            });
        }
    } else if (page == Page::Progress) {
        int ch = std::clamp(g_st.progCharIdx, 0, 1);
        const char* charLabelZh = (ch == progress::kCharJason) ? "杰森 (Jason)" : "露西亚 (Lucia)";
        const char* charLabelEn = (ch == progress::kCharJason) ? "Jason" : "Lucia";
        addChoice("目标主角 (切换角色)", "Target Protagonist", L(charLabelZh, charLabelEn),
                  [](int) { g_st.progCharIdx = (g_st.progCharIdx == 0) ? 1 : 0; });

        addAct("★ 一键健身四维全满 (100)", "★ Max All Fitness Stats (100)", [ch]() {
            int full[4] = {100, 100, 100, 100};
            for (int i = 0; i < 4; ++i) g_st.fitnessRanks[ch][i] = 100;
            std::string err = progress::setAllFitnessRanks(ch, full, g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已将该主角健身四维属性设为 100", "All 4 fitness ranks set to 100"));
        });

        static const char* kAttrZh[4] = {
            "健身 — 生命体质 (按Enter生效)",
            "健身 — 心肺体力 (按Enter生效)",
            "健身 — 力量近战 (按Enter生效)",
            "健身 — 专注能力 (按Enter生效)"
        };
        static const char* kAttrEn[4] = {
            "Fitness: Health (Enter to Apply)",
            "Fitness: Stamina (Enter to Apply)",
            "Fitness: Strength (Enter to Apply)",
            "Fitness: Focus (Enter to Apply)"
        };
        for (int a = 0; a < 4; ++a) {
            int val = g_st.fitnessRanks[ch][a];
            addChoice(kAttrZh[a], kAttrEn[a], std::to_string(val),
                      [ch, a](int dir) {
                          g_st.fitnessRanks[ch][a] = std::clamp(g_st.fitnessRanks[ch][a] + dir * 10, 0, 100);
                      },
                      [ch, a]() {
                          std::string err = progress::setFitnessRank(ch, a, g_st.fitnessRanks[ch][a], g_st.zh);
                          if (!err.empty()) overlay::toast(err);
                          else overlay::toast(std::string(L("健身属性已更新为: ", "Fitness rank updated: ")) +
                                              std::to_string(g_st.fitnessRanks[ch][a]));
                      });
        }
        addAct("应用以上四项健身属性", "Apply All 4 Fitness Ranks", [ch]() {
            std::string err = progress::setAllFitnessRanks(ch, g_st.fitnessRanks[ch], g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已同步全部健身属性", "All 4 fitness ranks applied"));
        });

        static const char* kCrimZh[4] = {"Lv.0 专业冷静", "Lv.1 老练冷酷", "Lv.2 暴力凶残", "Lv.3 疯批极恶"};
        static const char* kCrimEn[4] = {"Lv.0 Professional", "Lv.1 Hardened", "Lv.2 Violent", "Lv.3 Psycho"};
        {
            int curLv = progress::getCriminalProfileLevel(ch);
            std::string curStr = (curLv >= 0 && curLv <= 3) ? L(kCrimZh[curLv], kCrimEn[curLv]) : L("未读取", "N/A");
            addInfo("当前犯罪侧写等级", "Current Criminal Profile", curStr);
        }
        {
            int t = std::clamp(g_st.crimTarget[ch], 0, 3);
            addChoice("修改犯罪侧写 (按Enter应用)", "Set Criminal Profile (Enter)", L(kCrimZh[t], kCrimEn[t]),
                      [ch](int dir) { g_st.crimTarget[ch] = (g_st.crimTarget[ch] + dir + 4) % 4; },
                      [ch]() {
                          std::string err = progress::setCriminalProfileLevel(ch, g_st.crimTarget[ch], g_st.zh);
                          if (!err.empty()) overlay::toast(err);
                          else overlay::toast(L("正在切换犯罪侧写等级...", "Updating criminal profile..."));
                      });
        }

        {
            float curRel = progress::getRelationshipPoints();
            char rbuf[32];
            if (curRel >= 0.0f) snprintf(rbuf, sizeof(rbuf), "%.0f / 100", curRel);
            else snprintf(rbuf, sizeof(rbuf), "%s", L("未读取", "N/A"));
            addInfo("当前伴侣亲密度", "Current Relationship", rbuf);
        }
        addChoice("修改亲密度点数 (按Enter应用)", "Set Relationship (Enter)", std::to_string(g_st.relTarget),
                  [](int dir) { g_st.relTarget = std::clamp(g_st.relTarget + dir * 5, 0, 100); },
                  []() {
                      std::string err = progress::setRelationshipPoints(g_st.relTarget, g_st.zh);
                      if (!err.empty()) overlay::toast(err);
                      else overlay::toast(std::string(L("正在同步亲密度: ", "Syncing relationship: ")) +
                                          std::to_string(g_st.relTarget));
                  });
        addAct("★ 一键满亲密度 (100 / 最高等级)", "★ Max Relationship (100)", []() {
            g_st.relTarget = 100;
            std::string err = progress::setRelationshipPoints(100, g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在将亲密度设为满级 100...", "Setting relationship to 100..."));
        });
    } else if (page == Page::Weapons) {
        addSub("★ 刷出武器 (106款全武器库)", "★ Spawn Weapon (106 Catalog)", Page::SpawnWeapCats);
        addAct("★ 一键刷出特种作战满配武器", "★ Give Spec-Ops Tactical Loadout", []() {
            static constexpr struct { uint32_t hash; uint32_t ammo; const char* zh; const char* en; } kLoadout[] = {
                {0x5875B5DCu, 250, "克洛泽 K17 战术手枪",   "Klose K17"},
                {0x9B877501u, 400, "沃姆费尔 VF5 冲锋枪",   "Vom Feuer VF5"},
                {0x298D4E30u, 450, "公爵 556 战术突击步枪", "Duke 556"},
                {0x62315124u, 120, "科兹洛夫 KVGA-12 连喷", "Kozlov KVGA-12"},
                {0xF6F083A9u, 100, "费尔维尤 FF-50 反器材狙","Fairview FF-50"},
                {0x1FEF3CBDu,  20, "豪纳斯 H-AT 火箭筒",    "Hauners H-AT"},
                {0xC24E18BFu,  25, "破片手雷",              "Frag Grenade"},
                {0x4969611Cu,   1, "军用战术匕首",          "Combat Knife"},
            };
            std::string err;
            for (const auto& w : kLoadout) {
                err = progress::requestWeapon(w.hash, w.ammo, L(w.zh, w.en), false, g_st.zh);
                if (!err.empty()) break;
            }
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在依次刷出 8 件特种作战武器...", "Spawning 8 Spec-Ops tactical weapons..."));
        });
        addAct("补满当前武器弹药", "Refill Current Weapon Ammo", []() {
            std::string err = progress::refillCurrentWeaponAmmo(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("当前武器弹药已补满", "Current weapon ammo refilled"));
        });
        addTog("无限弹夹 (免换弹)", "Infinite Ammo Clip", g_st.infAmmo, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_PED_INFINITE_AMMO_CLIP(p, on ? TRUE : FALSE);
        });
        addTog("爆炸瞄准射击", "Explosive Aim Shots", g_st.explosiveAmmo);
        addTog("周围行人恐慌逃跑", "Nearby Peds Flee", g_st.pedsFlee);
        addAct("清除玩家动作卡死", "Clear Ped Tasks", []() {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
            overlay::toast(L("已重置玩家动作", "Ped tasks cleared"));
        });
    } else if (page == Page::SpawnWeapCats) {
        for (int i = 0; i < kWeaponCategoryCount; ++i) {
            const auto& cat = kWeaponCategories[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_weapCatIdx = i;
                openPage(Page::SpawnWeapList);
            }, nullptr});
        }
    } else if (page == Page::SpawnWeapList) {
        const auto& cat = kWeaponCategories[g_weapCatIdx];
        for (int i = 0; i < cat.count; ++i) {
            const auto& w = cat.weapons[i];
            std::string displayName = L(w.zh, w.en);
            bool owned = progress::ownsWeapon(w.hash);
            std::string badge = owned ? L("已持有/装备", "Owned") : L("刷出", "Spawn");
            items.push_back({displayName, badge, ItemKind::Action, false, [w, displayName]() {
                std::string err = progress::requestWeapon(w.hash, w.defaultAmmo, displayName, true, g_st.zh);
                if (!err.empty()) overlay::toast(err);
            }, nullptr});
        }
    } else if (page == Page::Vehicle) {
        addSub("刷出载具 (273款)", "Spawn Vehicle (273)", Page::SpawnVehCats);
        addTog("刷出后自动上车", "Warp Into Spawned Vehicle", g_st.warpIntoVeh);
        addTog("刷出时替换上一辆 (防重叠爆炸)", "Replace Previous Spawned Veh", g_st.replaceLastVeh);
        addTog("载具无敌 (防爆胎/不损)", "Vehicle God Mode", g_st.vehGod, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid() && !on) {
                N::SET_ENTITY_INVINCIBLE(v, FALSE);
                N::SET_VEHICLE_TYRES_CAN_BURST(v, TRUE);
                N::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, TRUE);
            }
        });
        addAct("修复并清洗当前载具", "Repair & Clean Vehicle", repairVehicle);
        addAct("瞬时氮气推进", "Instant Nitro Boost", boostVehicle);
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.0fx", kVehPowers[g_st.vehPowerIdx]);
            addChoice("引擎动力倍率", "Engine Power Multiplier", buf, [](int dir) {
                int cnt = static_cast<int>(sizeof(kVehPowers) / sizeof(kVehPowers[0]));
                g_st.vehPowerIdx = (g_st.vehPowerIdx + dir + cnt) % cnt;
                Ped p = N::PLAYER_PED_ID();
                Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
                if (v.valid()) N::SET_VEHICLE_CHEAT_POWER_INCREASE(v, kVehPowers[g_st.vehPowerIdx]);
                saveConfig(false);
            });
        }
        addTog("安全带 (防甩出车外)", "Seatbelt (No Eject)", g_st.seatbelt, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, on ? 1 : 0);
        });
        addAct("翻转回正载具", "Flip Vehicle Upright", []() {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) {
                N::SET_VEHICLE_ON_GROUND_PROPERLY(v, FALSE, 0, FALSE);
                overlay::toast(L("载具已回正", "Vehicle flipped upright"));
            } else {
                overlay::toast(L("当前未乘坐载具", "Not in a vehicle"));
            }
        });
        addAct("强制启动引擎", "Force Engine On", []() {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) {
                N::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
                overlay::toast(L("引擎已启动", "Engine started"));
            }
        });
        addAct("解锁车门", "Unlock Doors", []() {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) {
                N::SET_VEHICLE_DOORS_LOCKED(v, 1);
                overlay::toast(L("车门已解锁", "Doors unlocked"));
            }
        });
    } else if (page == Page::SpawnVehCats) {
        addAct("★ 刷出当前辖区真警车 (带警灯警笛)", "★ Spawn Local Police Cruiser", []() {
            std::string label = L("当前辖区警车", "Local Police Cruiser");
            std::string err = spawn::requestPoliceCar(true, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addAct("★ 刷出巡逻警车 (洛莱恩/蒙塔涅)", "★ Spawn Patrol Police Car", []() {
            std::string label = L("巡逻警车", "Patrol Police Car");
            std::string err = spawn::requestPoliceCar(false, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addTog("开警车不被通缉 (自动免通缉)", "No Wanted in Spawned Police Car", g_st.policeCarNoWanted);
        addTog("刷出后自动上车", "Warp Into Spawned Vehicle", g_st.warpIntoVeh);
        addTog("刷出时替换上一辆 (防重叠爆炸)", "Replace Previous Spawned Veh", g_st.replaceLastVeh);
        for (int i = 0; i < kVehCategoryCount; ++i) {
            const auto& cat = kVehCategories[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_vehCatIdx = i;
                openPage(Page::SpawnVehList);
            }, nullptr});
        }
    } else if (page == Page::SpawnVehList) {
        if (g_vehCatIdx == 11) {
            addAct("★ 当前辖区官方真警车 (带警灯警笛)", "★ Local Official Police Cruiser", []() {
                std::string label = L("当前辖区警车", "Local Police Cruiser");
                std::string err = spawn::requestPoliceCar(true, label, g_st.warpIntoVeh,
                                                          g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
                if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
                else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
            });
            addAct("★ 巡逻警车 (洛莱恩/蒙塔涅警车)", "★ Patrol Police Car", []() {
                std::string label = L("巡逻警车", "Patrol Police Car");
                std::string err = spawn::requestPoliceCar(false, label, g_st.warpIntoVeh,
                                                          g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
                if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
                else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
            });
        }
        const auto& cat = kVehCategories[g_vehCatIdx];
        for (int i = 0; i < cat.count; ++i) {
            const auto& m = cat.models[i];
            std::string displayName = L(m.zh, m.en);
            items.push_back({displayName, m.id, ItemKind::Action, false, [m, displayName]() {
                std::string err = spawn::requestVehicle(m.key, displayName, m.kind,
                                                        g_st.warpIntoVeh, g_st.replaceLastVeh, g_st.vehGod);
                if (!err.empty()) {
                    overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
                } else {
                    overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + displayName);
                }
            }, nullptr});
        }
    } else if (page == Page::OutfitCats) {
        addAct("恢复换装前穿搭", "Restore Original Outfit", []() {
            std::string err = spawn::restoreSavedLook(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在恢复原穿搭...", "Restoring original outfit..."));
        });
        addAct("手动保存当前穿搭", "Save Current Outfit", []() {
            std::string err = spawn::saveCurrentLook(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已保存当前穿搭", "Current outfit saved"));
        });
        for (int i = 0; i < kOutfitPresetCategoryCount; ++i) {
            const auto& cat = kOutfitPresetCategories[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_outfitCatIdx = i;
                openPage(Page::OutfitPresets);
            }, nullptr});
        }
        addSub("单件警用与军旅装备 (32件)", "Single Gear Pieces (32)", Page::OutfitPieces);
        addSub("脱下部位 / 清空服装", "Remove Clothing Slots", Page::OutfitRemove);
        addInfo("原穿搭备份", "Saved Look Backup",
                spawn::hasSavedLook() ? L("已备份", "Saved") : L("换装时自动备份", "Auto on first wear"));
    } else if (page == Page::OutfitPresets) {
        const auto& cat = kOutfitPresetCategories[g_outfitCatIdx];
        for (int i = 0; i < cat.count; ++i) {
            const auto& set = cat.presets[i];
            std::string label = L(set.zh, set.en);
            items.push_back({label, "", ItemKind::Action, false, [set, label]() {
                std::string err = spawn::applyGarments(set.items, set.count, label, true, g_st.zh);
                if (!err.empty()) overlay::toast(err);
                else overlay::toast(std::string(L("正在穿戴: ", "Equipping: ")) + label);
            }, nullptr});
        }
    } else if (page == Page::OutfitPieces) {
        for (int i = 0; i < kSinglePieceCount; ++i) {
            const auto& piece = kSinglePieces[i];
            std::string label = L(piece.zh, piece.en);
            items.push_back({label, "", ItemKind::Action, false, [piece, label]() {
                uint32_t item = piece.hash;
                std::string err = spawn::applyGarments(&item, 1, label, false, g_st.zh);
                if (!err.empty()) overlay::toast(err);
                else overlay::toast(std::string(L("正在穿戴: ", "Equipping: ")) + label);
            }, nullptr});
        }
    } else if (page == Page::OutfitRemove) {
        for (int i = 0; i < kRemovableSlotCount; ++i) {
            const auto& slot = kRemovableSlots[i];
            std::string label = L(slot.zh, slot.en);
            items.push_back({label, "", ItemKind::Action, false, [slot, label]() {
                std::string err = spawn::removeClothingSlot(slot.slotHash, label, g_st.zh);
                if (!err.empty()) overlay::toast(err);
                else overlay::toast(std::string(L("正在脱下: ", "Removing: ")) + label);
            }, nullptr});
        }
        addAct("清空全部服装 (仅留身体)", "Strip to Body Only", []() {
            std::string err = spawn::stripToBody(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在清空服装...", "Stripping clothing..."));
        });
    } else if (page == Page::PoliceDuty) {
        addTog("★ 警察执勤模式 (穿警服+刷警车+免通缉)", "★ Police Duty Mode (On/Off)", g_st.policeDuty,
               [](bool on) { setPoliceDuty(on); });
        {
            static const char* kDutyZh[] = {"VCPD修身巡警", "高速州警修身", "黑色战术警官", "SWAT重装特警", "便衣侦探"};
            static const char* kDutyEn[] = {"VCPD Slim", "Highway Trooper", "Tactical Cop", "SWAT Heavy", "Detective"};
            addChoice("执勤制服款式 (按Enter立即穿戴)", "Duty Uniform (Enter to Wear)",
                      L(kDutyZh[g_st.dutyUniformIdx], kDutyEn[g_st.dutyUniformIdx]),
                      [](int dir) { g_st.dutyUniformIdx = (g_st.dutyUniformIdx + dir + 5) % 5; saveConfig(false); },
                      []() { equipDutyUniform(); });
        }
        addAct("召唤当前辖区执勤警车 (带警灯警笛)", "Call Local Duty Police Cruiser", []() {
            std::string label = L("当前辖区警车", "Local Police Cruiser");
            std::string err = spawn::requestPoliceCar(true, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addAct("召唤巡逻警车 (洛莱恩/蒙塔涅)", "Call Patrol Police Car", []() {
            std::string label = L("巡逻警车", "Patrol Police Car");
            std::string err = spawn::requestPoliceCar(false, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.vehGod, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addAct("召唤警用直升机 (警用小蛮牛)", "Call Police Maverick Heli", []() {
            std::string label = L("警用小蛮牛直升机", "Police Maverick");
            std::string err = spawn::requestVehicle(0x58FC7079F9A30ABAull, label, spawn::VehKind::Aircraft,
                                                    g_st.warpIntoVeh, g_st.replaceLastVeh, g_st.vehGod);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addTog("下车保持警灯常亮", "Keep Siren On Without Driver", g_st.sirenNoDriver, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) N::SET_SIREN_WITH_NO_DRIVER(v, on ? TRUE : FALSE);
        });
        addTog("静音警笛 (仅闪警灯不吵)", "Mute Siren Audio (Lights Only)", g_st.sirenMuted, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) N::SET_VEHICLE_HAS_MUTED_SIRENS(v, on ? TRUE : FALSE);
        });
        addTog("强制交通车辆避让警笛", "Force Traffic Yield to Siren", g_st.forceSirenTraffic, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) N::SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON(v, on ? TRUE : FALSE);
        });
        addAct("补满生命与护甲状态", "Refill Health & Vitals", healPlayer);
        addAct("结束执勤并恢复原穿搭", "End Duty & Restore Civilian Look", []() { setPoliceDuty(false); });
    } else if (page == Page::Teleport) {
        addAct("传送至地图标记点 (Waypoint)", "Teleport to Waypoint", []() {
            if (!N::IS_WAYPOINT_ACTIVE()) {
                overlay::toast(L("请先在地图上设置标记点", "No waypoint set on map"));
                return;
            }
            Vector3 wp = N::GET_WAYPOINT_COORDS();
            startSafeTeleport(wp, L("地图标记点", "Waypoint"));
        });
        addSub("莱奥尼达热门地标", "Leonida Landmarks", Page::Landmarks);
        addAct("向前方穿墙传送 15m", "Teleport Forward 15m", []() {
            Entity e = currentMover();
            if (!e.valid()) return;
            Vector3 next = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, Vector3{0.0f, 15.0f, 0.5f, 0.0f});
            teleportRaw(e, next);
        });
        addAct("向高空传送 40m", "Teleport Up 40m", []() {
            Entity e = currentMover();
            if (!e.valid()) return;
            Vector3 pos = N::GET_ENTITY_COORDS(e, FALSE);
            pos.z += 40.0f;
            teleportRaw(e, pos);
        });
        for (int i = 0; i < 3; ++i) {
            std::string saveZh = "保存当前位置 -> 槽位 " + std::to_string(i + 1);
            std::string saveEn = "Save Position -> Slot " + std::to_string(i + 1);
            items.push_back({g_st.zh ? saveZh : saveEn, "", ItemKind::Action, false, [i]() {
                Entity e = currentMover();
                if (!e.valid()) return;
                Vector3 c = N::GET_ENTITY_COORDS(e, FALSE);
                g_st.slots[i] = {true, c.x, c.y, c.z};
                saveConfig();
                overlay::toast(std::string(L("已保存到槽位 ", "Saved to Slot ")) + std::to_string(i + 1));
            }, nullptr});

            std::string goZh = "传送至槽位 " + std::to_string(i + 1);
            std::string goEn = "Go to Slot " + std::to_string(i + 1);
            std::string stStr = g_st.slots[i].valid ? L("已存", "Saved") : L("空", "Empty");
            items.push_back({g_st.zh ? goZh : goEn, stStr, ItemKind::Choice, false, [i]() {
                if (!g_st.slots[i].valid) {
                    overlay::toast(L("该槽位尚未保存坐标", "Slot is empty"));
                    return;
                }
                startSafeTeleport(Vector3{g_st.slots[i].x, g_st.slots[i].y, g_st.slots[i].z, 0.0f},
                                  std::string(L("槽位 ", "Slot ")) + std::to_string(i + 1));
            }, nullptr});
        }
    } else if (page == Page::Landmarks) {
        for (const auto& lm : kLandmarks) {
            items.push_back({L(lm.zh, lm.en), "", ItemKind::Action, false, [lm]() {
                startSafeTeleport(Vector3{lm.x, lm.y, lm.z, 0.0f}, L(lm.zh, lm.en));
            }, nullptr});
        }
    } else if (page == Page::World) {
        {
            char tbuf[32];
            snprintf(tbuf, sizeof(tbuf), "%02d:%02d", N::GET_CLOCK_HOURS(), N::GET_CLOCK_MINUTES());
            addChoice("调整游戏时间 (±1小时)", "Game Time (±1h)", tbuf, [](int dir) {
                int h = (N::GET_CLOCK_HOURS() + dir + 24) % 24;
                N::SET_CLOCK_TIME(h, N::GET_CLOCK_MINUTES(), 0, FALSE);
            });
        }
        addAct("清晨 (07:00)", "Morning (07:00)", []() { N::SET_CLOCK_TIME(7, 0, 0, FALSE); });
        addAct("正午 (12:00)", "Noon (12:00)",    []() { N::SET_CLOCK_TIME(12, 0, 0, FALSE); });
        addAct("黄昏 (18:30)", "Sunset (18:30)",  []() { N::SET_CLOCK_TIME(18, 30, 0, FALSE); });
        addAct("午夜 (00:00)", "Midnight (00:00)",[]() { N::SET_CLOCK_TIME(0, 0, 0, FALSE); });
        addTog("暂停时间流动", "Pause Clock", g_st.pauseClock, [](bool on) {
            N::PAUSE_CLOCK(on ? TRUE : FALSE, FALSE);
        });
        addChoice("切换天气", "Weather", L(kWeathers[g_st.weatherIdx].zh, kWeathers[g_st.weatherIdx].en),
                  [](int dir) { applyWeather(g_st.weatherIdx + dir); },
                  []() { applyWeather(g_st.weatherIdx); });
        addAct("恢复动态天气", "Clear Weather Persist", []() {
            N::CLEAR_WEATHER_TYPE_PERSIST();
            overlay::toast(L("已恢复自动动态天气", "Dynamic weather restored"));
        });
        {
            char sbuf[32];
            snprintf(sbuf, sizeof(sbuf), "%.2fx", kTimeScales[g_st.timeScaleIdx]);
            addChoice("游戏速度倍率", "Time Scale", sbuf, [](int dir) {
                int cnt = static_cast<int>(sizeof(kTimeScales) / sizeof(kTimeScales[0]));
                g_st.timeScaleIdx = (g_st.timeScaleIdx + dir + cnt) % cnt;
                N::SET_TIME_SCALE(kTimeScales[g_st.timeScaleIdx]);
            });
        }
        addTog("无车流模式", "No Traffic", g_st.noTraffic);
        addTog("无行人模式", "No Pedestrians", g_st.noPeds);
        addAct("清除附近区域 (100m)", "Clear Nearby Area (100m)", []() {
            Ped p = N::PLAYER_PED_ID();
            if (!p.valid()) return;
            N::CLEAR_AREA(N::GET_ENTITY_COORDS(p, FALSE), 100.0f, 0);
            overlay::toast(L("已清理附近区域", "Area cleared"));
        });
    } else if (page == Page::Settings) {
        addChoice("界面语言 / Language", "Language / 界面语言", g_st.zh ? "简体中文" : "English",
                  [](int) { g_st.zh = !g_st.zh; saveConfig(false); });
        addAct("保存当前配置", "Save Config", []() { saveConfig(true); });
        addInfo("兼容运行层", "Runner Layer", core::layerName());
        addInfo("已绑定原生函数", "Bound Natives", std::to_string(core::nativeCount()));
        {
            Ped p = N::PLAYER_PED_ID();
            Vector3 c = p.valid() ? N::GET_ENTITY_COORDS(p, FALSE) : Vector3{};
            char posBuf[64];
            snprintf(posBuf, sizeof(posBuf), "%.1f, %.1f, %.1f", c.x, c.y, c.z);
            addInfo("当前坐标 (X,Y,Z)", "Coords (X,Y,Z)", posBuf);
        }
        addInfo("快捷键", "Menu Hotkey", "F5 / RB+Left");
    }

    return items;
}

void handleMenuInput(const std::vector<MenuItem>& items) {
    // Toggle open/close: F5 or RB + D-Pad Left
    bool toggleKey = core::keyPressed(VK_F5);
    bool togglePad = core::padDown(XINPUT_GAMEPAD_RIGHT_SHOULDER) && core::padPressed(XINPUT_GAMEPAD_DPAD_LEFT);
    if (toggleKey || togglePad) {
        g_menuOpen = !g_menuOpen;
        return;
    }
    if (!g_menuOpen) return;

    int count = static_cast<int>(items.size());
    if (count == 0) return;
    if (g_sel >= count) g_sel = count - 1;
    if (g_sel < 0) g_sel = 0;

    bool up    = core::keyPressed(VK_UP)    || core::keyPressed(VK_NUMPAD8) || core::padPressed(XINPUT_GAMEPAD_DPAD_UP);
    bool down  = core::keyPressed(VK_DOWN)  || core::keyPressed(VK_NUMPAD2) || core::padPressed(XINPUT_GAMEPAD_DPAD_DOWN);
    bool left  = core::keyPressed(VK_LEFT)  || core::keyPressed(VK_NUMPAD4) || core::padPressed(XINPUT_GAMEPAD_DPAD_LEFT);
    bool right = core::keyPressed(VK_RIGHT) || core::keyPressed(VK_NUMPAD6) || core::padPressed(XINPUT_GAMEPAD_DPAD_RIGHT);
    bool enter = core::keyPressed(VK_RETURN)|| core::keyPressed(VK_NUMPAD5) || core::padPressed(XINPUT_GAMEPAD_A);
    bool back  = core::keyPressed(VK_BACK)  || core::keyPressed(VK_ESCAPE)  || core::keyPressed(VK_NUMPAD0) || core::padPressed(XINPUT_GAMEPAD_B);

    if (up)   g_sel = (g_sel - 1 + count) % count;
    if (down) g_sel = (g_sel + 1) % count;

    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + kMaxVisibleRows) g_scroll = g_sel - kMaxVisibleRows + 1;

    const auto& cur = items[static_cast<size_t>(g_sel)];
    if (left && cur.onStep)  cur.onStep(-1);
    if (right && cur.onStep) cur.onStep(1);
    if (enter && cur.onEnter) {
        cur.onEnter();
        return;
    }
    if (back) {
        if (g_page == Page::Landmarks) openPage(Page::Teleport);
        else if (g_page == Page::SpawnWeapList) openPage(Page::SpawnWeapCats);
        else if (g_page == Page::SpawnWeapCats) openPage(Page::Weapons);
        else if (g_page == Page::SpawnVehList) openPage(Page::SpawnVehCats);
        else if (g_page == Page::SpawnVehCats) openPage(Page::Main);
        else if (g_page == Page::OutfitPresets || g_page == Page::OutfitPieces || g_page == Page::OutfitRemove) openPage(Page::OutfitCats);
        else if (g_page == Page::OutfitCats) openPage(Page::Main);
        else if (g_page != Page::Main) openPage(Page::Main);
        else g_menuOpen = false;
    }
}

void renderMenu(const std::vector<MenuItem>& items) {
    overlay::beginFrame();
    if (!g_menuOpen) {
        overlay::endFrame();
        return;
    }

    constexpr float kX       = 36.0f;
    constexpr float kY       = 36.0f;
    constexpr float kW       = 380.0f;
    constexpr float kHeaderH = 66.0f;
    constexpr float kSubH    = 32.0f;
    constexpr float kRowH    = 36.0f;
    constexpr float kFooterH = 30.0f;

    int count   = static_cast<int>(items.size());
    int visible = std::min(count, kMaxVisibleRows);
    float totalH = kHeaderH + kSubH + visible * kRowH + kFooterH + 8.0f;

    // Main dark glass panel
    overlay::drawRect(kX, kY, kW, totalH, 0x0E101CE6, 10.0f);
    overlay::drawBorder(kX, kY, kW, totalH, 0xFF2E9366, 1.5f, 10.0f);

    // Header banner (Vice City neon magenta accent bar + title)
    overlay::drawRect(kX, kY, kW, kHeaderH, 0x1A102AF2, 10.0f);
    overlay::drawRect(kX, kY + kHeaderH - 3.0f, kW, 3.0f, 0xFF2E93FF, 0.0f);
    overlay::drawText("GTA VI TRAINER", kX + 18.0f, kY + 8.0f, kW - 36.0f, 28.0f, 21.0f, 0xFFFFFFFF, overlay::ALIGN_LEFT, true);
    overlay::drawText(L("XSEmu 独立修改器  v1.0", "XSEmu Standalone Trainer  v1.0"),
                      kX + 18.0f, kY + 36.0f, kW - 36.0f, 22.0f, 12.5f, 0x00E5FFFF, overlay::ALIGN_LEFT, false);

    // Subheader: page name + index counter
    float sy = kY + kHeaderH;
    overlay::drawRect(kX + 1.0f, sy, kW - 2.0f, kSubH, 0x151829EB, 0.0f);
    overlay::drawText(pageTitle(g_page), kX + 18.0f, sy, kW - 100.0f, kSubH, 13.5f, 0xB8C4E0FF, overlay::ALIGN_LEFT, true);
    char cntBuf[32];
    snprintf(cntBuf, sizeof(cntBuf), "%d / %d", count > 0 ? g_sel + 1 : 0, count);
    overlay::drawText(cntBuf, kX + kW - 88.0f, sy, 70.0f, kSubH, 12.5f, 0x8A96B8FF, overlay::ALIGN_RIGHT, false);

    // Rows
    float ry = sy + kSubH + 4.0f;
    for (int i = 0; i < visible; ++i) {
        int idx = g_scroll + i;
        if (idx >= count) break;
        const auto& it = items[static_cast<size_t>(idx)];
        bool selected = (idx == g_sel);

        if (selected) {
            overlay::drawRect(kX + 8.0f, ry + 2.0f, kW - 16.0f, kRowH - 4.0f, 0xFF2E9344, 6.0f);
            overlay::drawRect(kX + 8.0f, ry + 5.0f, 4.0f, kRowH - 10.0f, 0x00E5FFFF, 2.0f);
        }

        uint32_t textCol = selected ? 0xFFFFFFFF : (it.kind == ItemKind::Info ? 0x9AA6C8FF : 0xDCE4F7FF);
        float labelW = (it.kind == ItemKind::Action && it.value.empty()) ? (kW - 40.0f) : (kW - 165.0f);
        overlay::drawText(it.label, kX + 20.0f, ry, labelW, kRowH, 14.0f, textCol, overlay::ALIGN_LEFT, selected);

        if (it.kind == ItemKind::Toggle) {
            uint32_t pillBg  = it.toggleState ? 0x00E5FF38 : 0xFFFFFF18;
            uint32_t pillTxt = it.toggleState ? 0x00E5FFFF : 0x8A96B8FF;
            overlay::drawRect(kX + kW - 72.0f, ry + 7.0f, 52.0f, kRowH - 14.0f, pillBg, 10.0f);
            overlay::drawText(it.value, kX + kW - 72.0f, ry, 52.0f, kRowH, 12.5f, pillTxt, overlay::ALIGN_CENTER, true);
        } else if (it.kind == ItemKind::Submenu) {
            overlay::drawText("›", kX + kW - 42.0f, ry, 24.0f, kRowH, 18.0f, selected ? 0x00E5FFFF : 0x8A96B8FF, overlay::ALIGN_RIGHT, true);
        } else if (!it.value.empty()) {
            std::string val = (it.kind == ItemKind::Choice) ? ("‹ " + it.value + " ›") : it.value;
            uint32_t vcol = (it.kind == ItemKind::Choice) ? (selected ? 0x00E5FFFF : 0xFF7EC8FF)
                          : (it.kind == ItemKind::Action) ? (selected ? 0xB8C4E0FF : 0x7A86A8FF)
                                                          : 0xA8B4D4FF;
            float valSize = (it.kind == ItemKind::Action) ? 11.5f : 13.0f;
            bool valBold = selected && (it.kind != ItemKind::Action);
            overlay::drawText(val, kX + kW - 140.0f, ry, 122.0f, kRowH, valSize, vcol, overlay::ALIGN_RIGHT, valBold);
        }

        ry += kRowH;
    }

    // Footer hints
    float fy = kY + totalH - kFooterH;
    overlay::drawRect(kX + 1.0f, fy, kW - 2.0f, kFooterH - 1.0f, 0x0B0D17E6, 8.0f);
    overlay::drawText(L("↑↓ 选择   ←→ 调节   Enter 确认   Back 返回   F5 隐藏",
                        "↑↓ Move   ←→ Adjust   Enter Select   Back Return   F5 Hide"),
                      kX + 12.0f, fy, kW - 24.0f, kFooterH, 11.5f, 0x8A96B8FF, overlay::ALIGN_CENTER, false);

    overlay::endFrame();
}

}  // namespace

void init() {
    loadConfig();
    core::log("Trainer initialized");
}

void onTick() {
    if (!g_welcomed) {
        g_welcomed = true;
        overlay::toast(L("GTA6 修改器已就绪 — 按 F5 打开菜单", "GTA6 Trainer Ready — Press F5"));
    }

    tickContinuousFeatures();
    spawn::tick(g_st.vehGod);
    progress::tick();
    auto items = buildItems(g_page);
    handleMenuInput(items);
    core::setInputBlocked(g_menuOpen);
    if (g_menuOpen) items = buildItems(g_page);
    renderMenu(items);
}

}  // namespace trainer
