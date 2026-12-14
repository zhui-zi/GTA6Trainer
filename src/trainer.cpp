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

constexpr float   kMoveRates[]   = {1.0f, 1.4f, 1.8f, 2.3f, 3.0f};
constexpr float   kVehPowers[]   = {1.0f, 2.0f, 4.0f, 8.0f, 16.0f};
constexpr float   kTimeScales[]  = {0.25f, 0.5f, 1.0f, 1.5f, 2.0f};
constexpr int64_t kCashAmounts[] = {100, 500, 1000, 5000, 10000, 50000, 100000, 250000, 1000000};
constexpr int     kCashAmountCount = static_cast<int>(sizeof(kCashAmounts) / sizeof(kCashAmounts[0]));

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
    int   cashAmountIdx  = 4;  // default $10,000
    int   moveRateIdx    = 0;
    int   gravityLevel   = 0;

    bool  infAmmo        = false;
    bool  explosiveAmmo  = false;
    bool  pedsFlee       = false;
    bool  aimStripMode   = false;

    bool  vehGod             = false;
    bool  seatbelt           = false;
    bool  warpIntoVeh        = true;
    bool  replaceLastVeh     = true;
    bool  policeCarNoWanted  = true;
    int   vehPowerIdx        = 0;

    bool  pauseClock     = false;
    int   weatherIdx     = 0;
    int   timeScaleIdx   = 2;  // 1.0x
    bool  noTraffic      = false;
    bool  noPeds         = false;

    int   progCharIdx    = progress::kCharJason;  // 0=Lucia, 1=Jason
    int   fitnessRanks[2][progress::kAttrCount] = {
        {100, 100, 100, 100, 100},
        {100, 100, 100, 100, 100},
    };
    int   crimTarget[2]  = {0, 0};
    int   relTarget      = 100;
    bool  autoGrantWardrobe = true;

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
    PlayerWanted,
    PlayerCash,
    Progress,
    Fitness,
    OutfitMenu,
    OutfitPresetCats,
    OutfitPresets,
    OutfitPieces,
    OutfitRemove,
    TargetOutfitRemove,
    Weapons,
    SpawnWeapCats,
    SpawnWeapList,
    Vehicle,
    SpawnVehCats,
    SpawnVehList,
    Teleport,
    Landmarks,
    TeleportSlots,
    World,
    WorldTime,
    Settings
};

struct NavFrame {
    Page page;
    int  sel;
    int  scroll;
};

bool  g_menuOpen   = false;
bool  g_welcomed   = false;
Page  g_page         = Page::Main;
std::vector<NavFrame> g_navStack;
int                g_vehCatIdx    = 0;
int                g_weapCatIdx   = 0;
int                g_outfitCatIdx = 0;
spawn::Protagonist g_outfitChar   = spawn::Protagonist::Jason;
int   g_sel          = 0;
int   g_scroll     = 0;
bool  g_wasNoclip         = false;
bool  g_wasInvis          = false;
bool  g_wasGod            = false;
bool  g_wasPoliceNoWanted = false;
int   g_clearWantedTicks  = 0;
Ped   g_aimedPed{};
Ped   g_lastAutoStrippedPed{};
std::vector<spawn::NearbyPed> g_nearbyPeds;
int                           g_nearbyPedIdx  = 0;
bool                          g_menuWasOpen   = false;
bool                          g_menuDirty     = true;
ULONGLONG                     g_menuRefreshAt = 0;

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
    f << "cashAmountIdx=" << g_st.cashAmountIdx << "\n";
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
        else if (k == "cashAmountIdx") g_st.cashAmountIdx = std::clamp(std::atoi(v.c_str()), 0, kCashAmountCount - 1);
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

std::string formatCash(int64_t amount) {
    bool neg = amount < 0;
    uint64_t v = neg ? static_cast<uint64_t>(-amount) : static_cast<uint64_t>(amount);
    std::string raw = std::to_string(v);
    std::string out;
    out.reserve(raw.size() + raw.size() / 3 + 2);
    if (neg) out.push_back('-');
    out.push_back('$');
    size_t lead = raw.size() % 3;
    if (lead == 0) lead = 3;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (i > 0 && (i == lead || (i > lead && (i - lead) % 3 == 0))) out.push_back(',');
        out.push_back(raw[i]);
    }
    return out;
}

void doAddStoryCash() {
    int64_t before = cash::getCash();
    std::string err = cash::addStoryCash();
    if (!err.empty()) {
        overlay::toast(std::string(L("现金修改失败: ", "Cash failed: ")) + err);
        return;
    }
    int64_t after = cash::getCash();
    if (before >= 0 && after >= 0) {
        overlay::toast(std::string(L("现金已补满: ", "Cash refilled: ")) +
                       formatCash(before) + " -> " + formatCash(after));
    } else {
        overlay::toast(L("已触发故事模式现金秘籍 (+$250,000 / 满上限)", "Story cash cheat triggered"));
    }
    g_menuDirty = true;
}

void doAddCustomCash() {
    int64_t amt = kCashAmounts[std::clamp(g_st.cashAmountIdx, 0, kCashAmountCount - 1)];
    std::string err = cash::addCash(amt);
    if (!err.empty()) {
        overlay::toast(std::string(L("增加现金失败: ", "Add cash failed: ")) + err);
        return;
    }
    overlay::toast(std::string(L("现金已增加: +", "Cash added: +")) + formatCash(amt));
    g_menuDirty = true;
}

