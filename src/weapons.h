#pragma once
#include <cstdint>
#include <iterator>

struct WeaponModel {
    uint32_t    hash;
    const char* zh;
    const char* en;
    uint32_t    defaultAmmo;
};

struct WeaponCategory {
    const char*        zh;
    const char*        en;
    const WeaponModel* weapons;
    int                count;

    template <std::size_t N>
    constexpr WeaponCategory(const char* zh, const char* en, const WeaponModel (&entries)[N])
        : zh(zh), en(en), weapons(entries), count(static_cast<int>(N)) {}
};

inline constexpr WeaponModel kWeapPistols[] = {
    {0x63701876u, "公爵 1922 手枪",         "Duke 1922",            250},
    {0x29EB8AE0u, "费尔维尤 .50 重型手枪",  "Fairview Kalinga .50", 200},
    {0xB46F4EFEu, "吉拉迪 ES18 自动手枪",   "Girardi ES18",         300},
    {0x362C337Eu, "吉拉迪 ES9 手枪",        "Girardi ES9",          250},
    {0x5875B5DCu, "克洛泽 K17 战术手枪",    "Klose K17",            250},
    {0x58A6DAA2u, "克洛泽 K17 MCD 定制版",  "Klose K17 MCD",        250},
    {0x9FCAD864u, "施拉姆 DRX 手枪",        "Schlamm DRX",          250},
    {0xA0F6D6A7u, "天蝎 .38 袖珍手枪",      "Scorpio Nipper .38",   200},
};

inline constexpr WeaponModel kWeapRevolvers[] = {
    {0x63900E61u, "公爵野马 .357 左轮",     "Duke Mustang .357",    180},
    {0xB0942FB7u, "霍克利特尔 .38 左轮",    "Hawk & Little .38",    180},
    {0x796A1F2Au, "霍克利特尔摩根左轮",     "Hawk & Little Morgan", 180},
    {0xA96D4140u, "天蝎阿库卢斯重型左轮",   "Scorpio Akulus",       180},
    {0x40C2BFB8u, "沃瑟姆 WCR1 左轮",       "Wortham WCR1",         180},
};

inline constexpr WeaponModel kWeapSmgs[] = {
    {0x78F78BADu, "AdB PD-90 个人防卫武器", "AdB PD-90",            400},
    {0x5EA6E528u, "BZI 瓦特拉冲锋枪",       "BZI Vatra",            400},
    {0x3B209582u, "迪弗科技 DSG 冲锋枪",    "Deever Tech DSG",      400},
    {0x42A2194Au, "施拉姆 DW-9 冲锋枪",     "Schlamm DW-9",         400},
    {0x9B877501u, "沃姆费尔 VF5 冲锋枪",    "Vom Feuer VF5",        400},
    {0xEDDA1BF8u, "沃姆费尔 VF5C 紧凑型",   "Vom Feuer VF5C",       400},
    {0x241C85A2u, "沃瑟姆 W-10 微型冲锋枪", "Wortham W-10",         400},
    {0x817F229Bu, "张武 9 式冲锋枪",        "Zhang Wu Type 9",      400},
};

inline constexpr WeaponModel kWeapShotguns[] = {
    {0x73C0E6BDu, "福琼戈斯 425 霰弹枪",    "Fortune & Son Gorse 425",    120},
    {0xF238661Cu, "福琼莫兰 850 霰弹枪",    "Fortune & Son Moreland 850", 120},
    {0x2E40179Cu, "吉拉迪 AZ1200 霰弹枪",   "Girardi AZ1200",             120},
    {0xA4C51AAEu, "吉拉迪 Super400 霰弹枪", "Girardi Super400",           120},
    {0x218CBD7Du, "吉拉迪 Verro 霰弹枪",    "Girardi Verro",              120},
    {0x8A47693Cu, "古德温 Comshot 12 战术", "Goodwin Comshot 12",         120},
    {0x62315124u, "科兹洛夫 KVGA-12 连喷",  "Kozlov KVGA-12",             120},
    {0x6EE185ACu, "梅森基恩长管双管猎枪",   "Mason & Keen Longshot",      120},
    {0xDD26FA33u, "梅森基恩短管削短霰弹",   "Mason & Keen Shortstraw",    120},
    {0x3A7F4DE1u, "什鲁斯伯里流浪者霰弹",   "Shrewsbury Drifter",         120},
    {0xF6A49C8Cu, "什鲁斯伯里游民霰弹枪",   "Shrewsbury Hobo",            120},
};

