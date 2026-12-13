#pragma once
#include <cstdint>

struct VehModel {
    const char* id;
    const char* zh;
    const char* en;
    uint64_t    key;
};

struct VehCategory {
    const char*     zh;
    const char*     en;
    const VehModel* models;
    int             count;
};

inline const VehModel kVehCat0[] = {
    {"emerus",   "培罗 艾梅鲁斯",     "Progen Emerus",     0x9132B1FA6B156C7Cull},
    {"thrax",    "特卢菲 特拉克斯",   "Truffade Thrax",    0x98616824B640027Aull},
    {"zorrusso", "佩嘉西 佐路索",     "Pegassi Zorrusso",  0xE2DB600C92AC9F01ull},
    {"furia",    "古罗帝 狂热",       "Grotti Furia",      0x53A3F4AE497E0C3Bull},
    {"tempesta", "佩嘉西 暴风雨",     "Pegassi Tempesta",  0xC5DFEB180225A12Aull},
    {"vitello",  "维泰洛 (超跑)",     "Vitello",           0xB6D4DCD1E5ACCBE0ull},
};

inline const VehModel kVehCat1[] = {
    {"banshee",      "冒险家 女妖",         "Bravado Banshee",        0x4892BE1F9E76DE37ull},
    {"carbonizzare", "古罗帝 碳纤奇才",     "Grotti Carbonizzare",    0xAB50F48174204E80ull},
    {"comet7",       "菲斯特 陆上彗星 S2",  "Pfister Comet S2 Cabrio",0xF061C09618DF81F2ull},
    {"cometretro",   "菲斯特 复古陆上彗星", "Pfister Comet Retro",    0xD13C87879EDBAE35ull},
    {"coquette",     "非凡 艳妇",           "Invetero Coquette",      0xEAAF21F38026627Dull},
    {"coquette4",    "非凡 艳妇 D10",       "Invetero Coquette D10",  0x96F79E5E3405B7E9ull},
    {"elegy",        "爱尼仕 挽歌复古",     "Annis Elegy Retro",      0xD3A19CECE719C563ull},
    {"growler",      "菲斯特 嚎叫者",       "Pfister Growler",        0x45F41128D3E3CCE2ull},
    {"italirsx",     "古罗帝 义塔力 RSX",   "Grotti Itali RSX",       0xFC18EF4CCE88602Dull},
    {"jugular",      "欧斯洛 扼喉",         "Ocelot Jugular",         0x910B1F8191B0BE04ull},
    {"neon",         "菲斯特 霓虹 (电跑)",  "Pfister Neon",           0xE37CF089BDAFE9F0ull},
    {"cheetah2",     "古罗帝 经典猎豹",     "Grotti Cheetah Classic", 0xA7F6AF9F0637077Cull},
    {"coquette2",    "非凡 经典艳妇",       "Invetero Coquette Classic", 0xD71B36A1BD18A62Cull},
    {"infernus2",    "佩嘉西 经典炼狱魔",   "Pegassi Infernus Classic",  0x541613F9417C82BAull},
    {"lasso",        "拉索 (跑车)",         "Lasso",                  0xEBFC100021CE01E2ull},
    {"mambagt",      "绝致 曼巴 GT",        "Declasse Mamba GT",      0x7BC49229355A3150ull},
    {"wymankitcar",  "怀曼改装跑车",        "Wyman Kit Car",          0x4D7D198C1208432Dull},
};

