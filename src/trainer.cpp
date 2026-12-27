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
    {"am_sunny",             "晴朗",       "Sunny"},
    {"am_clear",             "晴空万里",   "Clear"},
    {"am_highpressure",      "高压晴天",   "High Pressure"},
    {"am_mixed",             "多云",       "Partly Cloudy"},
    {"am_fog",               "薄雾",       "Light Fog"},
    {"am_veryfoggy",         "大雾",       "Heavy Fog"},
    {"am_heavyrain",         "暴雨",       "Heavy Rain"},
    {"am_thunder_storm",     "雷暴",       "Thunderstorm"},
    {"am_thunder_lightning", "闪电风暴",   "Lightning Storm"},
    {"am_tropical_storm",    "热带风暴",   "Tropical Storm"},
    {"am_hurricane",         "飓风",       "Hurricane"},
    {"am_highpressure_cool", "凉爽高压",   "Cool High Pressure"},
    {"am_clear_cool",        "凉爽晴天",   "Cool Clear"},
    {"am_scattered_clouds",  "零散云层",   "Scattered Clouds"},
    {"am_clouds",            "多云天",     "Cloudy"},
    {"am_mixed_heavy",       "浓云",       "Heavy Clouds"},
    {"am_overcast_light",    "轻度阴天",   "Light Overcast"},
    {"am_overcast_bright",   "明亮阴天",   "Bright Overcast"},
    {"am_overcast",          "阴天",       "Overcast"},
    {"am_haze",              "轻霾",       "Haze"},
    {"am_haze_cool",         "凉爽薄霾",   "Cool Haze"},
    {"am_veryhaze",          "重霾",       "Heavy Haze"},
    {"am_misty",             "雾气",       "Misty"},
    {"am_patchymist",        "局部薄雾",   "Patchy Mist"},
    {"am_seafog",            "海雾",       "Sea Fog"},
    {"am_drizzle",           "毛毛雨",     "Drizzle"},
    {"am_shower",            "阵雨",       "Showers"},
    {"am_heavyshowera",      "强阵雨",     "Heavy Showers"},
    {"am_heavyshowerb",      "密集强阵雨", "Heavy Showers II"},
    {"am_rain",              "中雨",       "Rain"},
    {"am_convection",        "雷云积聚",   "Building Storm"},
    {"am_thunder",           "雷鸣",       "Thunder"},
    {"sandstorm",            "沙尘暴",     "Sandstorm"},
};

constexpr float   kMoveRates[]   = {1.0f, 1.4f, 1.8f, 2.3f, 3.0f};
constexpr float   kVehPowers[]   = {1.0f, 2.0f, 4.0f, 8.0f, 16.0f};
constexpr float   kTimeScales[]  = {0.25f, 0.5f, 1.0f, 1.5f, 2.0f};
constexpr int64_t kCashAmounts[] = {100, 500, 1000, 5000, 10000, cash::kLimit};
constexpr int     kCashAmountCount = static_cast<int>(sizeof(kCashAmounts) / sizeof(kCashAmounts[0]));

struct SavedPos {
    bool  valid = false;
    float x = 0, y = 0, z = 0;
};

template <class T>
using ModelList = std::vector<const T*>;

template <class T>
bool contains(const ModelList<T>& list, const T* entry) {
    return std::find(list.begin(), list.end(), entry) != list.end();
}

template <class T, size_t Count>
ModelList<T> availableFavorites(const ModelList<T>& favorites, const ModelList<T> (&lists)[Count]) {
    ModelList<T> available;
    for (const T* entry : favorites) {
        if (std::any_of(std::begin(lists), std::end(lists), [entry](const auto& list) { return contains(list, entry); }))
            available.push_back(entry);
    }
    return available;
}

struct State {
    bool  zh             = true;
    bool  godMode        = false;
    bool  autoRegen      = false;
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
    bool  keepVehicleClean   = false;
    bool  speedometer        = false;
    bool  seatbelt           = false;
    bool  warpIntoVeh        = true;
    bool  replaceLastVeh     = true;
    bool  policeCarNoWanted  = true;
    int   vehPowerIdx        = 0;

    bool  pauseClock     = false;
    int   weatherIdx     = -1;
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

    ModelList<VehModel> favoriteVehicles;
    ModelList<WeaponModel> favoriteWeapons;
    SavedPos slots[3];
} g_st;

struct TeleportPoint {
    Ped owner{};
    Vector3 pos{};
    float heading = 0.f;
} g_lastTeleport;

enum class TeleportMode { Waypoint, Exact, Undo, Forward, Up };

struct TeleportTask {
    TeleportMode mode = TeleportMode::Waypoint;
    bool active = false;
    bool returning = false;
    bool found = false;
    Entity mover{};
    TeleportPoint origin{};
    TeleportPoint previous{};
    Vector3 dest{};
    Vector3 landing{};
    std::string label;
    ULONGLONG started = 0;
    ULONGLONG stableSince = 0;
    ULONGLONG groundSince = 0;
    float groundZ = 0.f;
    ULONGLONG watchUntil = 0;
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
Entity g_noclipMover{};
struct PlayerEffects {
    Ped ped{};
    bool god = false;
    bool hidden = false;
    bool noRagdoll = false;
    bool belt = false;
    bool infAmmo = false;
    bool police = false;
    bool everyone = false;
    bool noWanted = false;
    bool speed = false;
    float boost = 0.0f;
    float groundSpeed = 0.f;
    ULONGLONG lastPush = 0;
    struct Regeneration {
        int health = 0;
        ULONGLONG nextCheck = 0;
        ULONGLONG nextHeal = 0;
    } regen;
    struct Fall {
        bool airborne = false;
        float peak = 0.f;
        float last = 0.f;
        ULONGLONG landed = 0;
    } fall;
} g_player;
struct VehicleEffects {
    Vehicle vehicle{};
    bool god = false;
    int power = 0;
    ULONGLONG nextClean = 0;
    struct SpeedSample {
        ULONGLONG nextCheck = 0;
        ULONGLONG measuredAt = 0;
        Vector3 position{};
        float measured = -1.f;
    } speed;
} g_vehicle;
struct WantedState {
    int previousCap = -1;
    ULONGLONG clearUntil = 0;
    ULONGLONG watchUntil = 0;
    bool retried = false;
    bool sixStars = false;
} g_wanted;
Hash g_cycleWeather = 0;
bool g_applyGravity = false;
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

bool saveConfig(bool showToast = false) {
    const auto path = configPath();
    const auto temp = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    std::ofstream f(temp.c_str(), std::ios::out | std::ios::trunc);
    if (!f) {
        overlay::toast(L("无法写入配置文件", "Could not write settings"));
        return false;
    }
    f << "zh=" << (g_st.zh ? 1 : 0) << "\n";
    f << "godMode=" << (g_st.godMode ? 1 : 0) << "\n";
    f << "autoRegen=" << (g_st.autoRegen ? 1 : 0) << "\n";
    f << "neverWanted=" << (g_st.neverWanted ? 1 : 0) << "\n";
    f << "policeIgnore=" << (g_st.policeIgnore ? 1 : 0) << "\n";
    f << "everyoneIgnore=" << (g_st.everyoneIgnore ? 1 : 0) << "\n";
    f << "noRagdoll=" << (g_st.noRagdoll ? 1 : 0) << "\n";
    f << "autoGrantWardrobe=" << (g_st.autoGrantWardrobe ? 1 : 0) << "\n";
    f << "autoRefillCash=" << (g_st.autoRefillCash ? 1 : 0) << "\n";
    f << "cashAmountIdx=" << g_st.cashAmountIdx << "\n";
    f << "moveRateIdx=" << g_st.moveRateIdx << "\n";
    f << "gravityLevel=" << g_st.gravityLevel << "\n";
    f << "infAmmo=" << (g_st.infAmmo ? 1 : 0) << "\n";
    f << "explosiveAmmo=" << (g_st.explosiveAmmo ? 1 : 0) << "\n";
    f << "pedsFlee=" << (g_st.pedsFlee ? 1 : 0) << "\n";
    f << "vehGod=" << (g_st.vehGod ? 1 : 0) << "\n";
    f << "keepVehicleClean=" << (g_st.keepVehicleClean ? 1 : 0) << "\n";
    f << "speedometer=" << (g_st.speedometer ? 1 : 0) << "\n";
    f << "seatbelt=" << (g_st.seatbelt ? 1 : 0) << "\n";
    f << "warpIntoVeh=" << (g_st.warpIntoVeh ? 1 : 0) << "\n";
    f << "replaceLastVeh=" << (g_st.replaceLastVeh ? 1 : 0) << "\n";
    f << "policeCarNoWanted=" << (g_st.policeCarNoWanted ? 1 : 0) << "\n";
    f << "vehPowerIdx=" << g_st.vehPowerIdx << "\n";
    f << "noTraffic=" << (g_st.noTraffic ? 1 : 0) << "\n";
    f << "noPeds=" << (g_st.noPeds ? 1 : 0) << "\n";
    for (auto* m : g_st.favoriteVehicles) f << "favoriteVehicle=" << m->id << "\n";
    for (auto* w : g_st.favoriteWeapons) f << "favoriteWeapon=" << w->hash << "\n";
    f.precision(9);
    for (int i = 0; i < 3; ++i) {
        if (g_st.slots[i].valid) {
            f << "slot" << i << "=" << g_st.slots[i].x << " " << g_st.slots[i].y << " " << g_st.slots[i].z << "\n";
        }
    }
    f.close();
    if (!f || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp.c_str());
        overlay::toast(L("配置保存失败", "Could not save settings"));
        return false;
    }
    if (showToast) overlay::toast(L("配置已保存", "Configuration saved"));
    return true;
}

