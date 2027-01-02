#pragma once
// Ids the quest definitions refer to. They are the values of the game's own enums (D2Headers/d2_enums.h: eD2MonsterClassId,
// eD2LevelId, eD2SuperUniqueId) and item codes, written out as numbers so the
// definitions have no dependency on the game's headers.

// Town people (monster classes)
#define NPC_GHEED 147
#define NPC_AKARA 148
#define NPC_KASHYA 150
#define NPC_CHARSI 154
#define NPC_WARRIV1 155
#define NPC_WARRIV2 175
#define NPC_ATMA 176
#define NPC_DROGNAN 177
#define NPC_FARA 178
#define NPC_GREIZ 198
#define NPC_ELZIX 199
#define NPC_GEGLASH 200
#define NPC_JERHYN 201
#define NPC_LYSANDER 202
#define NPC_MESHIF1 210
#define NPC_CAIN1 146
#define NPC_CAIN2 244
#define NPC_CAIN3 245
#define NPC_CAIN4 246
#define NPC_CAIN5 265
#define NPC_ASHEARA 252
#define NPC_HRATLI 253
#define NPC_ALKOR 254
#define NPC_ORMUS 255
#define NPC_NATALYA 297
#define NPC_MESHIF2 264
#define NPC_TYRAEL1 251
#define NPC_TYRAEL2 367
#define NPC_TYRAEL3 521
#define NPC_LARZUK 511
#define NPC_DREHYA 512
#define NPC_MALAH 513
#define NPC_QUALKEHK 515
#define NPC_CAIN6 520
#define NPC_WATCHTOWER_LOOKOUT 608 // Lookout of the Watchtower (MonStats.txt watchnpc)

// Bosses (monster classes)
#define MON_ANDARIEL 156
#define MON_DURIEL 211
#define MON_RADAMENT 229
#define MON_MEPHISTO 242
#define MON_DIABLO 243
#define MON_SUMMONER 250
#define MON_IZUAL 256
#define MON_BLOODRAVEN 267

// Super uniques (the nB of a kill). A name stands for the row of superuniques.txt whose Superunique column it is: see gaQuestSuperUniques in QuestHost.cpp.
#define SUPERUNIQUE_BASE 0x10000
#define SUPERUNIQUE_COUNTESS (SUPERUNIQUE_BASE + 0) // "The Countess"

// Levels
#define LVL_DEN_OF_EVIL 8
#define LVL_BURIAL_GROUNDS 17
#define LVL_FORGOTTEN_TOWER 20
#define LVL_TOWER_CELLAR1 21
#define LVL_TOWER_CELLAR5 25
#define LVL_CATACOMBS1 34
#define LVL_CATACOMBS4 37
#define LVL_TRISTRAM 38

// Corpses of What Remains: rows of Objects.txt (the row is the class), one per player class in the game's class order
// (Amazon, Sorceress, Necromancer, Paladin, Barbarian, Druid, Assassin). A DS1 places one as type 2, id = row + 150.
#define OBJ_CORPSE_FIRST 573
#define OBJ_CORPSE_COUNT 7
#define OBJ_CORPSE_CLASSES { 573, 574, 575, 576, 577, 578, 579 }

// Items as four character codes packed the way the game packs them: the pickup and drop events carry the code of the item
#define ITEM_HORADRIC_MALUS 0x206d6468     // "hdm "
#define ITEM_SCROLL_OF_INIFUSS 0x20736b62  // "bks "

#define ITEMCODE_QUILL 0x206c6c71          // "qll "
#define ITEMCODE_ROGUE_MISSIVE 0x20317172  // "rq1 "
