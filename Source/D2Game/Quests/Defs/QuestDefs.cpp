#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestEngine.h"

using namespace D2Common::QuestDef;
using namespace D2Common::QuestEngine;

#include "Source/D2Game/Quests/Defs/QuestIds.h"

#define GOSSIP_ACCEPT_BLOOD_RAVEN 0x51   // the dialog lines of the vanilla quest
#define GOSSIP_CLAIM_BLOOD_RAVEN 0x5c
#define GOSSIP_ACCEPT_ANDARIEL 0xa6
#define GOSSIP_WARRIV_ACT2 0xb7
#define GOSSIP_ACCEPT_MALUS 0x92
#define GOSSIP_GIVE_MALUS 0xa3
#define ITEM_CODE_HDM 0x206d6468   // "hdm "
#define NPC_WARRIV NPC_WARRIV1

namespace D2Game::Quests::Defs {

// Text keys are the decimal ids of the vanilla string.tbl entries the old quest log used for this quest.
// Warriv's act introduction: a quest the player never sees, kept so other quests can ask whether the player has been
// welcomed to the act.
static void QUESTS_WarrivIntro() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.warriv_intro", 0, "");
    QUESTDEF_Hidden(&q);
    QUESTDEF_Legacy(&q, 0);  // QUEST_SpokeToWarriv: Warriv's greeting plays until this is set
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The free respec Akara gives for the Den of Evil: a quest the player never sees. Clearing the Den leaves its reward waiting
// (the vanilla bits RewardAwaits and JustCompleted, set by the code that grants it); using it finishes the quest.
static void QUESTS_FreeRespec() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.free_respec", 0, "");
    QUESTDEF_Hidden(&q);
    QUESTDEF_Legacy(&q, 41);  // QUEST_Respec
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_RESPEC_USED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Sisters' Burial Grounds: Kashya asks for Blood Raven, who waits in the Burial Grounds. A Sordid Introduction starts it when the player
// speaks to Kashya (QUESTACT_StartQuest), so there is no offer of its own. The text ids are the vanilla log's (gaQuestDescData_SistersBurialGrounds).
// Claiming the reward starts the Watchtower quest.
static void QUESTS_SistersBurialGrounds() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.sisters_burial_grounds", 0, "3715");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 2);  // QUEST_SistersBurialGrounds
    QUESTDEF_State(&q, "start");  // not started: the introduction starts it
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x52, QDLG_OPTION);
    QUESTDEF_Objective(&q, "enter", "3741", QEVENT_ENTER_LEVEL, LVL_BURIAL_GROUNDS, 1);
    QUESTDEF_OnObjectivesDone(&q, "slaying");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BLOODRAVEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "slaying");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x57, QDLG_OPTION);
    QUESTDEF_Status(&q, "3742", "3742");
    QUESTDEF_On(&q, QEVENT_KILL, MON_BLOODRAVEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x5c, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_KASHYA);
    QUESTDEF_LegacyBits(&q, 1 << 1);  // reward awaits
    QUESTDEF_Status(&q, "3743", "3743");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_KASHYA, GOSSIP_CLAIM_BLOOD_RAVEN);
    QUESTDEF_Do(&q, QUESTACT_Reward, NPC_KASHYA, "1");  // QREWARD_HIRE_MERC: Kashya's rogue
    QUESTDEF_Do(&q, QUESTACT_StartQuest, 0, "a1.watchtower");
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Say(&q, NPC_KASHYA, 0x5c, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The Search for Cain: Akara sends the player for the Scroll of Inifuss, which leads to Tristram and to Cain's cage.
static void QUESTS_SearchForCain() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.search_for_cain", 0, "3717");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 4);  // QUEST_TheSearchForCain
    QUESTDEF_Require(&q, QUESTREQ_QuestFinished, 0, "a1.sisters_burial_grounds");
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_AKARA, 0x61, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_ACCEPTED, D2QUEST_ANY);
    QUESTDEF_To(&q, "scroll");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_SCROLL_OF_INIFUSS, D2QUEST_ANY);
    QUESTDEF_To(&q, "decipher");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "scroll");
    QUESTDEF_Say(&q, NPC_AKARA, 0x63, QDLG_OPTION);
    QUESTDEF_Status(&q, "3744", "3744");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_SCROLL_OF_INIFUSS, D2QUEST_ANY);
    QUESTDEF_To(&q, "decipher");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "decipher");
    QUESTDEF_Say(&q, NPC_AKARA, 0x70, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_Status(&q, "3745", "3745");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_DECIPHERED, D2QUEST_ANY);
    QUESTDEF_To(&q, "stones");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "stones");
    QUESTDEF_Say(&q, NPC_AKARA, 0x75, QDLG_OPTION);
    QUESTDEF_Status(&q, "3746", "3746");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIRN_SOLVED, D2QUEST_ANY);
    QUESTDEF_To(&q, "rescue");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "rescue");
    QUESTDEF_Say(&q, NPC_AKARA, 0x75, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 4);  // step 4: the stones are solved
    QUESTDEF_Status(&q, "3747", "3747");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_RESCUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_AKARA, 0x76, QDLG_SAY);
    QUESTDEF_Say(&q, NPC_CAIN5, 0x7b, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_LegacyBits(&q, (1 << 1) | (1 << 13));  // reward awaits, just completed
    QUESTDEF_Status(&q, "3734", "3734");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_CAIN_REPORTED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Say(&q, NPC_AKARA, 0x76, QDLG_OPTION);
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Tools of the Trade: bring Charsi the Horadric Malus from the Barracks. Her reward, an imbued item, is claimed from the
// item screen; that is what finishes the quest.
static void QUESTS_ToolsOfTheTrade() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.tools_of_the_trade", 0, "3716");
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_Legacy(&q, 3);  // QUEST_ToolsOfTheTrade
    QUESTDEF_Require(&q, QUESTREQ_QuestFinished, 0, "a1.search_for_cain");
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_CHARSI, 0x92, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CHARSI);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CHARSI, GOSSIP_ACCEPT_MALUS);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "carrying");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_CHARSI, 0x96, QDLG_OPTION);
    QUESTDEF_Status(&q, "3755", "3755");
    QUESTDEF_On(&q, QEVENT_ITEM_PICKUP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "carrying");
    QUESTDEF_State(&q, "carrying");
    QUESTDEF_Say(&q, NPC_CHARSI, 0xa3, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CHARSI);
    QUESTDEF_Status(&q, "3756", "3756");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CHARSI, GOSSIP_GIVE_MALUS);
    QUESTDEF_If(&q, QUESTREQ_HasItem, ITEM_CODE_HDM, "");
    QUESTDEF_Do(&q, QUESTACT_RemoveItem, ITEM_CODE_HDM, "");
    QUESTDEF_To(&q, "imbue");
    QUESTDEF_On(&q, QEVENT_ITEM_DROP, ITEM_HORADRIC_MALUS, D2QUEST_ANY);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_State(&q, "imbue");
    QUESTDEF_LegacyBits(&q, 1 << 1);  // reward awaits: Charsi's imbue
    QUESTDEF_Status(&q, "3733", "3733");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_TOOLS_IMBUED, D2QUEST_ANY);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// The Forgotten Tower: go down to the Countess. The quest is complete when she dies; there is nobody to report to.