inline const VehModel kVehCat2[] = {
    {"buccaneer",        "亚班尼 风流海盗",     "Albany Buccaneer",     0x5E9E7A5F19DC7A1Aull},
    {"chino",            "威皮 奇诺",           "Vapid Chino",          0x6B51DDE796318472ull},
    {"deviant",          "赛乐斯特 异类",       "Schyster Deviant",     0xA6476A758597B199ull},
    {"dominator",        "威皮 公路霸者",       "Vapid Dominator",      0x01A1AE9AB2380F78ull},
    {"dominator9",       "威皮 公路霸者 GT",    "Vapid Dominator GT",   0x72D7BF7ED381CA0Cull},
    {"dominatorclassic", "威皮 经典公路霸者",   "Vapid Dominator Classic", 0x5C47104599AA0B25ull},
    {"gauntlet4",        "冒险家 铁腕地狱火",   "Bravado Gauntlet Hellfire", 0x1E4C5B339626C217ull},
    {"gauntlet5",        "冒险家 经典铁腕",     "Bravado Gauntlet Classic",  0x89A0FB6C8537830Eull},
    {"phoenix",          "英庞提 不死鸟",       "Imponte Phoenix",      0x7D409A35DAD5745Bull},
    {"ruiner",           "英庞提 灭世暴徒",     "Imponte Ruiner",       0xFD7543F31248CA3Aull},
    {"stallion",         "绝致 种马",           "Declasse Stallion",    0x48AE8B3AD2BCF538ull},
    {"transgressor",     "越界者 (肌肉车)",     "Transgressor",         0x72439F02BA1A9AC3ull},
    {"tulip",            "绝致 郁金香",         "Declasse Tulip",       0x3D45E1E69EC09232ull},
    {"tulip2",           "绝致 郁金香 M-100",   "Declasse Tulip M-100", 0x606B327520962239ull},
    {"vamos",            "绝致 瓦魔狮",         "Declasse Vamos",       0x4D2A4F546914F0A4ull},
};

inline const VehModel kVehCat3[] = {
    {"bandito",        "班迪托越野车",        "Bandito",               0xAE4C6DB4025AB2FEull},
    {"bfinjection4",   "毕福 注射越野车",     "BF Injection",          0xE1548070616D0EAAull},
    {"bison4",         "冒险家 野牛皮卡",     "Bravado Bison",         0x6034E585C058FD02ull},
    {"dominatorbuggy", "公路霸者沙地车",      "Dominator Buggy",       0x10B562DEC1E138AAull},
    {"marshall",       "雪佛 马绍尔 (大脚车)","Cheval Marshall",       0x218ED6596DF2B209ull},
    {"mesa",           "卡尼斯 梅萨越野",     "Canis Mesa",            0xBFB1B6CF400D352Aull},
    {"outlaw",         "长崎 不法之徒",       "Nagasaki Outlaw",       0x047F7E807B407545ull},
    {"swamp",          "沼泽大脚越野车",      "Swamp Buggy",           0x1064EA864C37F874ull},
    {"wastelander",    "MTL 废土复仇者",      "MTL Wastelander",       0x37BBC46694970469ull},
    {"aleutian",       "威皮 阿留申",         "Vapid Aleutian",        0x96CED66C211414EDull},
    {"allander",       "阿兰德 (SUV)",        "Allander",              0xF6A2671DB763F034ull},
    {"astron",         "菲斯特 宇航",         "Pfister Astron",        0x233129AD7F008CCFull},
    {"baller2",        "悠游行者 (二代)",     "Gallivanter Baller",    0xAC66DA55BED1EB5Full},
    {"baller8",        "悠游行者 ST-D",       "Baller ST-D",           0x40992EE4E6B8203Dull},
    {"cavalcade3",     "亚班尼 骑兵 XL",      "Albany Cavalcade XL",   0xE10EC77986103679ull},
    {"dorado",         "冒险家 多拉多",       "Bravado Dorado",        0x109C27150483CB0Full},
    {"dubsta",         "贝飞特 迪布达",       "Benefactor Dubsta",     0x2E0B7176D1978A5Cull},
    {"granger",        "绝致 屌客",           "Declasse Granger",      0x1226EFAFEE3CCE80ull},
    {"granger3600lx",  "绝致 屌客 3600LX",    "Granger 3600LX",        0xEAA63C6E490A96D5ull},
    {"gresleyxt",      "冒险家 格雷斯利 XT",  "Bravado Gresley XT",    0x879E06ECBD2569E2ull},
    {"hellion",        "爱尼仕 恶人",         "Annis Hellion",         0xFDF0D712CD97F52Cull},
    {"landstalker2",   "敦追里 陆上专家 XL",  "Landstalker XL",        0x0969E976D376E60Bull},
    {"montagne",       "蒙塔涅 (SUV)",        "Montagne",              0xAB8A9425D879B1C4ull},
    {"montagnexl",     "蒙塔涅 XL (大型SUV)", "Montagne XL",           0xA50F1E0137DD851Full},
    {"reblagts",       "绝品 瑞巴 GTS",       "Ubermacht Rebla GTS",   0x98DF87F7F6F8963Dull},
    {"toros",          "佩嘉西 奔牛",         "Pegassi Toros",         0xA01897A6CC17886Aull},
    {"xls",            "贝飞特 XLS",          "Benefactor XLS",        0x4BAA0F622BBAB2ADull},
};