template <class T>
void setFavorite(ModelList<T>& favorites, const T* entry, bool add) {
    if (contains(favorites, entry) == add) return;
    auto previous = favorites;
    if (add) favorites.push_back(entry);
    else std::erase(favorites, entry);
    if (!saveConfig()) {
        favorites.swap(previous);
        return;
    }
    overlay::toast(add ? L("已加入收藏", "Added to favorites") : L("已取消收藏", "Removed from favorites"));
}

bool validPosition(Vector3 pos);

void loadConfig() {
    std::ifstream f(configPath().c_str());
    if (!f) return;
    g_st.favoriteVehicles.clear();
    g_st.favoriteWeapons.clear();
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        if (k == "zh") g_st.zh = (v != "0");
        else if (k == "godMode") g_st.godMode = (v == "1");
        else if (k == "autoRegen") g_st.autoRegen = (v == "1");
        else if (k == "neverWanted") g_st.neverWanted = (v == "1");
        else if (k == "policeIgnore") g_st.policeIgnore = (v == "1");
        else if (k == "everyoneIgnore") g_st.everyoneIgnore = (v == "1");
        else if (k == "noRagdoll") g_st.noRagdoll = (v == "1");
        else if (k == "autoGrantWardrobe") g_st.autoGrantWardrobe = (v == "1");
        else if (k == "autoRefillCash") g_st.autoRefillCash = (v == "1");
        else if (k == "cashAmountIdx") g_st.cashAmountIdx = std::clamp(std::atoi(v.c_str()), 0, kCashAmountCount - 1);
        else if (k == "moveRateIdx") g_st.moveRateIdx = std::clamp(std::atoi(v.c_str()), 0, 4);
        else if (k == "gravityLevel") g_st.gravityLevel = std::clamp(std::atoi(v.c_str()), 0, 3);
        else if (k == "infAmmo") g_st.infAmmo = (v == "1");
        else if (k == "explosiveAmmo") g_st.explosiveAmmo = (v == "1");
        else if (k == "pedsFlee") g_st.pedsFlee = (v == "1");
        else if (k == "vehGod") g_st.vehGod = (v == "1");
        else if (k == "keepVehicleClean") g_st.keepVehicleClean = (v == "1");
        else if (k == "speedometer") g_st.speedometer = (v == "1");
        else if (k == "seatbelt") g_st.seatbelt = (v == "1");
        else if (k == "warpIntoVeh") g_st.warpIntoVeh = (v != "0");
        else if (k == "replaceLastVeh") g_st.replaceLastVeh = (v != "0");
        else if (k == "policeCarNoWanted") g_st.policeCarNoWanted = (v != "0");
        else if (k == "vehPowerIdx") g_st.vehPowerIdx = std::clamp(std::atoi(v.c_str()), 0, 4);
        else if (k == "noTraffic") g_st.noTraffic = (v == "1");
        else if (k == "noPeds") g_st.noPeds = (v == "1");
        else if (k == "favoriteVehicle") {
            for (const auto& cat : kVehCategories) {
                for (int i = 0; i < cat.count; ++i) {
                    const auto* m = &cat.models[i];
                    if (v == m->id && !contains(g_st.favoriteVehicles, m)) g_st.favoriteVehicles.push_back(m);
                }
            }
        } else if (k == "favoriteWeapon") {
            for (const auto& cat : kWeaponCategories) {
                for (int i = 0; i < cat.count; ++i) {
                    const auto* w = &cat.weapons[i];
                    if (v == std::to_string(w->hash) && !contains(g_st.favoriteWeapons, w)) g_st.favoriteWeapons.push_back(w);
                }
            }
        } else if (k.rfind("slot", 0) == 0 && k.size() == 5) {
            int idx = k[4] - '0';
            if (idx >= 0 && idx < 3) {
                float x = 0, y = 0, z = 0;
                if (sscanf(v.c_str(), "%f %f %f", &x, &y, &z) == 3 && validPosition({x, y, z})) {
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
    if (!core::lastNativeSucceeded()) return {};
    return v.valid() ? v : p;
}

bool validPosition(Vector3 pos) {
    return std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z) &&
           std::abs(pos.x) < 50000.0f && std::abs(pos.y) < 50000.0f && std::abs(pos.z) < 10000.0f;
}

bool readPosition(Entity e, Vector3& pos) {
    pos = N::GET_ENTITY_COORDS(e, FALSE);
    return core::lastNativeSucceeded() && validPosition(pos);
}

void teleportRaw(Entity e, Vector3 pos) {
    if (e.valid() && validPosition(pos)) N::SET_ENTITY_COORDS(e, pos, FALSE, FALSE, FALSE, FALSE, -1.0f);
}

bool probeSurface(Vector3 pos, float& z) {
    alignas(16) float height[4]{}, normal[4]{}, water[4]{};
    pos.z = 1000.0f;
    if (!N::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(pos, reinterpret_cast<Any>(height), reinterpret_cast<Any>(normal)) ||
        !std::isfinite(height[0]) || height[0] <= -250.0f || height[0] >= pos.z) return false;
    z = height[0];
    for (float ref : {z + 3.f, std::max(z, 0.f) + 40.f}) {
        pos.z = ref;
        if (N::GET_WATER_HEIGHT_NO_WAVES(pos, water) && std::isfinite(water[0]) &&
            water[0] > z + 0.3f && water[0] < z + 80.f && water[0] > -20.f && water[0] < 300.f) {
            z = water[0];
            return true;
        }
    }
    if (z < 0.0f) z = 0.0f;
    return true;
}

void releaseNoclip();

bool teleportBusy() {
    if (g_tp.active) overlay::toast(L("正在传送，请稍候", "Teleport in progress"));
    return g_tp.active;
}

bool isJump(TeleportMode mode) {
    return mode == TeleportMode::Forward || mode == TeleportMode::Up;
}

void startSafeTeleport(Vector3 dest, const std::string& label, TeleportMode mode = TeleportMode::Waypoint) {
    if (teleportBusy()) return;
    const Ped owner = N::PLAYER_PED_ID();
    const Entity mover = currentMover();
    if (!owner.valid() || !mover.valid() || !N::DOES_ENTITY_EXIST(mover) || N::IS_ENTITY_DEAD(mover) ||
        N::IS_PLAYER_SWITCH_IN_PROGRESS() || N::IS_PED_DEAD_OR_DYING(owner, TRUE)) {
        overlay::toast(L("当前无法传送", "Teleport unavailable"));
        return;
    }
    Vector3 origin{};
    const bool haveOrigin = readPosition(mover, origin);
    const float heading = N::GET_ENTITY_HEADING(mover);
    bool resolved = haveOrigin && core::lastNativeSucceeded() && std::isfinite(heading);
    if (mode == TeleportMode::Undo) {
        if (g_lastTeleport.owner != owner) {
            overlay::toast(L("没有可撤销的传送", "No teleport to undo"));
            return;
        }
        dest = g_lastTeleport.pos;
    } else if (mode == TeleportMode::Forward) {
        dest = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(mover, {0.f, 15.f, 0.5f});
        resolved = resolved && core::lastNativeSucceeded();
    } else if (mode == TeleportMode::Up) {
        dest = origin;
        dest.z += 40.f;
    }
    if (!resolved || !validPosition(dest)) {
        overlay::toast(L("传送坐标无效", "Invalid teleport position"));
        return;
    }
    releaseNoclip();
    g_vehicle.speed = {};
    g_tp = {};
    g_tp.active = true;
    g_tp.mode = mode;
    g_tp.mover = mover;
    g_tp.origin = {owner, origin, heading};
    g_tp.previous = g_lastTeleport;
    g_tp.dest = dest;
    g_tp.label = label;
    g_tp.started = GetTickCount64();
    if (isJump(mode)) {
        teleportRaw(mover, dest);
        return;
    }
    N::FREEZE_ENTITY_POSITION(mover, TRUE);
    N::SET_ENTITY_VELOCITY(mover, {});
    overlay::toast(std::string(L("正在传送: ", "Teleporting: ")) + label);
}

void returnFromTeleport(ULONGLONG now) {
    g_tp.active = true;
    g_tp.returning = true;
    g_tp.watchUntil = 0;
    g_tp.started = now;
    g_lastTeleport = g_tp.previous;
    g_tp.dest = g_tp.origin.pos;
    g_tp.mode = TeleportMode::Exact;
    g_tp.found = false;
    g_tp.stableSince = g_tp.groundSince = 0;
    N::FREEZE_ENTITY_POSITION(g_tp.mover, TRUE);
    N::REQUEST_COLLISION_AT_COORD(g_tp.origin.pos);
    teleportRaw(g_tp.mover, g_tp.origin.pos);
    N::SET_ENTITY_HEADING(g_tp.mover, g_tp.origin.heading);
    overlay::toast(L("落点未就绪，正在返回原位", "Landing unavailable. Returning to start…"));
}

void tickTeleport() {
    if (!g_tp.active && !g_tp.watchUntil) return;
    const auto now = GetTickCount64();
    const Entity e = g_tp.mover;
    const bool exists = N::DOES_ENTITY_EXIST(e) != 0;
    const bool checked = core::lastNativeSucceeded();
    if (!exists || g_tp.origin.owner != N::PLAYER_PED_ID() || e != currentMover() ||
        N::IS_PLAYER_SWITCH_IN_PROGRESS() || N::IS_ENTITY_DEAD(e) || N::IS_PED_DEAD_OR_DYING(g_tp.origin.owner, TRUE)) {
        if (g_tp.active && exists && !isJump(g_tp.mode)) {
            N::REQUEST_COLLISION_AT_COORD(g_tp.origin.pos);
            teleportRaw(e, g_tp.origin.pos);
            N::SET_ENTITY_HEADING(e, g_tp.origin.heading);
            N::FREEZE_ENTITY_POSITION(e, FALSE);
        } else if (g_tp.active && !checked && !isJump(g_tp.mode) && e == currentMover()) {
            N::FREEZE_ENTITY_POSITION(e, FALSE);
        }
        if (g_tp.active) overlay::toast(L("传送已中止", "Teleport cancelled"));
        g_tp = {};
        return;
    }

    if (isJump(g_tp.mode)) {
        Vector3 pos{};
        const auto& dest = g_tp.dest;
        if (readPosition(e, pos) && std::hypot(pos.x - dest.x, pos.y - dest.y, pos.z - dest.z) < 5.f) {
            g_lastTeleport = g_tp.origin;
        } else if (now - g_tp.started < 500) {
            return;
        } else {
            overlay::toast(L("未确认传送成功", "Teleport unconfirmed"));
        }
        g_tp = {};
        return;
    }

    if (g_tp.watchUntil) {
        Vector3 cur{};
        const Vector3 at = g_tp.landing;
        if (now >= g_tp.watchUntil || g_st.noclip || !readPosition(e, cur) || std::hypot(cur.x - at.x, cur.y - at.y) > 6.0f) {
            g_tp = {};
        } else if (cur.z < at.z - 5.0f) {
            returnFromTeleport(now);
        }
        return;
    }

    const auto elapsed = now - g_tp.started;
    Vector3 at = g_tp.dest;
    const bool exact = g_tp.mode != TeleportMode::Waypoint;
    if (!exact) {
        constexpr float heights[] = {40, 140, 8, 280, 450, 650, 850};
        at.z = heights[(elapsed / 750) % std::size(heights)];
    }
    float z = 0.f;
    const bool surface = probeSurface(at, z);
    if (!surface) {
        g_tp.groundSince = 0;
    } else if (!g_tp.groundSince || std::abs(g_tp.groundZ - z) > 0.25f) {
        g_tp.groundSince = now;
        g_tp.groundZ = z;
    }
    const bool candidate = exact || surface;
    if (surface && !exact) at.z = z + (e == g_tp.origin.owner ? 1.0f : 1.35f);
    if (!candidate || !g_tp.found || std::abs(at.z - g_tp.landing.z) > 0.25f) {
        g_tp.stableSince = now;
    }
    g_tp.found = candidate;
    g_tp.landing = at;
    N::REQUEST_COLLISION_AT_COORD(at);
    teleportRaw(e, at);
    // Some locations return stable terrain before the collision flag updates.
    const bool stableGround = g_tp.groundSince && now - g_tp.groundSince >= 600;
    Vector3 pos{};
    const bool arrived = readPosition(e, pos) && std::hypot(pos.x - at.x, pos.y - at.y, pos.z - at.z) < 5.f;
    const bool loaded = candidate && arrived && now - g_tp.stableSince >= 250 &&
                        (N::HAS_COLLISION_LOADED_AROUND_ENTITY(e) || stableGround);
    if (!loaded) {
        if (elapsed < (g_tp.returning ? 3000ull : 10000ull)) return;
        if (!g_tp.returning) return returnFromTeleport(now);
    }
    if (g_tp.returning) N::SET_ENTITY_HEADING(e, g_tp.origin.heading);
    else if (g_tp.mode == TeleportMode::Undo) N::SET_ENTITY_HEADING(e, g_tp.previous.heading);
    N::SET_ENTITY_VELOCITY(e, {});
    N::FREEZE_ENTITY_POSITION(e, FALSE);
    g_tp.active = false;
    if (g_tp.returning) {
        overlay::toast(loaded ? L("传送失败，已返回原位", "Teleport failed. Returned to start.")
                              : L("未能确认返回原位", "Return to start unconfirmed"));
        g_tp = {};
    } else {
        g_lastTeleport = g_tp.mode == TeleportMode::Undo ? TeleportPoint{} : g_tp.origin;
        g_tp.watchUntil = now + 2500;
        overlay::toast(std::string(L("已到达: ", "Arrived: ")) + g_tp.label);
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

void adjustCash(int64_t delta) {
    std::string error = cash::request(delta, g_st.zh);
    if (!error.empty()) {
        overlay::toast(error);
        return;
    }
    g_lastAutoCashMs = GetTickCount64() + 10000;
    overlay::toast(L("正在确认钱包余额…", "Checking wallet balance…"));
}

void checkCash() {
    const auto result = cash::tick();
    if (!result.finished) return;
    g_menuDirty = true;
    if (result.automatic) return;
    if (result.actual < 0) {
        overlay::toast(L("钱包已切换或暂不可用，未确认余额", "Wallet changed or unavailable. Balance unconfirmed."));
    } else if (result.actual != result.expected) {
        overlay::toast(std::string(L("现金调整未确认，当前余额 ", "Cash unconfirmed. Balance ")) + formatCash(result.actual));
    } else {
        overlay::toast(std::string(L("随身现金 ", "Cash ")) + formatCash(result.before) + " → " + formatCash(result.actual));
    }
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

void tickRegeneration(Ped p) {
    auto& regen = g_player.regen;
    if (!g_st.autoRegen) {
        regen = {};
        return;
    }
    const auto now = GetTickCount64();
    if (now < regen.nextCheck) return;
    regen.nextCheck = now + 100;
    if (N::IS_PLAYER_SWITCH_IN_PROGRESS() || !N::DOES_ENTITY_EXIST(p) ||
        N::IS_ENTITY_DEAD(p) || N::IS_PED_DEAD_OR_DYING(p, TRUE)) {
        regen.health = 0;
        return;
    }
    const int health = N::GET_ENTITY_HEALTH(p);
    if (regen.health <= 0 || health < regen.health) regen.nextHeal = now + 1500;
    regen.health = health;
    if (health <= 0 || now < regen.nextHeal) return;
    const int maxHp = N::GET_ENTITY_MAX_HEALTH(p, FALSE);
    regen.nextHeal = now + 500;
    if (health >= maxHp) return;
    regen.health += std::min(maxHp - health, std::max(1, maxHp / 25));
    N::SET_ENTITY_HEALTH(p, regen.health, Entity{}, FALSE, FALSE);
}

void cleanVehicle(Vehicle v) {
    N::REMOVE_DECALS_FROM_VEHICLE(v);
    N::SET_VEHICLE_DIRT_LEVEL(v, 0.f);
    // Some models lack the dirt record required by the wetness and mud natives.
    if (core::gameBuild() != 1794606036u) return;
    bool hasDirtRecord = N::VI_GET_INTERIOR_DIRT(v) > 0.f;
    if (!hasDirtRecord) {
        N::VI_SET_INTERIOR_DIRT(v, 0.5f);
        hasDirtRecord = N::VI_GET_INTERIOR_DIRT(v) > 0.f;
        N::VI_SET_INTERIOR_DIRT(v, 0.f);
    }
    if (!hasDirtRecord) return;
    N::VI_CLEAR_VEHICLE_DIRT(v);
    N::SET_VEHICLE_WET_LEVEL(v, 0.f);
}

void repairVehicle() {
    Ped p = N::PLAYER_PED_ID();
    Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
    if (!v.valid()) {
        overlay::toast(L("当前未乘坐载具", "Not in a vehicle"));
        return;
    }
    N::SET_VEHICLE_FIXED(v);
    cleanVehicle(v);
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

void releaseWantedCap() {
    if (g_wanted.previousCap >= 0) {
        N::SET_MAX_WANTED_LEVEL(g_wanted.previousCap);
        g_wanted.previousCap = -1;
    }
    g_wanted.sixStars = false;
}

bool rememberWantedCap() {
    if (g_wanted.previousCap >= 0) return true;
    const int limit = N::GET_MAX_WANTED_LEVEL();
    if (!core::lastNativeSucceeded() || limit < 0 || limit > 6) return false;
    g_wanted.previousCap = limit;
    return true;
}

void setWantedSuppressed(Ped p, bool active) {
    if (active) {
        if (rememberWantedCap()) N::SET_MAX_WANTED_LEVEL(0);
        g_wanted.sixStars = false;
        N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
        N::CLEAR_PLAYER_WANTED_LEVEL(p);
    } else if (g_player.noWanted) {
        N::SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
        releaseWantedCap();
    }
    g_player.noWanted = active;
}

void clearWantedNow() {
    const Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return;
    g_wanted.clearUntil = GetTickCount64() + 1000;
    g_wanted.watchUntil = 0;
    g_wanted.retried = false;
    setWantedSuppressed(p, true);
    overlay::toast(L("正在清除通缉…", "Clearing wanted level…"));
}

void changeWanted(int dir) {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return;
    const int current = N::GET_PLAYER_WANTED_LEVEL(p);
    if (!core::lastNativeSucceeded() || current < 0 || current > 6) {
        overlay::toast(L("无法读取通缉星级", "Wanted level unavailable"));
        return;
    }
    const int level = std::clamp(current + dir, 0, 6);
    if (level == 0) return clearWantedNow();
    if (g_st.policeCarNoWanted && spawn::isInSpawnedPoliceCar()) {
        overlay::toast(L("当前警车已启用免通缉", "Wanted levels disabled in this police car"));
        return;
    }
    if (level == 6 && !core::nativeExists(0xEA51341D15921F32ull)) {
        overlay::toast(L("当前版本不支持六星通缉", "Six stars unavailable"));
        return;
    }
    if (g_st.neverWanted) {
        g_st.neverWanted = false;
        saveConfig();
    }
    g_wanted.clearUntil = g_wanted.watchUntil = 0;
    setWantedSuppressed(p, false);
    if (level == 6 && !rememberWantedCap()) {
        overlay::toast(L("无法读取通缉上限", "Wanted limit unavailable"));
        return;
    }
    // The raise native cannot lower an existing level.
    N::CLEAR_PLAYER_WANTED_LEVEL(p);
    if (level == 6) {
        N::SET_MAX_WANTED_LEVEL(6);
        N::SET_MAX_WANTED_SCORE(20000);
        g_wanted.sixStars = true;
    } else if (g_wanted.sixStars) {
        releaseWantedCap();
    }
    N::VI_RAISE_PLAYER_WANTED_LEVEL(p, level);
}

void tickWanted(Ped p, bool policeCar) {
    const auto now = GetTickCount64();
    if (g_wanted.clearUntil && now >= g_wanted.clearUntil) {
        g_wanted.clearUntil = 0;
        g_wanted.watchUntil = now + 1500;
    }
    const bool suppress = g_st.neverWanted || policeCar || g_wanted.clearUntil != 0;
    setWantedSuppressed(p, suppress);
    if (g_wanted.watchUntil) {
        int stars = N::GET_PLAYER_WANTED_LEVEL(p);
        if (!core::lastNativeSucceeded()) stars = -1;
        if (stars > 0 && !suppress && !g_wanted.retried) {
            g_wanted.retried = true;
            g_wanted.clearUntil = now + 1000;
            g_wanted.watchUntil = 0;
            setWantedSuppressed(p, true);
        } else if (now >= g_wanted.watchUntil) {
            g_wanted.watchUntil = 0;
            overlay::toast(stars == 0 ? L("通缉已清除", "Wanted level cleared")
                                      : L("未能清除通缉", "Wanted level still active"));
        }
    }
    if (g_wanted.sixStars && N::GET_PLAYER_WANTED_LEVEL(p) == 0 && core::lastNativeSucceeded()) releaseWantedCap();
}

void applyWeather(int idx) {
    const int count = static_cast<int>(std::size(kWeathers));
    idx = (idx + count) % count;
    const Hash before = N::GET_NEXT_WEATHER_TYPE_HASH_NAME();
    const Hash requested = joaat(kWeathers[idx].id);
    N::SET_WEATHER_TYPE(requested, TRUE);
    const Hash next = N::GET_NEXT_WEATHER_TYPE_HASH_NAME();
    if (!next || (next != requested && next == before && N::GET_PREV_WEATHER_TYPE_HASH_NAME() == before)) {
        overlay::toast(L("游戏未确认天气切换", "Weather change unconfirmed"));
        return;
    }
    if (g_st.weatherIdx < 0) g_cycleWeather = before;
    g_st.weatherIdx = idx;
    overlay::toast(std::string(L("天气已切换: ", "Weather: ")) + L(kWeathers[idx].zh, kWeathers[idx].en));
}

Hash forcedWeather() {
    alignas(16) Hash persistent[4]{}, other[4]{};
    N::GET_FORCED_WEATHER(persistent, other);
    return persistent[0];
}

void restoreWeather() {
    N::CLEAR_OVERRIDE_WEATHER();
    N::CLEAR_WEATHER_TYPE_PERSIST();
    const Hash next = N::GET_NEXT_WEATHER_TYPE_HASH_NAME();
    for (Hash type : {g_cycleWeather, next}) {
        if (!forcedWeather()) break;
        if (type) N::SET_WEATHER_TYPE(type, FALSE);
    }
    if (forcedWeather()) {
        N::SET_RANDOM_WEATHER_TYPE(FALSE, FALSE);
        const Hash type = N::GET_NEXT_WEATHER_TYPE_HASH_NAME();
        if (type) N::SET_WEATHER_TYPE(type, FALSE);
    }
    if (forcedWeather()) {
        overlay::toast(L("游戏仍在强制指定天气", "Weather override still active"));
        return;
    }
    g_cycleWeather = 0;
    g_st.weatherIdx = -1;
    overlay::toast(L("已恢复动态天气", "Dynamic weather restored"));
}

void releaseNoclip() {
    if (g_noclipMover.valid() && N::DOES_ENTITY_EXIST(g_noclipMover)) {
        N::SET_ENTITY_COLLISION(g_noclipMover, TRUE, TRUE, FALSE);
        N::FREEZE_ENTITY_POSITION(g_noclipMover, FALSE);
        N::SET_ENTITY_VELOCITY(g_noclipMover, {});
    }
    g_noclipMover = {};
}

void tickNoclip(Entity mover) {
    if (mover != g_noclipMover || !g_st.noclip) {
        if (g_noclipMover.valid()) releaseNoclip();
    }
    if (!mover.valid() || !g_st.noclip || g_tp.active) return;
    g_noclipMover = mover;
    N::FREEZE_ENTITY_POSITION(mover, TRUE);
    N::SET_ENTITY_COLLISION(mover, FALSE, FALSE, FALSE);
    const float fwd = float(core::keyDown('W')) - float(core::keyDown('S'));
    const float right = float(core::keyDown('D')) - float(core::keyDown('A'));
    const float up = float(core::keyDown(VK_SPACE)) - float(core::keyDown(VK_CONTROL));
    if (fwd == 0 && right == 0 && up == 0) return;

    Vector3 pos{};
    if (!readPosition(mover, pos)) return;
    Vector3 cam = N::GET_GAMEPLAY_CAM_COORD();
    float dx = pos.x - cam.x, dy = pos.y - cam.y, dz = pos.z + 0.4f - cam.z;
    const float horizontal = std::hypot(dx, dy);
    const float len = std::hypot(horizontal, dz);
    Vector3 forward{}, side{};
    if (horizontal > 0.15f && len > 0.75f) {
        forward = {dx / len, dy / len, dz / len};
        side = {dy / horizontal, -dx / horizontal, 0.0f};
    } else {
        const auto rot = N::GET_GAMEPLAY_CAM_ROT(2);
        const float pitch = rot.x * 0.01745329252f, yaw = rot.z * 0.01745329252f;
        side = {std::cos(yaw), std::sin(yaw), 0.0f};
        forward = {-side.y * std::cos(pitch), side.x * std::cos(pitch), std::sin(pitch)};
    }
    Vector3 dir{forward.x * fwd + side.x * right, forward.y * fwd + side.y * right, forward.z * fwd + up};
    const float dt = N::GET_FRAME_TIME();
    if (!std::isfinite(dt) || dt <= 0.0f) return;
    const float step = (core::keyDown(VK_SHIFT) ? 75.0f : 22.0f) * std::min(dt, 0.08f)
                       / std::max(1.0f, std::hypot(dir.x, dir.y, dir.z));
    teleportRaw(mover, {pos.x + dir.x * step, pos.y + dir.y * step, pos.z + dir.z * step});
}

void tickMoveRate(Ped p, bool enabled) {
    if (!enabled) {
        if (g_player.speed) N::SET_PED_MOVE_RATE_OVERRIDE(p, 1.0f);
        g_player.boost = 0.0f;
        g_player.speed = false;
        g_player.lastPush = 0;
        return;
    }
    g_player.speed = true;
    // The animation override ignores rates above 1.15. Boost only grounded movement.
    const float rate = kMoveRates[g_st.moveRateIdx];
    N::SET_PED_MOVE_RATE_OVERRIDE(p, std::min(1.15f, rate));
    const auto now = GetTickCount64();
    const Vector3 vel = N::GET_ENTITY_SPEED_VECTOR(p, FALSE);
    const float speed = std::hypot(vel.x, vel.y);
    const bool airborne = N::IS_ENTITY_IN_AIR(p) || N::IS_PED_JUMPING(p) || N::IS_PED_FALLING(p);
    if (!std::isfinite(speed) || !N::IS_PED_ON_FOOT(p) || N::IS_PED_RAGDOLL(p) ||
        N::IS_PED_SWIMMING(p) || N::IS_PED_DIVING(p) || N::IS_PED_GETTING_UP(p) ||
        N::IS_PED_CLIMBING(p) || N::IS_PED_VAULTING(p) || N::IS_PED_IN_PARACHUTE_FREE_FALL(p)) {
        g_player.boost = 0.f;
        g_player.lastPush = 0;
        return;
    }
    if (airborne) {
        // Ground motion resets each frame. In the air a late push would accumulate.
        if (g_player.lastPush && now - g_player.lastPush < 600 && speed > g_player.groundSpeed + 0.5f &&
            std::isfinite(vel.z)) {
            const float ratio = g_player.groundSpeed / speed;
            N::SET_ENTITY_VELOCITY(p, {vel.x * ratio, vel.y * ratio, vel.z});
        }
        g_player.boost = 0.f;
        return;
    }
    const float base = N::IS_PED_SPRINTING(p) ? 7.0f : N::IS_PED_RUNNING(p) ? 4.5f :
                       N::IS_PED_WALKING(p) ? 1.6f : 0.0f;
    const float dt = N::GET_FRAME_TIME();
    g_player.lastPush = 0;
    if (!std::isfinite(dt) || dt <= 0.0f || base == 0 || speed < base * 0.5f) {
        g_player.boost = 0.0f;
        return;
    }
    const float target = base * rate;
    const float force = std::clamp((target - base) / 0.8f + (target - speed) * 0.5f, 0.0f, 24.0f);
    g_player.boost += (force - g_player.boost) * std::min(1.0f, dt * 9.0f);
    if (speed > target * 1.25f) return;
    const auto forward = N::GET_ENTITY_FORWARD_VECTOR(p);
    const float len = std::hypot(forward.x, forward.y);
    if (!std::isfinite(len) || len < 0.1f) return;
    const float scale = g_player.boost / (speed * len);
    N::APPLY_LOCAL_FORCE(p, {(vel.x * forward.y - vel.y * forward.x) * scale,
                             (vel.x * forward.x + vel.y * forward.y) * scale, 0.f});
    g_player.groundSpeed = std::min(speed, target);
    g_player.lastPush = now;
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
        return cand;
    }
    return {};
}

void setVehicleProtection(Vehicle v, bool on) {
    N::SET_ENTITY_INVINCIBLE(v, on);
    N::SET_VEHICLE_TYRES_CAN_BURST(v, !on);
    N::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, !on);
    N::SET_VEHICLE_CAN_BREAK(v, !on);
    N::SET_VEHICLE_ENGINE_CAN_DEGRADE(v, !on);
    N::SET_DISABLE_VEHICLE_ENGINE_FIRES(v, on);
}

void tickVehicleUtilities(Vehicle v) {
    static int displayed = -1;
    const auto show = [](int kph) {
        if (displayed == kph) return;
        displayed = kph;
        overlay::setVehicleSpeed(kph);
    };
    auto& speed = g_vehicle.speed;
    const auto now = GetTickCount64();
    if (!g_st.speedometer || !v.valid()) {
        speed = {};
        show(-1);
    }
    if (!g_st.keepVehicleClean) g_vehicle.nextClean = 0;
    const bool clean = g_st.keepVehicleClean && now >= g_vehicle.nextClean;
    const bool sample = g_st.speedometer && now >= speed.nextCheck;
    if (!v.valid() || (!clean && !sample)) return;
    if (N::IS_PLAYER_SWITCH_IN_PROGRESS() || !N::DOES_ENTITY_EXIST(v) || N::IS_ENTITY_DEAD(v) ||
        N::IS_PED_DEAD_OR_DYING(g_player.ped, TRUE)) {
        speed = {};
        speed.nextCheck = g_vehicle.nextClean = now + 100;
        show(-1);
        return;
    }
    if (clean) {
        cleanVehicle(v);
        g_vehicle.nextClean = now + 500;
    }
    if (!sample) return;
    if (g_tp.active || g_st.noclip) {
        speed = {};
        show(-1);
        return;
    }
    speed.nextCheck = now + 100;
    const float raw = N::GET_ENTITY_SPEED(v);
    const bool valid = core::lastNativeSucceeded() && std::isfinite(raw) && raw >= 0.f && raw < 500.f;
    // Some runners report zero while moving. Ignore jumps and long gaps between samples.
    if (valid && raw > 0.f) {
        speed.measuredAt = 0;
        speed.measured = -1.f;
    } else if (!speed.measuredAt || now - speed.measuredAt >= 500) {
        Vector3 pos{};
        const bool havePosition = readPosition(v, pos);
        const auto dt = now - speed.measuredAt;
        speed.measured = -1.f;
        if (speed.measuredAt && dt <= 1000 && havePosition) {
            const auto& old = speed.position;
            const float mps = std::hypot(pos.x - old.x, pos.y - old.y, pos.z - old.z) * 1000.f / dt;
            if (mps < 500.f) speed.measured = mps;
        }
        speed.position = pos;
        speed.measuredAt = havePosition ? now : 0;
    }
    const float mps = !valid || (raw == 0.f && speed.measured >= 1.f) ? speed.measured : raw;
    show(mps < 0.f ? -1 : static_cast<int>(std::lround(mps * 3.6f)));
}

void tickVehicleEffects(Vehicle v) {
    const bool changed = v != g_vehicle.vehicle;
    if (changed && g_vehicle.vehicle.valid() && N::DOES_ENTITY_EXIST(g_vehicle.vehicle)) {
        if (g_vehicle.god) setVehicleProtection(g_vehicle.vehicle, false);
        if (g_vehicle.power) N::SET_VEHICLE_CHEAT_POWER_INCREASE(g_vehicle.vehicle, 0.0f);
    }
    if (changed) g_vehicle = {v};
    tickVehicleUtilities(v);
    if (!v.valid()) return;
    if (g_st.vehGod || g_vehicle.god) setVehicleProtection(v, g_st.vehGod);
    g_vehicle.god = g_st.vehGod;
    if (g_vehicle.power != g_st.vehPowerIdx) {
        g_vehicle.power = g_st.vehPowerIdx;
        N::SET_VEHICLE_CHEAT_POWER_INCREASE(v, kVehPowers[g_vehicle.power] - 1.0f);
    }
}

void recoverLanding(Ped p) {
    auto& fall = g_player.fall;
    if (g_tp.active || g_tp.watchUntil || g_st.noclip || !N::IS_PED_ON_FOOT(p) ||
        N::IS_ENTITY_DEAD(p) || N::IS_PLAYER_SWITCH_IN_PROGRESS() || N::IS_ENTITY_IN_WATER(p) ||
        N::IS_PED_SWIMMING(p) || N::IS_PED_DIVING(p) || N::IS_PED_CLIMBING(p) ||
        N::IS_PED_VAULTING(p) || N::IS_PED_IN_PARACHUTE_FREE_FALL(p)) {
        fall = {};
        return;
    }
    const bool airborne = N::IS_ENTITY_IN_AIR(p);
    if (!airborne && !fall.airborne && !fall.landed) return;
    const float z = N::GET_ENTITY_COORDS(p, FALSE).z;
    if (!core::lastNativeSucceeded() || !std::isfinite(z) ||
        ((fall.airborne || fall.landed) && std::abs(fall.last - z) > 15.f)) {
        fall = {};
        return;
    }
    fall.last = z;
    if (airborne) {
        fall.peak = fall.airborne ? std::max(fall.peak, z) : z;
        fall.airborne = true;
        fall.landed = 0;
        return;
    }
    const auto now = GetTickCount64();
    if (fall.airborne) {
        fall.airborne = false;
        if (fall.peak - z >= 3.5f) fall.landed = now;
    }
    if (fall.landed && now - fall.landed >= 150) {
        // With ragdoll blocked, a high fall may leave its animation running on the ground.
        if (N::GET_ENTITY_SPEED(p) < 0.5f && !N::IS_PED_GETTING_UP(p)) {
            N::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
            N::SET_ENTITY_VELOCITY(p, {});
        }
        fall = {};
    }
}

void applyPlayerEffects(Ped p, bool active, bool riding, bool policeCar) {
    auto apply = [](bool& previous, bool on, auto set) {
        if (on || previous) set(on);
        previous = on;
    };
    apply(g_player.god, active && g_st.godMode, [p](bool on) { N::SET_ENTITY_INVINCIBLE(p, on); });
    apply(g_player.hidden, active && g_st.invisible, [p](bool on) { N::SET_ENTITY_VISIBLE(p, !on); });
    apply(g_player.noRagdoll, active && g_st.noRagdoll, [p](bool on) {
        N::SET_PED_CAN_RAGDOLL(p, !on);
        N::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(p, !on);
        constexpr int flags = 0x3FFFF & ~(1 << 12);
        if (on) {
            N::SET_RAGDOLL_BLOCKING_FLAGS(p, flags);
            recoverLanding(p);
        } else {
            N::CLEAR_RAGDOLL_BLOCKING_FLAGS(p, flags);
            g_player.fall = {};
        }
    });
    apply(g_player.belt, active && riding && g_st.seatbelt, [p](bool on) {
        N::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(p, on ? 1 : 0);
    });
    apply(g_player.infAmmo, active && g_st.infAmmo, [p](bool on) { N::SET_PED_INFINITE_AMMO_CLIP(p, on); });
    apply(g_player.police, active && (g_st.policeIgnore || policeCar), [p](bool on) {
        N::SET_POLICE_IGNORE_PLAYER(p, on);
    });
    apply(g_player.everyone, active && g_st.everyoneIgnore, [p](bool on) {
        N::SET_EVERYONE_IGNORE_PLAYER(p, on);
    });
    if (g_player.everyone && !g_st.pedsFlee) {
        N::BLOCK_AMBIENT_REACTIONS_THIS_FRAME();
        N::SUPPRESS_SHOCKING_EVENTS_THIS_FRAME();
    }
    tickMoveRate(p, active && !riding && !g_st.noclip && !g_tp.active && g_st.moveRateIdx > 0);
}

void tickContinuousFeatures() {
    const Ped p = N::PLAYER_PED_ID();
    if (p != g_player.ped) {
        Ped old = g_player.ped;
        if (old.valid() && N::DOES_ENTITY_EXIST(old)) {
            applyPlayerEffects(old, false, false, false);
            if (g_player.noWanted) N::SET_DISABLE_PLAYER_WANTED_LEVEL(old, FALSE);
        }
        releaseWantedCap();
        g_wanted = {};
        g_player = {p};
        g_lastTeleport = {};
    }
    Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Vehicle{};
    tickVehicleEffects(v);
    tickTeleport();
    tickNoclip(v.valid() ? v : p);
    if (!p.valid()) return;
    if (g_applyGravity) {
        N::SET_GRAVITY_LEVEL(g_st.gravityLevel);
        g_applyGravity = false;
    }
    if (g_st.timeScaleIdx != 2) N::SET_TIME_SCALE(kTimeScales[g_st.timeScaleIdx]);
    const bool policeCar = v.valid() && g_st.policeCarNoWanted && spawn::isInSpawnedPoliceCar();
    tickRegeneration(p);
    tickWanted(p, policeCar);
    applyPlayerEffects(p, true, v.valid(), policeCar);

    if (g_st.explosiveAmmo && N::IS_PED_SHOOTING(p)) {
        Entity target{};
        int pidx = N::GET_PLAYER_INDEX();
        if (N::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(pidx, reinterpret_cast<Any>(&target)) && target.valid()) {
            Vector3 tc{};
            if (readPosition(target, tc)) N::ADD_EXPLOSION(tc, 2, 1.0f, TRUE, FALSE, 0.35f);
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

    if (g_st.noTraffic) {
        N::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
    }
    if (g_st.noPeds) {
        N::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
        N::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(0.0f);
    }

    if (g_st.autoRefillCash && cash::canRefill()) {
        ULONGLONG now = GetTickCount64();
        if (now >= g_lastAutoCashMs) {
            int64_t cur = cash::getCash();
            if (cur >= 0 && cur < 15000) {
                std::string err = cash::request(cash::kLimit, g_st.zh, true);
                g_lastAutoCashMs = now + (err.empty() ? 10000 : 15000);
            } else {
                g_lastAutoCashMs = now + 3000;
            }
        }
    }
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
    const char* tag = spawn::hasSavedTargetLook(np.ped) ? L(" [已存]", " [Saved]") : "";
    char buf[80];
    snprintf(buf, sizeof(buf), "#%d %s %.1fm%s", rank1Based, who, np.dist, tag);
    return buf;
}

constexpr int kFavorites = -1;
ModelList<VehModel> g_vehicleLists[kVehCategoryCount];
ModelList<WeaponModel> g_weaponLists[kWeaponCategoryCount];

void pushPage(Page p) {
    g_navStack.push_back({g_page, g_sel, g_scroll});
    g_page   = p;
    g_sel    = 0;
    g_scroll = 0;
    g_menuDirty = true;
    if (p == Page::SpawnVehCats) {
        for (int i = 0; i < kVehCategoryCount; ++i) {
            const auto& cat = kVehCategories[i];
            auto& list = g_vehicleLists[i];
            list.clear();
            for (int j = 0; j < cat.count; ++j) {
                if (spawn::isVehicleModelAvailable(cat.models[j].key)) list.push_back(&cat.models[j]);
            }
        }
    } else if (p == Page::SpawnWeapCats) {
        for (int i = 0; i < kWeaponCategoryCount; ++i) {
            const auto& cat = kWeaponCategories[i];
            auto& list = g_weaponLists[i];
            list.clear();
            for (int j = 0; j < cat.count; ++j) {
                if (N::IS_WEAPON_VALID(cat.weapons[j].hash)) list.push_back(&cat.weapons[j]);
            }
        }
    } else if (p == Page::Progress) {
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
        case Page::SpawnWeapCats:    return L("刷出武器 — 选择分类", "Spawn Weapon — Category");
        case Page::SpawnWeapList:
            if (g_weapCatIdx == kFavorites) return L("武器收藏", "Favorite Weapons");
            return L(kWeaponCategories[g_weapCatIdx].zh, kWeaponCategories[g_weapCatIdx].en);
        case Page::Vehicle:          return L("载具管理", "Vehicles");
        case Page::SpawnVehCats:     return L("刷出载具 — 选择分类", "Spawn Vehicle — Category");
        case Page::SpawnVehList:
            if (g_vehCatIdx == kFavorites) return L("载具收藏", "Favorite Vehicles");
            return L(kVehCategories[g_vehCatIdx].zh, kVehCategories[g_vehCatIdx].en);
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
        addTog("无敌模式", "God Mode", g_st.godMode);
        addAct("满血满状态", "Heal & Max Vitals", healPlayer);
        addTog("自动回血", "Health Regeneration", g_st.autoRegen);
        addTog("隐身模式", "Invisible", g_st.invisible);
        addTog("防摔倒 / 防布娃娃", "No Ragdoll", g_st.noRagdoll);
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.1fx", kMoveRates[g_st.moveRateIdx]);
            addChoice("移动速度倍率", "Move Speed", buf, [](int dir) {
                int cnt = static_cast<int>(sizeof(kMoveRates) / sizeof(kMoveRates[0]));
                g_st.moveRateIdx = (g_st.moveRateIdx + dir + cnt) % cnt;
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
            addChoice("通缉星级 (0-6★)", "Wanted Level (0-6)", std::to_string(curW) + " ★", changeWanted);
        }
        addAct("立即清除通缉", "Clear Wanted Level", clearWantedNow);
        addTog("永不通缉", "Never Wanted", g_st.neverWanted);
        addTog("警察无视玩家", "Police Ignore Player", g_st.policeIgnore);
        addTog("全员无视玩家", "Everyone Ignore Player", g_st.everyoneIgnore);
    } else if (page == Page::PlayerCash) {
        const int64_t balance = cash::getCash();
        addInfo("当前随身现金", "Current Cash", balance >= 0 ? formatCash(balance) : L("未读取", "N/A"));
        const int64_t amount = kCashAmounts[g_st.cashAmountIdx];
        addChoice("选择调整数额 (←/→)", "Cash Amount (←/→)", formatCash(amount), [](int dir) {
            g_st.cashAmountIdx = (g_st.cashAmountIdx + dir + kCashAmountCount) % kCashAmountCount;
            saveConfig(false);
        });
        const int64_t add = balance < 0 ? amount : std::clamp(cash::kLimit - balance, int64_t{0}, amount);
        const int64_t take = balance < 0 ? amount : std::min(balance, amount);
        items.push_back({std::string(L("增加现金 (+", "Add Cash (+")) + formatCash(add) + ")", "", ItemKind::Action,
                         false, [amount]() { adjustCash(amount); }, nullptr});
        items.push_back({std::string(L("减少现金 (-", "Remove Cash (-")) + formatCash(take) + ")", "", ItemKind::Action,
                         false, [amount]() { adjustCash(-amount); }, nullptr});
        addAct("补满随身现金 ($20,000)", "Fill Wallet ($20,000)", []() { adjustCash(cash::kLimit); });
        addAct("清空随身现金 ($0)", "Clear Carried Cash ($0)", []() { adjustCash(INT64_MIN); });
        addTog("自动补满现金 (低于 $15,000)", "Auto-Refill Cash (<$15k)", g_st.autoRefillCash);
    } else if (page == Page::Progress) {
        int ch = std::clamp(g_st.progCharIdx, 0, 1);
        const char* charLabelZh = (ch == progress::kCharJason) ? "杰森 (Jason)" : "露西亚 (Lucia)";
        const char* charLabelEn = (ch == progress::kCharJason) ? "Jason" : "Lucia";
        addChoice("目标主角 (切换角色)", "Target Protagonist", L(charLabelZh, charLabelEn),
                  [](int) { g_st.progCharIdx = (g_st.progCharIdx == 0) ? 1 : 0; });

        addSub("健身与体能 (肌肉/生命/耐力/力量/专注)", "Fitness & Physique (5 Stats)", Page::Fitness);

        static const char* kCrimZh[progress::kProfileCount] = {"Lv.0 专业冷静", "Lv.1 老练冷酷", "Lv.2 暴力凶残", "Lv.3 疯批极恶", "无可救药"};
        static const char* kCrimEn[progress::kProfileCount] = {"Lv.0 Professional", "Lv.1 Hardened", "Lv.2 Violent", "Lv.3 Psycho", "Irredeemable"};
        {
            int curLv = progress::getCriminalProfileLevel(ch);
            std::string curStr = (curLv >= 0 && curLv < progress::kProfileCount) ? L(kCrimZh[curLv], kCrimEn[curLv]) : L("未读取", "N/A");
            addInfo("当前犯罪侧写等级", "Current Criminal Profile", curStr);
        }
        {
            int t = std::clamp(g_st.crimTarget[ch], 0, progress::kProfileCount - 1);
            addChoice("修改犯罪侧写 (按Enter应用)", "Set Criminal Profile (Enter)", L(kCrimZh[t], kCrimEn[t]),
                      [ch](int dir) { g_st.crimTarget[ch] = (g_st.crimTarget[ch] + dir + progress::kProfileCount) % progress::kProfileCount; },
                      [ch]() {
                          std::string err = progress::setCriminalProfileLevel(ch, g_st.crimTarget[ch], g_st.zh);
                          if (!err.empty()) overlay::toast(err);
                          else overlay::toast(L("犯罪侧写已更新", "Criminal profile updated"));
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
        const auto curChar = spawn::currentProtagonist();
        bool isLucia = (curChar == spawn::Protagonist::Lucia);
        const auto targetChar = curChar;
        addInfo("当前操控主角", "Active Protagonist",
                isLucia ? L("露西亚 (Lucia)", "Lucia")
                        : (curChar == spawn::Protagonist::Jason ? L("杰森 (Jason)", "Jason")
                                                                : L("未识别", "Unknown")));
        if (curChar != spawn::Protagonist::Unknown) {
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
                const auto err = spawn::applyGarments(set.items, set.count, label, true, g_st.zh,
                                                       targetChar, g_st.autoGrantWardrobe);
                if (!err.empty()) overlay::toast(err);
                else overlay::toast(std::string(L("正在穿戴: ", "Equipping: ")) + label);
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
                const auto err = spawn::applyGarments(&item, 1, label, false, g_st.zh,
                                                       targetChar, g_st.autoGrantWardrobe);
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
        {
            int savedCnt = spawn::savedTargetLookCount();
            if (savedCnt > 0) {
                char rbuf[96];
                snprintf(rbuf, sizeof(rbuf),
                         g_st.zh ? "恢复全部已脱衣角色原穿搭 (%d人)" : "Restore All Stripped Peds (%d)",
                         savedCnt);
                items.push_back({rbuf, "", ItemKind::Action, false, []() {
                    std::string err = spawn::restoreAllTargetPedLooks(g_st.zh);
                    if (!err.empty()) overlay::toast(err);
                    else overlay::toast(L("正在依次恢复全部角色原穿搭...", "Restoring all stripped ped outfits..."));
                }, nullptr});
            }
        }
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
        addSub("刷出武器与工具", "Spawn Weapons & Gear", Page::SpawnWeapCats);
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
        addAct("补满全部随身武器弹药", "Refill All Carried Ammo", []() {
            overlay::toast(progress::refillCarriedAmmo(g_st.zh));
        });
        addTog("无限弹夹 (免换弹)", "Infinite Ammo Clip", g_st.infAmmo);
        addTog("爆炸瞄准射击", "Explosive Aim Shots", g_st.explosiveAmmo);
    } else if (page == Page::SpawnWeapCats) {
        const auto favorites = availableFavorites(g_st.favoriteWeapons, g_weaponLists);
        const auto title = std::string(L("★ 武器收藏", "★ Favorite Weapons")) + " (" + std::to_string(favorites.size()) + ")";
        items.push_back({title, ">", ItemKind::Submenu, false, []() {
            g_weapCatIdx = kFavorites;
            pushPage(Page::SpawnWeapList);
        }, nullptr});
        for (int i = 0; i < kWeaponCategoryCount; ++i) {
            const auto& cat = kWeaponCategories[i];
            const auto count = g_weaponLists[i].size();
            if (!count) continue;
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_weapCatIdx = i;
                pushPage(Page::SpawnWeapList);
            }, nullptr});
        }
        if (items.size() == 1) addInfo("当前没有可用的武器", "No weapons available", "");
    } else if (page == Page::SpawnWeapList) {
        const auto favorites = g_weapCatIdx == kFavorites ? availableFavorites(g_st.favoriteWeapons, g_weaponLists) : ModelList<WeaponModel>{};
        const auto& list = g_weapCatIdx == kFavorites ? favorites : g_weaponLists[g_weapCatIdx];
        if (list.empty()) addInfo("请在分类列表中按 → 收藏", "Press → on a category item to favorite it", "");
        for (const auto* entry : list) {
            const auto& w = *entry;
            std::string displayName = L(w.zh, w.en);
            bool owned = progress::ownsWeapon(w.hash);
            std::string badge = owned ? L("已持有/装备", "Owned") : L("刷出", "Spawn");
            const auto label = contains(g_st.favoriteWeapons, entry) ? "★ " + displayName : displayName;
            items.push_back({label, badge, ItemKind::Action, false, [w, displayName]() {
                std::string err = progress::requestWeapon(w.hash, w.defaultAmmo, displayName, true, g_st.zh);
                if (!err.empty()) overlay::toast(err);
            }, [entry](int dir) { setFavorite(g_st.favoriteWeapons, entry, dir > 0); }});
        }
    } else if (page == Page::Vehicle) {
        addSub("刷出载具与警车", "Spawn Vehicles & Police Cars", Page::SpawnVehCats);
        addTog("刷出后自动上车", "Warp Into Spawned Vehicle", g_st.warpIntoVeh);
        addTog("刷出时替换上一辆 (防重叠爆炸)", "Replace Previous Spawned Veh", g_st.replaceLastVeh);
        addTog("开警车不被通缉 (自动免通缉)", "No Wanted in Spawned Police Car", g_st.policeCarNoWanted);
        addTog("载具无敌 (防爆胎/不损)", "Vehicle God Mode", g_st.vehGod);
        addTog("安全带 (防甩出车外)", "Seatbelt (No Eject)", g_st.seatbelt);
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%.0fx", kVehPowers[g_st.vehPowerIdx]);
            addChoice("引擎动力倍率", "Engine Power Multiplier", buf, [](int dir) {
                int cnt = static_cast<int>(sizeof(kVehPowers) / sizeof(kVehPowers[0]));
                g_st.vehPowerIdx = (g_st.vehPowerIdx + dir + cnt) % cnt;
                saveConfig(false);
            });
        }
        addAct("修复并清洗当前载具", "Repair & Clean Vehicle", repairVehicle);
        addTog("保持载具清洁", "Keep Vehicle Clean", g_st.keepVehicleClean);
        addTog("车速表 (km/h)", "Speedometer (km/h)", g_st.speedometer);
        addAct("瞬时氮气推进", "Instant Nitro Boost", boostVehicle);
        addAct("翻转回正载具", "Flip Vehicle Upright", []() {
            Ped p = N::PLAYER_PED_ID();
            Vehicle v = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Entity{};
            if (v.valid()) {
                const auto rotation = N::GET_ENTITY_ROTATION(v, 2);
                N::SET_ENTITY_ROTATION(v, {0.0f, 0.0f, rotation.z}, 2, TRUE);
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
        const auto favorites = availableFavorites(g_st.favoriteVehicles, g_vehicleLists);
        const auto title = std::string(L("★ 载具收藏", "★ Favorite Vehicles")) + " (" + std::to_string(favorites.size()) + ")";
        items.push_back({title, ">", ItemKind::Submenu, false, []() {
            g_vehCatIdx = kFavorites;
            pushPage(Page::SpawnVehList);
        }, nullptr});
        addAct("★ 刷出当前辖区真警车 (带警灯警笛)", "★ Spawn Local Police Cruiser", []() {
            std::string label = L("当前辖区警车", "Local Police Cruiser");
            std::string err = spawn::requestPoliceCar(true, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        addAct("★ 刷出巡逻警车 (洛莱恩/蒙塔涅)", "★ Spawn Patrol Police Car", []() {
            std::string label = L("巡逻警车", "Patrol Police Car");
            std::string err = spawn::requestPoliceCar(false, label, g_st.warpIntoVeh,
                                                      g_st.replaceLastVeh, g_st.zh);
            if (!err.empty()) overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
            else overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + label);
        });
        for (int i = 0; i < kVehCategoryCount; ++i) {
            const auto& cat = kVehCategories[i];
            const auto count = g_vehicleLists[i].size();
            if (!count) continue;
            std::string label = std::string(L(cat.zh, cat.en)) + " (" + std::to_string(count) + ")";
            items.push_back({label, ">", ItemKind::Submenu, false, [i]() {
                g_vehCatIdx = i;
                pushPage(Page::SpawnVehList);
            }, nullptr});
        }
    } else if (page == Page::SpawnVehList) {
        const auto favorites = g_vehCatIdx == kFavorites ? availableFavorites(g_st.favoriteVehicles, g_vehicleLists) : ModelList<VehModel>{};
        const auto& list = g_vehCatIdx == kFavorites ? favorites : g_vehicleLists[g_vehCatIdx];
        if (list.empty()) addInfo("请在分类列表中按 → 收藏", "Press → on a category item to favorite it", "");
        for (const auto* entry : list) {
            const auto& m = *entry;
            std::string displayName = L(m.zh, m.en);
            const auto label = contains(g_st.favoriteVehicles, entry) ? "★ " + displayName : displayName;
            items.push_back({label, m.id, ItemKind::Action, false, [m, displayName]() {
                std::string err = spawn::requestVehicle(m.key, displayName, m.kind,
                                                        g_st.warpIntoVeh && m.hasDriverSeat, g_st.replaceLastVeh, g_st.zh);
                if (!err.empty()) {
                    overlay::toast(std::string(L("刷出失败: ", "Spawn failed: ")) + err);
                } else {
                    overlay::toast(std::string(L("正在刷出: ", "Spawning: ")) + displayName);
                }
            }, [entry](int dir) { setFavorite(g_st.favoriteVehicles, entry, dir > 0); }});
        }
    } else if (page == Page::Teleport) {
        addAct("传送至地图标记点 (Waypoint)", "Teleport to Waypoint", []() {
            if (!N::IS_WAYPOINT_ACTIVE()) {
                overlay::toast(L("请先在地图上设置标记点", "No waypoint set on map"));
                return;
            }
            Vector3 wp = N::GET_WAYPOINT_COORDS();
            if (!core::lastNativeSucceeded()) {
                overlay::toast(L("无法读取标记点", "Waypoint unavailable"));
                return;
            }
            startSafeTeleport(wp, L("地图标记点", "Waypoint"));
        });
        addAct("撤销上次传送", "Undo Last Teleport", []() {
            startSafeTeleport({}, L("原位置", "Previous Position"), TeleportMode::Undo);
        });
        addSub("莱奥尼达热门地标 (12处)", "Leonida Landmarks (12)", Page::Landmarks);
        addSub("自定义坐标槽位 (3组)", "Saved Position Slots (3)", Page::TeleportSlots);
        addAct("向前方穿墙传送 15m", "Teleport Forward 15m", []() {
            startSafeTeleport({}, "", TeleportMode::Forward);
        });
        addAct("向高空传送 40m", "Teleport Up 40m", []() {
            startSafeTeleport({}, "", TeleportMode::Up);
        });
    } else if (page == Page::Landmarks) {
        for (const auto& lm : kLandmarks) {
            items.push_back({L(lm.zh, lm.en), "", ItemKind::Action, false, [lm]() {
                startSafeTeleport(Vector3{lm.x, lm.y, lm.z, 0.0f}, L(lm.zh, lm.en), TeleportMode::Exact);
            }, nullptr});
        }
    } else if (page == Page::TeleportSlots) {
        for (int i = 0; i < 3; ++i) {
            std::string saveZh = "保存当前位置 -> 槽位 " + std::to_string(i + 1);
            std::string saveEn = "Save Position -> Slot " + std::to_string(i + 1);
            items.push_back({g_st.zh ? saveZh : saveEn, "", ItemKind::Action, false, [i]() {
                if (teleportBusy()) return;
                Entity e = currentMover();
                Vector3 c{};
                if (!e.valid() || N::IS_PLAYER_SWITCH_IN_PROGRESS() || !readPosition(e, c)) {
                    overlay::toast(L("无法读取当前位置", "Position unavailable"));
                    return;
                }
                const auto previous = g_st.slots[i];
                g_st.slots[i] = {true, c.x, c.y, c.z};
                if (!saveConfig()) {
                    g_st.slots[i] = previous;
                    return;
                }
                overlay::toast(std::string(L("已保存到槽位 ", "Saved to Slot ")) + std::to_string(i + 1));
            }, nullptr});

            std::string goZh = "传送至槽位 " + std::to_string(i + 1);
            std::string goEn = "Go to Slot " + std::to_string(i + 1);
            std::string stStr = g_st.slots[i].valid ? L("已存", "Saved") : L("空", "Empty");
            items.push_back({g_st.zh ? goZh : goEn, stStr, ItemKind::Action, false, [i]() {
                if (!g_st.slots[i].valid) {
                    overlay::toast(L("该槽位尚未保存坐标", "Slot is empty"));
                    return;
                }
                startSafeTeleport(Vector3{g_st.slots[i].x, g_st.slots[i].y, g_st.slots[i].z, 0.0f},
                                  std::string(L("槽位 ", "Slot ")) + std::to_string(i + 1), TeleportMode::Exact);
            }, nullptr});
        }
    } else if (page == Page::World) {
        addSub("时间设置", "Time of Day", Page::WorldTime);
        const char* weather = g_st.weatherIdx < 0 ? L("动态", "Dynamic")
                              : L(kWeathers[g_st.weatherIdx].zh, kWeathers[g_st.weatherIdx].en);
        addChoice("切换天气", "Weather", weather, [](int dir) {
            applyWeather(g_st.weatherIdx < 0 ? (dir > 0 ? 0 : -1) : g_st.weatherIdx + dir);
        }, []() { applyWeather(std::max(0, g_st.weatherIdx)); });
        addAct("恢复动态天气", "Restore Dynamic Weather", restoreWeather);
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
            Vector3 pos{};
            if (!p.valid() || !readPosition(p, pos)) {
                overlay::toast(L("无法读取当前位置", "Position unavailable"));
                return;
            }
            N::CLEAR_AREA(pos, 100.0f, 0);
            overlay::toast(core::lastNativeSucceeded() ? L("已清理附近区域", "Area cleared")
                                                      : L("清理附近区域失败", "Could not clear area"));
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
            Vector3 c{};
            char posBuf[64] = "--";
            if (p.valid() && readPosition(p, c)) snprintf(posBuf, sizeof(posBuf), "%.1f, %.1f, %.1f", c.x, c.y, c.z);
            addInfo("当前坐标 (X,Y,Z)", "Coords (X,Y,Z)", posBuf);
        }
        addInfo("快捷键", "Menu Hotkey", "F5 / RB+Left");
    }

    return items;
}

void clampSelection(int count) {
    g_sel = std::clamp(g_sel, 0, std::max(0, count - 1));
    g_scroll = std::clamp(g_scroll, 0, std::max(0, count - kMaxVisibleRows));
    if (g_sel < g_scroll) g_scroll = g_sel;
    if (g_sel >= g_scroll + kMaxVisibleRows) g_scroll = g_sel - kMaxVisibleRows + 1;
}

bool handleMenuInput(const std::vector<MenuItem>& items) {
    const int count = static_cast<int>(items.size());
    clampSelection(count);
    bool up    = core::keyPressed(VK_UP)    || core::keyPressed(VK_NUMPAD8) || core::padPressed(XINPUT_GAMEPAD_DPAD_UP);
    bool down  = core::keyPressed(VK_DOWN)  || core::keyPressed(VK_NUMPAD2) || core::padPressed(XINPUT_GAMEPAD_DPAD_DOWN);
    bool left  = core::keyPressed(VK_LEFT)  || core::keyPressed(VK_NUMPAD4) || core::padPressed(XINPUT_GAMEPAD_DPAD_LEFT);
    bool right = core::keyPressed(VK_RIGHT) || core::keyPressed(VK_NUMPAD6) || core::padPressed(XINPUT_GAMEPAD_DPAD_RIGHT);
    bool enter = core::keyPressed(VK_RETURN)|| core::keyPressed(VK_NUMPAD5) || core::padPressed(XINPUT_GAMEPAD_A);
    bool back  = core::keyPressed(VK_BACK)  || core::keyPressed(VK_ESCAPE)  || core::keyPressed(VK_NUMPAD0) || core::padPressed(XINPUT_GAMEPAD_B);

    if (back) {
        popPage();
        return true;
    }
    if (items.empty()) return false;
    if (up != down) {
        g_sel = (g_sel + (up ? count - 1 : 1)) % count;
        clampSelection(count);
        return true;
    }
    const auto& cur = items[static_cast<size_t>(g_sel)];
    if (enter && cur.onEnter) {
        cur.onEnter();
        return true;
    }
    if (left != right && cur.onStep) {
        cur.onStep(left ? -1 : 1);
        return true;
    }
    return false;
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
    clampSelection(count);
    int visible = std::min(count, kMaxVisibleRows);
    float totalH = kHeaderH + kSubH + visible * kRowH + kFooterH + 8.0f;

    // Main dark glass panel
    overlay::drawRect(kX, kY, kW, totalH, 0x0E101CE6, 10.0f);
    overlay::drawBorder(kX, kY, kW, totalH, 0xFF2E9366, 1.5f, 10.0f);

    // Header banner (Vice City neon magenta accent bar + title)
    overlay::drawRect(kX, kY, kW, kHeaderH, 0x1A102AF2, 10.0f);
    overlay::drawRect(kX, kY + kHeaderH - 3.0f, kW, 3.0f, 0xFF2E93FF, 0.0f);
    overlay::drawText("GTA VI TRAINER", kX + 18.0f, kY + 8.0f, kW - 36.0f, 28.0f, 21.0f, 0xFFFFFFFF, overlay::ALIGN_LEFT, true);
    overlay::drawText(L("XSEmu 独立修改器", "XSEmu Standalone Trainer"),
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
        const float labelW = kW - (it.kind == ItemKind::Toggle ? 100.0f :
                                    it.kind == ItemKind::Submenu ? 64.0f :
                                    it.value.empty() ? 40.0f : 165.0f);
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
    const bool spawnList = g_page == Page::SpawnVehList || g_page == Page::SpawnWeapList;
    const char* hint = spawnList
        ? L("→ 收藏   ← 取消收藏   Enter 刷出   Back 返回", "→ Favorite   ← Remove   Enter Spawn   Back Return")
        : L("↑↓ 选择   ←→ 调节   Enter 确认   Back 返回   F5 隐藏",
            "↑↓ Move   ←→ Adjust   Enter Select   Back Return   F5 Hide");
    overlay::drawText(hint, kX + 12.0f, fy, kW - 24.0f, kFooterH, 11.5f, 0x8A96B8FF, overlay::ALIGN_CENTER, false);

    overlay::endFrame();
}

}  // namespace

void init() {
    loadConfig();
    g_applyGravity = g_st.gravityLevel != 0;
    core::log("Trainer initialized");
}

void onTick() {
    if (!g_welcomed) {
        g_welcomed = true;
        overlay::toast(L("GTA6 修改器已就绪 — 按 F5 打开菜单", "GTA6 Trainer Ready — Press F5"));
    }

    tickContinuousFeatures();
    checkCash();
    spawn::tick(g_st.vehGod);
    progress::tick();

    bool toggleKey = core::keyPressed(VK_F5);
    bool togglePad = core::padPressed(XINPUT_GAMEPAD_RIGHT_SHOULDER | XINPUT_GAMEPAD_DPAD_LEFT);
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
    bool isDynamicPage = (g_page == Page::PlayerWanted || g_page == Page::OutfitMenu ||
                          g_page == Page::TargetOutfitRemove ||
                          g_page == Page::PlayerCash || g_page == Page::Progress ||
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

    const bool visible = overlay::menuVisible();
    bool changed = visible && !toggleKey && !togglePad && handleMenuInput(s_cachedItems);
    core::setInputBlocked(g_menuOpen && visible);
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
