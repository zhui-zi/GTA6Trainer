#pragma once
#include <cstdint>
#include <iterator>
#include "spawn.h"

struct VehModel {
    const char*    id;
    const char*    zh;
    const char*    en;
    uint64_t       key;
    spawn::VehKind kind;
    bool           hasDriverSeat = true;
};

struct VehCategory {
    const char*     zh;
    const char*     en;
    const VehModel* models;
    int             count;

    template <std::size_t N>
    constexpr VehCategory(const char* zh, const char* en, const VehModel (&entries)[N])
        : zh(zh), en(en), models(entries), count(static_cast<int>(N)) {}
};

using VK = spawn::VehKind;

// 0. Hyper & Super
inline constexpr VehModel kVehCat0[] = {
    {"emerus",   "培罗 艾梅鲁斯",     "Progen Emerus",     0x9132B1FA6B156C7Cull, VK::Ground},
    {"thrax",    "特卢菲 特拉克斯",   "Truffade Thrax",    0x98616824B640027Aull, VK::Ground},
    {"zorrusso", "佩嘉西 佐路索",     "Pegassi Zorrusso",  0xE2DB600C92AC9F01ull, VK::Ground},
    {"furia",    "古罗帝 狂热",       "Grotti Furia",      0x53A3F4AE497E0C3Bull, VK::Ground},
    {"tempesta", "佩嘉西 暴风雨",     "Pegassi Tempesta",  0xC5DFEB180225A12Aull, VK::Ground},
    {"vitello",  "维泰洛 (超跑)",     "Vitello",           0xB6D4DCD1E5ACCBE0ull, VK::Ground},
};

// 1. Sports
inline constexpr VehModel kVehCat1[] = {
    {"banshee",      "冒险家 女妖",         "Bravado Banshee",          0x4892BE1F9E76DE37ull, VK::Ground},
    {"carbonizzare", "古罗帝 碳纤奇才",     "Grotti Carbonizzare",      0xAB50F48174204E80ull, VK::Ground},
    {"comet7",       "菲斯特 陆上彗星 S2",  "Pfister Comet S2 Cabrio",  0xF061C09618DF81F2ull, VK::Ground},
    {"cometretro",   "菲斯特 复古陆上彗星", "Pfister Comet Retro",      0xD13C87879EDBAE35ull, VK::Ground},
    {"coquette",     "非凡 艳妇",           "Invetero Coquette",        0xEAAF21F38026627Dull, VK::Ground},
    {"coquette4",    "非凡 艳妇 D10",       "Invetero Coquette D10",    0x96F79E5E3405B7E9ull, VK::Ground},
    {"elegy",        "爱尼仕 挽歌复古",     "Annis Elegy Retro",        0xD3A19CECE719C563ull, VK::Ground},
    {"growler",      "菲斯特 嚎叫者",       "Pfister Growler",          0x45F41128D3E3CCE2ull, VK::Ground},
    {"italirsx",     "古罗帝 义塔力 RSX",   "Grotti Itali RSX",         0xFC18EF4CCE88602Dull, VK::Ground},
    {"jugular",      "欧斯洛 扼喉",         "Ocelot Jugular",           0x910B1F8191B0BE04ull, VK::Ground},
    {"neon",         "菲斯特 霓虹 (电跑)",  "Pfister Neon",             0xE37CF089BDAFE9F0ull, VK::Ground},
    {"cheetah2",     "古罗帝 经典猎豹",     "Grotti Cheetah Classic",   0xA7F6AF9F0637077Cull, VK::Ground},
    {"coquette2",    "非凡 经典艳妇",       "Invetero Coquette Classic",0xD71B36A1BD18A62Cull, VK::Ground},
    {"infernus2",    "佩嘉西 经典炼狱魔",   "Pegassi Infernus Classic", 0x541613F9417C82BAull, VK::Ground},
    {"lasso",        "拉索 (跑车)",         "Lasso",                    0xEBFC100021CE01E2ull, VK::Ground},
    {"mambagt",      "绝致 曼巴 GT",        "Declasse Mamba GT",        0x7BC49229355A3150ull, VK::Ground},
    {"wymankitcar",  "怀曼改装跑车",        "Wyman Kit Car",            0x4D7D198C1208432Dull, VK::Ground},
};

// 2. Muscle
inline constexpr VehModel kVehCat2[] = {
    {"buccaneer",        "亚班尼 风流海盗",     "Albany Buccaneer",          0x5E9E7A5F19DC7A1Aull, VK::Ground},
    {"chino",            "威皮 奇诺",           "Vapid Chino",               0x6B51DDE796318472ull, VK::Ground},
    {"deviant",          "赛乐斯特 异类",       "Schyster Deviant",          0xA6476A758597B199ull, VK::Ground},
    {"dominator",        "威皮 公路霸者",       "Vapid Dominator",           0x01A1AE9AB2380F78ull, VK::Ground},
    {"dominator9",       "威皮 公路霸者 GT",    "Vapid Dominator GT",        0x72D7BF7ED381CA0Cull, VK::Ground},
    {"dominatorclassic", "威皮 经典公路霸者",   "Vapid Dominator Classic",   0x5C47104599AA0B25ull, VK::Ground},
    {"gauntlet4",        "冒险家 铁腕地狱火",   "Bravado Gauntlet Hellfire", 0x1E4C5B339626C217ull, VK::Ground},
    {"gauntlet5",        "冒险家 经典铁腕",     "Bravado Gauntlet Classic",  0x89A0FB6C8537830Eull, VK::Ground},
    {"phoenix",          "英庞提 不死鸟",       "Imponte Phoenix",           0x7D409A35DAD5745Bull, VK::Ground},
    {"ruiner",           "英庞提 灭世暴徒",     "Imponte Ruiner",            0xFD7543F31248CA3Aull, VK::Ground},
    {"stallion",         "绝致 种马",           "Declasse Stallion",         0x48AE8B3AD2BCF538ull, VK::Ground},
    {"transgressor",     "越界者 (肌肉车)",     "Transgressor",              0x72439F02BA1A9AC3ull, VK::Ground},
    {"tulip",            "绝致 郁金香",         "Declasse Tulip",            0x3D45E1E69EC09232ull, VK::Ground},
    {"tulip2",           "绝致 郁金香 M-100",   "Declasse Tulip M-100",      0x606B327520962239ull, VK::Ground},
    {"vamos",            "绝致 瓦魔狮",         "Declasse Vamos",            0x4D2A4F546914F0A4ull, VK::Ground},
};

