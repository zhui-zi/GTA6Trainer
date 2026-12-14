#pragma once
#include <cstdint>

struct OutfitPreset {
    const char*     zh;
    const char*     en;
    const uint32_t* items;
    int             count;
};

struct OutfitPresetCategory {
    const char*         zh;
    const char*         en;
    const OutfitPreset* presets;
    int                 count;
};

struct GarmentPiece {
    const char* zh;
    const char* en;
    uint32_t    hash;
};

struct ClothingSlot {
    const char* zh;
    const char* en;
    uint32_t    slotHash;
};

// All clothing hashes below are verified male protagonist (Jason / mr1) garments
// from GTA VI build 1.0.2.1 with valid in-game meshes.
// Blazers/jackets are paired with sleeveless inner tanks to prevent sleeve clipping.

// ============================================================================
// Category 0: Law Enforcement, Military & Special Forces (19 sets)
// ============================================================================
inline constexpr uint32_t kSetPolice[] = {
    0xC8D69F59u,  // Police Uniform Cap
    0x03B49E0Fu,  // Police Duty Belt
    0x3023C5CDu,  // Police Inner Earpiece
    0x30860462u,  // Gold Aviator Sunglasses
    0xFFBEEE93u,  // Slim Fit Long Sleeve Shirt (Midnight Blue)
    0x820C4204u,  // Slim Stretch Chinos (Dark Blue)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetHighwayCop[] = {
    0xC8D69F59u,  // Police Uniform Cap
    0x03B49E0Fu,  // Police Duty Belt
    0x3023C5CDu,  // Police Inner Earpiece
    0xF9F575BDu,  // Silver Mirrored Aviators
    0x735AD275u,  // Slim Fit Long Sleeve Shirt (Icy Blue)
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0xD7B65029u,  // Ankle Cushion Logger Boots (Black Leather)
};