inline const VehModel kVehCat4[] = {
    {"alvinov1",     "阿尔维诺 V1 (摩托)",   "Alvino V1",             0x303FCE14BF767611ull},
    {"avarus",       "LCC 阿瓦鲁斯",         "LCC Avarus",            0x94A0AD092C470C9Dull},
    {"carbonrs",     "长崎 碳纤 RS",         "Nagasaki Carbon RS",    0x736D06980A834213ull},
    {"cliffhanger",  "西部 崖壁攀爬者",      "Western Cliffhanger",   0x0664E3ECEF2012C2ull},
    {"double",       "丁卡 双 T",            "Dinka Double-T",        0xBBE573F0B7DA49A8ull},
    {"enduro",       "丁卡 恩斗罗 (越野)",   "Dinka Enduro",          0xC63881012176A9D4ull},
    {"esskey",       "佩嘉西 爱斯基",        "Pegassi Esskey",        0x87B6C9B709DD0B2Full},
    {"fcr",          "佩嘉西 FCR 1000",      "Pegassi FCR 1000",      0xC7F646CD87F9A2F4ull},
    {"lectro",       "普林西比 雷克托",      "Principe Lectro",       0x3E6C5CF47EB6609Dull},
    {"manchez",      "麦霸子 曼切兹",        "Maibatsu Manchez",      0x502184DCCEADEC47ull},
    {"nightblade2",  "西部 夜刃二代",        "Western Nightblade II", 0xA31EFFE428B7274Cull},
    {"pulsebike",    "脉冲摩托",             "Pulse Bike",            0x036FE6FD0A3959A0ull},
    {"ragno",        "拉格诺 (重机)",        "Ragno",                 0x5CC62112F58B4E42ull},
    {"sanchez",      "麦霸子 桑切斯 (越野)", "Maibatsu Sanchez",      0x10D323D555AC74DBull},
    {"sfb1000",      "SFB 1000 街车",        "SFB 1000",              0x074C429DDE950BC5ull},
    {"sovereign107", "西部 君主 107 (巡航)", "Western Sovereign 107", 0x9E726DFFC8D22DECull},
    {"zombieb",      "西部 僵尸短尾",        "Western Zombie Bobber", 0xABC6A0AF403D7B74ull},
    {"blast",        "爆裂四轮摩托",         "Blast ATV",             0xFDA9BEA1D416F987ull},
    {"blazer4",      "长崎 街头烈焰 (四轮)", "Nagasaki Street Blazer",0xF72D33977C9E3BBBull},
    {"verus",        "丁卡 维鲁斯 (四轮)",   "Dinka Verus",           0x4B82320CC5293143ull},
};