// 3. Sedans — includes base models used for VCPD patrol cars
inline constexpr VehModel kVehCat3[] = {
    {"stanier",    "威皮 史塔尼亚 (警车原型)", "Vapid Stanier",         0x72373068D9E0599Eull, VK::Ground},
    {"stanierg2",  "威皮 史塔尼亚 G2 (新警车原型)", "Vapid Stanier G2", 0xBF0A70C52349C98Full, VK::Ground},
    {"buffalo",    "冒险家 猛牛 (警车原型)",   "Bravado Buffalo",       0x4A107770FE63D53Aull, VK::Ground},
    {"buffalo6",   "冒险家 猛牛 6 (新款)",     "Bravado Buffalo 6",     0x006FB8715D528CAEull, VK::Ground},
    {"sultan",     "卡林 王者",                "Karin Sultan",          0x17E47FD641C94862ull, VK::Ground},
    {"tailgater2", "奥北 密探 S",              "Obey Tailgater S",      0x973E6181F0D879DDull, VK::Ground},
    {"schafter3",  "贝飞特 莎夫特 V12",        "Benefactor Schafter V12",0x503D4B6178ED53FFull, VK::Ground},
    {"schafters",  "贝飞特 莎夫特 S",          "Benefactor Schafter S", 0xFC18BB001EEEAB2Full, VK::Ground},
    {"vstr",       "亚班尼 V-STR",             "Albany V-STR",          0xFD47A5EC186F2E11ull, VK::Ground},
    {"impaler5",   "绝致 穿刺者 SZ",           "Declasse Impaler SZ",   0xA8F68CE7E46E0D83ull, VK::Ground},
    {"animus",     "阿尼姆斯 (轿车)",          "Animus",                0xDA58F0E6EFC40711ull, VK::Ground},
    {"asterope2",  "卡林 爱硕普 GZ",           "Karin Asterope GZ",     0x3E06C57806FDECD2ull, VK::Ground},
    {"bogan",      "博根 (轿车)",              "Bogan",                 0xF2AE22B4FF884488ull, VK::Ground},
    {"chavosxs",   "麦霸子 查沃斯 XS",         "Chavos XS",             0x08B52B6B0C6D8F2Cull, VK::Ground},
    {"emperor",    "亚班尼 帝王",              "Albany Emperor",        0x8DB3B5E206EACA67ull, VK::Ground},
    {"feroci",     "冒险家 费罗奇",            "Bravado Feroci",        0x096412BE222F408Bull, VK::Ground},
    {"greta",      "格蕾塔 (轿车)",            "Greta",                 0x1A57DBC37E9F7092ull, VK::Ground},
    {"grouse",     "格劳斯 (轿车)",            "Grouse",                0xD9B8ECE077B55D68ull, VK::Ground},
    {"intruder",   "卡林 入侵者",              "Karin Intruder",        0xF859BABFBA9680C7ull, VK::Ground},
    {"lowline",    "洛莱恩 (轿车)",            "Lowline",               0xE72C86983FEF4C16ull, VK::Ground},
    {"meritlx",    "绝致 梅里特 LX",           "Declasse Merit LX",     0xD955DFF62D34D472ull, VK::Ground},
    {"pmp700",     "赛乐斯特 PMP 700",         "Schyster PMP 700",      0x3907B800D6180FB1ull, VK::Ground},
    {"primo",      "亚班尼 初代",              "Albany Primo",          0x334A71C4C0F2E29Eull, VK::Ground},
    {"sugoi",      "丁卡 斯国一",              "Dinka Sugoi",           0x370BE17E0B6B7ED5ull, VK::Ground},
    {"willard",    "威拉德",                   "Willard",               0xB30F87FE30CA5AC0ull, VK::Ground},
};

// 4. Coupes, Compacts & Custom
inline constexpr VehModel kVehCat4[] = {
    {"cypher",     "绝品 塞弗",         "Ubermacht Cypher",    0x321B763D05866BADull, VK::Ground},
    {"drafter",    "奥北 8F 尾随者",    "Obey 8F Drafter",     0x23C17EE8ED35894Aull, VK::Ground},
    {"dominator7", "威皮 公路霸者 ASP", "Vapid Dominator ASP", 0xC9B18CF6B7CCF553ull, VK::Ground},
    {"futo",       "卡林 福多 (漂移)",  "Karin Futo",          0x4C4015FEB328AF2Cull, VK::Ground},
    {"fr36",       "深水 FR36",         "Fathom FR36",         0xD8AD81C94214C243ull, VK::Ground},
    {"penumbra",   "麦霸子 半影使者",   "Maibatsu Penumbra",   0xF213540D1A44A7F7ull, VK::Ground},
    {"penumbraff", "麦霸子 半影使者 FF","Maibatsu Penumbra FF",0xAB82B7E169E2278Eull, VK::Ground},
    {"vectre",     "皇霸天 韦柯特",     "Emperor Vectre",      0xCAD62DB35E82D608ull, VK::Ground},
    {"arcturus",   "大角星 (轿跑)",     "Arcturus",            0x6CA96923A869BA29ull, VK::Ground},
    {"hermes",     "亚班尼 赫耳墨斯",   "Albany Hermes",       0xD15B07BA93B816BDull, VK::Ground},
    {"hustler",    "威皮 赫斯勒",       "Vapid Hustler",       0x2F81C06CC0A606B0ull, VK::Ground},
    {"slamvan",    "威皮 斯拉姆万",     "Vapid Slamvan",       0xC5101D817A676095ull, VK::Ground},
    {"akane",      "茜 (紧凑两厢)",     "Akane",               0x81C17FD1616D25F4ull, VK::Ground},
    {"blista2",    "丁卡 紧凑型旅行车", "Dinka Blista Compact",0x2C2AED8CDC208C27ull, VK::Ground},
};