void doRemoveCustomCash() {
    int64_t cur = cash::getCash();
    if (cur == 0) {
        overlay::toast(L("当前随身现金已为 $0", "Cash is already $0"));
        return;
    }
    int64_t amt = kCashAmounts[std::clamp(g_st.cashAmountIdx, 0, kCashAmountCount - 1)];
    int64_t actual = (cur > 0 && amt > cur) ? cur : amt;
    std::string err = cash::removeCash(actual);
    if (!err.empty()) {
        overlay::toast(std::string(L("减少现金失败: ", "Remove cash failed: ")) + err);
        return;
    }
    overlay::toast(std::string(L("现金已减少: -", "Cash removed: -")) + formatCash(actual));
    g_menuDirty = true;
}

void doClearCash() {
    int64_t cur = cash::getCash();
    if (cur == 0) {
        overlay::toast(L("当前随身现金已为 $0", "Cash is already $0"));
        return;
    }
    if (cur < 0) {
        overlay::toast(L("未读取到当前现金", "Unable to read current cash"));
        return;
    }
    std::string err = cash::removeCash(cur);
    if (!err.empty()) {
        overlay::toast(std::string(L("清空现金失败: ", "Clear cash failed: ")) + err);
        return;
    }
    overlay::toast(std::string(L("已清空随身现金 (-", "Cleared carried cash (-")) + formatCash(cur) + ")");
    g_menuDirty = true;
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

void clearWantedNow() {
    Ped p = N::PLAYER_PED_ID();
    N::SET_MAX_WANTED_LEVEL(0);
    if (p.valid()) {
        N::VI_RAISE_PLAYER_WANTED_LEVEL(p, 0);
        N::CLEAR_PLAYER_WANTED_LEVEL(p);
    }
    g_clearWantedTicks = 20;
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

Ped resolveAimedPed() {
    Ped self = N::PLAYER_PED_ID();
    int pidx = N::GET_PLAYER_INDEX();
    Entity cand{};
    bool hit = N::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(pidx, reinterpret_cast<Any>(&cand)) != 0;
    if (!hit || !cand.valid()) {
        cand = Entity{};
        hit = N::GET_PLAYER_TARGET_ENTITY(pidx, reinterpret_cast<Any>(&cand)) != 0;
    }
    if (hit && cand.valid() && cand != self &&
        N::DOES_ENTITY_EXIST(cand) && N::IS_ENTITY_A_PED(cand) && N::IS_PED_HUMAN(cand)) {
        g_aimedPed = cand;
    }
    if (g_aimedPed.valid() && (!N::DOES_ENTITY_EXIST(g_aimedPed) || g_aimedPed == self)) {
        g_aimedPed = Ped{};
    }
    return g_aimedPed;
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

    if (g_clearWantedTicks > 0) {
        N::SET_MAX_WANTED_LEVEL(0);
        N::VI_RAISE_PLAYER_WANTED_LEVEL(p, 0);
        N::CLEAR_PLAYER_WANTED_LEVEL(p);
        --g_clearWantedTicks;
        if (g_clearWantedTicks == 0 && !g_st.neverWanted) {
            N::SET_MAX_WANTED_LEVEL(6);
        }
    }

    if (g_st.neverWanted) {
        N::SET_MAX_WANTED_LEVEL(0);
        if (N::GET_PLAYER_WANTED_LEVEL(p) > 0) {
            N::VI_RAISE_PLAYER_WANTED_LEVEL(p, 0);
            N::CLEAR_PLAYER_WANTED_LEVEL(p);
        }
    }

    if (g_st.policeCarNoWanted && spawn::isInSpawnedPoliceCar()) {
        N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
        N::SET_POLICE_IGNORE_PLAYER(p, TRUE);
        if (N::GET_PLAYER_WANTED_LEVEL(p) > 0) {
            N::VI_RAISE_PLAYER_WANTED_LEVEL(p, 0);
            N::CLEAR_PLAYER_WANTED_LEVEL(p);
        }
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

    if (g_st.aimStripMode) {
        Ped aimed = resolveAimedPed();
        if (aimed.valid() && aimed != g_lastAutoStrippedPed && !spawn::isLookBusy()) {
            std::string err = spawn::stripPedToBody(aimed, g_st.zh);
            if (err.empty()) {
                g_lastAutoStrippedPed = aimed;
            }
        }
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
        if (now >= g_lastAutoCashMs) {
            int64_t cur = cash::getCash();
            if (cur >= 0 && cur < 15000) {
                std::string err = cash::addStoryCash();
                g_lastAutoCashMs = now + (err.empty() ? 10000 : 15000);
            } else {
                g_lastAutoCashMs = now + 3000;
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

const char* dirLabel(float relDeg) {
    if (relDeg >= -30.0f && relDeg <= 30.0f)    return L("正前方", "Front");
    if (relDeg >   30.0f && relDeg <= 75.0f)    return L("右前方", "Front-Right");
    if (relDeg >   75.0f && relDeg <= 120.0f)   return L("右侧",   "Right");
    if (relDeg >  120.0f && relDeg <= 155.0f)   return L("右后方", "Back-Right");
    if (relDeg >= -75.0f && relDeg < -30.0f)    return L("左前方", "Front-Left");
    if (relDeg >= -120.0f && relDeg < -75.0f)   return L("左侧",   "Left");
    if (relDeg >= -155.0f && relDeg < -120.0f)  return L("左后方", "Back-Left");
    return L("正后方", "Behind");
}

void refreshNearbyPeds(bool preserveSelection = true) {
    Ped prev{};
    if (preserveSelection && g_nearbyPedIdx >= 0 && g_nearbyPedIdx < static_cast<int>(g_nearbyPeds.size())) {
        prev = g_nearbyPeds[static_cast<size_t>(g_nearbyPedIdx)].ped;
    }
    g_nearbyPeds = spawn::scanNearbyPeds(120.0f, 40);
    g_nearbyPedIdx = 0;
    if (prev.valid()) {
        for (size_t i = 0; i < g_nearbyPeds.size(); ++i) {
            if (g_nearbyPeds[i].ped == prev) {
                g_nearbyPedIdx = static_cast<int>(i);
                break;
            }
        }
    }
}

Ped selectedNearbyPed() {
    if (g_nearbyPeds.empty()) return Ped{};
    int idx = std::clamp(g_nearbyPedIdx, 0, static_cast<int>(g_nearbyPeds.size()) - 1);
    Ped t = g_nearbyPeds[static_cast<size_t>(idx)].ped;
    if (!t.valid() || !N::DOES_ENTITY_EXIST(t)) return Ped{};
    return t;
}

std::string formatNearbyPedShort(const spawn::NearbyPed& np, int rank1Based) {
    const char* who = np.isJason ? L("杰森", "Jason")
                    : np.isLucia ? L("露西亚", "Lucia")
                    : np.isMale  ? L("男", "M")
                                 : L("女", "F");
    char buf[64];
    snprintf(buf, sizeof(buf), "#%d %s %.1fm", rank1Based, who, np.dist);
    return buf;
}

void pushPage(Page p) {
    g_navStack.push_back({g_page, g_sel, g_scroll});
    g_page   = p;
    g_sel    = 0;
    g_scroll = 0;
    g_menuDirty = true;
    if (p == Page::Progress || p == Page::Fitness) {
        auto who = spawn::currentProtagonist();
        if (who == spawn::Protagonist::Lucia) g_st.progCharIdx = progress::kCharLucia;
        else if (who == spawn::Protagonist::Jason) g_st.progCharIdx = progress::kCharJason;
    } else if (p == Page::TargetOutfitRemove) {
        refreshNearbyPeds(false);
    }
}

void popPage() {
    if (!g_navStack.empty()) {
        NavFrame f = g_navStack.back();
        g_navStack.pop_back();
        g_page   = f.page;
        g_sel    = f.sel;
        g_scroll = f.scroll;
    } else if (g_page != Page::Main) {
        g_page   = Page::Main;
        g_sel    = 0;
        g_scroll = 0;
    } else {
        g_menuOpen = false;
    }
}

std::string pageTitle(Page p) {
    switch (p) {
        case Page::Main:             return L("主菜单", "Main Menu");
        case Page::Player:           return L("玩家状态", "Player");
        case Page::PlayerWanted:     return L("通缉与警方", "Wanted & Police");
        case Page::PlayerCash:       return L("现金管理", "Cash");
        case Page::Progress:         return L("主角成长", "Protagonist Growth");
        case Page::Fitness:          return L("健身与体能 (5项属性)", "Fitness & Physique");
        case Page::OutfitMenu: {
            bool isLucia = (spawn::currentProtagonist() == spawn::Protagonist::Lucia);
            return isLucia ? L("主角外观与换装 — 露西亚", "Wardrobe — Lucia")
                           : L("主角外观与换装 — 杰森", "Wardrobe — Jason");
        }
        case Page::OutfitPresetCats: {
            char buf[64];
            if (g_outfitChar == spawn::Protagonist::Lucia) {
                snprintf(buf, sizeof(buf),
                         g_st.zh ? "露西亚套装分类 (%d套)" : "Lucia Outfit Sets (%d)",
                         kLuciaOutfitPresetTotalCount);
            } else {
                snprintf(buf, sizeof(buf),
                         g_st.zh ? "杰森套装分类 (%d套)" : "Jason Outfit Sets (%d)",
                         kOutfitPresetTotalCount);
            }
            return buf;
        }
        case Page::OutfitPresets: {
            if (g_outfitChar == spawn::Protagonist::Lucia) {
                int idx = std::clamp(g_outfitCatIdx, 0, kLuciaOutfitPresetCategoryCount - 1);
                return L(kLuciaOutfitPresetCategories[idx].zh, kLuciaOutfitPresetCategories[idx].en);
            }
            int idx = std::clamp(g_outfitCatIdx, 0, kOutfitPresetCategoryCount - 1);
            return L(kOutfitPresetCategories[idx].zh, kOutfitPresetCategories[idx].en);
        }
        case Page::OutfitPieces:
            return (g_outfitChar == spawn::Protagonist::Lucia)
                       ? L("露西亚单件装备与配饰", "Lucia Single Pieces")
                       : L("杰森单件警用与军旅装备", "Jason Single Gear Pieces");
        case Page::OutfitRemove:       return L("脱下部位 / 清空服装", "Remove Clothing Slots");
        case Page::TargetOutfitRemove: return L("移除指定角色服装 (按距离选择)", "Remove Ped Clothing (By Distance)");
        case Page::Weapons:          return L("武器与战斗", "Weapons & Combat");
        case Page::SpawnWeapCats:    return L("刷出武器 — 选择分类 (106款)", "Spawn Weapon — Category (106)");
        case Page::SpawnWeapList:    return L(kWeaponCategories[g_weapCatIdx].zh, kWeaponCategories[g_weapCatIdx].en);
        case Page::Vehicle:          return L("载具管理", "Vehicles");
        case Page::SpawnVehCats:     return L("刷出载具 — 选择分类 (273款)", "Spawn Vehicle — Category (273)");
        case Page::SpawnVehList:     return L(kVehCategories[g_vehCatIdx].zh, kVehCategories[g_vehCatIdx].en);
        case Page::Teleport:         return L("传送与位置", "Teleport");
        case Page::Landmarks:        return L("莱奥尼达热门地标", "Leonida Landmarks");
        case Page::TeleportSlots:    return L("自定义坐标槽位", "Saved Position Slots");
        case Page::World:            return L("世界与环境", "World & Environment");
        case Page::WorldTime:        return L("时间设置", "Time of Day");
        case Page::Settings:         return L("系统设置", "Settings & Info");
    }
    return "";
}

std::vector<MenuItem> buildItems(Page page) {
    std::vector<MenuItem> items;
    auto addSub = [&](const char* zh, const char* en, Page target) {
        items.push_back({L(zh, en), ">", ItemKind::Submenu, false, [=]() { pushPage(target); }, nullptr});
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
        addSub("玩家状态",                      "Player",                  Page::Player);
        addSub("主角成长 (健身/侧写/亲密度)",   "Protagonist Growth",      Page::Progress);
        addSub("主角外观与换装",                "Wardrobe & Outfits",      Page::OutfitMenu);
        addSub("武器与战斗",                    "Weapons & Combat",        Page::Weapons);
        addSub("载具管理",                      "Vehicles",                Page::Vehicle);
        addSub("传送与位置",                    "Teleport",                Page::Teleport);
        addSub("世界与环境",                    "World & Environment",     Page::World);
        addSub("系统设置",                      "Settings & Info",         Page::Settings);
    } else if (page == Page::Player) {
        addSub("通缉与警方",                    "Wanted & Police",         Page::PlayerWanted);
        addSub("现金管理",                      "Cash",                    Page::PlayerCash);
        addTog("无敌模式", "God Mode", g_st.godMode, [](bool on) {
            if (!on) { Ped p = N::PLAYER_PED_ID(); if (p.valid()) N::SET_ENTITY_INVINCIBLE(p, FALSE); }
        });
        addAct("满血满状态", "Heal & Max Vitals", healPlayer);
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
        addAct("清除动作卡死", "Clear Ped Tasks", []() {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
            overlay::toast(L("已重置玩家动作", "Ped tasks cleared"));
        });
    } else if (page == Page::PlayerWanted) {
        {
            Ped p = N::PLAYER_PED_ID();
            int curW = p.valid() ? N::GET_PLAYER_WANTED_LEVEL(p) : 0;
            addChoice("通缉星级 (0-6★)", "Wanted Level (0-6)", std::to_string(curW) + " ★", [](int dir) {
                Ped pp = N::PLAYER_PED_ID();
                if (!pp.valid()) return;
                int w = std::clamp(N::GET_PLAYER_WANTED_LEVEL(pp) + dir, 0, 6);
                if (w == 0) {
                    clearWantedNow();
                } else {
                    g_clearWantedTicks  = 0;
                    g_st.neverWanted    = false;
                    g_st.policeIgnore   = false;
                    g_st.everyoneIgnore = false;
                    g_st.noTraffic      = false;
                    g_st.noPeds         = false;
                    N::SET_DISABLE_PLAYER_WANTED_LEVEL(pp, FALSE);
                    N::SET_POLICE_IGNORE_PLAYER(pp, FALSE);
                    N::SET_EVERYONE_IGNORE_PLAYER(pp, FALSE);
                    N::SET_MAX_WANTED_LEVEL(6);
                    N::VI_RAISE_PLAYER_WANTED_LEVEL(pp, w);
                }
            });
        }
        addAct("立即清除通缉", "Clear Wanted Level", []() {
            clearWantedNow();
            overlay::toast(L("通缉已清除", "Wanted level cleared"));
        });
        addTog("永不通缉", "Never Wanted", g_st.neverWanted, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            N::SET_MAX_WANTED_LEVEL(on ? 0 : 6);
            if (on && p.valid()) {
                N::VI_RAISE_PLAYER_WANTED_LEVEL(p, 0);
                N::CLEAR_PLAYER_WANTED_LEVEL(p);
            }
        });
        addTog("警察无视玩家", "Police Ignore Player", g_st.policeIgnore, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_POLICE_IGNORE_PLAYER(p, on ? TRUE : FALSE);
        });
        addTog("全员无视玩家", "Everyone Ignore Player", g_st.everyoneIgnore, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_EVERYONE_IGNORE_PLAYER(p, on ? TRUE : FALSE);
        });
    } else if (page == Page::PlayerCash) {
        {
            int64_t c = cash::getCash();
            addInfo("当前随身现金", "Current Cash", (c >= 0) ? formatCash(c) : L("未读取", "N/A"));
        }
        int64_t selAmt = kCashAmounts[std::clamp(g_st.cashAmountIdx, 0, kCashAmountCount - 1)];
        std::string amtStr = formatCash(selAmt);
        addChoice("选择调整数额 (←/→)", "Cash Amount (←/→)", amtStr, [](int dir) {
            g_st.cashAmountIdx = (g_st.cashAmountIdx + dir + kCashAmountCount) % kCashAmountCount;
            saveConfig(false);
        });
        {
            std::string addZh = "增加现金 (+" + amtStr + ")";
            std::string addEn = "Add Cash (+" + amtStr + ")";
            items.push_back({L(addZh.c_str(), addEn.c_str()), "", ItemKind::Action, false, doAddCustomCash, nullptr});
        }
        {
            std::string subZh = "减少现金 (-" + amtStr + ")";
            std::string subEn = "Remove Cash (-" + amtStr + ")";
            items.push_back({L(subZh.c_str(), subEn.c_str()), "", ItemKind::Action, false, doRemoveCustomCash, nullptr});
        }
        addAct("一键补满现金 (+$250,000 / 满上限)", "Refill Max Cash (Story Cheat)", doAddStoryCash);
        addAct("清空随身现金 ($0)", "Clear Carried Cash ($0)", doClearCash);
        addTog("自动保持满现金 (<$15k自动补)", "Auto-Refill Cash (<$15k)", g_st.autoRefillCash);
    } else if (page == Page::Progress) {
        int ch = std::clamp(g_st.progCharIdx, 0, 1);
        const char* charLabelZh = (ch == progress::kCharJason) ? "杰森 (Jason)" : "露西亚 (Lucia)";
        const char* charLabelEn = (ch == progress::kCharJason) ? "Jason" : "Lucia";
        addChoice("目标主角 (切换角色)", "Target Protagonist", L(charLabelZh, charLabelEn),
                  [](int) { g_st.progCharIdx = (g_st.progCharIdx == 0) ? 1 : 0; });

        addSub("健身与体能 (肌肉/生命/耐力/力量/专注)", "Fitness & Physique (5 Stats)", Page::Fitness);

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
    } else if (page == Page::Fitness) {
        int ch = std::clamp(g_st.progCharIdx, 0, 1);
        const char* charLabelZh = (ch == progress::kCharJason) ? "杰森 (Jason)" : "露西亚 (Lucia)";
        const char* charLabelEn = (ch == progress::kCharJason) ? "Jason" : "Lucia";
        addChoice("目标主角 (切换角色)", "Target Protagonist", L(charLabelZh, charLabelEn),
                  [](int) { g_st.progCharIdx = (g_st.progCharIdx == 0) ? 1 : 0; });

        addAct("★ 一键健身全部满级 (100%)", "★ Max All Fitness Stats (100%)", [ch]() {
            int full[progress::kAttrCount] = {100, 100, 100, 100, 100};
            for (int i = 0; i < progress::kAttrCount; ++i) g_st.fitnessRanks[ch][i] = 100;
            std::string err = progress::setAllFitnessRanks(ch, full, g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已将该主角全部健身属性设为满级", "All fitness attributes maxed"));
        });

        static const char* kAttrZh[progress::kAttrCount] = {
            "肌肉体格 (按Enter生效)",
            "生命体质 (按Enter生效)",
            "心肺耐力 (按Enter生效)",
            "近战力量 (按Enter生效)",
            "专注能力 (按Enter生效)"
        };
        static const char* kAttrEn[progress::kAttrCount] = {
            "Muscle / Physique (Enter)",
            "Health / Vitality (Enter)",
            "Stamina / Cardio (Enter)",
            "Strength / Melee (Enter)",
            "Focus (Enter)"
        };
        for (int a = 0; a < progress::kAttrCount; ++a) {
            int val = g_st.fitnessRanks[ch][a];
            progress::FitnessInfo info = progress::getFitnessInfo(ch, a);
            std::string disp;
            if (info.rank >= 0 && info.maxRank > 0) {
                disp = std::to_string(info.rank) + "/" + std::to_string(info.maxRank) + " -> " + std::to_string(val) + "%";
            } else {
                disp = std::to_string(val) + "%";
            }
            addChoice(kAttrZh[a], kAttrEn[a], disp,
                      [ch, a](int dir) {
                          g_st.fitnessRanks[ch][a] = std::clamp(g_st.fitnessRanks[ch][a] + dir * 10, 0, 100);
                      },
                      [ch, a]() {
                          std::string err = progress::setFitnessRank(ch, a, g_st.fitnessRanks[ch][a], g_st.zh);
                          if (!err.empty()) {
                              overlay::toast(err);
                          } else {
                              progress::FitnessInfo after = progress::getFitnessInfo(ch, a);
                              if (after.rank >= 0 && after.maxRank > 0) {
                                  overlay::toast(std::string(L("健身属性已更新: ", "Fitness updated: ")) +
                                                 std::to_string(after.rank) + "/" + std::to_string(after.maxRank));
                              } else {
                                  overlay::toast(std::string(L("健身属性已更新: ", "Fitness updated: ")) +
                                                 std::to_string(g_st.fitnessRanks[ch][a]) + "%");
                              }
                          }
                      });
        }
        addAct("应用以上全部健身属性", "Apply All Fitness Stats", [ch]() {
            std::string err = progress::setAllFitnessRanks(ch, g_st.fitnessRanks[ch], g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已同步全部健身属性", "All fitness attributes applied"));
        });
    } else if (page == Page::OutfitMenu) {
        spawn::Protagonist curChar = spawn::currentProtagonist();
        bool isLucia = (curChar == spawn::Protagonist::Lucia);
        spawn::Protagonist targetChar = isLucia ? spawn::Protagonist::Lucia : spawn::Protagonist::Jason;
        addInfo("当前操控主角", "Active Protagonist",
                isLucia ? L("露西亚 (Lucia)", "Lucia")
                        : (curChar == spawn::Protagonist::Jason ? L("杰森 (Jason)", "Jason")
                                                                : L("未识别", "Unknown")));
        {
            char setBuf[64];
            char pieceBuf[64];
            if (isLucia) {
                snprintf(setBuf, sizeof(setBuf),
                         g_st.zh ? "露西亚套装穿搭 (%d套)" : "Lucia Outfit Sets (%d)",
                         kLuciaOutfitPresetTotalCount);
                snprintf(pieceBuf, sizeof(pieceBuf),
                         g_st.zh ? "露西亚单件装备与配饰 (%d件)" : "Lucia Single Pieces (%d)",
                         kLuciaSinglePieceCount);
            } else {
                snprintf(setBuf, sizeof(setBuf),
                         g_st.zh ? "杰森套装穿搭 (%d套)" : "Jason Outfit Sets (%d)",
                         kOutfitPresetTotalCount);
                snprintf(pieceBuf, sizeof(pieceBuf),
                         g_st.zh ? "杰森单件警用与军旅装备 (%d件)" : "Jason Single Gear Pieces (%d)",
                         kSinglePieceCount);
            }
            items.push_back({setBuf, ">", ItemKind::Submenu, false, [targetChar]() {
                                 g_outfitChar = targetChar;
                                 pushPage(Page::OutfitPresetCats);
                             }, nullptr});
            items.push_back({pieceBuf, ">", ItemKind::Submenu, false, [targetChar]() {
                                 g_outfitChar = targetChar;
                                 pushPage(Page::OutfitPieces);
                             }, nullptr});
        }
        addSub("脱下部位 / 清空服装", "Remove Clothing Slots", Page::OutfitRemove);
        addAct("恢复当前主角原穿搭", "Restore Original Outfit", []() {
            std::string err = spawn::restoreSavedLook(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在恢复当前主角原穿搭...", "Restoring original outfit..."));
        });
        addAct("手动保存当前主角穿搭", "Save Current Outfit", []() {
            std::string err = spawn::saveCurrentLook(g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("已保存当前主角穿搭", "Current outfit saved"));
        });
        addTog("换装时永久写入衣柜", "Permanent Wardrobe Grant", g_st.autoGrantWardrobe);
        addSub("移除指定角色服装 (按距离选择)", "Remove Ped Clothing (By Distance)", Page::TargetOutfitRemove);
    } else if (page == Page::OutfitPresetCats) {
        bool isLucia = (g_outfitChar == spawn::Protagonist::Lucia);
        const OutfitPresetCategory* cats = isLucia ? kLuciaOutfitPresetCategories : kOutfitPresetCategories;
        int catCount = isLucia ? kLuciaOutfitPresetCategoryCount : kOutfitPresetCategoryCount;
        for (int i = 0; i < catCount; ++i) {
            const auto& cat = cats[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_outfitCatIdx = i;
                pushPage(Page::OutfitPresets);
            }, nullptr});
        }
    } else if (page == Page::OutfitPresets) {
        bool isLucia = (g_outfitChar == spawn::Protagonist::Lucia);
        const OutfitPresetCategory* cats = isLucia ? kLuciaOutfitPresetCategories : kOutfitPresetCategories;
        int catCount = isLucia ? kLuciaOutfitPresetCategoryCount : kOutfitPresetCategoryCount;
        const auto& cat = cats[std::clamp(g_outfitCatIdx, 0, catCount - 1)];
        spawn::Protagonist targetChar = g_outfitChar;
        for (int i = 0; i < cat.count; ++i) {
            const auto& set = cat.presets[i];
            std::string label = L(set.zh, set.en);
            items.push_back({label, "", ItemKind::Action, false, [set, label, targetChar]() {
                if (spawn::currentProtagonist() != targetChar) {
                    overlay::toast(L("主角已切换，请返回换装主页刷新对应服装",
                                     "Protagonist changed — return to Wardrobe menu"));
                    return;
                }
                progress::WardrobeGrantResult gr{};
                if (g_st.autoGrantWardrobe && progress::isWardrobeGrantAvailable()) {
                    gr = progress::grantWardrobeGarments(set.items, set.count);
                }
                std::string err = spawn::applyGarments(set.items, set.count, label, true, g_st.zh, targetChar);
                if (!err.empty()) {
                    overlay::toast(err);
                } else if (gr.granted > 0) {
                    char buf[160];
                    snprintf(buf, sizeof(buf),
                             g_st.zh ? "已写入衣柜(+%d件) 并穿戴: %s" : "Added to wardrobe (+%d) & equipping: %s",
                             gr.granted, label.c_str());
                    overlay::toast(buf);
                } else {
                    overlay::toast(std::string(L("正在穿戴: ", "Equipping: ")) + label);
                }
            }, nullptr});
        }
    } else if (page == Page::OutfitPieces) {
        bool isLucia = (g_outfitChar == spawn::Protagonist::Lucia);
        const GarmentPiece* pieces = isLucia ? kLuciaSinglePieces : kSinglePieces;
        int pieceCount = isLucia ? kLuciaSinglePieceCount : kSinglePieceCount;
        spawn::Protagonist targetChar = g_outfitChar;
        for (int i = 0; i < pieceCount; ++i) {
            const auto& piece = pieces[i];
            std::string label = L(piece.zh, piece.en);
            items.push_back({label, "", ItemKind::Action, false, [piece, label, targetChar]() {
                if (spawn::currentProtagonist() != targetChar) {
                    overlay::toast(L("主角已切换，请返回换装主页刷新对应服装",
                                     "Protagonist changed — return to Wardrobe menu"));
                    return;
                }
                uint32_t item = piece.hash;
                progress::WardrobeGrantResult gr{};
                if (g_st.autoGrantWardrobe && progress::isWardrobeGrantAvailable()) {
                    gr = progress::grantWardrobeGarments(&item, 1);
                }
                std::string err = spawn::applyGarments(&item, 1, label, false, g_st.zh, targetChar);
                if (!err.empty()) {
                    overlay::toast(err);
                } else if (gr.granted > 0) {
                    overlay::toast(std::string(L("已写入衣柜并穿戴: ", "Added to wardrobe & equipping: ")) + label);
                } else {
                    overlay::toast(std::string(L("正在穿戴: ", "Equipping: ")) + label);
                }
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
    } else if (page == Page::TargetOutfitRemove) {
        int pedCnt = static_cast<int>(g_nearbyPeds.size());
        if (pedCnt > 0) {
            g_nearbyPedIdx = std::clamp(g_nearbyPedIdx, 0, pedCnt - 1);
            const auto& cur = g_nearbyPeds[static_cast<size_t>(g_nearbyPedIdx)];
            std::string shortVal = formatNearbyPedShort(cur, g_nearbyPedIdx + 1);
            addChoice("选择角色 (近→远)", "Target Ped (Near→Far)", shortVal,
                      [](int dir) {
                          int n = static_cast<int>(g_nearbyPeds.size());
                          if (n > 0) g_nearbyPedIdx = (g_nearbyPedIdx + dir + n) % n;
                      },
                      []() {
                          refreshNearbyPeds(true);
                          char b[96];
                          snprintf(b, sizeof(b), g_st.zh ? "已刷新附近角色 (共 %zu 人)" : "Refreshed nearby peds (%zu found)",
                                   g_nearbyPeds.size());
                          overlay::toast(b);
                      });
            char infoBuf[96];
            snprintf(infoBuf, sizeof(infoBuf), g_st.zh ? "%s · 共 %d 人" : "%s · %d found",
                     dirLabel(cur.relAngleDeg), pedCnt);
            addInfo("方位与数量", "Direction & Count", infoBuf);
        } else {
            addInfo("选择角色 (近→远)", "Target Ped (Near→Far)", L("附近未发现角色", "No nearby peds"));
        }

        addAct("刷新附近角色列表 (按距离排序)", "Refresh Nearby Peds (By Distance)", []() {
            refreshNearbyPeds(true);
            char b[96];
            snprintf(b, sizeof(b), g_st.zh ? "已扫描附近角色 (共 %zu 人，按近→远排序)" : "Scanned %zu nearby peds (nearest first)",
                     g_nearbyPeds.size());
            overlay::toast(b);
        });
        addAct("★ 清空所选角色全部服装 (仅留身体)", "★ Strip Selected Ped to Body", []() {
            Ped t = selectedNearbyPed();
            std::string err = spawn::stripPedToBody(t, g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在清空所选角色服装...", "Stripping selected ped clothing..."));
        });
        addAct("恢复所选角色原穿搭", "Restore Selected Ped Outfit", []() {
            Ped t = selectedNearbyPed();
            std::string err = spawn::restoreTargetPedLook(t, g_st.zh);
            if (!err.empty()) overlay::toast(err);
            else overlay::toast(L("正在恢复所选角色原穿搭...", "Restoring selected ped outfit..."));
        });
        for (int i = 0; i < kRemovableSlotCount; ++i) {
            const auto& slot = kRemovableSlots[i];
            std::string label = L(slot.zh, slot.en);
            items.push_back({label, "", ItemKind::Action, false, [slot, label]() {
                Ped t = selectedNearbyPed();
                std::string err = spawn::removePedClothingSlot(t, slot.slotHash,
                                                               std::string(L("指定角色: ", "Target: ")) + label,
                                                               g_st.zh);
                if (!err.empty()) overlay::toast(err);
                else overlay::toast(std::string(L("正在移除所选角色部位: ", "Removing from target: ")) + label);
            }, nullptr});
        }
        addTog("瞄准自动脱光模式 (备用)", "Aim-to-Strip Mode (Optional)", g_st.aimStripMode, [](bool) {
            g_lastAutoStrippedPed = Ped{};
        });
    } else if (page == Page::Weapons) {
        addSub("刷出武器 (106款全武器库)", "Spawn Weapon (106 Catalog)", Page::SpawnWeapCats);
        addAct("★ 一键特种作战满配武器", "★ Give Spec-Ops Tactical Loadout", []() {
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
    } else if (page == Page::SpawnWeapCats) {
        for (int i = 0; i < kWeaponCategoryCount; ++i) {
            const auto& cat = kWeaponCategories[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_weapCatIdx = i;
                pushPage(Page::SpawnWeapList);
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
        addSub("刷出载具 (273款 + 真警车)", "Spawn Vehicle (273 + Police)", Page::SpawnVehCats);
        addTog("刷出后自动上车", "Warp Into Spawned Vehicle", g_st.warpIntoVeh);
        addTog("刷出时替换上一辆 (防重叠爆炸)", "Replace Previous Spawned Veh", g_st.replaceLastVeh);
        addTog("开警车不被通缉 (自动免通缉)", "No Wanted in Spawned Police Car", g_st.policeCarNoWanted);
        addTog("载具无敌 (防爆胎/不损)", "Vehicle God Mode", g_st.vehGod, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid() && !on) {
                N::SET_ENTITY_INVINCIBLE(v, FALSE);
                N::SET_VEHICLE_TYRES_CAN_BURST(v, TRUE);
                N::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, TRUE);
            }
        });
        addTog("安全带 (防甩出车外)", "Seatbelt (No Eject)", g_st.seatbelt, [](bool on) {
            Ped p = N::PLAYER_PED_ID();
            if (p.valid()) N::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, on ? 1 : 0);
        });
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
        addAct("修复并清洗当前载具", "Repair & Clean Vehicle", repairVehicle);
        addAct("瞬时氮气推进", "Instant Nitro Boost", boostVehicle);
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
        addAct("清除定位器 / 设为本人载具", "Clear Tracker & Claim Vehicle", []() {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) {
                spawn::claimVehicle(v);
                overlay::toast(L("已设为本人载具 (免偷窃/定位上报)", "Vehicle claimed (no theft/tracker report)"));
            } else {
                overlay::toast(L("当前未乘坐载具", "Not in a vehicle"));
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
        for (int i = 0; i < kVehCategoryCount; ++i) {
            const auto& cat = kVehCategories[i];
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(cat.count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_vehCatIdx = i;
                pushPage(Page::SpawnVehList);
            }, nullptr});
        }
    } else if (page == Page::SpawnVehList) {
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
    } else if (page == Page::Teleport) {
        addAct("传送至地图标记点 (Waypoint)", "Teleport to Waypoint", []() {
            if (!N::IS_WAYPOINT_ACTIVE()) {
                overlay::toast(L("请先在地图上设置标记点", "No waypoint set on map"));
                return;
            }
            Vector3 wp = N::GET_WAYPOINT_COORDS();
            startSafeTeleport(wp, L("地图标记点", "Waypoint"));
        });
        addSub("莱奥尼达热门地标 (12处)", "Leonida Landmarks (12)", Page::Landmarks);
        addSub("自定义坐标槽位 (3组)", "Saved Position Slots (3)", Page::TeleportSlots);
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
    } else if (page == Page::Landmarks) {
        for (const auto& lm : kLandmarks) {
            items.push_back({L(lm.zh, lm.en), "", ItemKind::Action, false, [lm]() {
                startSafeTeleport(Vector3{lm.x, lm.y, lm.z, 0.0f}, L(lm.zh, lm.en));
            }, nullptr});
        }
    } else if (page == Page::TeleportSlots) {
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
    } else if (page == Page::World) {
        addSub("时间设置", "Time of Day", Page::WorldTime);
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
        {
            static const char* kGravZh[] = {"正常", "低重力", "月球", "零重力"};
            static const char* kGravEn[] = {"Normal", "Low", "Moon", "Zero"};
            addChoice("重力等级", "Gravity Level", L(kGravZh[g_st.gravityLevel], kGravEn[g_st.gravityLevel]), [](int dir) {
                g_st.gravityLevel = (g_st.gravityLevel + dir + 4) % 4;
                N::SET_GRAVITY_LEVEL(g_st.gravityLevel);
                saveConfig(false);
            });
        }
        addTog("无车流模式", "No Traffic", g_st.noTraffic);
        addTog("无行人模式", "No Pedestrians", g_st.noPeds);
        addTog("周围行人恐慌逃跑", "Nearby Peds Flee", g_st.pedsFlee);
        addAct("清除附近区域 (100m)", "Clear Nearby Area (100m)", []() {
            Ped p = N::PLAYER_PED_ID();
            if (!p.valid()) return;
            N::CLEAR_AREA(N::GET_ENTITY_COORDS(p, FALSE), 100.0f, 0);
            overlay::toast(L("已清理附近区域", "Area cleared"));
        });
    } else if (page == Page::WorldTime) {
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

bool handleMenuInput(const std::vector<MenuItem>& items) {
    int count = static_cast<int>(items.size());
    if (count == 0) return false;
    if (g_sel >= count) g_sel = count - 1;
    if (g_sel < 0) g_sel = 0;

    bool up    = core::keyPressed(VK_UP)    || core::keyPressed(VK_NUMPAD8) || core::padPressed(XINPUT_GAMEPAD_DPAD_UP);
    bool down  = core::keyPressed(VK_DOWN)  || core::keyPressed(VK_NUMPAD2) || core::padPressed(XINPUT_GAMEPAD_DPAD_DOWN);
    bool left  = core::keyPressed(VK_LEFT)  || core::keyPressed(VK_NUMPAD4) || core::padPressed(XINPUT_GAMEPAD_DPAD_LEFT);
    bool right = core::keyPressed(VK_RIGHT) || core::keyPressed(VK_NUMPAD6) || core::padPressed(XINPUT_GAMEPAD_DPAD_RIGHT);
    bool enter = core::keyPressed(VK_RETURN)|| core::keyPressed(VK_NUMPAD5) || core::padPressed(XINPUT_GAMEPAD_A);
    bool back  = core::keyPressed(VK_BACK)  || core::keyPressed(VK_ESCAPE)  || core::keyPressed(VK_NUMPAD0) || core::padPressed(XINPUT_GAMEPAD_B);

    bool moved = false;
    if (up)   { g_sel = (g_sel - 1 + count) % count; moved = true; }
    if (down) { g_sel = (g_sel + 1) % count; moved = true; }

    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + kMaxVisibleRows) g_scroll = g_sel - kMaxVisibleRows + 1;

    bool changed = moved;
    const auto& cur = items[static_cast<size_t>(g_sel)];
    if (left && cur.onStep)  { cur.onStep(-1); changed = true; }
    if (right && cur.onStep) { cur.onStep(1);  changed = true; }
    if (enter && cur.onEnter) {
        cur.onEnter();
        return true;
    }
    if (back) {
        popPage();
        return true;
    }
    return changed;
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

    bool toggleKey = core::keyPressed(VK_F5);
    bool togglePad = core::padDown(XINPUT_GAMEPAD_RIGHT_SHOULDER) && core::padPressed(XINPUT_GAMEPAD_DPAD_LEFT);
    if (toggleKey || togglePad) {
        g_menuOpen  = !g_menuOpen;
        g_menuDirty = true;
    }

    if (!g_menuOpen) {
        core::setInputBlocked(false);
        if (g_menuWasOpen) {
            renderMenu({});
            g_menuWasOpen = false;
        }
        return;
    }

    static std::vector<MenuItem> s_cachedItems;
    ULONGLONG now = GetTickCount64();
    bool isDynamicPage = (g_page == Page::PlayerCash || g_page == Page::Progress ||
                          g_page == Page::Fitness    || g_page == Page::WorldTime ||
                          g_page == Page::Settings   || g_page == Page::SpawnWeapList);
    if (!g_menuWasOpen || g_menuDirty || (isDynamicPage && now >= g_menuRefreshAt)) {
        if (!g_menuWasOpen && g_page == Page::TargetOutfitRemove) {
            refreshNearbyPeds(true);
        }
        s_cachedItems = buildItems(g_page);
        g_menuDirty = false;
        g_menuRefreshAt = now + 500;
        renderMenu(s_cachedItems);
        g_menuWasOpen = true;
    }

    bool changed = (!toggleKey && !togglePad) ? handleMenuInput(s_cachedItems) : false;
    core::setInputBlocked(g_menuOpen);
    if (!g_menuOpen) {
        renderMenu({});
        g_menuWasOpen = false;
        return;
    }
    if (changed || g_menuDirty) {
        s_cachedItems = buildItems(g_page);
        g_menuDirty = false;
        g_menuRefreshAt = now + 500;
        renderMenu(s_cachedItems);
    }
}

}  // namespace trainer