inline const VehModel kVehCat5[] = {
    {"216cstreamer", "216C 流光轻型机",      "216C Streamer",         0xA10BB1F7EDA7D841ull},
    {"buzzard",      "秃鹰攻击直升机",       "Buzzard Attack Chopper",0x964E35F77D2E6F77ull},
    {"dodo",         "猛犸 嘟嘟鸟 (水上机)", "Mammoth Dodo",          0xAFBE251620DAF34Dull},
    {"duster",       "西部 洒药机",          "Western Duster",        0xA44599A225B944EEull},
    {"duster2",      "西部 洒药机二代",      "Western Duster 300-H",  0x01707A893E970344ull},
    {"dzy",          "DZY 轻型机",           "DZY",                   0xBDA59CADE99A8DD5ull},
    {"dzy200",       "DZY 200 飞机",         "DZY 200",               0xA63BAA8E11CBBCFFull},
    {"dzy80",        "DZY 80 飞机",          "DZY 80",                0x82626DC593D0A997ull},
    {"jet",          "大型民航客机",         "Jetliner",              0x719E595BD68E4625ull},
    {"jet2",         "大型民航客机 2",       "Jetliner 2",            0xC4B9356855245200ull},
    {"mallard",      "西部 野鸭 (特技机)",   "Western Mallard",       0xF9C61F0E90752BEDull},
    {"mammatus",     "乔氏 乳云 (螺旋桨)",   "JoBuilt Mammatus",      0x67A1CBFE0ADDFD54ull},
    {"maverick",     "白金汉 小蛮牛直升机",  "Buckingham Maverick",   0x7261F9EAA39B720Eull},
    {"nimbus",       "白金汉 灵气 (公务机)", "Buckingham Nimbus",     0xE083106878133705ull},
    {"seasparrow",   "海雀水上直升机",       "Sea Sparrow",           0xA71A14DE62ABC578ull},
    {"shamal",       "白金汉 夏玛尔 (喷气)", "Buckingham Shamal",     0xA12D0ADFB58E0BC1ull},
    {"supervolito",  "白金汉 超级沃利托",    "SuperVolito",           0x1B71D2901009EB57ull},
    {"swift",        "白金汉 斯威夫特",      "Buckingham Swift",      0x82DB2B6C2C21A79Aull},
    {"volatus",      "白金汉 沃拉图斯",      "Buckingham Volatus",    0xD1AC77F0E14DBC67ull},
};

inline const VehModel kVehCat6[] = {
    {"brigade",    "旅团装甲车",         "Brigade",               0x813B4B530E463889ull},
    {"crake",      "克雷克警用巡逻车",   "Crake Patrol",          0x785D0AEFE4DFABBBull},
    {"polmav",     "警用小蛮牛直升机",   "Police Maverick",       0x58FC7079F9A30ABAull},
    {"riot",       "防暴警用装甲车",     "Police Riot",           0x0BB9FDEFC4BDE3DBull},
    {"apc",        "HVY 装甲运兵车",     "HVY APC",               0x3E44C05A19E2EBBDull},
    {"cargobob",   "运兵直升机",         "Cargobob",              0x27169B29EB40B641ull},
    {"lazer",      "P-996 天煞战斗机",   "P-996 LAZER",           0x6C0088BE0B1440A1ull},
    {"patriot3",   "猛犸 爱国者军用版",  "Patriot Mil-Spec",      0x4F973E5E23201EB3ull},
    {"rhino",      "犀牛主战坦克",       "Rhino Tank",            0x833F7939ECB6A4E3ull},
    {"ridgway",    "里奇韦军用战术车",   "Ridgway",               0x4F0A932DE35A0E73ull},
    {"valkyrie",   "女武神武装直升机",   "Buckingham Valkyrie",   0x8BE72B3190F3264Eull},
    {"firetruk2",  "重型消防车",         "Fire Truck",            0x9F174535F0776A5Bull},
    {"ambulance",  "急救救护车",         "Ambulance",             0x3B0670BEA7102573ull},
    {"ambulance2", "急救救护车 2",       "Ambulance 2",           0x4987C27AFC041E6Dull},
};