// 5. Classic & Luxury
inline constexpr VehModel kVehCat5[] = {
    {"devanity",         "德瓦尼蒂 (豪华车)",   "Devanity",              0xE0E74980BEB45423ull, VK::Ground},
    {"impaler6",         "绝致 穿刺者 LX",      "Declasse Impaler LX",   0x263BED25BE0A4AFAull, VK::Ground},
    {"manana",           "亚班尼 明日之星",     "Albany Manana",         0x3FF96578A9E94CCEull, VK::Ground},
    {"parkland",         "帕克兰 (经典轿车)",   "Parkland",              0xB0BE6E84D970FC62ull, VK::Ground},
    {"sentinelclassic2", "绝品 卫士经典宽体",   "Sentinel Classic Wide", 0x4956E53AFB9AE09Aull, VK::Ground},
    {"stanier55",        "威皮 史塔尼亚 55",    "Vapid Stanier '55",     0xE5735C4129014981ull, VK::Ground},
    {"sungrazer",        "掠日者 (经典车)",     "Sungrazer",             0x4491DD0C59FF2889ull, VK::Ground},
    {"woodland",         "林地旅行车",          "Woodland",              0x78BDE0055076A5DEull, VK::Ground},
    {"jubilee",          "埃努斯 银禧",         "Enus Jubilee",          0xDFEDAFE6AF0544CAull, VK::Ground},
    {"paragon",          "埃努斯 帕拉贡 R",     "Enus Paragon R",        0xD97CB42A0C5CC67Dull, VK::Ground},
    {"windsor2",         "埃努斯 温莎敞篷",     "Enus Windsor Drop",     0xE35F4C932B2E9C3Full, VK::Ground},
    {"vigero3",          "绝致 活力够 ZX 敞篷", "Vigero ZX Convertible", 0x30034415462A23E1ull, VK::Ground},
    {"zion2",            "绝品 锡安敞篷",       "Ubermacht Zion Cabrio", 0x460AE9E4BC7992D1ull, VK::Ground},
    {"raiden",           "旋风 雷电 (电轿跑)",  "Coil Raiden",           0xF2126B1FE8E6E83Cull, VK::Ground},
    {"schutzen",         "舒茨恩 (豪华电车)",   "Schutzen",              0x2334AD44ED971FF4ull, VK::Ground},
};

// 6. Off-Road & SUV
inline constexpr VehModel kVehCat6[] = {
    {"bandito",        "班迪托越野车",        "BF Bandito",            0xAE4C6DB4025AB2FEull, VK::Ground},
    {"bfinjection4",   "毕福 注射越野车",     "BF Injection",          0xE1548070616D0EAAull, VK::Ground},
    {"bison4",         "冒险家 野牛越野版",   "Bravado Bison Offroad", 0x6034E585C058FD02ull, VK::Ground},
    {"dominatorbuggy", "公路霸者沙地车",      "Dominator Buggy",       0x10B562DEC1E138AAull, VK::Ground},
    {"marshall",       "雪佛 马绍尔 (大脚车)","Cheval Marshall",       0x218ED6596DF2B209ull, VK::LargeGround},
    {"mesa",           "卡尼斯 梅萨越野",     "Canis Mesa",            0xBFB1B6CF400D352Aull, VK::Ground},
    {"outlaw",         "长崎 不法之徒",       "Nagasaki Outlaw",       0x047F7E807B407545ull, VK::Ground},
    {"swamp",          "沼泽大脚越野车",      "Swamp Buggy",           0x1064EA864C37F874ull, VK::LargeGround},
    {"wastelander",    "MTL 废土复仇者",      "MTL Wastelander",       0x37BBC46694970469ull, VK::LargeGround},
    {"aleutian",       "威皮 阿留申",         "Vapid Aleutian",        0x96CED66C211414EDull, VK::Ground},
    {"allander",       "阿兰德 (SUV)",        "Allander",              0xF6A2671DB763F034ull, VK::Ground},
    {"astron",         "菲斯特 宇航",         "Pfister Astron",        0x233129AD7F008CCFull, VK::Ground},
    {"baller2",        "悠游行者 (二代)",     "Gallivanter Baller",    0xAC66DA55BED1EB5Full, VK::Ground},
    {"baller8",        "悠游行者 ST-D",       "Baller ST-D",           0x40992EE4E6B8203Dull, VK::Ground},
    {"cavalcade3",     "亚班尼 骑兵 XL",      "Albany Cavalcade XL",   0xE10EC77986103679ull, VK::Ground},
    {"dorado",         "冒险家 多拉多",       "Bravado Dorado",        0x109C27150483CB0Full, VK::Ground},
    {"dubsta",         "贝飞特 迪布达",       "Benefactor Dubsta",     0x2E0B7176D1978A5Cull, VK::Ground},
    {"granger",        "绝致 屌客",           "Declasse Granger",      0x1226EFAFEE3CCE80ull, VK::Ground},
    {"granger3600lx",  "绝致 屌客 3600LX",    "Granger 3600LX",        0xEAA63C6E490A96D5ull, VK::Ground},
    {"gresleyxt",      "冒险家 格雷斯利 XT",  "Bravado Gresley XT",    0x879E06ECBD2569E2ull, VK::Ground},
    {"hellion",        "爱尼仕 恶人",         "Annis Hellion",         0xFDF0D712CD97F52Cull, VK::Ground},
    {"landstalker2",   "敦追里 陆上专家 XL",  "Landstalker XL",        0x0969E976D376E60Bull, VK::Ground},
    {"montagne",       "蒙塔涅 (SUV)",        "Montagne",              0xAB8A9425D879B1C4ull, VK::Ground},
    {"montagnexl",     "蒙塔涅 XL (大型SUV)", "Montagne XL",           0xA50F1E0137DD851Full, VK::Ground},
    {"reblagts",       "绝品 瑞巴 GTS",       "Ubermacht Rebla GTS",   0x98DF87F7F6F8963Dull, VK::Ground},
    {"toros",          "佩嘉西 奔牛",         "Pegassi Toros",         0xA01897A6CC17886Aull, VK::Ground},
    {"xls",            "贝飞特 XLS",          "Benefactor XLS",        0x4BAA0F622BBAB2ADull, VK::Ground},
};