inline constexpr uint32_t kSetTacticalCop[] = {
    0xBC75E802u,  // Slim Fit Long Sleeve Shirt (Black)
    0x63EEBFA8u,  // Black Body Armor
    0x03B49E0Fu,  // Police Duty Belt
    0x89174C8Cu,  // Tactical Gloves
    0x67BE753Au,  // Shield Aviators (Black & Black)
    0x3023C5CDu,  // Police Inner Earpiece
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetSwat[] = {
    0x20FDC5FFu,  // Black Long Sleeve Shirt
    0x5599FB5Bu,  // SWAT Torso Armor
    0xF6343F87u,  // SWAT Arm Armor
    0x89174C8Cu,  // Tactical Gloves
    0x436606B6u,  // Kneepad Utility Cargos (Black Camo)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
    0x0703D646u,  // Full Black Respirator
};

inline constexpr uint32_t kSetSoldier[] = {
    0x2A8B7F69u,  // Black Long Sleeve Tactical Top
    0x03FC7FC1u,  // Earthy Green Body Armor
    0x960AC1F8u,  // Tactical Over-Ear Headset
    0x89174C8Cu,  // Tactical Gloves
    0x1915B216u,  // Kneepad Utility Cargos (Earthy Green Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kSetJungleSniper[] = {
    0x594D7B7Au,  // ARM Boonie Hat (Earthy Green)
    0x2A8B7F69u,  // Black Long Sleeve Tactical Top
    0x03FC7FC1u,  // Earthy Green Body Armor
    0x89174C8Cu,  // Tactical Gloves
    0x278B48A0u,  // Hunting Cargos (Forest Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kSetHeist[] = {
    0x57CDBA0Eu,  // Black Pullover Hoodie
    0x63EEBFA8u,  // Black Body Armor
    0x88C33563u,  // Hockey Mask (Black & White)
    0x89174C8Cu,  // Tactical Gloves
    0x7DCFB6C3u,  // Slim Classic Cargos (Black Contrast Stitch)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetDetective[] = {
    0xE84696DEu,  // Badges Jungle Field Jacket (Faded Olive)
    0x840C8C50u,  // White Tank Top
    0x3023C5CDu,  // Police Inner Earpiece
    0x96BCBC6Au,  // Crowex Submerge Watch (Steel & Black)
    0x30860462u,  // Gold Aviator Sunglasses
    0x4F1FD997u,  // Slim Fit Jeans (Dark Faded Black)
    0xD7B65029u,  // Black Leather Logger Boots
};

inline constexpr uint32_t kSetTacticalPlain[] = {
    0x20FDC5FFu,  // Black Long Sleeve Shirt
    0x63EEBFA8u,  // Black Body Armor
    0x89174C8Cu,  // Tactical Gloves
    0x3023C5CDu,  // Police Earpiece
    0x7DCFB6C3u,  // Slim Classic Cargos (Black Contrast Stitch)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetArmyField[] = {
    0x1BFC1CFFu,  // Retro Zipped Windbreaker (Taupe U.S. Army)
    0xDD566590u,  // Black Tank Top
    0x95440700u,  // Army Cap (Earthy Camo)
    0x0D079399u,  // Large Pocket Cargos (Khaki Digital Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kSetBodyguard[] = {
    0xBC75E802u,  // Slim Fit Long Sleeve Shirt (Black)
    0x63EEBFA8u,  // Black Body Armor
    0x67BE753Au,  // Shield Aviators (Black & Black)
    0x3023C5CDu,  // Inner Earpiece
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0x91E08F75u,  // Old Leather Work Boots (Distressed Black)
};

inline constexpr uint32_t kSetDesertSpecOps[] = {
    0xFB5F68F6u,  // Henley Top (Taupe) — arm-safe under Body Armor
    0xCF6B169Fu,  // Body Armor (Brown)
    0x960AC1F8u,  // Tactical Over-Ear Headset
    0x0EFB4F91u,  // Neck Gaiter (Beige & Green Camo)
    0x89174C8Cu,  // Tactical Gloves
    0x9E2FF786u,  // Tactical Cargos (Muted Brown)
    0x28179FECu,  // Lightweight Hiking Boots (Tan)
};

inline constexpr uint32_t kSetUrbanSpecOps[] = {
    0xE244EEE5u,  // Eris Origins Long Sleeve Top (Gray) — arm-safe under Body Armor
    0x63EEBFA8u,  // Body Armor (Black)
    0x960AC1F8u,  // Tactical Over-Ear Headset
    0x75549C46u,  // Neck Gaiter (Black)
    0x23AB051Fu,  // Wrap Shades (Gray Camo)
    0x89174C8Cu,  // Tactical Gloves
    0x436606B6u,  // Kneepad Utility Cargos (Black Camo)
    0x0284D4C7u,  // Lightweight Tactical Boots (Gray)
};

inline constexpr uint32_t kSetNightGhost[] = {
    0xA71F3E5Du,  // Aimtru Boonie Hat (Black)
    0x2A8B7F69u,  // Black Long Sleeve Tactical Top
    0x63EEBFA8u,  // Body Armor (Black)
    0x75549C46u,  // Neck Gaiter (Black)
    0x67BE753Au,  // Shield Aviators (Black & Black)
    0x89174C8Cu,  // Tactical Gloves
    0x436606B6u,  // Kneepad Utility Cargos (Black Camo)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetWoodlandCommando[] = {
    0xBE055882u,  // Army Cap (Earthy Green)
    0x9319F3EAu,  // Military Shirt (Gray Moss)
    0x03FC7FC1u,  // Body Armor (Earthy Green)
    0x6412F9C3u,  // Neck Gaiter (Dark Olive)
    0x960AC1F8u,  // Tactical Over-Ear Headset
    0x89174C8Cu,  // Tactical Gloves
    0x31BD6365u,  // Kneepad Utility Cargos (Deep Olive Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kSetUsArmyInfantry[] = {
    0x95440700u,  // Army Cap (Earthy Camo)
    0xF207AA60u,  // US Army Jacket (Worn Beige)
    0xDD566590u,  // Black Tank Top
    0x89174C8Cu,  // Tactical Gloves
    0x0D079399u,  // Large Pocket Cargos (Khaki Digital Camo)
    0x28179FECu,  // Lightweight Hiking Boots (Tan)
};

inline constexpr uint32_t kSetJungleAssault[] = {
    0x594D7B7Au,  // ARM Boonie Hat (Earthy Green)
    0xACAED6BDu,  // Jungle Jacket (Green Duck Camo)
    0x64DD5A9Bu,  // Fitted Tank (Olive)
    0x1839620Du,  // Neck Gaiter (Green Duck Camo)
    0x89174C8Cu,  // Tactical Gloves
    0x64F1C9CDu,  // Pocket Utility Cargos (Olive Duck Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kSetMarineDigital[] = {
    0x2900AE77u,  // Army Cap (Black)
    0x9319F3EAu,  // Military Shirt (Gray Moss)
    0x63EEBFA8u,  // Body Armor (Black)
    0x4665B0C8u,  // Shooting Glasses (Leafy Camo & Brown)
    0x89174C8Cu,  // Tactical Gloves
    0xC2087F54u,  // Slim Fit Cargos (Green Digital Camo)
    0xE49462F2u,  // Combat Boots
};

inline constexpr uint32_t kSetTigerRecon[] = {
    0xBAE12188u,  // Bigness Ski Mask (Navy & Green Tiger Camo)
    0x2A8B7F69u,  // Black Long Sleeve Tactical Top
    0x03FC7FC1u,  // Body Armor (Earthy Green)
    0x997B6A37u,  // Tactical Harness
    0x89174C8Cu,  // Tactical Gloves
    0xCC0ED340u,  // Slim Classic Cargos (Navy & Green Tiger Camo)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetSummerSpecOps[] = {
    0x5353CFD1u,  // Crew Neck T-Shirt (Dark Olive) — clean solid military tee
    0x03FC7FC1u,  // Body Armor (Earthy Green)
    0x5028444Du,  // Shooting Glasses (Black & Smoky)
    0x3023C5CDu,  // Covert Inner Earpiece
    0xF06DC5BFu,  // Ripstop Cargo Shorts (Deep Olive Camo)
    0xEDD2AB63u,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr OutfitPreset kPresetCat0[] = {
    {"VCPD 修身巡警 (午夜蓝修身+墨镜+腰带)", "VCPD Slim Patrol Officer",  kSetPolice,          7},
    {"高速州警修身制服 (冰蓝衬衫+黑修身裤)", "Highway Trooper (Slim)",    kSetHighwayCop,      7},
    {"VCPD 黑色战术警官 (黑修身+防弹衣+腰带)","VCPD Tactical Duty Officer",kSetTacticalCop,     8},
    {"SWAT 重装特警 (护甲+护臂+护膝裤)",     "SWAT Heavy Tactical",       kSetSwat,            7},
    {"特种兵迷彩套装 (军绿防弹衣+迷彩裤)",   "Military Tactical Soldier", kSetSoldier,         6},
    {"丛林侦察狙击手 (奔尼帽+林地迷彩)",     "Jungle Recon Sniper",       kSetJungleSniper,    6},
    {"劫匪蒙面套装 (曲棍球面具+防弹衣)",     "Heist Masked Robber",       kSetHeist,           6},
    {"便衣侦探套装 (野战夹克+耳麦+墨镜)",     "Undercover Detective",      kSetDetective,       7},
    {"特勤防弹便衣 (黑防弹衣+黑战术裤)",     "Plainclothes Tactical",     kSetTacticalPlain,   6},
    {"军旅野战风衣 (迷彩军帽+卡其迷彩裤)",   "Army Field Windbreaker",    kSetArmyField,       5},
    {"黑衣武装保镖 (黑防弹衣+全黑护目镜)",   "Armored Black Bodyguard",   kSetBodyguard,       6},
    {"沙漠特种兵 (卡其长袖+沙色防弹衣)",     "Desert Special Ops",        kSetDesertSpecOps,   7},
    {"都市反恐特种兵 (灰黑长袖+黑护甲)",     "Urban Grey Spec-Ops",       kSetUrbanSpecOps,    8},
    {"暗夜幽灵特种兵 (黑奔尼帽+黑面罩全黑)", "Night Ops Ghost",           kSetNightGhost,      8},
    {"重装林地特种兵 (军绿军帽+深橄榄护膝)", "Woodland Heavy Commando",   kSetWoodlandCommando,8},
    {"美军常规陆军 (沙色美军夹克+数码迷彩)", "U.S. Army Infantry",        kSetUsArmyInfantry,  6},
    {"丛林野战突击兵 (绿鸭迷彩夹克+奔尼帽)", "Jungle Field Assault",      kSetJungleAssault,   7},
    {"海军陆战队 (军装衬衫+绿数码迷彩+军靴)","Marine Digital Camo",       kSetMarineDigital,   7},
    {"虎纹特种侦察兵 (虎纹头套+战术背带)",   "Tiger Camo Recon",          kSetTigerRecon,      7},
    {"特战迷彩短袖短裤 (军绿T恤+隐蔽耳麦)",  "Spec-Ops Olive Tee & Shorts",kSetSummerSpecOps,   6},
};

// ============================================================================
// Category 1: Suits & Vice City Boss (11 sets — sleeveless inner for zero clip)
// ============================================================================
inline constexpr uint32_t kSetViceBoss[] = {
    0xAC0C448Au,  // Single Breasted Blazer (Pale Blue Linen)
    0x840C8C50u,  // White Tank Top
    0x553B6450u,  // Loose Linen Pants (Ivory)
    0xFAB4EC5Au,  // Penny Loafers (Warm Brown Leather)
    0xF9F575BDu,  // Silver Mirrored Aviators
};

inline constexpr uint32_t kSetOysterWhite[] = {
    0x4E5807F7u,  // Single Breasted Blazer (Oyster Satin)
    0x840C8C50u,  // White Tank Top
    0x84EE7E8Bu,  // Drawstring Chinos (White Linen)
    0x11EB277Eu,  // Horsebit Loafers (Black Leather & Gold)
    0x30860462u,  // Gold Aviator Sunglasses
};

inline constexpr uint32_t kSetAgentSuit[] = {
    0x9519B992u,  // Fitted Suit Jacket (Black)
    0x840C8C50u,  // White Tank Top
    0x2BDB9191u,  // Loose Linen Pants (Black)
    0xF2180BBEu,  // Wingtip Brogues (Black Patent Leather)
    0x30860462u,  // Gold Aviator Sunglasses
    0x3023C5CDu,  // Secret Service Earpiece
};

inline constexpr uint32_t kSetGoldJacquard[] = {
    0xB718D853u,  // Single Breasted Blazer (Black & Gold Jacquard)
    0xDD566590u,  // Black Tank Top
    0x2BDB9191u,  // Loose Linen Pants (Black)
    0x11EB277Eu,  // Horsebit Loafers (Black Leather & Gold)
    0x30860462u,  // Gold Aviator Sunglasses
};

inline constexpr uint32_t kSetNavyVelvet[] = {
    0x5C60A408u,  // Single Breasted Blazer (Navy Velvet)
    0x840C8C50u,  // White Tank Top
    0x477948CCu,  // Loose Linen Pants (Midnight Blue)
    0x115CF667u,  // Horsebit Loafers (Black Leather & Silver)
    0xF9F575BDu,  // Silver Mirrored Aviators
};

inline constexpr uint32_t kSetPinstripe[] = {
    0x822F6E81u,  // Single Breasted Blazer (Black Pinstripe)
    0x840C8C50u,  // White Tank Top
    0x2BDB9191u,  // Loose Linen Pants (Black)
    0xC6928412u,  // Penny Loafers (Black Leather)
    0x30860462u,  // Gold Aviator Sunglasses
};

inline constexpr uint32_t kSetSnakeskinBoss[] = {
    0x698FBD46u,  // Single Breasted Blazer (Anthracite Snakeskin)
    0xDD566590u,  // Black Tank Top
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0xBA5B341Fu,  // Crocodile Work Boots (Chestnut)
    0x67BE753Au,  // Shield Aviators (Black & Black)
};

inline constexpr uint32_t kSetGentlemanBrown[] = {
    0xB9DC5EFAu,  // Single Breasted Blazer (Cream & Brown Pinstripe)
    0x840C8C50u,  // White Tank Top
    0xC6D127E8u,  // Loose Linen Pants (Cream & Brown Pinstripe)
    0xD7E126AFu,  // Penny Loafers (Brown Leather)
    0xE6F27FC5u,  // Double Bar Aviators (Gold & Brown)
};

inline constexpr uint32_t kSetOliveBlazer[] = {
    0x4C22A5E7u,  // Single Breasted Blazer (Olive)
    0x840C8C50u,  // White Tank Top
    0x3F303C49u,  // Slim Stretch Chinos (Taupe)
    0xE662B919u,  // Wingtip Brogues (Walnut Leather)
    0x7386601Bu,  // Classic Aviators (Silver & Smoky)
};

inline constexpr uint32_t kSetWalnutBlazer[] = {
    0xC7F57A0Cu,  // Single Breasted Blazer (Walnut)
    0xDD566590u,  // Black Tank Top
    0xECDC9233u,  // Slim Stretch Chinos (Ivory)
    0x9C923016u,  // Horsebit Loafers (Brown Leather & Gold)
    0x8DEC4195u,  // Shield Aviators (Tortoiseshell & Brown)
};

inline constexpr uint32_t kSetPlumClub[] = {
    0xC3EF7320u,  // Single Breasted Blazer (Plum Jacquard)
    0xDD566590u,  // Black Tank Top
    0x2BDB9191u,  // Loose Linen Pants (Black)
    0x210438F8u,  // Horsebit Loafers (Black Suede)
};

inline constexpr OutfitPreset kPresetCat1[] = {
    {"迈阿密大佬西装 (浅蓝亚麻+米白裤)",   "Vice City Pastel Blazer",   kSetViceBoss,       5},
    {"珍珠白丝缎礼服 (白西装+白亚麻裤)",   "Oyster White Satin Suit",   kSetOysterWhite,    5},
    {"黑西装特工套装 (修身黑西装+墨镜)",   "Black Suit Agent",          kSetAgentSuit,      6},
    {"黑金提花奢华西装 (黑金礼服+乐福鞋)", "Black & Gold Jacquard",     kSetGoldJacquard,   5},
    {"午夜蓝丝绒西装 (藏蓝丝绒+银墨镜)",   "Navy Velvet Evening Suit",  kSetNavyVelvet,     5},
    {"经典黑条纹西装 (黑条纹+乐福鞋)",     "Classic Black Pinstripe",   kSetPinstripe,      5},
    {"蛇纹黑帮教父 (蛇纹西装+鳄鱼皮靴)",   "Snakeskin Crime Boss",      kSetSnakeskinBoss,  5},
    {"米棕条纹复古绅士 (成套条纹亚麻)",    "Cream & Brown Pinstripe",   kSetGentlemanBrown, 5},
    {"橄榄绿轻奢雅痞 (橄榄西装+卡其裤)",   "Olive Smart Casual",        kSetOliveBlazer,    5},
    {"胡桃棕名流穿搭 (棕西装+米白斜纹裤)", "Walnut Luxury Blazer",      kSetWalnutBlazer,   5},
    {"暗紫夜店大佬西装 (梅紫提花+麂皮鞋)", "Plum Jacquard Nightclub",   kSetPlumClub,       4},
};

// ============================================================================
// Category 2: Vice City Shirts & Nightclub (8 sets)
// ============================================================================
inline constexpr uint32_t kSetHawaiian[] = {
    0x661296B5u,  // Hawaiian Shirt (Blue Beach Tile)
    0xD54AFDC2u,  // Pre-Loved Slim Fit Jeans (Raw Indigo)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
    0x30860462u,  // Gold Aviator Sunglasses
};

inline constexpr uint32_t kSetPalmHawaiian[] = {
    0xC3A651DBu,  // Hawaiian Shirt (Green Palms & Flowers)
    0x84EE7E8Bu,  // Drawstring Chinos (White Linen)
    0x19D628F3u,  // Canvas Low Tops (Cream)
    0x4844FE3Fu,  // Bucket Hat (Seafoam Palm Print)
    0xF9F575BDu,  // Silver Mirrored Aviators
};

inline constexpr uint32_t kSetTigerCuban[] = {
    0xB2DEB380u,  // Cuban Shirt (Tiger Print)
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0x11EB277Eu,  // Horsebit Loafers (Black Leather & Gold)
    0x30860462u,  // Gold Aviator Sunglasses
};

inline constexpr uint32_t kSetSnakeskinClub[] = {
    0x82EC9129u,  // Cuban Shirt (Anthracite Snakeskin)
    0x08E4B12Cu,  // Worn Leather Jeans (Black)
    0xD7B65029u,  // Ankle Cushion Logger Boots (Black Leather)
    0x67BE753Au,  // Shield Aviators (Black & Black)
};

inline constexpr uint32_t kSetWhiteSilk[] = {
    0x7FE44D8Cu,  // Cuban Shirt (White Silk)
    0x820C4204u,  // Slim Stretch Chinos (Dark Blue)
    0xFAB4EC5Au,  // Penny Loafers (Warm Brown Leather)
    0x7386601Bu,  // Classic Aviators (Silver & Smoky)
};

inline constexpr uint32_t kSetBlackSilk[] = {
    0x27B29C32u,  // Cuban Shirt (Black Silk)
    0xECDC9233u,  // Slim Stretch Chinos (Ivory)
    0xC6928412u,  // Penny Loafers (Black Leather)
    0x17E8BB9Cu,  // Flat Top Aviators (White, Pink & Teal Retro)
};

inline constexpr uint32_t kSetBurgundyResort[] = {
    0x755C3548u,  // Hawaiian Shirt (Burgundy Trouard's)
    0x3F303C49u,  // Slim Stretch Chinos (Taupe)
    0xD7E126AFu,  // Penny Loafers (Brown Leather)
    0x9B5319F9u,  // Raffia Panama Hat (Navy Band)
};

inline constexpr uint32_t kSetYellowFloral[] = {
    0x7FD2CA35u,  // Hawaiian Shirt (Yellow Greco Floral)
    0x88F03659u,  // Regular Cargo Shorts (Black)
    0x32BADBC0u,  // Vintage Canvas Low Tops (Black & White)
    0x116F9095u,  // VC Stylized Bucket Hat (Light Teal)
};

inline constexpr OutfitPreset kPresetCat2[] = {
    {"罪恶都市蓝花衬衫 (蓝花衬衫+牛仔)",   "Vice City Blue Hawaiian",   kSetHawaiian,       4},
    {"绿棕榈热带度假 (绿花衬衫+白亚麻裤)", "Green Palm Tropical",       kSetPalmHawaiian,   5},
    {"虎纹狂野大佬 (虎纹古巴衬衫+黑金鞋)", "Tiger Print Cuban Boss",    kSetTigerCuban,     4},
    {"黑蛇纹夜店狂徒 (蛇纹衬衫+黑皮裤)",   "Snakeskin Nightclub",       kSetSnakeskinClub,  4},
    {"白色真丝贵公子 (白真丝+深蓝斜纹裤)", "White Silk Resort",         kSetWhiteSilk,      4},
    {"黑色真丝复古潮男 (黑真丝+粉青墨镜)", "Black Silk & Retro Shades", kSetBlackSilk,      4},
    {"酒红复古花衬衫 (酒红衬衫+巴拿马帽)", "Burgundy Resort & Panama",  kSetBurgundyResort, 4},
    {"明黄印花街头风 (黄花衬衫+罪城渔夫帽)","Yellow Floral & VC Bucket", kSetYellowFloral,   4},
};

// ============================================================================
// Category 3: Street, Varsity & Americana (12 sets)
// ============================================================================
inline constexpr uint32_t kSetStreetHoodie[] = {
    0x57CDBA0Eu,  // Drip Drops Pullover Hoodie (Black)
    0x4F1FD997u,  // Slim Fit Jeans (Dark Faded Black)
    0x32BADBC0u,  // Vintage Canvas Low Tops (Black & White)
    0x3DE288C2u,  // Quickscope Cap (Deep Gray)
};

inline constexpr uint32_t kSetSunsetHoodie[] = {
    0x68012ED4u,  // Key Lento Sunset Hoodie (Midnight Blue)
    0xC5995E5Fu,  // Pre-Loved Slim Fit Jeans (Light Gray Wash)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
    0xD43F4B5Au,  // Tall Beanie (Black)
};

inline constexpr uint32_t kSetForestHoodie[] = {
    0xAA41DEF9u,  // Drip Drops Pullover Hoodie (Forest Green)
    0x55202A2Au,  // Pocket Utility Cargos (Beige)
    0x32BADBC0u,  // Vintage Canvas Low Tops (Black & White)
    0x36765AA2u,  // Bucket Hat (Black Woven)
};

inline constexpr uint32_t kSetSfVarsity[] = {
    0x2BCA6492u,  // San Fierro Disruptors Jacket (Navy, Orange & Leather)
    0x840C8C50u,  // White Tank Top
    0xD54AFDC2u,  // Pre-Loved Slim Fit Jeans (Raw Indigo)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
};

inline constexpr uint32_t kSetRedBaseball[] = {
    0x6C028F24u,  // Eris Baseball Jacket (Red & White)
    0x840C8C50u,  // White Tank Top
    0x4F1FD997u,  // Slim Fit Jeans (Dark Faded Black)
    0x7DD7E2C7u,  // Retro Baseball Low Tops (Dirty White & Red)
    0x555F1E19u,  // Eris Origins Cap (Dark Red & White)
};

inline constexpr uint32_t kSetVarsity[] = {
    0xB06E17EEu,  // Void Varsity Jacket (Midnight Blue & White)
    0x840C8C50u,  // White Tank Top
    0xD54AFDC2u,  // Pre-Loved Slim Fit Jeans (Raw Indigo)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
};

inline constexpr uint32_t kSetIvoryLeather[] = {
    0x2C6A9BA7u,  // Bigness Bomber Jacket (Ivory Leather)
    0xDD566590u,  // Black Tank Top
    0x4F1FD997u,  // Slim Fit Jeans (Dark Faded Black)
    0x91E08F75u,  // Old Leather Work Boots (Distressed Black)
    0x7386601Bu,  // Classic Aviators (Silver & Smoky)
};

inline constexpr uint32_t kSetBrownLeather[] = {
    0xF5E1AE96u,  // Bigness Bomber Jacket (Muted Brown Leather)
    0x840C8C50u,  // White Tank Top
    0x22E2568Eu,  // Distressed Slim Fit Jeans (Raw Indigo)
    0x7FB67E6Au,  // Moc Toe Boots (Tan Leather)
    0xE6F27FC5u,  // Double Bar Aviators (Gold & Brown)
};

inline constexpr uint32_t kSetBiker[] = {
    0xFDDAE7E3u,  // Eris Elite Bomber Jacket (Black)
    0xDD566590u,  // Black Tank Top
    0x08E4B12Cu,  // Worn Leather Jeans (Black)
    0xD7B65029u,  // Ankle Cushion Logger Boots (Black Leather)
    0x247B4D11u,  // Final Chapter Biker Helmet (Black)
    0x89174C8Cu,  // Tactical Gloves
};

inline constexpr uint32_t kSetDenim[] = {
    0x37F79225u,  // Long Sleeve Trucker Jacket (Faded Indigo)
    0xDD566590u,  // Black Tank Top
    0xD54AFDC2u,  // Pre-Loved Slim Fit Jeans (Raw Indigo)
    0xFB7797A3u,  // Ankle Cushion Logger Boots (Tan Leather)
};

inline constexpr uint32_t kSetGiletOutdoor[] = {
    0x20603C91u,  // Hinterland Gilet (Black)
    0xE244EEE5u,  // Eris Origins Long Sleeve Top (Gray)
    0x55202A2Au,  // Pocket Utility Cargos (Beige)
    0x7FB67E6Au,  // Moc Toe Boots (Tan Leather)
};

inline constexpr uint32_t kSetSporty[] = {
    0x50266205u,  // Liberty City Swingers Track Jacket (Navy)
    0x840C8C50u,  // White Tank Top
    0x3DF2B50Du,  // Classic Joggers (Gray Heather Melange)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
    0xC94A8A45u,  // LC Swingers Cap (Navy)
};

inline constexpr OutfitPreset kPresetCat3[] = {
    {"街头潮酷黑卫衣 (黑卫衣+黑牛+板鞋)",  "Street Black Hoodie",       kSetStreetHoodie, 4},
    {"日落海湾潮牌卫衣 (午夜蓝卫衣+毛线帽)","Sunset Hoodie & Beanie",    kSetSunsetHoodie, 4},
    {"森林绿工装潮男 (森绿卫衣+卡其工装)", "Forest Hoodie & Cargos",    kSetForestHoodie, 4},
    {"圣菲耶罗皮袖棒球服 (蓝橙拼色皮袖)",  "SF Disruptors Varsity",     kSetSfVarsity,    4},
    {"红白热血棒球夹克 (红白棒球服+红白鞋)","Red & White Baseball",      kSetRedBaseball,  5},
    {"学院风蓝白棒球服 (午夜蓝白+牛仔裤)", "Midnight Blue Varsity",     kSetVarsity,      4},
    {"象牙白皮衣潮男 (白皮飞行夹克+黑靴)", "Ivory Leather Bomber",      kSetIvoryLeather, 5},
    {"复古棕皮衣骑士 (棕皮夹克+工装靴)",   "Brown Leather & Denim",     kSetBrownLeather, 5},
    {"机车骑士套装 (黑夹克+皮裤+头盔)",    "Biker Bomber & Leather",    kSetBiker,        6},
    {"美式丹宁牛仔夹克 (牛仔外套+棕战靴)", "Denim Trucker Casual",      kSetDenim,        4},
    {"户外机能马甲风 (黑马甲+灰卫衣+工装)","Outdoor Gilet & Cargos",    kSetGiletOutdoor, 4},
    {"休闲运动慢跑套装 (运动外套+慢跑裤)", "Sporty Tracksuit",          kSetSporty,       5},
};

// ============================================================================
// Category 4: Beach, Outdoors & Special Jobs (8 sets)
// ============================================================================
inline constexpr uint32_t kSetBeach[] = {
    0x127DDE2Eu,  // Old VC Super Raceway Tank (White)
    0xC04B24AAu,  // Gill Joy Baggy Board Shorts (Cyan Tiki Skull)
    0x19D628F3u,  // Canvas Low Tops (Cream)
    0x9B5319F9u,  // Raffia Panama Hat (Navy Band)
    0xF9F575BDu,  // Silver Mirrored Aviators
};

inline constexpr uint32_t kSetFishing[] = {
    0x7641DBFBu,  // Lure & Reel Graphic Top (White & Blue Camo)
    0x4B29DF27u,  // Lure & Reel Boonie Hat (Soft Blue)
    0xD71652ACu,  // Regular Cargo Shorts (Faded Navy)
    0xA66D06E4u,  // Hiking Boots (Black)
};

inline constexpr uint32_t kSetSummerShorts[] = {
    0xAE080664u,  // Killtelligence T-Shirt (Gray Heather)
    0x88F03659u,  // Regular Cargo Shorts (Black)
    0x32BADBC0u,  // Vintage Canvas Low Tops (Black & White)
    0xE693407Fu,  // Eris Elite Cap (Deep Gray & Black)
};

inline constexpr uint32_t kSetFlannel[] = {
    0x7B4B0B44u,  // Old Flannel Shirt (Faded Red & Blue Plaid)
    0x22E2568Eu,  // Distressed Slim Fit Jeans (Raw Indigo)
    0xE914F2E6u,  // Ankle Cushion Logger Boots (Chestnut Leather)
};

inline constexpr uint32_t kSetPilot[] = {
    0xC117F097u,  // Flight Helmet (Gray Gloss)
    0x1BFC1CFFu,  // Retro Zipped Windbreaker (Taupe U.S. Army)
    0xDD566590u,  // Black Tank Top
    0x997B6A37u,  // Tactical Harness
    0x89174C8Cu,  // Tactical Gloves
    0x7DCFB6C3u,  // Slim Classic Cargos (Black Contrast Stitch)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetHazmat[] = {
    0xFE635241u,  // BDC Hazmat Suit (Light Teal)
    0xC961C1DEu,  // Gas Mask
    0x44DEC54Bu,  // Chemical Gloves
    0xA66D06E4u,  // Hiking Boots (Black)
};

inline constexpr uint32_t kSetMotocross[] = {
    0x2A8B7F69u,  // Eris Elite Long Sleeve Top (Black)
    0x8C81E84Du,  // Motocross Chest Armor
    0x7A223A03u,  // Motocross Arm Armor
    0xDC20DCA0u,  // Off-Road Motorcycle Helmet (Black)
    0x12C94970u,  // Motocross Pants (Black, Lime & Blue)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetCoveralls[] = {
    0x6452D4D5u,  // Scared Shit Coveralls (Red)
    0x723FF14Au,  // PG Fire Service Cap (Black)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr OutfitPreset kPresetCat4[] = {
    {"罪恶海滩度假风 (白背心+冲浪裤+草帽)", "Vice Beach Resort",        kSetBeach,        5},
    {"海湾垂钓户外风 (垂钓帽+短裤+徒步靴)", "Bayou Fishing Outdoors",   kSetFishing,      4},
    {"夏日街头短裤风 (灰T恤+黑工装短裤)",   "Summer Cargo Shorts",      kSetSummerShorts, 4},
    {"美式复古格子衫 (法兰绒+复古牛仔)",    "Classic Flannel & Jeans",  kSetFlannel,      3},
    {"战斗机飞行员 (飞行头盔+战术背带)",    "Fighter Pilot",            kSetPilot,        7},
    {"BDC 防化服套装 (防化服+防毒面具)",    "BDC Hazmat Suit",          kSetHazmat,       4},
    {"越野摩托护甲 (护胸+护臂+越野头盔)",   "Motocross Armor",          kSetMotocross,    6},
    {"红色工装连体服 (消防帽+红色连体服)",  "Red Utility Coveralls",    kSetCoveralls,    3},
};

// ============================================================================
// Category 5: Swimwear, Shirtless & Fun Styles (12 sets)
// ============================================================================
inline constexpr uint32_t kSetBriefsOnly[] = {
    0x8211522Fu,  // Meat Shield Briefs (Emerald Green) — briefs only, barefoot
};

inline constexpr uint32_t kSetBriefsBeach[] = {
    0x8211522Fu,  // Meat Shield Briefs (Emerald Green)
    0x30860462u,  // Gold Aviator Sunglasses
    0x7394658Eu,  // Classic Cuban Chain (Gold)
    0x0E0CF685u,  // Eris Basics Slides (Black)
};

inline constexpr uint32_t kSetShowerTowel[] = {
    0x4A19048Du,  // Bath Towel (White)
    0xFB01506Eu,  // Eris Basics Slides (White & Black)
};

inline constexpr uint32_t kSetLeopardSwim[] = {
    0x6A0EF0C7u,  // Short Swim Shorts (Leopard Print)
    0x7394658Eu,  // Classic Cuban Chain (Gold)
    0x30860462u,  // Gold Aviator Sunglasses
    0x7BA2CEA2u,  // Double Strap Sandals (Warm Brown Leather)
};

inline constexpr uint32_t kSetTigerSwim[] = {
    0xF3922468u,  // Santo Capra Swim Shorts (Black & Gold Tiger Print)
    0x7394658Eu,  // Classic Cuban Chain (Gold)
    0x3CA00518u,  // Crowex Octane Watch (Gold & Green)
    0xB0EABC2Au,  // Eris Basics Slides (Black Leather)
};

inline constexpr uint32_t kSetBlueSwim[] = {
    0x6068DD7Bu,  // Short Swim Shorts (Blue Ombre)
    0xF9F575BDu,  // Silver Mirrored Aviators
    0x4B2AFBBAu,  // Classic Foam Slides (Deep Blue)
};

inline constexpr uint32_t kSetLuchador[] = {
    0x58CCE181u,  // Luchador Mask (Navy, Red & Silver)
    0x6D8E6665u,  // Vice City Narcos Shorts (Neon Pink)
    0x35E0E108u,  // Canvas Low Tops (White & Black)
};

inline constexpr uint32_t kSetGymShirtless[] = {
    0x2546D5D7u,  // Eris Elite Shorts (Black Mesh & White Logo)
    0x60DEC023u,  // Classic Cuban Chain (Silver)
    0x3616C698u,  // Eris Basics Slides (Black & White)
};

inline constexpr uint32_t kSetCowboy[] = {
    0x1321EB02u,  // Cowboy Hat (Gator Skin)
    0x7B4B0B44u,  // Old Flannel Shirt (Red & Blue Plaid)
    0x22E2568Eu,  // Distressed Slim Fit Jeans (Raw Indigo)
    0xBA5B341Fu,  // Crocodile Work Boots (Chestnut)
};

inline constexpr uint32_t kSetRapperBling[] = {
    0x65DFE328u,  // Rib Knit Polo Shirt (Black & Gold Geo Collar)
    0x7394658Eu,  // Classic Cuban Chain (Gold)
    0x3CA00518u,  // Crowex Octane Watch (Gold & Green)
    0x3FC7A60Fu,  // Full Grill Set (Gold & Diamond Bejeweled)
    0x7F78BCDDu,  // Slim Stretch Chinos (Black)
    0x11EB277Eu,  // Horsebit Loafers (Black Leather & Gold)
};

inline constexpr uint32_t kSetProRacer[] = {
    0xB0BAB3F2u,  // Sponsor Racer Jacket (Red & White)
    0x840C8C50u,  // White Tank Top
    0x0FBC8536u,  // Sport Motorcycle Helmet (White)
    0xD63D6549u,  // Mayhem Racing Gloves
    0x08E4B12Cu,  // Worn Leather Jeans (Black)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kSetSkiMaskHeist[] = {
    0xBD62256Eu,  // Hoxxoh Ski Mask (Black & White)
    0xE244EEE5u,  // Eris Origins Long Sleeve Top (Gray)
    0x63EEBFA8u,  // Black Body Armor
    0x89174C8Cu,  // Tactical Gloves
    0x7DCFB6C3u,  // Slim Classic Cargos (Black Contrast Stitch)
    0xC906E1C8u,  // Lightweight Tactical Boots (Black)
};

inline constexpr OutfitPreset kPresetCat5[] = {
    {"纯三角泳裤 (仅穿三角泳裤/赤膊光脚)", "Swim Briefs Only (Barefoot)", kSetBriefsOnly,   1},
    {"三角泳裤海滩型男 (三角裤+金链+拖鞋)","Swim Briefs & Slides",        kSetBriefsBeach,  4},
    {"刚洗完澡 (只围白色浴巾+拖鞋)",       "White Bath Towel & Slides",   kSetShowerTowel,  2},
    {"赤膊豹纹泳裤 (豹纹短泳裤+金链+凉鞋)","Leopard Swim Shorts",         kSetLeopardSwim,  4},
    {"赤膊黑金虎纹泳裤 (虎纹泳裤+金表拖鞋)","Black & Gold Tiger Swim",    kSetTigerSwim,    4},
    {"赤膊渐变蓝泳裤 (蓝泳裤+银墨镜+拖鞋)","Blue Ombre Swim Shorts",      kSetBlueSwim,     3},
    {"墨西哥蒙面摔角手 (赤膊+摔角面具)",   "Shirtless Luchador",          kSetLuchador,     3},
    {"健身房赤膊猛男 (网眼运动短裤+拖鞋)", "Shirtless Gym Shorts",        kSetGymShirtless, 3},
    {"西部鳄鱼皮牛仔 (鳄鱼牛仔帽+鳄鱼靴)", "Gator Skin Western Cowboy",   kSetCowboy,       4},
    {"迈阿密说唱富豪 (黑金Polo+金链+金牙)","Miami Bling & Gold Grillz",   kSetRapperBling,  6},
    {"红白职业赛车手 (赛车皮衣+头盔+手套)","Pro Sponsor Racer",           kSetProRacer,     6},
    {"蒙面头套银行劫匪 (头套+迷彩战术衫)", "Ski Mask Bank Heist",         kSetSkiMaskHeist, 6},
};

inline constexpr OutfitPresetCategory kOutfitPresetCategories[] = {
    {"执法、军旅与特种兵", "Police & Special Forces",  kPresetCat0, 20},
    {"西装与大佬穿搭",     "Suits & Boss",             kPresetCat1, 11},
    {"罪城花衬衫与夜店",   "Vice Shirts & Nightclub",  kPresetCat2,  8},
    {"街头、潮酷与复古",   "Street & Americana",       kPresetCat3, 12},
    {"海滩、户外与职业",   "Beach & Special Jobs",     kPresetCat4,  8},
    {"泳装、赤膊与个性",   "Swim, Shirtless & Fun",    kPresetCat5, 12},
};
inline constexpr int kOutfitPresetCategoryCount = 6;
inline constexpr int kOutfitPresetTotalCount    = 71;

// ============================================================================
// Single Gear Pieces (32 verified items — preserves current outfit)
// ============================================================================
inline constexpr GarmentPiece kSinglePieces[] = {
    {"大檐警帽 (警用制服帽)",         "Police Uniform Cap",          0xC8D69F59u},
    {"消防局鸭舌帽 (黑色)",           "PG Fire Service Cap",         0x723FF14Au},
    {"军帽 (军绿色)",                 "Army Cap (Earthy Green)",     0xBE055882u},
    {"军帽 (迷彩款)",                 "Army Cap (Earthy Camo)",      0x95440700u},
    {"军帽 (黑色)",                   "Army Cap (Black)",            0x2900AE77u},
    {"黑色战术奔尼帽",                "Aimtru Boonie Hat (Black)",   0xA71F3E5Du},
    {"警用武装腰带 (配枪套)",         "Police Duty Belt",            0x03B49E0Fu},
    {"军用战术腰带",                  "Military Duty Belt",          0x54C397B0u},
    {"SWAT 重型防弹护甲",             "SWAT Heavy Torso Armor",      0x5599FB5Bu},
    {"SWAT 护臂护甲",                 "SWAT Arm Armor",              0xF6343F87u},
    {"黑色军用防弹衣",                "Black Body Armor",            0x63EEBFA8u},
    {"军绿色防弹衣",                  "Green Body Armor",            0x03FC7FC1u},
    {"沙漠棕军用防弹衣",              "Brown Body Armor",            0xCF6B169Fu},
    {"黑色战术手套",                  "Tactical Gloves",             0x89174C8Cu},
    {"警用隐蔽耳麦",                  "Police Inner Earpiece",       0x3023C5CDu},
    {"战术降噪耳机",                  "Tactical Over-Ear Headset",   0x960AC1F8u},
    {"黑色战术面罩 (脖套)",           "Black Tactical Neck Gaiter",  0x75549C46u},
    {"迷彩战术面罩 (沙绿)",           "Camo Tactical Neck Gaiter",   0x0EFB4F91u},
    {"战斗机飞行员头盔",              "Flight Helmet (Gray)",        0xC117F097u},
    {"黑色越野摩托头盔",              "Off-Road Moto Helmet",        0xDC20DCA0u},
    {"防毒面具 (Gas Mask)",           "Gas Mask",                    0xC961C1DEu},
    {"全覆式黑色防毒呼吸面罩",        "Black Full Respirator",       0x0703D646u},
    {"曲棍球战术面具 (黑白)",         "Hockey Mask (Black & White)", 0x88C33563u},
    {"黑色战术射击墨镜",              "Tactical Shooting Glasses",   0x5028444Du},
    {"金边飞行员墨镜",                "Gold Aviator Sunglasses",     0x30860462u},
    {"银色反光飞行员墨镜",            "Silver Mirrored Aviators",    0xF9F575BDu},
    {"灰黑色长袖战术上衣",              "Gray Tactical Long Sleeve",   0xE244EEE5u},
    {"黑色修身西装外套",              "Fitted Black Suit Jacket",    0x9519B992u},
    {"深蓝长袖制服风衬衫",            "Muted Blue Long Sleeve Shirt",0x47B41AF7u},
    {"黑色工装战术长裤",              "Black Slim Classic Cargos",   0x7DCFB6C3u},
    {"深蓝警风战术长裤",              "Dark Blue Slim Cargos",       0xAEB810C7u},
    {"黑色轻便战术靴",                "Black Tactical Boots",        0xC906E1C8u},
    {"军用重型作战靴",                "Military Combat Boots",       0xE49462F2u},
};
inline constexpr int kSinglePieceCount = 33;

inline constexpr ClothingSlot kRemovableSlots[] = {
    {"脱下帽子",         "Remove Hat",        0x9925C067u},
    {"脱下头盔",         "Remove Helmet",     0x119F1244u},
    {"脱下面具 / 面罩",  "Remove Mask",       0x7505EF42u},
    {"脱下眼镜 / 墨镜",  "Remove Glasses",    0x05CB9F45u},
    {"脱下墨镜",         "Remove Sunglasses", 0xD49A5421u},
    {"脱下外套",         "Remove Jacket",     0xB82D0DBAu},
    {"脱下背心 / 防弹衣","Remove Vest",       0x485EE834u},
    {"脱下衬衫 / 上衣",  "Remove Shirt",      0x1B3E549Cu},
    {"脱下裤子",         "Remove Pants",      0x1D4C528Au},
    {"脱下短裤",         "Remove Shorts",     0x917311A8u},
    {"脱下裙子",         "Remove Skirt",      0xA0E3AB7Fu},
    {"脱下胸衣 / 内衣",  "Remove Bra",        0xA997270Cu},
    {"脱下底裤 / 泳裤",  "Remove Underwear",  0x768BC00Au},
    {"脱下鞋子",         "Remove Shoes",      0xD7C6BADDu},
    {"脱下靴子",         "Remove Boots",      0x777EC6EFu},
    {"脱下手套",         "Remove Gloves",     0xEABE0032u},
};
inline constexpr int kRemovableSlotCount = 16;

// ============================================================================
// Female Protagonist (Lucia / fr1) — 8 Categories, 83 Verified Outfits + 28 Pieces
// All hashes below are verified story-protagonist (s01 / fr1) garments from GTA VI 1.0.2.1.
// Every dress, mini skirt, sarong, and sheer cover-up includes matching underwear/swimwear.
// ============================================================================

// Lucia Category 0: Evening & Cocktail Dresses (10 sets)
inline constexpr uint32_t kLuciaRubySlip[] = {
    0x7157C161u,  // Satin Slip Dress (Ruby Red)
    0x5DDA37FCu,  // String Thong Bikini Bottoms (Blood Red)
    0xE89C5F5Fu,  // Pointed Toe Court Shoes (Black Patent Leather)
    0x7C29D1B6u,  // Fishbone Choker (Gold)
};

inline constexpr uint32_t kLuciaLeatherBodycon[] = {
    0xC6C8095Cu,  // Strappy Bodycon Dress (Black Leather)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x92D3D2BDu,  // Ankle Strap Stilettos (Black Leather Studded)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr uint32_t kLuciaRedDiamante[] = {
    0xD8A1AD0Fu,  // Strappy Bodycon Dress (Red Satin Diamanté)
    0x5DDA37FCu,  // String Thong Bikini Bottoms (Blood Red)
    0x2BEAB321u,  // Twisted Strap Stilettos (Pale Gold)
    0x33B535E4u,  // Bejeweled Body Chains (Gold)
};

inline constexpr uint32_t kLuciaBlackMaxi[] = {
    0x07E3474Au,  // Cutout Strappy Maxi Dress (Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x95B4268Au,  // Twisted Strap Stilettos (Black Patent Crocodile)
    0x058D22F6u,  // Double Chain Necklace (Gold)
};

inline constexpr uint32_t kLuciaCreamMaxi[] = {
    0xF68DA49Fu,  // Cutout Strappy Maxi Dress (Cream)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0xAC9BE75Fu,  // Pointed Toe Court Shoes (Champagne Satin)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
};

inline constexpr uint32_t kLuciaGreenMaxi[] = {
    0x64187FB3u,  // Cutout Strappy Maxi Dress (Deep Green)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x4CDFA7E8u,  // Pointed Toe Court Shoes (Gold)
    0x058D22F6u,  // Double Chain Necklace (Gold)
    0x7DF8ABE8u,  // Crowex Ambassador (Gold & White)
};

inline constexpr uint32_t kLuciaMagentaHalter[] = {
    0x0C6E1C09u,  // Peep Hole Halter Mini Dress (Magenta Satin)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0xE742EE9Bu,  // Peep Toe Stilettos (Silver & Clear Acrylic)
    0x50D7B98Au,  // Double Chain Necklace (Silver)
};

inline constexpr uint32_t kLuciaBlueSequin[] = {
    0x86AFEC11u,  // Martini Glass Mini Dress (Vibrant Blue Sequin)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0xD37F096Au,  // Ankle Strap Stilettos (Silver Diamanté)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr uint32_t kLuciaGoldStrapless[] = {
    0x60BDCF9Fu,  // Ferruccio Tucci Mini Dress (Black, White & Gold)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x8A18FA6Cu,  // Pointed Toe Court Shoes (Gold Satin)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
    0xD9BFE381u,  // Crowex Ambassador (Gold & Diamond)
};

inline constexpr uint32_t kLuciaBronzeSequin[] = {
    0x5D6A4F8Cu,  // Single Slit Mini Dress (Bronze Snakeskin Sequin)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x2BEAB321u,  // Twisted Strap Stilettos (Pale Gold)
    0x7C29D1B6u,  // Fishbone Choker (Gold)
};

inline constexpr OutfitPreset kLuciaCat0[] = {
    {"红宝石丝缎吊带裙 (红吊带+黑漆皮高跟)", "Ruby Satin Slip Dress", kLuciaRubySlip, 4},
    {"黑皮紧身夜店连衣裙 (黑皮裙+铆钉高跟)", "Black Leather Bodycon", kLuciaLeatherBodycon, 4},
    {"红钻丝缎礼服裙 (红钻裙+金身体链)", "Red Satin Diamante Dress", kLuciaRedDiamante, 4},
    {"暗黑露背高开叉长裙 (黑长裙+鳄鱼高跟)", "Black Cutout Maxi Dress", kLuciaBlackMaxi, 4},
    {"奶油白露背晚礼服 (米白长裙+香槟高跟)", "Cream Cutout Evening Gown", kLuciaCreamMaxi, 4},
    {"祖母绿露背晚礼服 (深绿长裙+金高跟)", "Deep Green Evening Gown", kLuciaGreenMaxi, 5},
    {"洋红丝缎露背短裙 (洋红裙+水晶高跟)", "Magenta Satin Halter Mini", kLuciaMagentaHalter, 4},
    {"蔚蓝亮片鸡尾酒裙 (亮片裙+银钻高跟)", "Vibrant Blue Sequin Mini", kLuciaBlueSequin, 4},
    {"黑金奢华无肩短裙 (黑金礼服+金高跟)", "Ferruccio Tucci Gold Mini", kLuciaGoldStrapless, 5},
    {"古铜蛇纹亮片开叉裙 (蛇纹裙+淡金跟)", "Bronze Snakeskin Sequin Mini", kLuciaBronzeSequin, 4},
};

// Lucia Category 1: Nightclub, Leather & Corsets (10 sets)
inline constexpr uint32_t kLuciaBlackJumpsuit[] = {
    0xE6AEEE84u,  // Leather Strapless Fitted Jumpsuit (Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0xF3D6736Bu,  // Knee High Leather Boots (Black Patent Crocodile)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
};

inline constexpr uint32_t kLuciaRedJumpsuit[] = {
    0x1B63D7EDu,  // Strapless Fitted Jumpsuit (Red Crepe)
    0x5DDA37FCu,  // String Thong Bikini Bottoms (Blood Red)
    0x4CDFA7E8u,  // Pointed Toe Court Shoes (Gold)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
};

inline constexpr uint32_t kLuciaSnakeJumpsuit[] = {
    0x7ABA16D0u,  // Strapless Fitted Jumpsuit (Anthracite Snakeskin)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x95B4268Au,  // Twisted Strap Stilettos (Black Patent Crocodile)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
};

inline constexpr uint32_t kLuciaLaceCorset[] = {
    0x45A54E86u,  // Boned Corset (Black Lace)
    0x6393B674u,  // Pleated Mini Skirt (Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x1EC345B0u,  // SN Knee High Boots (Black Suede)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr uint32_t kLuciaLeatherBustier[] = {
    0x54B89827u,  // Zip Cropped Bustier (Black Leather)
    0x31605944u,  // Split Flared Leggings (Black Leather)
    0x2D1E84D4u,  // Block Heel Ankle Boots (Black Suede)
    0x57BF7FA6u,  // Double Bar Aviators (Silver & Smoky)
};

inline constexpr uint32_t kLuciaSilverBustier[] = {
    0xA757C504u,  // Clasped Cropped Bustier (Silver Sequin)
    0xC3377285u,  // Mini Skirt (Silver Rhinestone)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0xD37F096Au,  // Ankle Strap Stilettos (Silver Diamanté)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr uint32_t kLuciaSnowFurClub[] = {
    0x0B505823u,  // Cropped Thick Fur Jacket (Snow Leopard)
    0x54B89827u,  // Zip Cropped Bustier (Black Leather)
    0x840F48ACu,  // Cutoff Mini Skirt (Dark Faded Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x1EC345B0u,  // SN Knee High Boots (Black Suede)
    0x34D89B60u,  // Edgy Cat Eye Shades (Black)
};

inline constexpr uint32_t kLuciaBlackFurLace[] = {
    0xE31707B1u,  // Cropped Thick Fur Jacket (Black)
    0x45A54E86u,  // Boned Corset (Black Lace)
    0xDF709AA2u,  // High Split Maxi Skirt (Black Satin)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x92D3D2BDu,  // Ankle Strap Stilettos (Black Leather Studded)
    0x21679149u,  // Bejeweled Body Chains (Silver)
};

inline constexpr uint32_t kLuciaTigerClub[] = {
    0x1DDBB195u,  // Long Sleeve Bra Top (Tiger Print)
    0x2BEEB3A1u,  // High Split Maxi Skirt (Tiger Print)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x2B2A5E7Au,  // Knee High Pony Hair Boots (Tiger Print)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
};

inline constexpr uint32_t kLuciaLatexClub[] = {
    0xB6420735u,  // Thin Stretch Bandeau (Black Oil Slick)
    0x91E61F50u,  // Laced Latex Pants (Black)
    0xF98D132Fu,  // Peep Toe Stilettos (Black & Black Acrylic)
    0x25DEA521u,  // Fishbone Choker (Silver)
    0x88390D3Du,  // Edgy Cat Eye Shades (Rhinestone & Black)
};

inline constexpr OutfitPreset kLuciaCat1[] = {
    {"黑皮抹胸紧身连体裤 (黑皮裤+及膝长靴)", "Black Leather Jumpsuit", kLuciaBlackJumpsuit, 4},
    {"绯红抹胸优雅连体裤 (红连体裤+金高跟)", "Red Crepe Fitted Jumpsuit", kLuciaRedJumpsuit, 4},
    {"暗灰蛇纹抹胸连体裤 (蛇纹连体+鳄鱼跟)", "Snakeskin Strapless Jumpsuit", kLuciaSnakeJumpsuit, 4},
    {"暗黑蕾丝束腰套装 (黑蕾丝+百褶裙+长靴)", "Black Lace Corset & Skirt", kLuciaLaceCorset, 5},
    {"黑皮胸衣暗夜女枭 (皮胸衣+开叉皮裤)", "Black Leather Bustier & Pants", kLuciaLeatherBustier, 4},
    {"银钻抹胸夜店辣妹 (银亮片胸衣+钻短裙)", "Silver Sequin Club Set", kLuciaSilverBustier, 5},
    {"雪豹皮草夜店女王 (雪豹皮草+黑皮胸衣裙)", "Snow Leopard Fur & Leather", kLuciaSnowFurClub, 6},
    {"黑皮草蕾丝暗夜女王 (黑皮草+蕾丝+高叉裙)", "Black Fur & Lace Club Queen", kLuciaBlackFurLace, 6},
    {"虎纹高开叉夜店套装 (虎纹上衣+高叉裙)", "Tiger Print High-Split Club", kLuciaTigerClub, 5},
    {"暗黑漆皮系带辣妹 (漆皮抹胸+系带皮裤)", "Oil-Slick Bandeau & Latex", kLuciaLatexClub, 5},
};

// Lucia Category 2: Bikinis, Swimwear & Beach (12 sets)
inline constexpr uint32_t kLuciaBlackBikini[] = {
    0x76D331DCu,  // Ribbon Tie Bikini Top (Black)
    0x50724F1Eu,  // Tied Thong Bikini Bottoms (Black)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
    0x33B535E4u,  // Bejeweled Body Chains (Gold)
    0x71FD6990u,  // Gladiator Strap Sandals (Black)
};

inline constexpr uint32_t kLuciaLeopardBikini[] = {
    0xAE6120F7u,  // Ribbon Tie Bikini Top (Leopard Print)
    0x97885FB5u,  // Thong Bikini Bottoms (Leopard Print)
    0xA15C2189u,  // Short Sarong (Leopard Print)
    0xBD3CB9A0u,  // Double Bar Aviators (Gold & Yellow)
    0x4EDCA34Fu,  // Gladiator Strap Sandals (Gold)
};

inline constexpr uint32_t kLuciaCoralBikini[] = {
    0xE461DF72u,  // Double Back Strap Bikini Top (Coral Sequin)
    0x741290D4u,  // Skimpy Hike Bikini Bottoms (Coral Sequin)
    0x27723DCBu,  // Double Bar Aviators (Rose Gold & Brown)
    0x7884F214u,  // Jeweled T-Strap Sandals (Ecru)
};

inline constexpr uint32_t kLuciaOceanBikini[] = {
    0xAE9353E9u,  // Ribbon Tie Bikini Top (Baby Blue & Ocean Blue)
    0x1DB460C5u,  // Skimpy Hike Bikini Bottoms (Baby Blue & Ocean Blue)
    0x57BF7FA6u,  // Double Bar Aviators (Silver & Smoky)
    0x67BA550Au,  // Gladiator Strap Sandals (White)
};

inline constexpr uint32_t kLuciaFloralBikini[] = {
    0xE3C03E42u,  // Ribbon Tie Bikini Top (Burgundy Floral)
    0x2324EEF2u,  // Skimpy Hike Bikini Bottoms (Burgundy Floral)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
    0xBD9BFC41u,  // Jeweled T-Strap Sandals (Tan Leather & Brown)
};

inline constexpr uint32_t kLuciaTealBikini[] = {
    0x77D5865Bu,  // Double Back Strap Bikini Top (Teal Glitter)
    0xD888D9BBu,  // Skimpy Hike Bikini Bottoms (Teal Glitter)
    0xA2A96BB8u,  // VC Stylized Bucket Hat (Light Teal)
    0x67BA550Au,  // Gladiator Strap Sandals (White)
};

inline constexpr uint32_t kLuciaWhiteSwimsuit[] = {
    0x3BD7493Fu,  // Santo Capra Swimsuit (White & Gold)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
    0x4EDCA34Fu,  // Gladiator Strap Sandals (Gold)
};

inline constexpr uint32_t kLuciaCrochetBeach[] = {
    0x3D7FEB1Bu,  // Scoop Neck Side Slit Dress (Ivory Crochet)
    0xC8E155F7u,  // Ribbon Tie Bikini Top (Ivory Glitter)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0x0B451C21u,  // Gladiator Strap Sandals (Tan)
    0x27723DCBu,  // Double Bar Aviators (Rose Gold & Brown)
    0x19F1D6ABu,  // Bucket Hat (Cream Woven)
};

inline constexpr uint32_t kLuciaGoldSwimsuit[] = {
    0xBD1CCA53u,  // Side & Plunge Cutout Swimsuit (Gold Glitter)
    0x0A927230u,  // Wide Brim Sun Hat (Dark Brown Straw)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
    0x4EDCA34Fu,  // Gladiator Strap Sandals (Gold)
};

inline constexpr uint32_t kLuciaFuchsiaSwim[] = {
    0x1FEAE202u,  // Cross Strap Plunge Swimsuit (Fuchsia Rhinestone)
    0x21679149u,  // Bejeweled Body Chains (Silver)
    0x1DE6A322u,  // Flat Top Aviators (Magenta)
    0x88E482EBu,  // H Strap Sandals (Silver Snakeskin)
};

inline constexpr uint32_t kLuciaUsFlagBikini[] = {
    0x84054C40u,  // Ribbon Tie Bikini Top (White US Flag)
    0x33C695C7u,  // Tied Thong Bikini Bottoms (White US Flag)
    0x3AFC6F73u,  // Raffia Panama Hat (Light with Black Band)
    0x67BA550Au,  // Gladiator Strap Sandals (White)
};

inline constexpr uint32_t kLuciaSnRingBikini[] = {
    0x2C653A69u,  // SN Ring-Linked Bikini (Dark Taupe & Gold)
    0xE7097C92u,  // SN Tied Thong Bikini Bottoms (Dark Taupe & Gold)
    0x27723DCBu,  // Double Bar Aviators (Rose Gold & Brown)
    0x0B451C21u,  // Gladiator Strap Sandals (Tan)
};

inline constexpr OutfitPreset kLuciaCat2[] = {
    {"经典纯黑绑带比基尼 (黑比基尼+金身体链)", "Classic Black Tie Bikini", kLuciaBlackBikini, 5},
    {"野性豹纹沙滩比基尼 (豹纹三件套+纱笼)", "Leopard Bikini & Sarong", kLuciaLeopardBikini, 5},
    {"珊瑚亮片海滩比基尼 (珊瑚亮片+玫瑰金镜)", "Coral Sequin Bikini", kLuciaCoralBikini, 4},
    {"海洋蓝拼色比基尼 (蓝比基尼+白罗马凉鞋)", "Ocean Blue Tie Bikini", kLuciaOceanBikini, 4},
    {"酒红碎花度假比基尼 (碎花比基尼+宝石鞋)", "Burgundy Floral Bikini", kLuciaFloralBikini, 4},
    {"亮青闪粉露背比基尼 (亮青闪粉+罪城渔夫帽)", "Teal Glitter Bikini & Bucket", kLuciaTealBikini, 4},
    {"圣托卡普拉白金连体泳衣 (白金泳衣+金凉鞋)", "Santo Capra White & Gold Swim", kLuciaWhiteSwimsuit, 4},
    {"米白镂空钩针沙滩裙 (钩针长裙+内搭比基尼)", "Ivory Crochet Beach Dress", kLuciaCrochetBeach, 6},
    {"鎏金闪粉深V镂空泳衣 (金泳衣+宽檐遮阳帽)", "Gold Glitter Cutout Swimsuit", kLuciaGoldSwimsuit, 4},
    {"玫红水钻交叉深V泳衣 (玫红泳衣+银身体链)", "Fuchsia Rhinestone Plunge Swim", kLuciaFuchsiaSwim, 4},
    {"美式星条旗海滩比基尼 (星条旗+巴拿马草帽)", "US Flag Beach Bikini & Panama", kLuciaUsFlagBikini, 4},
    {"深棕金环丝绒比基尼 (丝绒比基尼+棕凉鞋)", "SN Dark Taupe & Gold Bikini", kLuciaSnRingBikini, 4},
};

// Lucia Category 3: Lingerie, Lounge & Bath (8 sets)
inline constexpr uint32_t kLuciaBathTowel[] = {
    0xAFFEB862u,  // Bath Towel (White)
    0x93388DE0u,  // Eris Basics Slides (White & Black)
};

inline constexpr uint32_t kLuciaBathrobe[] = {
    0xD1E9C114u,  // garment_s01_jacketrobe_fr1_001_001
    0xF0E27C75u,  // Thin Stretch Bandeau (White)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0x93388DE0u,  // Eris Basics Slides (White & Black)
};

inline constexpr uint32_t kLuciaBlackLaceLingerie[] = {
    0x9F022EE9u,  // Balcony Bra (Black Lace)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x33B535E4u,  // Bejeweled Body Chains (Gold)
    0x81E911FAu,  // Pointed Toe Court Shoes (Black Lace)
};

inline constexpr uint32_t kLuciaRedLaceLingerie[] = {
    0x705F51A4u,  // Balcony Bra (Red Lace)
    0x5DDA37FCu,  // String Thong Bikini Bottoms (Blood Red)
    0x7C29D1B6u,  // Fishbone Choker (Gold)
    0x2BEAB321u,  // Twisted Strap Stilettos (Pale Gold)
};

inline constexpr uint32_t kLuciaWhiteBodysuit[] = {
    0xDB670846u,  // Sleeveless Turtleneck Bodysuit (White)
    0xAC9BE75Fu,  // Pointed Toe Court Shoes (Champagne Satin)
    0x0767B679u,  // Paperclip Chain Necklace (Gold)
};

inline constexpr uint32_t kLuciaTshirtDress[] = {
    0x83B2B803u,  // Map of Leonida T-Shirt Dress (Cream)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0x93388DE0u,  // Eris Basics Slides (White & Black)
};

inline constexpr uint32_t kLuciaCozyCardigan[] = {
    0x6237B79Cu,  // Rib Knit Button Cardigan (Baby Blue)
    0x56D431CBu,  // Scoop Neck Tank (White)
    0xAA9A3750u,  // Terry Sweatpants (White Heather Melange)
    0x93388DE0u,  // Eris Basics Slides (White & Black)
};

inline constexpr uint32_t kLuciaLilacLaceSet[] = {
    0x72879F57u,  // Long Sleeve Shrug (Lilac Lace)
    0x5A98B754u,  // Paneled Bustier (Lilac)
    0x51D612F9u,  // Pleated Mini Skirt (White)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0x03A51574u,  // Pointed Toe Court Shoes (Light Pink Leather)
};

inline constexpr OutfitPreset kLuciaCat3[] = {
    {"刚洗完澡 (仅围白色浴巾+黑白拖鞋)", "White Bath Towel & Slides", kLuciaBathTowel, 2},
    {"酒店奢华浴袍居家风 (浴袍+抹胸+拖鞋)", "Hotel Bathrobe & Slides", kLuciaBathrobe, 4},
    {"暗黑蕾丝轻奢内衣 (黑蕾丝+金身体链+高跟)", "Black Lace Balcony Lingerie", kLuciaBlackLaceLingerie, 4},
    {"绯红蕾丝魅惑内衣 (红蕾丝+金项圈+金高跟)", "Red Lace Balcony Lingerie", kLuciaRedLaceLingerie, 4},
    {"珍珠白高领无袖紧身衣 (白紧身衣+香槟跟)", "White Turtleneck Bodysuit", kLuciaWhiteBodysuit, 3},
    {"慵懒居家大T恤裙 (莱奥尼达T恤裙+拖鞋)", "Cozy T-Shirt Dress & Slides", kLuciaTshirtDress, 3},
    {"居家针织开衫休闲 (雾蓝开衫+白吊带+棉裤)", "Cozy Cardigan & Sweatpants", kLuciaCozyCardigan, 4},
    {"丁香紫甜心蕾丝套装 (紫蕾丝披肩+白百褶)", "Lilac Lace Shrug & Bustier", kLuciaLilacLaceSet, 5},
};

// Lucia Category 4: Suits, Blazers & Boss Lady (10 sets)
inline constexpr uint32_t kLuciaWhiteBlazer[] = {
    0x9F11FEA0u,  // Single Breasted Blazer (White)
    0x56D431CBu,  // Scoop Neck Tank (White)
    0x739B0546u,  // Wide Leg Dress Pants (White)
    0xAC9BE75Fu,  // Pointed Toe Court Shoes (Champagne Satin)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
    0x7DF8ABE8u,  // Crowex Ambassador (Gold & White)
};

inline constexpr uint32_t kLuciaBlackAgent[] = {
    0xD2F83DFFu,  // Single Breasted Blazer (Black)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x6E3733F4u,  // Wide Creased Suit Pants (Black)
    0xE89C5F5Fu,  // Pointed Toe Court Shoes (Black Patent Leather)
    0x57BF7FA6u,  // Double Bar Aviators (Silver & Smoky)
    0x2B6BA4B2u,  // Clef Earbuds (Black)
};

inline constexpr uint32_t kLuciaRedBlazer[] = {
    0xB81A5005u,  // Single Breasted Blazer (Red)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0xD7476291u,  // Wide Leg Dress Pants (Red)
    0xE89C5F5Fu,  // Pointed Toe Court Shoes (Black Patent Leather)
    0x058D22F6u,  // Double Chain Necklace (Gold)
};

inline constexpr uint32_t kLuciaSnakeBoss[] = {
    0x4CCBB1A8u,  // Single Breasted Blazer (Anthracite Snakeskin)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x227BF921u,  // Wide Leg Dress Pants (Anthracite Snakeskin)
    0x95B4268Au,  // Twisted Strap Stilettos (Black Patent Crocodile)
    0x7C0F552Bu,  // Double Bridge Aviators (Gold & Black Lens)
};

inline constexpr uint32_t kLuciaOliveSuit[] = {
    0xE4A0614Fu,  // Single Breasted Blazer (Olive)
    0x9D52BF35u,  // Scoop Neck Tank (Cream)
    0x5F1195A9u,  // Wide Creased Suit Pants (Olive)
    0x5EEFF974u,  // Side Zip Ankle Boots (Taupe Suede)
    0x27723DCBu,  // Double Bar Aviators (Rose Gold & Brown)
};

inline constexpr uint32_t kLuciaSequinBlazer[] = {
    0x999ECB4Du,  // Single Breasted Blazer (Black Sequin)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x6E3733F4u,  // Wide Creased Suit Pants (Black)
    0xABDDBA20u,  // Ankle Strap Stilettos (Black Diamanté)
    0xD9BFE381u,  // Crowex Ambassador (Gold & Diamond)
};

inline constexpr uint32_t kLuciaCamelSuit[] = {
    0x2F837714u,  // Single Breasted Blazer (Camel)
    0x9D52BF35u,  // Scoop Neck Tank (Cream)
    0x47CBC3C0u,  // Linen Dress Pants (Camel)
    0xF5ECFA00u,  // Sessanta Nove Court Shoes (Walnut)
    0x01C74280u,  // Cat Eye Shades (Tortoiseshell & Black)
};

inline constexpr uint32_t kLuciaFuchsiaBlazer[] = {
    0x2A8310C1u,  // Single Breasted Blazer (Fuchsia)
    0x56D431CBu,  // Scoop Neck Tank (White)
    0x739B0546u,  // Wide Leg Dress Pants (White)
    0xE4E0AC2Du,  // Ankle Strap Stilettos (Light Pink Leather)
    0x174F4DEEu,  // Oval Cat Eye Shades (White & Black)
};

inline constexpr uint32_t kLuciaOfficeSatin[] = {
    0x48314B75u,  // Long Sleeve Satin Blouse (Champagne)
    0xA425130Au,  // Tailored Pencil Skirt (Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0xE89C5F5Fu,  // Pointed Toe Court Shoes (Black Patent Leather)
    0x7DF8ABE8u,  // Crowex Ambassador (Gold & White)
};

inline constexpr uint32_t kLuciaTucciSilk[] = {
    0x55136539u,  // Ferruccio Tucci Blouse (Black, White & Gold)
    0xE4FF680Du,  // Linen Dress Pants (Black)
    0x4CDFA7E8u,  // Pointed Toe Court Shoes (Gold)
    0xAA4393DCu,  // Butterfly Shades (Black)
    0x147077F4u,  // Crowex Octane 'Elite' (Gold & Black)
};

inline constexpr OutfitPreset kLuciaCat4[] = {
    {"纯白西装迈阿密女王 (白西装+阔腿西裤)", "Vice City White Boss Blazer", kLuciaWhiteBlazer, 6},
    {"全黑西装冷艳特工 (黑西装+耳麦+漆皮高跟)", "Black Suit Female Agent", kLuciaBlackAgent, 6},
    {"烈焰红西装套装 (红西装+金双层项链)", "Flame Red Power Suit", kLuciaRedBlazer, 5},
    {"暗灰蛇纹霸气女大佬 (成套蛇纹+鳄鱼跟)", "Snakeskin Crime Queen", kLuciaSnakeBoss, 5},
    {"橄榄绿轻奢职场风 (橄榄西装+麂皮短靴)", "Olive Smart Luxury Suit", kLuciaOliveSuit, 5},
    {"黑亮片奢华晚宴西装 (亮片西装+黑钻高跟)", "Black Sequin Luxury Blazer", kLuciaSequinBlazer, 5},
    {"驼色法式名媛西装 (驼色亚麻+玳瑁猫眼镜)", "Camel Luxury Linen Suit", kLuciaCamelSuit, 5},
    {"玫红迈阿密女总裁 (玫红西装+白阔腿裤)", "Fuchsia Boss Lady Blazer", kLuciaFuchsiaBlazer, 5},
    {"香槟丝缎OL包臀裙 (丝缎衬衫+黑铅笔裙)", "Champagne Satin Office OL", kLuciaOfficeSatin, 5},
    {"黑金名媛真丝衬衫 (黑金衬衫+黑西裤+蝴蝶镜)", "Ferruccio Tucci Silk & Pants", kLuciaTucciSilk, 5},
};

// Lucia Category 5: Street, Denim & Y2K (12 sets)
inline constexpr uint32_t kLuciaFlamingos[] = {
    0xC9DB2102u,  // Vice City Flamingos Jacket (Black & Hot Pink)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0xA0EAC6B2u,  // Ripped Stretch Skinny Jeans (Indigo)
    0xA684AEF6u,  // Vice City Flamingos Sneakers (Black & Hot Pink)
};

inline constexpr uint32_t kLuciaDenimHot[] = {
    0x23F60CD1u,  // Studded Trucker Jacket (Light Faded Indigo)
    0xCD418E98u,  // Thin Strap Cropped Tank (White)
    0x045CC76Au,  // Short Cutoffs (Medium Faded Indigo)
    0x7FF59A9Fu,  // Ankle Cushion Logger Boots (Tan Leather)
};

inline constexpr uint32_t kLuciaLipsHoodie[] = {
    0x9DDD595Fu,  // Drip Drops Lips Hoodie (Black)
    0x5EE07AD3u,  // Second-Hand Bootcut Jeans (Bleached Black)
    0x3009898Du,  // Classic Sneakers (White Mono)
    0x2C1CFB01u,  // Bucket Hat (Black Woven)
};

inline constexpr uint32_t kLuciaSunsetHoodie[] = {
    0x0A75B296u,  // Key Lento Sunset Hoodie (Pale Blue)
    0x7D92B7E0u,  // Loose Fit Cuffed Jeans (Medium Bleach Wash)
    0xD4526D76u,  // Classic Tennis Shoes (White Mono)
};

inline constexpr uint32_t kLuciaPlaidSkirt[] = {
    0xEB28698Fu,  // Long Sleeve Crop Top (Black)
    0x7F4BEDE4u,  // Pleated Mini Skirt (Yellow Plaid)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x12510F45u,  // Plain Sports Socks (White)
    0x1080942Bu,  // Leather Platform Boots (Black)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr uint32_t kLuciaLeopardStreet[] = {
    0xB41CFB79u,  // Long Sleeve Crop Top (Leopard Print)
    0xB614F943u,  // Cargo Mini Skirt (Black)
    0xA0BB721Bu,  // Thong Bikini Bottoms (Black)
    0x1EC345B0u,  // SN Knee High Boots (Black Suede)
    0x13A38E9Cu,  // Flat Top Aviators (White, Pink & Teal Retro)
};

inline constexpr uint32_t kLuciaCowgirl[] = {
    0x310C2F19u,  // Genuine Cowboy Hat (Brown Leather)
    0x45B8D964u,  // Yoke Detail Shirt (Red Buffalo Plaid)
    0xDAF6AC13u,  // Cuffed Denim Shorts (Light Faded Indigo)
    0x063CB46Bu,  // Stitch Detail Cowboy Boots (Faded Beige)
};

inline constexpr uint32_t kLuciaGatorCowgirl[] = {
    0x66A91A56u,  // Cowboy Hat (Gator Skin)
    0x6332BCBFu,  // Studded Denim Bustier (Indigo)
    0xEB4A5C39u,  // Distressed High Waisted Jeans (Medium Faded Indigo)
    0x063CB46Bu,  // Stitch Detail Cowboy Boots (Faded Beige)
};

inline constexpr uint32_t kLuciaVarsityStreet[] = {
    0x4200C295u,  // Los Santos Pounders Jacket (Black & Leather Sleeves)
    0xCD418E98u,  // Thin Strap Cropped Tank (White)
    0xD88C531Cu,  // Slinger Skinny Jeans (Black Overdye)
    0x3009898Du,  // Classic Sneakers (White Mono)
};

inline constexpr uint32_t kLuciaCapraStreet[] = {
    0x00EB36E5u,  // Santo Capra Pullover Hoodie (Black & Gold)
    0x1B95F267u,  // Santo Capra Jeans (Black & Gold Tiger Print)
    0x1080942Bu,  // Leather Platform Boots (Black)
    0x147077F4u,  // Crowex Octane 'Elite' (Gold & Black)
};

inline constexpr uint32_t kLuciaHawaiianStreet[] = {
    0xBB240803u,  // Hawaiian Shirt (Teal Palms)
    0x034B989Du,  // Denim Cutoffs (White)
    0x67BA550Au,  // Gladiator Strap Sandals (White)
    0xA2A96BB8u,  // VC Stylized Bucket Hat (Light Teal)
};

inline constexpr uint32_t kLuciaGothHotpants[] = {
    0xE6E13A7Au,  // Vice Vinyl Zipped Hoodie (Black)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x07393E68u,  // Zipped Leather Hot Pants (Dark Brown)
    0x1EC345B0u,  // SN Knee High Boots (Black Suede)
    0x25DEA521u,  // Fishbone Choker (Silver)
};

inline constexpr OutfitPreset kLuciaCat5[] = {
    {"罪城火烈鸟潮酷套装 (黑粉夹克+破洞牛仔)", "VC Flamingos Bomber Street", kLuciaFlamingos, 4},
    {"美式丹宁铆钉辣妹 (牛仔外套+牛仔热裤)", "Studded Denim & Cutoffs", kLuciaDenimHot, 4},
    {"街头黑唇连帽卫衣 (黑卫衣+渔夫帽+小白鞋)", "Drip Drops Lips Hoodie", kLuciaLipsHoodie, 4},
    {"日落海湾浅蓝卫衣 (浅蓝卫衣+挽脚牛仔裤)", "Key Lento Pale Blue Hoodie", kLuciaSunsetHoodie, 3},
    {"甜酷格纹学院风 (黑露脐+黄格百褶+白袜厚靴)", "Plaid Mini Skirt & Platforms", kLuciaPlaidSkirt, 6},
    {"Y2K 豹纹工装辣妹 (豹纹上衣+黑工装裙)", "Y2K Leopard Crop & Cargo", kLuciaLeopardStreet, 5},
    {"美式红格牛仔女郎 (皮牛仔帽+红格衫+牛仔靴)", "Red Plaid Western Cowgirl", kLuciaCowgirl, 4},
    {"鳄鱼皮西部牛仔辣妹 (鳄鱼牛仔帽+丹宁胸衣)", "Gator Western Denim Cowgirl", kLuciaGatorCowgirl, 4},
    {"洛圣都棒球皮袖夹克 (黑皮袖棒球服+黑紧牛)", "LS Pounders Leather Varsity", kLuciaVarsityStreet, 4},
    {"圣托卡普拉黑金潮牌 (黑金卫衣+虎纹牛仔裤)", "Santo Capra Black & Gold Street", kLuciaCapraStreet, 4},
    {"罪城花衬衫夏日街头 (青棕榈花衫+白牛仔短裤)", "Teal Palms Hawaiian & Cutoffs", kLuciaHawaiianStreet, 4},
    {"暗黑哥特皮热裤辣妹 (黑拉链卫衣+皮热裤长靴)", "Goth Zip Hoodie & Leather Shorts", kLuciaGothHotpants, 5},
};

// Lucia Category 6: Police, Tactical & Heist (10 sets)
inline constexpr uint32_t kLuciaPolice[] = {
    0xE1CD9FB3u,  // Army Cap (Black)
    0xAA9DECEFu,  // Body Armor (Black)
    0x54BF5F2Cu,  // Eris Elite Long Sleeve Top (Black Space Dye Melange)
    0x2B6BA4B2u,  // Clef Earbuds (Black)
    0x57BF7FA6u,  // Double Bar Aviators (Silver & Smoky)
    0x5D8591E7u,  // Cuffed Utility Cargos (Black)
    0xF4F941C2u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kLuciaSwat[] = {
    0xAA9DECEFu,  // Body Armor (Black)
    0x24F9B9B8u,  // Quarter Zip Tactical Shirt (Gray Camo)
    0xE2473AE8u,  // Full Respirator (Black)
    0xFD5152D1u,  // Clef Headphones (Black)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0x5D8591E7u,  // Cuffed Utility Cargos (Black)
    0x572496A3u,  // Combat Boots (Black)
};

inline constexpr uint32_t kLuciaNightOps[] = {
    0x09E213DEu,  // Aimtru Boonie Hat (Black)
    0x54BF5F2Cu,  // Eris Elite Long Sleeve Top (Black Space Dye Melange)
    0xAA9DECEFu,  // Body Armor (Black)
    0x196F5A4Fu,  // Neck Gaiter (Black)
    0x434E35A0u,  // Shooting Glasses (Black & Smoky)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0x5D8591E7u,  // Cuffed Utility Cargos (Black)
    0xF4F941C2u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kLuciaWoodland[] = {
    0x7B22D257u,  // Army Cap (Earthy Green)
    0x12289416u,  // Quarter Zip Tactical Shirt (Brown Camo)
    0xAA9DECEFu,  // Body Armor (Black)
    0xFFAC26C9u,  // Neck Gaiter (Dark Olive)
    0x342B975Bu,  // Shooting Glasses (Leafy Camo & Brown)
    0x48ED1019u,  // Pre-Loved Baggy Cargos (Green & Brown Camo)
    0x99700AADu,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kLuciaJungleAssault[] = {
    0xA6882921u,  // Army Cap (Earthy Camo)
    0x23509BD2u,  // Lightweight Windbreaker (Forest Camo)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x07F6B766u,  // Neck Gaiter (Green Duck Camo)
    0x16480369u,  // Cuffed Utility Cargos (Green Duck Camo)
    0x99700AADu,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr uint32_t kLuciaDesertSpecOps[] = {
    0x8D5B76C8u,  // Old Army Cap (Sandstone Digital Camo)
    0x12289416u,  // Quarter Zip Tactical Shirt (Brown Camo)
    0xAA9DECEFu,  // Body Armor (Black)
    0xF6B914EBu,  // Neck Gaiter (Beige & Green Camo)
    0x918AF9F1u,  // Cuffed Utility Cargos (Brown Digital Camo)
    0x07ADE72Bu,  // Lightweight Hiking Boots (Tan)
};

inline constexpr uint32_t kLuciaTigerRecon[] = {
    0x0F9EAF68u,  // Bigness Ski Mask (Navy & Green Tiger Camo)
    0x54BF5F2Cu,  // Eris Elite Long Sleeve Top (Black Space Dye Melange)
    0xAA9DECEFu,  // Body Armor (Black)
    0x17BB063Bu,  // Loose Fit Utility Cargos (Navy & Olive Tiger Camo)
    0xF4F941C2u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kLuciaHockeyHeist[] = {
    0x69BB712Bu,  // Hockey Mask (Wings of Flame)
    0x9DDD595Fu,  // Drip Drops Lips Hoodie (Black)
    0xAA9DECEFu,  // Body Armor (Black)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0x5D8591E7u,  // Cuffed Utility Cargos (Black)
    0x572496A3u,  // Combat Boots (Black)
};

inline constexpr uint32_t kLuciaSkiMaskHeist[] = {
    0x44F79A15u,  // 1 Hole Ski Mask (Black Rib Knit)
    0xE6E13A7Au,  // Vice Vinyl Zipped Hoodie (Black)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0xAA9DECEFu,  // Body Armor (Black)
    0x29F12AA7u,  // Loose Fit Utility Cargos (Black Contrast Stitch)
    0xF4F941C2u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kLuciaSummerSpecOps[] = {
    0xE1CD9FB3u,  // Army Cap (Black)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0xAA9DECEFu,  // Body Armor (Black)
    0x434E35A0u,  // Shooting Glasses (Black & Smoky)
    0x13788DE5u,  // Short Cargo Shorts (Earthy Digital Camo)
    0x99700AADu,  // Lightweight Tactical Boots (Earthy Green)
};

inline constexpr OutfitPreset kLuciaCat6[] = {
    {"VCPD 黑色战术女警 (黑军帽+防弹衣+耳麦)", "VCPD Tactical Female Officer", kLuciaPolice, 7},
    {"SWAT 都市重装女特警 (防弹衣+全黑呼吸面罩)", "SWAT Heavy Tactical Lucia", kLuciaSwat, 7},
    {"暗夜幽灵特种女兵 (黑奔尼帽+防弹衣+黑面罩)", "Night Ops Tactical Lucia", kLuciaNightOps, 8},
    {"林地迷彩女特种兵 (军绿军帽+棕迷彩衫+迷彩裤)", "Woodland Camo Commando", kLuciaWoodland, 7},
    {"丛林突击迷彩女兵 (迷彩军帽+林地风衣+绿鸭裤)", "Jungle Duck Camo Assault", kLuciaJungleAssault, 6},
    {"沙漠特战女兵 (沙色数码帽+棕迷彩+沙色战靴)", "Desert Tan Special Ops", kLuciaDesertSpecOps, 6},
    {"虎纹蒙面特种侦察兵 (虎纹头套+防弹衣+虎纹裤)", "Tiger Camo Recon Lucia", kLuciaTigerRecon, 5},
    {"烈焰曲棍球银行劫匪 (曲棍球面具+黑卫衣防弹衣)", "Flame Hockey Mask Heist", kLuciaHockeyHeist, 6},
    {"蒙面头套武装劫匪 (黑头套+拉链卫衣+防弹衣)", "Ski Mask Armed Heist", kLuciaSkiMaskHeist, 6},
    {"夏日特战迷彩短裤 (黑军帽+防弹衣+迷彩短裤)", "Summer Spec-Ops Cargo Shorts", kLuciaSummerSpecOps, 6},
};

// Lucia Category 7: Gym, Sports & Special Jobs (11 sets)
inline constexpr uint32_t kLuciaGym[] = {
    0x85C10CD2u,  // Santo Capra Sports Bra (Black & Gold)
    0x063F7DD9u,  // Santo Capra Training Leggings (Black & Gold)
    0x12510F45u,  // Plain Sports Socks (White)
    0x3009898Du,  // Classic Sneakers (White Mono)
};

inline constexpr uint32_t kLuciaSportRomper[] = {
    0x3C1B1F99u,  // Zipped Sleeveless Romper (Black)
    0xD4526D76u,  // Classic Tennis Shoes (White Mono)
    0x1DE6A322u,  // Flat Top Aviators (Magenta)
};

inline constexpr uint32_t kLuciaGymUnitard[] = {
    0x6AB9230Du,  // Eris Basics Unitard (Fuchsia)
    0xE5F3BFCFu,  // VC Narcos Headband (Neon Pink, Gray & White)
    0x12510F45u,  // Plain Sports Socks (White)
    0x3009898Du,  // Classic Sneakers (White Mono)
};

inline constexpr uint32_t kLuciaTennisGirl[] = {
    0xF08FDEFAu,  // Eris Origins Sports Bra (White & Black)
    0x1942ADB2u,  // Sports Skirt (White & Black Stripe)
    0x69318308u,  // Thong Bikini Bottoms (Ivory)
    0x12510F45u,  // Plain Sports Socks (White)
    0xD4526D76u,  // Classic Tennis Shoes (White Mono)
    0xDA7F0D1Eu,  // LS Pounders Visor (Black & White)
};

inline constexpr uint32_t kLuciaBasketball[] = {
    0xCA522232u,  // Vice City Narcos Jersey (Neon Pink)
    0xC1D7E7DBu,  // Vice City Narcos Shorts (Neon Pink)
    0xE5F3BFCFu,  // VC Narcos Headband (Neon Pink, Gray & White)
    0x12510F45u,  // Plain Sports Socks (White)
    0x3009898Du,  // Classic Sneakers (White Mono)
};

inline constexpr uint32_t kLuciaBiker[] = {
    0x9C3F71ECu,  // Classic Biker Jacket (Black Distressed Leather)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x2DFA5776u,  // Laced Leather Pants (Black Distressed)
    0x572496A3u,  // Combat Boots (Black)
    0xC3A45326u,  // Final Chapter Biker Helmet (Black Fiberglass)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
};

inline constexpr uint32_t kLuciaProRacer[] = {
    0xA20A9626u,  // Cloax Racer Jacket (Red & White)
    0x56D431CBu,  // Scoop Neck Tank (White)
    0x80BC2E88u,  // Open Face Motorcycle Helmet (White & Red)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0x2DFA5776u,  // Laced Leather Pants (Black Distressed)
    0x572496A3u,  // Combat Boots (Black)
};

inline constexpr uint32_t kLuciaMotocross[] = {
    0x54BF5F2Cu,  // Eris Elite Long Sleeve Top (Black Space Dye Melange)
    0x46F4D9D2u,  // Off-Road Motorcycle Helmet (Iridescent Green & Gold)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0xF951BDD0u,  // Motocross Pants (Navy, Red & Yellow)
    0xB777AC7Cu,  // Motocross Boots (Black, Red & Yellow)
};

inline constexpr uint32_t kLuciaHazmat[] = {
    0xDB6FFE03u,  // BDC Hazmat Suit (Light Teal)
    0xE2473AE8u,  // Full Respirator (Black)
    0x245E8B26u,  // garment_s01_gloveschemical_fr1_000_001
    0x572496A3u,  // Combat Boots (Black)
};

inline constexpr uint32_t kLuciaPilot[] = {
    0x6503C8C9u,  // Flight Helmet (Matte Green Star)
    0x9C48837Du,  // Eris Elite Bomber Jacket (Black)
    0xA8A35568u,  // Scoop Neck Tank (Black)
    0x51A1206Fu,  // Mayhem Racing Gloves (Black Skull Print & Orange)
    0x5071BD4Au,  // Tactical Cargos (Muted Green)
    0xF4F941C2u,  // Lightweight Tactical Boots (Black)
};

inline constexpr uint32_t kLuciaOnesie[] = {
    0xAD37E894u,  // Peewees x Mr Enigma Onesie (Vibrant Magenta)
    0xCE1A039Eu,  // Eris Basics Slides (Fuchsia & White)
};

inline constexpr OutfitPreset kLuciaCat7[] = {
    {"黑金健身辣妹 (圣托卡普拉运动内衣+瑜伽裤)", "Black & Gold Gym Athleisure", kLuciaGym, 4},
    {"罪城拉链运动连体短裤 (黑连体+粉墨镜)", "Black Sporty Zipped Romper", kLuciaSportRomper, 3},
    {"荧光粉健身连体紧身衣 (玫红连体+发带白鞋)", "Fuchsia Gym Unitard", kLuciaGymUnitard, 4},
    {"网球甜心运动短裙 (白运动内衣+网球裙+空顶帽)", "Tennis Skirt & Visor", kLuciaTennisGirl, 6},
    {"罪城霓虹篮球队辣妹 (粉球衣+粉短裤+发带)", "VC Narcos Basketball Girl", kLuciaBasketball, 5},
    {"暗夜机车女骑士 (经典皮机车服+皮裤+头盔手套)", "Black Leather Biker Girl", kLuciaBiker, 6},
    {"红白职业女赛车手 (红白赛车皮衣+头盔+手套)", "Pro Red & White Racer", kLuciaProRacer, 6},
    {"越野摩托女车手 (越野头盔+越野裤+越野靴)", "Motocross Pro Rider", kLuciaMotocross, 5},
    {"BDC 防化服套装 (浅青防化服+全黑防毒面具)", "BDC Hazmat Suit", kLuciaHazmat, 4},
    {"战斗机女飞行员 (军绿飞行头盔+黑夹克战术裤)", "Fighter Pilot Lucia", kLuciaPilot, 6},
    {"奇趣洋红连体动物睡衣 (萌趣连体衣+粉拖鞋)", "Magenta Animal Onesie", kLuciaOnesie, 2},
};

inline constexpr OutfitPresetCategory kLuciaOutfitPresetCategories[] = {
    {"晚礼服与鸡尾酒裙", "Evening & Cocktail Dresses", kLuciaCat0, 10},
    {"夜店辣妹与暗黑皮衣", "Nightclub, Leather & Corsets", kLuciaCat1, 10},
    {"比基尼、泳装与海滩", "Bikinis, Swimwear & Beach", kLuciaCat2, 12},
    {"内衣、居家与沐浴", "Lingerie, Lounge & Bath", kLuciaCat3, 8},
    {"西装、职场与名媛", "Suits, Blazers & Boss Lady", kLuciaCat4, 10},
    {"街头潮酷、丹宁与Y2K", "Street, Denim & Y2K", kLuciaCat5, 12},
    {"女警、特种作战与劫匪", "Police, Tactical & Heist", kLuciaCat6, 10},
    {"健身运动与特殊职业", "Gym, Sports & Special Jobs", kLuciaCat7, 11},
};
inline constexpr int kLuciaOutfitPresetCategoryCount = 8;
inline constexpr int kLuciaOutfitPresetTotalCount    = 83;

// Lucia Single Gear & Fashion Pieces (28 verified s01 / fr1 items)
inline constexpr GarmentPiece kLuciaSinglePieces[] = {
    {"露西亚黑色军帽", "Army Cap (Black)", 0xE1CD9FB3u},
    {"露西亚军绿色军帽", "Army Cap (Earthy Green)", 0x7B22D257u},
    {"露西亚黑色战术奔尼帽", "Aimtru Boonie Hat (Black)", 0x09E213DEu},
    {"露西亚战斗机飞行头盔", "Flight Helmet (Matte Green)", 0x6503C8C9u},
    {"露西亚黑机车头盔", "Biker Helmet (Black)", 0xC3A45326u},
    {"露西亚棕皮西部牛仔帽", "Cowboy Hat (Brown Leather)", 0x310C2F19u},
    {"露西亚宽檐编织遮阳帽", "Wide Brim Sun Hat (Straw)", 0x0A927230u},
    {"露西亚黑色军用防弹衣", "Black Body Armor (Lucia)", 0xAA9DECEFu},
    {"露西亚黑色战术面罩 (脖套)", "Black Neck Gaiter (Lucia)", 0x196F5A4Fu},
    {"露西亚全黑防毒呼吸面罩", "Black Full Respirator", 0xE2473AE8u},
    {"露西亚半覆式黑色防毒面具", "Black Half Respirator", 0x78B5145Fu},
    {"露西亚曲棍球面具 (烈焰之翼)", "Hockey Mask (Wings of Flame)", 0x69BB712Bu},
    {"露西亚黑色蒙面头套", "Black 1-Hole Ski Mask", 0x44F79A15u},
    {"露西亚赛车骷髅手套", "Mayhem Racing Gloves", 0x51A1206Fu},
    {"露西亚黑色降噪头戴耳机", "Clef Headphones (Black)", 0xFD5152D1u},
    {"露西亚黑色入耳耳麦", "Clef Earbuds (Black)", 0x2B6BA4B2u},
    {"露西亚金边黑镜飞行员墨镜", "Gold & Black Aviators", 0x7C0F552Bu},
    {"露西亚银边墨镜", "Silver & Smoky Aviators", 0x57BF7FA6u},
    {"露西亚黑钻猫眼墨镜", "Rhinestone Cat Eye Shades", 0x88390D3Du},
    {"露西亚暗黑蝴蝶墨镜", "Black Butterfly Shades", 0xAA4393DCu},
    {"露西亚金色镶钻身体链", "Bejeweled Body Chains (Gold)", 0x33B535E4u},
    {"露西亚金色鱼骨项圈", "Fishbone Choker (Gold)", 0x7C29D1B6u},
    {"露西亚克洛威克斯钻表 (金钻)", "Crowex Gold & Diamond Watch", 0xD9BFE381u},
    {"露西亚雪豹厚皮草外套", "Snow Leopard Fur Jacket", 0x0B505823u},
    {"露西亚白色浴巾", "White Bath Towel", 0xAFFEB862u},
    {"露西亚黑漆皮鳄鱼纹及膝长靴", "Black Croc Knee-High Boots", 0xF3D6736Bu},
    {"露西亚黑色轻便战术靴", "Black Tactical Boots (Lucia)", 0xF4F941C2u},
    {"露西亚黑漆皮尖头高跟鞋", "Black Patent Court Heels", 0xE89C5F5Fu},
};
inline constexpr int kLuciaSinglePieceCount = 28;