inline const VehModel kVehCat7[] = {
    {"blade500",     "利刃 500 快艇",     "Blade 500",             0x0AF5430C4343839Eull},
    {"clarion",      "克莱瑞恩游艇",      "Clarion",               0xE8C66FF6F335D9C2ull},
    {"nepa",         "内帕快艇",          "Nepa",                  0x32C29D59D28ACF7Aull},
    {"rhode",        "罗德游艇",          "Rhode",                 0x9B5FFA9D722EF2D7ull},
    {"speeder700gt", "极速 700 GT 赛艇",  "Speeder 700 GT",        0xEED924E131E0F119ull},
    {"squalo",       "诗津 思快乐快艇",   "Shitzu Squalo",         0x1894B0C683E7E218ull},
    {"azure",        "蔚蓝游艇",          "Azure",                 0x56A1339AB42CC155ull},
    {"seashark",     "海鲨水上摩托",      "Seashark",              0x22E9AE3CD4DC5EFFull},
    {"sedna",        "塞德娜快艇",        "Sedna",                 0x5C11A6E01395A464ull},
    {"airgator",     "沼泽风力气垫船",    "Airgator Airboat",      0x10880FEC5B245C35ull},
};

inline const VehModel kVehCat8[] = {
    {"devanity",         "德瓦尼蒂 (豪华车)",   "Devanity",                0xE0E74980BEB45423ull},
    {"impaler6",         "绝致 穿刺者 LX",      "Declasse Impaler LX",     0x263BED25BE0A4AFAull},
    {"manana",           "亚班尼 明日之星",     "Albany Manana",           0x3FF96578A9E94CCEull},
    {"parkland",         "帕克兰 (经典轿车)",   "Parkland",                0xB0BE6E84D970FC62ull},
    {"sentinelclassic2", "绝品 卫士经典宽体",   "Sentinel Classic Wide",   0x4956E53AFB9AE09Aull},
    {"stanier55",        "威皮 史塔尼亚 55",    "Vapid Stanier '55",       0xE5735C4129014981ull},
    {"sungrazer",        "掠日者 (经典车)",     "Sungrazer",               0x4491DD0C59FF2889ull},
    {"woodland",         "林地旅行车",          "Woodland",                0x78BDE0055076A5DEull},
    {"jubilee",          "埃努斯 银禧",         "Enus Jubilee",            0xDFEDAFE6AF0544CAull},
    {"paragon",          "埃努斯 帕拉贡 R",     "Enus Paragon R",          0xD97CB42A0C5CC67Dull},
    {"windsor2",         "埃努斯 温莎敞篷",     "Enus Windsor Drop",       0xE35F4C932B2E9C3Full},
    {"vigero3",          "绝致 活力够 ZX 敞篷", "Vigero ZX Convertible",   0x30034415462A23E1ull},
    {"zion2",            "绝品 锡安敞篷",       "Ubermacht Zion Cabrio",   0x460AE9E4BC7992D1ull},
    {"raiden",           "旋风 雷电 (电轿跑)",  "Coil Raiden",             0xF2126B1FE8E6E83Cull},
    {"schutzen",         "舒茨恩 (豪华轿车)",   "Schutzen",                0x2334AD44ED971FF4ull},
};

inline const VehCategory kVehCategories[] = {
    {"超级跑车",         "Hyper & Super",     kVehCat0, 6},
    {"跑车",             "Sports",            kVehCat1, 17},
    {"肌肉车",           "Muscle",            kVehCat2, 15},
    {"越野与 SUV",       "Off-Road & SUV",    kVehCat3, 27},
    {"摩托车与全地形车", "Motorbikes & ATVs", kVehCat4, 20},
    {"飞机与直升机",     "Aircraft",          kVehCat5, 19},
    {"警用、军用与特种", "Police & Military", kVehCat6, 14},
    {"快艇与水上载具",   "Boats & Watercraft",kVehCat7, 10},
    {"经典与豪华轿车",   "Classic & Luxury",  kVehCat8, 15},
};
inline constexpr int kVehCategoryCount = 9;