// 7. Pickups
inline constexpr VehModel kVehCat7[] = {
    {"bison",            "冒险家 野牛皮卡",     "Bravado Bison",         0x81BDC927EE9C8D03ull, VK::Ground},
    {"bison900",         "冒险家 野牛 900",     "Bravado Bison 900",     0x9F29DF31FB88898Full, VK::Ground},
    {"bison1800",        "冒险家 野牛 1800",    "Bravado Bison 1800",    0x090032E09079F6FEull, VK::Ground},
    {"bison3800",        "冒险家 野牛 3800",    "Bravado Bison 3800",    0x8F3AF4A6D6096AE5ull, VK::Ground},
    {"bobcatxl",         "威皮 山猫 XL",        "Vapid Bobcat XL",       0x5003005B5D442414ull, VK::Ground},
    {"caracara4x4",      "威皮 卡拉卡拉 4x4",   "Vapid Caracara 4x4",    0x72FF33CB56CBAFCBull, VK::Ground},
    {"contender",        "威皮 争夺者",         "Vapid Contender",       0xDEAC79748CD8CB2Cull, VK::Ground},
    {"crawler",          "攀爬者皮卡",          "Crawler",               0xAEBBE86DFF3FAC68ull, VK::Ground},
    {"declasse500",      "绝致 山猫 500 ('55)", "Declasse Bobcat 500",   0xB9B9435DF4F32CE5ull, VK::Ground},
    {"ganado",           "加纳多皮卡",          "Ganado",                0x65A46D35B8A9CFADull, VK::Ground},
    {"kamacho",          "卡尼斯 卡马乔",       "Canis Kamacho",         0x42DC813EB4C33611ull, VK::Ground},
    {"montagnepu",       "蒙塔涅皮卡",          "Montagne Pickup",       0xF8725D4D916C3935ull, VK::Ground},
    {"picador",          "雪佛 斗牛士",         "Cheval Picador",        0x0BF60E4074345147ull, VK::Ground},
    {"rancher",          "绝致 牧场主",         "Declasse Rancher",      0xFDC2384703533C75ull, VK::Ground},
    {"rebel",            "卡林 叛逆男女",       "Karin Rebel",           0xE6D023B848F1A02Cull, VK::Ground},
    {"reclaimer",        "收复者皮卡",          "Reclaimer",             0x2C53994D504CB073ull, VK::Ground},
    {"reclaimerclassic", "经典收复者皮卡",      "Reclaimer Classic",     0x272CFEA2B47C0A26ull, VK::Ground},
    {"riata",            "威皮 利雅塔",         "Vapid Riata",           0x1798B68C10F9C5D6ull, VK::Ground},
    {"riataclassic",     "威皮 经典利雅塔",     "Vapid Riata Classic",   0xFD9FB6022CD2E727ull, VK::Ground},
    {"sandkingxt",       "威皮 沙王 XT",        "Vapid Sandking XT",     0x0BC314DB3E5FF14Full, VK::Ground},
    {"walton",           "绝致 沃尔顿",         "Declasse Walton",       0xB74B3DC9EF39491Eull, VK::Ground},
    {"yosemite",         "绝致 约塞米蒂",       "Declasse Yosemite",     0x3A3B70BC9FAEDEE9ull, VK::Ground},
    {"yosemite1500",     "绝致 约塞米蒂 1500",  "Declasse Yosemite 1500",0x896C98E9E590C2EBull, VK::Ground},
    {"sandking_4dr",      "威皮 沙王 XL",           "Sandking XL",             0x5414B212485DF7C9ull, VK::Ground},
};

// 8. Motorbikes & ATVs
inline constexpr VehModel kVehCat8[] = {
    {"alvinov1",     "阿尔维诺 V1 (摩托)",   "Alvino V1",             0x303FCE14BF767611ull, VK::Ground},
    {"avarus",       "LCC 阿瓦鲁斯",         "LCC Avarus",            0x94A0AD092C470C9Dull, VK::Ground},
    {"carbonrs",     "长崎 碳纤 RS",         "Nagasaki Carbon RS",    0x736D06980A834213ull, VK::Ground},
    {"cliffhanger",  "西部 崖壁攀爬者",      "Western Cliffhanger",   0x0664E3ECEF2012C2ull, VK::Ground},
    {"double",       "丁卡 双 T",            "Dinka Double-T",        0xBBE573F0B7DA49A8ull, VK::Ground},
    {"enduro",       "丁卡 恩斗罗 (越野)",   "Dinka Enduro",          0xC63881012176A9D4ull, VK::Ground},
    {"esskey",       "佩嘉西 爱斯基",        "Pegassi Esskey",        0x87B6C9B709DD0B2Full, VK::Ground},
    {"fcr",          "佩嘉西 FCR 1000",      "Pegassi FCR 1000",      0xC7F646CD87F9A2F4ull, VK::Ground},
    {"lectro",       "普林西比 雷克托",      "Principe Lectro",       0x3E6C5CF47EB6609Dull, VK::Ground},
    {"manchez",      "麦霸子 曼切兹",        "Maibatsu Manchez",      0x502184DCCEADEC47ull, VK::Ground},
    {"nightblade2",  "西部 夜刃二代",        "Western Nightblade II", 0xA31EFFE428B7274Cull, VK::Ground},
    {"pulsebike",    "西部 脉冲摩托",        "Western Pulsebike",     0x036FE6FD0A3959A0ull, VK::Ground},
    {"ragno",        "拉格诺 (重机)",        "Ragno",                 0x5CC62112F58B4E42ull, VK::Ground},
    {"sanchez",      "麦霸子 桑切斯 (越野)", "Maibatsu Sanchez",      0x10D323D555AC74DBull, VK::Ground},
    {"sfb1000",      "SFB 1000 街车",        "SFB 1000",              0x074C429DDE950BC5ull, VK::Ground},
    {"sovereign107", "西部 君主 107 (巡航)", "Western Sovereign 107", 0x9E726DFFC8D22DECull, VK::Ground},
    {"zombieb",      "西部 僵尸短尾",        "Western Zombie Bobber", 0xABC6A0AF403D7B74ull, VK::Ground},
    {"blast",        "爆裂四轮摩托",         "Blast ATV",             0xFDA9BEA1D416F987ull, VK::Ground},
    {"blazer4",      "长崎 街头烈焰 (四轮)", "Nagasaki Street Blazer",0xF72D33977C9E3BBBull, VK::Ground},
    {"verus",        "丁卡 维鲁斯 (四轮)",   "Dinka Verus",           0x4B82320CC5293143ull, VK::Ground},
};