static void QUESTS_ForgottenTower() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.forgotten_tower", 0, "3718");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 5);  // QUEST_ForgottenTower
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_TOWER_TOME_READ, D2QUEST_ANY);
    QUESTDEF_To(&q, "descend");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_FORGOTTEN_TOWER, D2QUEST_ANY);
    QUESTDEF_To(&q, "descend");
    QUESTDEF_State(&q, "descend");
    QUESTDEF_Status(&q, "3751", "3751");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_TOWER_CELLAR5, D2QUEST_ANY);
    QUESTDEF_To(&q, "countess");
    QUESTDEF_On(&q, QEVENT_KILL, D2QUEST_ANY, SUPERUNIQUE_COUNTESS);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "countess");
    QUESTDEF_Status(&q, "3752", "3752");
    QUESTDEF_On(&q, QEVENT_KILL, D2QUEST_ANY, SUPERUNIQUE_COUNTESS);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Sisters to the Slaughter: Andariel, at the bottom of the Catacombs. Warriv takes the player east afterwards.
static void QUESTS_SistersToTheSlaughter() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.sisters_to_the_slaughter", 0, "3719");
    QUESTDEF_Credit(&q, QCREDIT_PARTY);
    QUESTDEF_Legacy(&q, 6);  // QUEST_SistersToTheSlaughter
    QUESTDEF_State(&q, "start");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xa6, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_CAIN5, GOSSIP_ACCEPT_ANDARIEL);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS1, D2QUEST_ANY);
    QUESTDEF_To(&q, "hunting");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS4, D2QUEST_ANY);
    QUESTDEF_To(&q, "lair");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");  // QREWARD_ACT_CLEARED
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "hunting");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xa7, QDLG_OPTION);
    QUESTDEF_Status(&q, "3758", "3758");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_CATACOMBS4, D2QUEST_ANY);
    QUESTDEF_To(&q, "lair");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "lair");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xad, QDLG_OPTION);
    QUESTDEF_Status(&q, "3759", "3759");
    QUESTDEF_On(&q, QEVENT_KILL, MON_ANDARIEL, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "3");
    QUESTDEF_To(&q, "report");
    QUESTDEF_State(&q, "report");
    QUESTDEF_Say(&q, NPC_CAIN5, 0xb8, QDLG_SAY);
    QUESTDEF_Say(&q, NPC_WARRIV, 0xb7, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CAIN5);
    QUESTDEF_Icon(&q, NPC_WARRIV);
    QUESTDEF_LegacyBits(&q, (1 << 1) | (1 << 13));  // reward awaits, just completed
    QUESTDEF_Status(&q, "3760", "3760");
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_WARRIV1, GOSSIP_WARRIV_ACT2);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_LegacyBits(&q, 1 << 0);  // completed
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// What Remains: Warriv says the player's gear is still in the Yeti cave. In the second level of the cave there is a corpse for
// each class (Objects.txt, OBJ_CORPSE_FIRST on); only the one of the player's own class counts, and only while this quest is
// active. Using it drops the treasure class for the class and finishes the quest.
#define STR_WHAT_REMAINS_TITLE "30109"
#define STR_WHAT_REMAINS_CAVE "30110"
#define STR_WHAT_REMAINS_SEARCH "30111"
#define LVL_YETI_DEN 12
#define LVL_YETI_FEEDING_GROUNDS 16
static void QUESTS_WhatRemains() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.what_remains", 0, STR_WHAT_REMAINS_TITLE);
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, D2QUEST_ANY);
    QUESTDEF_To(&q, "cave");
    QUESTDEF_State(&q, "cave");
    QUESTDEF_Status(&q, STR_WHAT_REMAINS_CAVE, STR_WHAT_REMAINS_CAVE);
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_YETI_DEN, D2QUEST_ANY);
    QUESTDEF_To(&q, "search");
    QUESTDEF_On(&q, QEVENT_ENTER_LEVEL, LVL_YETI_FEEDING_GROUNDS, D2QUEST_ANY);
    QUESTDEF_To(&q, "search");
    QUESTDEF_State(&q, "search");
    QUESTDEF_Status(&q, STR_WHAT_REMAINS_SEARCH, STR_WHAT_REMAINS_SEARCH);
    QUESTDEF_On(&q, QEVENT_OBJECT_USE, D2QUEST_ANY, D2QUEST_ANY);
    QUESTDEF_If(&q, QUESTREQ_EventClass, 0, "");  // the event says which class the corpse belongs to
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "4");      // QREWARD_CLASS_TC
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// A Sordid Introduction: the first conversations of the game. Warriv sends the player to Gheed (500 gold), Gheed to Akara,
// Akara to Kashya, Kashya to Charsi, and Charsi hands over a crafted item of the player's class (item level 2, the fixed
// prefix of MagicPrefix.txt "<Class> Beginner's"). Talking to the NPC at its turn is the whole of each step.
#define STR_SORDID_TITLE "30100"
#define STR_SORDID_GHEED "30101"
#define STR_SORDID_AKARA "30102"
#define STR_SORDID_KASHYA "30103"
#define STR_SORDID_CHARSI "30104"
#define STR_SORDID_SAY_WARRIV 30105
#define STR_SORDID_SAY_GHEED 30106
#define STR_SORDID_SAY_AKARA 30107
#define STR_SORDID_SAY_KASHYA 30112
#define STR_SORDID_SAY_CHARSI 30108
static void QUESTS_SordidIntroduction() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.sordid_introduction", 0, STR_SORDID_TITLE);
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_State(&q, "start");
    QUESTDEF_On(&q, QEVENT_CUSTOM, QCUSTOM_WARRIV_GREETED, D2QUEST_ANY);
    QUESTDEF_To(&q, "gheed");
    QUESTDEF_State(&q, "gheed");
    QUESTDEF_Status(&q, STR_SORDID_GHEED, STR_SORDID_GHEED);
    QUESTDEF_Say(&q, NPC_GHEED, STR_SORDID_SAY_GHEED, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_GHEED);
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_GHEED, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 500, "6");  // QREWARD_DROP_GOLD: Gheed drops it, where the player sees it
    QUESTDEF_To(&q, "akara");
    QUESTDEF_State(&q, "akara");
    QUESTDEF_Status(&q, STR_SORDID_AKARA, STR_SORDID_AKARA);
    QUESTDEF_Say(&q, NPC_AKARA, STR_SORDID_SAY_AKARA, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_AKARA);
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_AKARA, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_StartQuest, 0, "a1.taking_inventory");  // Akara's job for the player
    QUESTDEF_To(&q, "kashya");
    QUESTDEF_State(&q, "kashya");
    QUESTDEF_Status(&q, STR_SORDID_KASHYA, STR_SORDID_KASHYA);
    QUESTDEF_Say(&q, NPC_KASHYA, STR_SORDID_SAY_KASHYA, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_KASHYA);
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_KASHYA, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_StartQuest, 0, "a1.sisters_burial_grounds");  // Kashya's job for the player
    QUESTDEF_To(&q, "charsi");
    QUESTDEF_State(&q, "charsi");
    QUESTDEF_Status(&q, STR_SORDID_CHARSI, STR_SORDID_CHARSI);
    QUESTDEF_Say(&q, NPC_CHARSI, STR_SORDID_SAY_CHARSI, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_CHARSI);
    QUESTDEF_On(&q, QEVENT_NPC_TALK, NPC_CHARSI, D2QUEST_ANY);
    QUESTDEF_Do(&q, QUESTACT_Reward, 0, "5");  // QREWARD_CLASS_CRAFTED
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Taking Inventory: Akara wants quills from the Quill Rats. A Sordid Introduction starts it when the player speaks to Akara. The reward is
// stock in Akara's shop: the slots of Vendors.txt whose Quest column is this quest.
#define STR_INVENTORY_TITLE "30124"
#define STR_INVENTORY_STATUS "30125"
#define STR_INVENTORY_SAY_AKARA 30126
#define QUILLS_WANTED "10"
static void QUESTS_TakingInventory() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.taking_inventory", 0, STR_INVENTORY_TITLE);
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_State(&q, "start");  // not started: the introduction starts it
    QUESTDEF_State(&q, "collecting");
    QUESTDEF_Status(&q, STR_INVENTORY_STATUS, STR_INVENTORY_STATUS);
    QUESTDEF_Say(&q, NPC_AKARA, STR_INVENTORY_SAY_AKARA, QDLG_OPTION);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_AKARA, STR_INVENTORY_SAY_AKARA);
    QUESTDEF_If(&q, QUESTREQ_HasItems, ITEMCODE_QUILL, QUILLS_WANTED);
    QUESTDEF_Do(&q, QUESTACT_TakeItems, ITEMCODE_QUILL, QUILLS_WANTED);
    QUESTDEF_To(&q, "done");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

