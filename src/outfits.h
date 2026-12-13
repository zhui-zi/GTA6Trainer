#pragma once
#include <cstdint>

struct OutfitModel {
    const char* id;
    const char* zh;
    const char* en;
    uint64_t    key;
};

struct OutfitCategory {
    const char*        zh;
    const char*        en;
    const OutfitModel* models;
    int                count;
};

// 0. Police & SWAT (17)
inline const OutfitModel kOutfitCat0[] = {
    {"vcpd_m",     "罪恶都市巡警 (男)",     "VCPD Officer (Male)",      0x905A787467808668ull},
    {"vcpd_f",     "罪恶都市巡警 (女)",     "VCPD Officer (Female)",    0xD7514B926F90F07Dull},
    {"polbike_m",  "罪恶都市骑警 (男)",     "VCPD Bike Cop (Male)",     0xB16CFC6294DBBBDCull},
    {"polbike_f",  "罪恶都市骑警 (女)",     "VCPD Bike Cop (Female)",   0xDFF477347FAC5072ull},
    {"beachcop_m", "海滩巡逻警 (男)",       "Beach Police (Male)",      0x5E3EA50245DD7619ull},
    {"beachcop_f", "海滩巡逻警 (女)",       "Beach Police (Female)",    0xF9F15F93B83EE75Dull},
    {"aircop_m",   "机场警员 (男)",         "Airport Police (Male)",    0x0919D05FDCAF3819ull},
    {"aircop_f",   "机场警员 (女)",         "Airport Police (Female)",  0x8D0AB576048238D2ull},
    {"polheli_m",  "警用直升机飞行员",      "Police Heli Pilot",        0x7D2042290C6283EFull},
    {"polboat_m",  "水上警察 (男)",         "Harbor Police (Male)",     0x2078E097D8983D22ull},
    {"polboat_f",  "水上警察 (女)",         "Harbor Police (Female)",   0xBFD119ED676ED92Eull},
    {"swat_heavy", "重装特警 (Armored SWAT)","Armored SWAT",            0xE30935864A8FDB5Aull},
    {"swat_light", "轻装特警 (Light SWAT)", "Light Armored SWAT",       0xF3DE794C9BFD8990ull},
    {"tac_heavy",  "重型战术特警",          "Heavy Tactical Police",    0xBAD2D44A1C5B52FBull},
    {"tac_light",  "轻型战术特警",          "Light Tactical Police",    0x805B0BB8D215893Full},
    {"dirtycop1",  "便衣黑警 1",            "Dirty Cop 1",              0xDFD6736EAE43BE37ull},
    {"dirtycop2",  "便衣黑警 2",            "Dirty Cop 2",              0x1BEA588ACACF75ADull},
};

// 1. Military, Fire & EMS (11)
inline const OutfitModel kOutfitCat1[] = {
    {"cg_m",       "海岸警卫队 (男)",       "Coast Guard (Male)",       0x7C1609848CA49D85ull},
    {"cg_f",       "海岸警卫队 (女)",       "Coast Guard (Female)",     0x12CD96FF8452592Aull},
    {"cg_elite",   "精锐海岸警卫队 (重装)", "Elite Coast Guard Heavy",  0x9840711075AE2DD8ull},
    {"navypilot",  "海军战斗机飞行员",      "Navy Pilot",               0x6CDD53B4F85A54FCull},
    {"airpilot",   "民航机长制服",          "Airline Pilot",            0x4C7734F50820B5A9ull},
    {"fire_m",     "消防员制服 (男)",       "Firefighter (Male)",       0x49CBEA11ECC603FCull},
    {"fire_f",     "消防员制服 (女)",       "Firefighter (Female)",     0x186203F95F2451F4ull},
    {"medic_m",    "急救医护人员 (男)",     "Medical Staff (Male)",     0x7462BBDCEB2B8C3Bull},
    {"medic_f",    "急救医护人员 (女)",     "Medical Staff (Female)",   0x8EB4DCF5D5E5A2D4ull},
    {"ranger_m",   "国家公园护林员 (男)",   "Park Ranger (Male)",       0xA5624D7F943BF2D0ull},
    {"ranger_f",   "国家公园护林员 (女)",   "Park Ranger (Female)",     0x9B6F23983ACBEF8Aull},
};

// 2. Security, Prison & Suits (9)
inline const OutfitModel kOutfitCat2[] = {
    {"bodyguard",  "私人保镖西装",          "Private Bodyguard",        0x4C526F3BBA2D8444ull},
    {"banksec",    "银行安保制服",          "Bank Security Guard",      0x7A0560E1931C1ECEull},
    {"sec_f",      "高级女安保",            "High-End Security (F)",    0x1DB6838691F188B1ull},
    {"pentsec",    "顶层豪宅安保",          "Penthouse Security",       0x0CF7D6E42B585A9Full},
    {"mafia",      "意大利黑手党西装",      "Italian Mafia Suit",       0x60EF4825CE79BDFEull},
    {"pguard_m",   "监狱狱警 (男)",         "Prison Guard (Male)",      0x0E08D3B4E1D1BD35ull},
    {"pguard_f",   "监狱狱警 (女)",         "Prison Guard (Female)",    0x397ADC12AC14EEE3ull},
    {"prisoner_m", "囚犯服 (男)",           "Prisoner (Male)",          0x90FA3D768D81E7A5ull},
    {"prisoner_f", "囚犯服 (女)",           "Prisoner (Female)",        0x55AE3168ADD0C2F3ull},
};

// 3. Story Leads (2)
inline const OutfitModel kOutfitCat3[] = {
    {"lead_0", "主角 1 (杰森 / Jason)", "Lead 1 (Jason)", 0x6B13B6B43F959856ull},
    {"lead_1", "主角 2 (露西娅 / Lucia)","Lead 2 (Lucia)", 0xFBF1DAE41545B75Dull},
};

inline const OutfitCategory kOutfitCategories[] = {
    {"警服与特警制服",       "Police & SWAT",         kOutfitCat0, 17},
    {"军警、消防与急救",     "Military, Fire & EMS",  kOutfitCat1, 11},
    {"安保、狱警与西装",     "Security & Prison",     kOutfitCat2,  9},
    {"切换主角形象",         "Story Leads",           kOutfitCat3,  2},
};
inline constexpr int kOutfitCategoryCount = 4;
inline constexpr int kOutfitTotalCount    = 39;