// 9. Bicycles & Scooters
inline constexpr VehModel kVehCat9[] = {
    {"bmx",             "BMX 特技自行车",  "BMX",              0x70D54E4D43616BCBull, VK::Ground},
    {"cruiser",         "巡航自行车",      "Cruiser Bike",     0xC90B5928E300DA7Full, VK::Ground},
    {"scorcher",        "山地越野车",      "Scorcher",         0xB8A9409BD69C586Cull, VK::Ground},
    {"tribike",         "公路竞速车",      "Tri-Cycles Race",  0xC6886898E7AAE4AFull, VK::Ground},
    {"eboost",          "FAN-E 电动滑板车","Shift-E FAN-E",    0x8EA8FC103C513F9Aull, VK::Ground},
    {"mobilityscooter", "电动代步车",      "Mobility Scooter", 0x3CBD42C50F146E14ull, VK::Ground},
    {"wheelchair",      "轮椅",            "Wheelchair",       0x7F6580222551992Eull, VK::Ground},
    {"aphid",           "蚜虫滑板车",      "Aphid",            0x64C00B97DCD65192ull, VK::Ground},
    {"crusher",         "碾压者单车",      "Crusher",          0x475005FA83394E3Eull, VK::Ground},
    {"erode",           "伊罗德单车",      "Erode",            0x80E3E11FE143AFD4ull, VK::Ground},
    {"lombike",         "隆拜克单车",      "Lombike",          0x51FE21298AB08763ull, VK::Ground},
    {"nimbe",           "宁贝代步车",      "Nimbe",            0xA4E829B7E368EF47ull, VK::Ground},
};

// 10. Aircraft
inline constexpr VehModel kVehCat10[] = {
    {"buzzard",      "秃鹰攻击直升机",       "Buzzard Attack Chopper",0x964E35F77D2E6F77ull, VK::Aircraft},
    {"maverick",     "白金汉 小蛮牛直升机",  "Buckingham Maverick",   0x7261F9EAA39B720Eull, VK::Aircraft},
    {"seasparrow",   "海雀水上直升机",       "Sea Sparrow",           0xA71A14DE62ABC578ull, VK::Aircraft},
    {"supervolito",  "白金汉 超级沃利托",    "SuperVolito",           0x1B71D2901009EB57ull, VK::Aircraft},
    {"swift",        "白金汉 斯威夫特",      "Buckingham Swift",      0x82DB2B6C2C21A79Aull, VK::Aircraft},
    {"volatus",      "白金汉 沃拉图斯",      "Buckingham Volatus",    0xD1AC77F0E14DBC67ull, VK::Aircraft},
    {"mallard",      "西部 野鸭 (特技机)",   "Western Mallard",       0xF9C61F0E90752BEDull, VK::Aircraft},
    {"mammatus",     "乔氏 乳云 (螺旋桨)",   "JoBuilt Mammatus",      0x67A1CBFE0ADDFD54ull, VK::Aircraft},
    {"dodo",         "猛犸 嘟嘟鸟 (水上机)", "Mammoth Dodo",          0xAFBE251620DAF34Dull, VK::Aircraft},
    {"duster",       "西部 洒药机",          "Western Duster",        0xA44599A225B944EEull, VK::Aircraft},
    {"duster2",      "拉普温 300-H 洒药机",  "Lapwing 300-H",         0x01707A893E970344ull, VK::Aircraft},
    {"216cstreamer", "216C 流光轻型机",      "216C Streamer",         0xA10BB1F7EDA7D841ull, VK::Aircraft},
    {"dzy80",        "DZY 80 飞机",          "DZY 80",                0x82626DC593D0A997ull, VK::Aircraft},
    {"dzy200",       "DZY 200 飞机",         "DZY 200",               0xA63BAA8E11CBBCFFull, VK::Aircraft},
    {"shamal",       "白金汉 夏玛尔 (喷气)", "Buckingham Shamal",     0xA12D0ADFB58E0BC1ull, VK::LargeAircraft},
    {"nimbus",       "白金汉 灵气 (公务机)", "Buckingham Nimbus",     0xE083106878133705ull, VK::LargeAircraft},
    {"jet",          "大型民航客机",         "Jetliner",              0x719E595BD68E4625ull, VK::LargeAircraft},
    {"jet2",         "大型民航客机 2",       "Jetliner 2",            0xC4B9356855245200ull, VK::LargeAircraft},
};

// 11. Police, Military & Emergency
inline constexpr VehModel kVehCat11[] = {
    {"riot",       "警用防暴装甲车",       "Police Riot",           0x0BB9FDEFC4BDE3DBull, VK::LargeGround},
    {"brigade",    "豪纳斯 旅团重型车",    "Hauners Brigade",       0x813B4B530E463889ull, VK::LargeGround},
    {"polmav",     "警用小蛮牛直升机",     "Police Maverick",       0x58FC7079F9A30ABAull, VK::Aircraft},
    {"crake",      "德克 克雷克 (警用直升机)", "Decker Crake (Heli)", 0x785D0AEFE4DFABBBull, VK::Aircraft},
    {"coastguard", "海岸警卫队巡逻艇",     "Coastguard Boat",       0x12AD0BECCB5DE87Cull, VK::Boat},
    {"stockade",   "安保防弹运钞车",       "Brute Stockade",        0xBD6121AD56729DC4ull, VK::LargeGround},
    {"firetruk2",  "MTL 重型消防车",       "MTL Pumper Fire Truck", 0x9F174535F0776A5Bull, VK::LargeGround},
    {"ambulance",  "绝致 急救救护车",      "Declasse Ambulance",    0x3B0670BEA7102573ull, VK::LargeGround},
    {"ambulance2", "州际 急救救护车",      "Interstate Ambulance",  0x4987C27AFC041E6Dull, VK::LargeGround},
    {"rhino",      "犀牛主战坦克",         "Rhino Tank",            0x833F7939ECB6A4E3ull, VK::LargeGround},
    {"apc",        "HVY 装甲运兵车",       "HVY APC",               0x3E44C05A19E2EBBDull, VK::LargeGround},
    {"patriot3",   "猛犸 爱国者军用版",    "Patriot Mil-Spec",      0x4F973E5E23201EB3ull, VK::Ground},
    {"ridgway",    "里奇韦军用战术车",     "Ridgway",               0x4F0A932DE35A0E73ull, VK::LargeGround},
    {"lazer",      "P-996 天煞战斗机",     "P-996 LAZER",           0x6C0088BE0B1440A1ull, VK::Aircraft},
    {"valkyrie",   "女武神武装直升机",     "Buckingham Valkyrie",   0x8BE72B3190F3264Eull, VK::Aircraft},
    {"cargobob",   "运兵重型直升机",       "Cargobob",              0x27169B29EB40B641ull, VK::LargeAircraft},
};