// Watchtower: Kashya gives the player a message for the lookout of the Watchtower, and the player takes it there. Claiming the reward of
// Sisters' Burial Grounds starts it. A player who drops the message gets another from Kashya.
#define STR_WATCHTOWER_TITLE "30127"
#define STR_WATCHTOWER_DELIVER "30128"
#define STR_WATCHTOWER_SAY_LOOKOUT 30129
#define STR_WATCHTOWER_LOST "30130"
#define STR_WATCHTOWER_SAY_KASHYA 30131
static void QUESTS_Watchtower() {
    D2QuestBuilderStrc q;
    QUESTDEF_Begin(&q, "a1.watchtower", 0, STR_WATCHTOWER_TITLE);
    QUESTDEF_Credit(&q, QCREDIT_PERSONAL);
    QUESTDEF_State(&q, "start");  // not started: the Burial Grounds quest starts it
    QUESTDEF_State(&q, "deliver");
    QUESTDEF_OnEnter(&q, QUESTACT_GiveItem, ITEMCODE_ROGUE_MISSIVE, "");
    QUESTDEF_Status(&q, STR_WATCHTOWER_DELIVER, STR_WATCHTOWER_DELIVER);
    QUESTDEF_Say(&q, NPC_WATCHTOWER_LOOKOUT, STR_WATCHTOWER_SAY_LOOKOUT, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_WATCHTOWER_LOOKOUT);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_WATCHTOWER_LOOKOUT, STR_WATCHTOWER_SAY_LOOKOUT);
    QUESTDEF_If(&q, QUESTREQ_HasItem, ITEMCODE_ROGUE_MISSIVE, "");
    QUESTDEF_Do(&q, QUESTACT_RemoveItem, ITEMCODE_ROGUE_MISSIVE, "");
    QUESTDEF_To(&q, "done");
    QUESTDEF_On(&q, QEVENT_ITEM_DROP, ITEMCODE_ROGUE_MISSIVE, D2QUEST_ANY);
    QUESTDEF_To(&q, "lost");
    QUESTDEF_State(&q, "lost");
    QUESTDEF_Status(&q, STR_WATCHTOWER_LOST, STR_WATCHTOWER_LOST);
    QUESTDEF_Say(&q, NPC_KASHYA, STR_WATCHTOWER_SAY_KASHYA, QDLG_SAY);
    QUESTDEF_Icon(&q, NPC_KASHYA);
    QUESTDEF_On(&q, QEVENT_GOSSIP, NPC_KASHYA, STR_WATCHTOWER_SAY_KASHYA);
    QUESTDEF_To(&q, "deliver");
    QUESTDEF_State(&q, "done");
    QUESTDEF_Finished(&q, QOUTCOME_SUCCESS);
    QUESTDEF_Register(&q);
}

void QUESTDEFS_RegisterAct1() {
    QUESTS_SistersBurialGrounds();
    QUESTS_SearchForCain();
    QUESTS_ToolsOfTheTrade();
    QUESTS_ForgottenTower();
    QUESTS_SistersToTheSlaughter();
    QUESTS_WarrivIntro();
    QUESTS_FreeRespec();
    QUESTS_WhatRemains();
    QUESTS_SordidIntroduction();
    QUESTS_TakingInventory();
    QUESTS_Watchtower();
}

void QUESTDEFS_RegisterAll() {
    QUESTDEF_ClearRegistry();
    QUESTDEFS_RegisterAct1();
}

} // namespace D2Game::Quests::Defs