inline constexpr WeaponModel kWeapRifles[] = {
    {0xD20C3144u, "AdB FRA 突击步枪",       "AdB FRA",              450},
    {0x298D4E30u, "公爵 556 战术突击步枪",  "Duke 556",             450},
    {0x1CDD313Eu, "希林格异教徒突击步枪",   "Hillinger Heathen",    450},
    {0x01B42DD9u, "科兹洛夫雌鹿突击步枪",   "Kozlov Hind",          450},
    {0x5DD5E66Du, "科兹洛夫 KZ-59 步枪",    "Kozlov KZ-59",         450},
    {0xB371B958u, "沃姆费尔 VF-G1 步枪",    "Vom Feuer VF-G1",      450},
};

inline constexpr WeaponModel kWeapCarbines[] = {
    {0xE685E32Fu, "霍克利特尔调解者步枪",   "Hawk & Little Mediator", 350},
    {0xACBF3E81u, "希林格 M306 战斗步枪",   "Hillinger M306",         350},
    {0xCF339C0Du, "希林格 M306 TMR 精准",   "Hillinger M306 TMR",     350},
    {0x77080F3Eu, "沃瑟姆 W-14 卡宾枪",     "Wortham W-14",           350},
    {0x5694B416u, "沃瑟姆 W-22 步枪",       "Wortham W-22",           350},
};

inline constexpr WeaponModel kWeapSnipers[] = {
    {0xF6F083A9u, "费尔维尤 FF-50 反器材狙","Fairview FF-50",          100},
    {0x2F824957u, "费尔维尤 FF-SR 狙击步枪","Fairview FF-SR",          100},
    {0x13A8DC79u, "福琼莱尔德 350 栓动狙",  "Fortune & Son Laird 350", 100},
    {0x3DB03763u, "什鲁斯伯里 SM-69 狙击",  "Shrewsbury SM-69",        100},
    {0xC4E9D4EDu, "什鲁斯伯里 SMS-01 狙击", "Shrewsbury SMS-01",       100},
};

inline constexpr WeaponModel kWeapLmgs[] = {
    {0xD1882243u, "AdB M350 轻机枪",        "AdB M350",             600},
    {0xF2FB85F4u, "古德温 LMG 6 通用机枪",  "Goodwin LMG 6",        600},
};

inline constexpr WeaponModel kWeapHeavy[] = {
    {0x9C7767FEu, "阿拉斯公牛头发射器",     "Arras Bullhead",       20},
    {0x7115D13Au, "迪弗 GLR40 榴弹发射器",  "Deever Tech GLR40",    20},
    {0x1FEF3CBDu, "豪纳斯 H-AT 火箭筒",     "Hauners H-AT",         20},
    {0x9A605B86u, "希林格爆破者重武器",     "Hillinger Boomer",     20},
};

inline constexpr WeaponModel kWeapThrowables[] = {
    {0xC24E18BFu, "破片手雷",               "Frag Grenade",         25},
    {0x25EAE03Cu, "粘性炸弹 (C4)",          "Sticky Bomb",          25},
    {0x517AB3F0u, "燃烧瓶",                 "Molotov",              25},
    {0x82ACE2D4u, "闪光震撼弹",             "Flash Grenade",        25},
};

inline constexpr WeaponModel kWeapTactical[] = {
    {0xF591E1D5u, "线圈电击枪 (泰瑟)",      "Coil Shocker",         50},
    {0xCECD88ABu, "阿拉斯炫目枪",           "Arras Flasher",        50},
};