// 12. Boats, Yachts & Watercraft
inline constexpr VehModel kVehCat12[] = {
    {"seashark",          "海鲨水上摩托",       "Seashark",            0x22E9AE3CD4DC5EFFull, VK::Boat},
    {"airgator",          "沼泽风力气垫船",     "Airgator Airboat",    0x10880FEC5B245C35ull, VK::Boat},
    {"blade500",          "利刃 500 快艇",      "Blade 500",           0x0AF5430C4343839Eull, VK::Boat},
    {"speeder700gt",      "极速 700 GT 赛艇",   "Speeder 700 GT",      0xEED924E131E0F119ull, VK::Boat},
    {"squalo",            "诗津 思快乐快艇",    "Shitzu Squalo",       0x1894B0C683E7E218ull, VK::Boat},
    {"clarion",           "克莱瑞恩游艇",       "Clarion",             0xE8C66FF6F335D9C2ull, VK::Boat},
    {"nepa",              "内帕快艇",           "Nepa",                0x32C29D59D28ACF7Aull, VK::Boat},
    {"rhode",             "罗德游艇",           "Rhode",               0x9B5FFA9D722EF2D7ull, VK::Boat},
    {"azure",             "蔚蓝运动艇",         "Azure",               0x56A1339AB42CC155ull, VK::Boat},
    {"sedna",             "塞德娜快艇",         "Sedna",               0x5C11A6E01395A464ull, VK::Boat},
    {"dinghy",            "长崎 小艇",          "Nagasaki Dinghy",     0xCA0D7CD291657C2Aull, VK::Boat},
    {"marquis",           "侯爵帆船",           "Dinka Marquis",       0xBACEFD457E065833ull, VK::Boat},
    {"kayak",             "皮划艇",             "Kayak",               0x590417B30B283C70ull, VK::Boat},
    {"inflatableflamingo","充气火烈鸟浮床",     "Inflatable Flamingo", 0x3B2B126772B99471ull, VK::Boat},
    {"seacab",            "水上观光出租船",     "Seacab",              0x00408EADCA42BEF4ull, VK::Boat},
    {"seaenchantress",    "海洋魔女豪华游艇",   "Sea Enchantress",     0x1D607A69053F1E1Dull, VK::Boat},
    {"calder",            "考尔德游艇",         "Calder Yacht",        0x7929BE798B1D0469ull, VK::Boat},
    {"dibnah",            "迪布纳游艇",         "Dibnah Yacht",        0x253F459366E7DC59ull, VK::Boat},
    {"shasa",             "莎萨游艇",           "Shasa Yacht",         0x59428F74A4FF74E6ull, VK::Boat},
    {"torlan",            "托兰游艇",           "Torlan Yacht",        0x132AA45AE110FEDBull, VK::Boat},
    {"yakuruna",          "雅库鲁纳游艇",       "Yakuruna Yacht",      0x13BE53D008CE965Full, VK::Boat},
    {"cretacean",         "捕鱼船 (白垩号)",    "Cretacean",           0xEB823EA1DAEE0460ull, VK::Boat},
    {"fortune",           "财富号渔船",         "Fortune",             0x14B868D41CBF2B96ull, VK::Boat},
    {"hemming",           "海明号渔船",         "Hemming",             0x743D62FABE07D567ull, VK::Boat},
    {"bombora",           "邦博拉小艇",         "Bombora",             0xC82C4ABAAC7897A2ull, VK::Boat},
    {"pontoon",           "浮筒船",             "Pontoon",             0x786497C08FD081F8ull, VK::Boat},
    {"flatdeck",          "平甲板船",               "Flatdeck",                0xC5BD523449A93C6Full, VK::Boat, false},
    {"inflatabletowring", "充气拖圈",               "Inflatable Towring",      0xB65A13C589DAA389ull, VK::Boat, false},
    {"lurepredator",      "L35P 巡逻艇",            "L35P",                    0x4788466D317AC90Cull, VK::Boat},
    {"skivvy",            "L20S 快艇",              "L20S",                    0xAF87F68524660D3Cull, VK::Boat},
    {"tao",               "陶号",                   "Tao",                     0xFA7E8F53297907DCull, VK::Boat},
};

// 13. Commercial, Buses, Vans & Utility
inline constexpr VehModel kVehCat13[] = {
    {"bus2",           "城市公交巴士",        "City Bus",            0x684A6B97B6B0AC27ull, VK::LargeGround},
    {"coach",          "长途大巴",            "Dashound Coach",      0x49BCB0CD2D5CEE43ull, VK::LargeGround},
    {"airbus",         "机场摆渡巴士",        "Airport Bus",         0xEEBAE6AD3830E800ull, VK::LargeGround},
    {"rentalbus",      "租赁小巴",            "Rental Shuttle Bus",  0x8FDCF2BD589C7CA0ull, VK::LargeGround},
    {"shuttle",        "接驳巴士",            "Shuttle",             0xC38702A78B32861Bull, VK::LargeGround},
    {"phantom3",       "乔氏 魅影定制重卡",   "JoBuilt Phantom",     0xEFA16C1FC306C197ull, VK::LargeGround},
    {"hauler",         "乔氏 搬运者重卡",     "JoBuilt Hauler",      0xA2D98D0BFF75BABBull, VK::LargeGround},
    {"packer",         "MTL 打包者重卡",      "MTL Packer",          0xD9DFB2A33DCC6CD0ull, VK::LargeGround},
    {"benson",         "威皮 班森货车",       "Vapid Benson",        0xB1AABBE379E6C06Bull, VK::LargeGround},
    {"mule",           "麦霸子 骡子货车",     "Maibatsu Mule",       0x2E5F37F8732E594Full, VK::LargeGround},
    {"towtruck",       "拖车",                "Tow Truck",           0x3F0D910B190DB6FCull, VK::LargeGround},
    {"tiptruck",       "绝致 D7700 自卸车",   "Declasse D7700",      0x81641535832FBD74ull, VK::LargeGround},
    {"rubble",         "乔氏 碎石卡车",       "JoBuilt Rubble",      0xA8E5B3B75595F855ull, VK::LargeGround},
    {"biff",           "HVY 比夫卡车",        "HVY Biff",            0xDDEF8843112B2F92ull, VK::LargeGround},
    {"guardiantx2",    "威皮 守护者 TX2",     "Guardian TX2",        0xA3BA78A119B73731ull, VK::LargeGround},
    {"bulldozer",      "HVY 推土机",          "HVY Dozer",           0xDB4399E43A1C19DEull, VK::LargeGround},
    {"dump",           "HVY 巨型矿用自卸车",  "HVY Dump",            0x14A504B2366C4081ull, VK::LargeGround},
    {"digger",         "挖掘机",              "Digger",              0xC5D7B9CD1CA9D5DEull, VK::LargeGround},
    {"crane",          "吊车",                "Crane",               0xF93024C990FA5BEEull, VK::LargeGround},
    {"telehandler",    "伸缩臂叉车",          "Telehandler",         0xE335F1738A073FEBull, VK::LargeGround},
    {"forklift",       "叉车",                "Forklift",            0x1E24E10BAA8F013Aull, VK::Ground},
    {"tractor2",       "农用拖拉机",          "Fieldmaster Tractor", 0x384976E3228FB145ull, VK::Ground},
    {"golfcarthotrod", "改装狂飙高尔夫球车",  "Hot Rod Golf Cart",   0xB59FFDA014CF5C1Aull, VK::Ground},
    {"caddy",          "高尔夫球车",          "Caddy",               0x7859CDC26928CE2Dull, VK::Ground},
    {"boxville",       "威猛 厢村",           "Brute Boxville",      0xEFBDE46D13A6E565ull, VK::LargeGround},
    {"burrito",        "绝致 墨西哥卷",       "Declasse Burrito",    0x6D2E53BDC0867BE1ull, VK::Ground},
    {"journey",        "齐尔康 房车",         "Zirconium Journey",   0x21D5061307A28EDCull, VK::LargeGround},
    {"minivan",        "威皮 迷你厢型车",     "Vapid Minivan",       0xAFB9906D03F76A66ull, VK::Ground},
    {"rumpo",          "冒险家 澜波",         "Bravado Rumpo",       0xF1F7FF01F23FE089ull, VK::Ground},
    {"speedo",         "威皮 速度厢型车",     "Vapid Speedo",        0xFBE64412FD712CE6ull, VK::Ground},
    {"taco",           "墨西哥卷饼餐车",      "Taco Van",            0x17CBD2686317A450ull, VK::LargeGround},
    {"youga2",         "冒险家 游侠经典",     "Bravado Youga Classic",0x9694FFEC76339500ull, VK::Ground},
    {"yougaxl",        "冒险家 游侠 XL",      "Bravado Youga XL",    0x96E180FBD7265F71ull, VK::Ground},
    {"vivanite",       "卡林 维瓦尼特",       "Karin Vivanite",      0xBCAF15C845737BDDull, VK::Ground},
    {"voyager",        "航海家休旅车",        "Voyager",             0x2D3AD15FD56BCBC0ull, VK::Ground},
    {"moocher",        "穆彻厢型车",          "Moocher",             0x071F190F26C024CCull, VK::Ground},
    {"shifter",        "希夫特厢型车",        "Shifter",             0x72B512241F9BB986ull, VK::Ground},
    {"trotter",        "特罗特厢型车",        "Trotter",             0x2559BA9E0E35B891ull, VK::Ground},
    {"airtug",            "机场牵引车",             "Airtug",                  0xF5CCDB992CA0BFD0ull, VK::LargeGround},
    {"baletrailer",       "草捆拖车",               "Bale Trailer",            0x36A5593334CF0B3Aull, VK::LargeGround, false},
    {"caddy2",            "高尔夫球车 (1982)",      "Caddy (1982)",            0xB961DE72C18EDF77ull, VK::LargeGround},
    {"furrowtc2350",      "福罗 TC 2350",           "Furrow TC 2350",          0xEF09B242B682B9A9ull, VK::LargeGround},
    {"graintrailer",      "谷物拖车",               "Grain Trailer",           0xE629C6719A92536Full, VK::LargeGround, false},
    {"iota",              "约塔",                   "Iota",                    0x585D8E38D55ED8B4ull, VK::LargeGround},
    {"mb210",             "MB2-10",                 "MB2-10",                  0x449A8943A9DA8B26ull, VK::LargeGround},
    {"muckspreader",      "撒粪车",                 "Mucker",                  0xF3482F1C2BBA4F6Full, VK::LargeGround, false},
    {"ripley",            "里普利机场牵引车",       "Ripley",                  0x61E7A0A5901B7F5Cull, VK::LargeGround},
    {"sprayer",           "喷雾机",                 "Sprayer",                 0x87B4C6DC5B0F23AEull, VK::LargeGround},
    {"spreader",          "撒播机",                 "Spreader",                0x93081C85322F5E40ull, VK::LargeGround, false},
    {"bus2_dmg",          "巴士 (受损)",            "Bus (Damaged)",           0x04183F18C5BB63B7ull, VK::LargeGround, false},
    {"bus2_frag",         "巴士 (残骸)",            "Bus (Wrecked)",           0x8B94586263CA99C1ull, VK::LargeGround, false},
    {"spritz",            "斯普里茨",               "Spritz",                  0xCECE28CC3ED61D3Eull, VK::LargeGround},
};