inline constexpr WeaponModel kWeapMelee[] = {
    {0x4969611Cu, "军用战术匕首",           "Combat Knife",         1},
    {0xED6E6008u, "开山砍刀",               "Machete",              1},
    {0x304358EDu, "警棍",                   "Baton",                1},
    {0xE9578D10u, "指虎",                   "Brass Knuckles",       1},
    {0x3DEF9F33u, "弹簧折刀",               "Switchblade",          1},
    {0xA17B7528u, "荒野求生刀",             "Survival Knife",       1},
    {0x8D6185FCu, "丛林生存刀",             "Bushcraft Knife",      1},
    {0x6B992EEEu, "猎刀",                   "Hunting Knife",        1},
    {0xEC26DA4Au, "潜水刀",                 "Diving Knife",         1},
    {0xBB98E9A9u, "随身战术折刀 (EDC)",     "EDC Knife",            1},
    {0xD5B28DE0u, "屠夫菜刀",               "Cleaver",              1},
    {0x98E79C22u, "主厨刀",                 "Chef's Knife",         1},
    {0x1F1A340Cu, "剔骨刀",                 "Fillet Knife",         1},
    {0x8A545EC9u, "蔬菜刀",                 "Vegetable Knife",      1},
    {0xA856495Au, "铝合金棒球棒",           "Aluminum Bat",         1},
    {0x29E48687u, "木制棒球棒",             "Baseball Bat",         1},
    {0xD39BACD9u, "撬棍",                   "Crowbar",              1},
    {0x027DF103u, "重型大锤",               "Sledgehammer",         1},
    {0x92B24A47u, "短柄大锤",               "Club Hammer",          1},
    {0xF59F9D17u, "羊角锤",                 "Claw Hammer",          1},
    {0x72E7B75Cu, "木槌",                   "Mallet",               1},
    {0x2EDAFB4Bu, "铁管",                   "Pipe",                 1},
    {0xDC972F17u, "管钳",                   "Pipe Wrench",          1},
    {0xC64CC482u, "扭矩扳手",               "Torque Wrench",        1},
    {0x6531E559u, "扳手",                   "Wrench",               1},
    {0x25DCBACCu, "台球杆",                 "Pool Cue",             1},
    {0xFB1F3128u, "铁锹",                   "Shovel",               1},
    {0x44B3E022u, "方铲",                   "Spade",                1},
    {0x3BB4EDF6u, "羊角锤",                  "Claw Hammer",              1},
    {0x573FE73Au, "羊角锤 2",                "Claw Hammer #2",           1},
    {0x2ADA4BA0u, "管钳",                    "Pipe Wrench",              1},
    {0x57DF654Fu, "铁铲 2",                  "Shovel #2",                1},
    {0xCD41EFD4u, "铁铲 3",                  "Shovel #3",                1},
    {0x535741A4u, "扳手",                    "Wrench",                   1},
};

inline constexpr WeaponModel kWeapSports[] = {
    {0x665A20B5u, "篮球",                   "Basketball",           1},
    {0x300AEA9Fu, "橄榄球",                 "Football",             1},
    {0x9BFBEA47u, "迷你橄榄球",             "Mini Football",        1},
    {0xC35C9BF1u, "排球",                   "Volleyball",           1},
    {0x7B806ACEu, "网球拍",                 "Tennis Racket",        1},
    {0x0208AC5Fu, "高尔夫一号木杆",         "Driver",               1},
    {0x2B14D923u, "高尔夫铁杆",             "Iron",                 1},
    {0x6D3C24F6u, "高尔夫挖起杆",           "Wedge",                1},
    {0x1D1EABBBu, "高尔夫推杆",             "Putter",               1},
    {0x74FBF8D2u, "迷你推杆",               "Mini Putter",          1},
    {0x48281305u, "飞盘",                   "Wheee Disc",           1},
    {0xB77A8708u, "复活节彩蛋",             "Easter Egg",           1},
};