// 14. Trailers & Trains
inline constexpr VehModel kVehCat14[] = {
    {"airmule",           "机场货运车",             "Airmule",                 0x36D5B35F2DB4DECFull, VK::LargeGround, false},
    {"freight",           "货运机车",               "Freight Train",           0x9C1EF98E53D915CFull, VK::LargeGround, false},
    {"freightcar",        "货运车厢",               "Freight Car",             0x9D6CE81487AAFE39ull, VK::LargeGround, false},
    {"freightgrain",      "货运集装箱",             "Freight Container",       0x64784D26585B4C19ull, VK::LargeGround, false},
    {"freighttrailer",    "货运拖车",               "Freight Trailer",         0x1D8B67FC5923E749ull, VK::LargeGround, false},
    {"metromule",         "地铁牵引车",             "Metromule",               0xFC6D3606FCE5C4B4ull, VK::LargeGround, false},
    {"metrotrain2",       "地铁列车",               "Metrotrain",              0x0D9CA116D9C1B64Aull, VK::LargeGround, false},
    {"quadtrailer",       "全地形车拖车",           "Quad Trailer",            0x2E6077A8514A5F6Cull, VK::LargeGround, false},
    {"tankercar",         "TR5000 罐车",            "TR5000",                  0xDDED95FD84DEC483ull, VK::LargeGround, false},
    {"traileradvert",     "广告拖车",               "Advert Trailer",          0x812159B63354BDF5ull, VK::LargeGround, false},
    {"trailerbaggage1",   "行李拖车 1",             "Baggage Trailer 1",       0x95419D130DB9CFC8ull, VK::LargeGround, false},
    {"trailerbaggage2",   "行李拖车 2",             "Baggage Trailer 2",       0x5206C866C9A12887ull, VK::LargeGround, false},
    {"trailerboats1",     "船用拖车 1",             "Boat Trailer 1",          0xC6046E50D9AAB079ull, VK::LargeGround, false},
    {"trailerboats2",     "船用拖车 2",             "Boat Trailer 2",          0xB237161F01B3A9ADull, VK::LargeGround, false},
    {"trailerboats3",     "船用拖车 3",             "Boat Trailer 3",          0x3D4C96A3B2BD14FEull, VK::LargeGround, false},
    {"trailerboats4",     "船用拖车 4",             "Boat Trailer 4",          0x5E5E5958D4AD69D2ull, VK::LargeGround, false},
    {"trailerboats5",     "船用拖车 5",             "Boat Trailer 5",          0xE9C20F736C4ECA84ull, VK::LargeGround, false},
    {"trailerbox",        "厢式拖车",               "Box Trailer",             0x8AB3B730A31FA764ull, VK::LargeGround, false},
    {"trailercar",        "运车拖车",               "Car Trailer",             0x1AE7FB9402B19C09ull, VK::LargeGround, false},
    {"trailerfood",       "餐饮拖车",               "Food Trailer",            0xC7D11853C8F8DDBDull, VK::LargeGround, false},
    {"trailerfuel",       "油罐拖车",               "Fuel Trailer",            0x4B07DB8965F39AB4ull, VK::LargeGround, false},
    {"trailergenerator",  "发电机拖车",             "Generator Trailer",       0x482842F930E9CB85ull, VK::LargeGround, false},
    {"trailergooseneck",  "鹅颈拖车",               "Gooseneck Trailer",       0x524EE43F28963650ull, VK::LargeGround, false},
    {"trailerjetfuel",    "航空油料拖车",           "Jet Fuel Trailer",        0xDB8CB92A4CBA3353ull, VK::LargeGround, false},
    {"trailerlivestock",  "牲畜拖车",               "Livestock Trailer",       0x590D9A862B150F3Bull, VK::LargeGround, false},
    {"trailermotorbike",  "摩托车拖车",             "Motorbike Trailer",       0xDDAEB6DEB3F0CBDAull, VK::LargeGround, false},
    {"trailers",          "半挂车",                 "Semi Trailer",            0xFE29572E616C25ADull, VK::LargeGround, false},
    {"trailersmall",      "小型拖车",               "Small Trailer",           0x7D26ACDBD3BCB481ull, VK::LargeGround, false},
    {"trailersmoker",     "烧烤拖车",               "Smoker Trailer",          0xFD51227D82ADB62Full, VK::LargeGround, false},
    {"trailertip",        "自卸拖车",               "Tipper Trailer",          0x8FFF5E427EB5B1CEull, VK::LargeGround, false},
    {"traileruld1",       "航空集装拖车 1",         "ULD Trailer 1",           0x8970C692A0DAE75Cull, VK::LargeGround, false},
    {"traileruld2",       "航空集装拖车 2",         "ULD Trailer 2",           0x15A062E3FD993486ull, VK::LargeGround, false},
    {"trailerwyman",      "怀曼拖车",               "Wyman Trailer",           0x7B4E1D9F1CB85552ull, VK::LargeGround, false},
    {"train",             "AML 205 列车",           "AML 205",                 0xB93E52D4DD9036FFull, VK::LargeGround, false},
    {"traincar2",         "AML C2 车厢",            "AML C2",                  0x2B33B0680B745963ull, VK::LargeGround, false},
};

inline constexpr VehCategory kVehCategories[] = {
    {"超级跑车",             "Hyper & Super",         kVehCat0},
    {"跑车",                 "Sports",                kVehCat1},
    {"肌肉车",               "Muscle",                kVehCat2},
    {"轿车 (含警车原型)",    "Sedans",                kVehCat3},
    {"轿跑与改装车",         "Coupes & Custom",       kVehCat4},
    {"经典与豪华",           "Classic & Luxury",      kVehCat5},
    {"越野与 SUV",           "Off-Road & SUV",        kVehCat6},
    {"皮卡",                 "Pickups",               kVehCat7},
    {"摩托车与全地形车",     "Motorbikes & ATVs",     kVehCat8},
    {"自行车与代步车",       "Bicycles & Scooters",   kVehCat9},
    {"飞机与直升机",         "Aircraft",              kVehCat10},
    {"警用、军用与特种",     "Police & Military",     kVehCat11},
    {"快艇、游艇与水上",     "Boats & Yachts",        kVehCat12},
    {"商用、卡车与工程车",   "Commercial & Trucks",   kVehCat13},
    {"拖车与列车",           "Trailers & Trains",     kVehCat14},
};
inline constexpr int kVehCategoryCount = std::size(kVehCategories);
inline constexpr int kVehTotalCount = [] {
    int total = 0;
    for (const auto& category : kVehCategories) total += category.count;
    return total;
}();