inline constexpr WeaponModel kWeapTools[] = {
    {0xEBA4BBDEu, "战术手电筒",             "Flashlight",           1},
    {0x9B1C613Cu, "双筒望远镜",             "Binoculars",           1},
    {0xA6023444u, "相机",                   "Camera",               1},
    {0xCCCA787Du, "钓鱼竿",                 "Fishing Rod",          1},
    {0xA2FB1CAEu, "汽油桶",                 "Gas Can",              100},
    {0xD17E2826u, "金属探测器",             "Metal Detector",       1},
    {0xA120AF7Bu, "双筒望远镜 2",            "Binoculars #2",            1},
};

inline constexpr WeaponModel kWeapStory[] = {
    {0xA13BCF8Eu, "突击步枪 (剧情)",         "Assault Rifle (Story Version)", 180},
    {0x5DDF8E20u, "豪纳斯 H-AT (剧情)",      "Hauners H-AT (Story Version)", 3},
    {0x7F0243FEu, "手枪 (剧情)",             "Pistol (Story Version)",   90},
    {0xE33BF980u, "霰弹枪 (剧情)",           "Shotgun (Story Version)",  32},
};

inline constexpr WeaponModel kWeapHidden[] = {
    {0x117C38E9u, "徒手变体 1",              "Unarmed Variant 1",        1},
    {0x36570765u, "徒手变体 2",              "Unarmed Variant 2",        1},
    {0x49D27B05u, "徒手变体 3",              "Unarmed Variant 3",        1},
    {0x51F46B13u, "徒手变体 4",              "Unarmed Variant 4",        1},
    {0x7CE5574Eu, "徒手变体 5",              "Unarmed Variant 5",        1},
    {0xAA9A07A0u, "徒手变体 6",              "Unarmed Variant 6",        1},
    {0xCA18897Au, "徒手变体 7",              "Unarmed Variant 7",        1},
    {0xD09C7B82u, "徒手变体 8",              "Unarmed Variant 8",        1},
    {0xE55C5763u, "徒手变体 9",              "Unarmed Variant 9",        1},
    {0xE7A06CE9u, "徒手变体 10",             "Unarmed Variant 10",       1},
    {0xED1CDFF9u, "徒手变体 11",             "Unarmed Variant 11",       1},
    {0xF0C8AEDAu, "徒手变体 12",             "Unarmed Variant 12",       1},
    {0x7834603Fu, "未命名投掷物",            "Unnamed Throwable",        1},
};

inline constexpr WeaponCategory kWeaponCategories[] = {
    {"手枪",             "Pistols",              kWeapPistols},
    {"左轮手枪",         "Revolvers",            kWeapRevolvers},
    {"冲锋枪",           "SMGs",                 kWeapSmgs},
    {"霰弹枪",           "Shotguns",             kWeapShotguns},
    {"突击步枪",         "Assault Rifles",       kWeapRifles},
    {"卡宾 / 精准步枪",  "Carbines & DMRs",      kWeapCarbines},
    {"狙击步枪",         "Sniper Rifles",        kWeapSnipers},
    {"轻机枪",           "LMGs",                 kWeapLmgs},
    {"重型发射器",       "Heavy Launchers",      kWeapHeavy},
    {"投掷物 / 爆炸物",  "Throwables",           kWeapThrowables},
    {"战术非致命武器",   "Tactical / Non-Lethal",kWeapTactical},
    {"近战武器",         "Melee Weapons",        kWeapMelee},
    {"运动与趣味",       "Sports & Fun",         kWeapSports},
    {"工具与装备",       "Tools & Gear",         kWeapTools},
    {"剧情与 NPC 武器",  "Story & NPC Versions",  kWeapStory},
    {"隐藏变体",         "Hidden Variants",       kWeapHidden},
};
inline constexpr int kWeaponCategoryCount = std::size(kWeaponCategories);
inline constexpr int kWeaponTotalCount = [] {
    int total = 0;
    for (const auto& category : kWeaponCategories) total += category.count;
    return total;
}();
